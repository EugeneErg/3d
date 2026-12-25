// Water that cannot be compressed. Pieces of water carry motion, a grid makes sure that as much flows in as out.
// Zhu and Bridson 2005 (FLIP), Jiang et al. 2015 (APIC); pressure to the end by multigrid (McAdams et al. 2010);
// volume is kept by a second solve of the same kind, for density (Kugelstadt et al. 2019). Stiff bodies enter the same pressure equation
// with their own mass and volume, so water carries, pushes and holds them (Archimedes is not written anywhere).
#pragma once
#include "poisson.hpp"
#include "world.hpp"

namespace stiff {

class Water {
 public:
  static constexpr int maxPatches = 4000;
  static constexpr int maxDrops = 90000, maxCells = 130000, perCell = 8;
  static constexpr real density = 1000, heatCapacity = 4186, boiling = 373.15f, steamHeat = 2.26e6f, freezing = 273.15f, iceHeat = 3.34e5f;

  struct Drop { Vec3 x, v; Vec3 slope[3]; real temperature, hidden; };  // hidden: J/kg on the way to steam (+) or to ice (-)
  int rounds = 0;  // the last solve took so many
  int count = 0;
  Drop drop[maxDrops];
  real cell = 0.02f, per = 50;  // size of a cell and one over it
  int n[3] = {0, 0, 0};
  int boiled = 0, frozen = 0, drained = 0;
  struct Jet { bool on = false; Vec3 at, velocity; real radius = 0.02f, temperature = 290; } jet;
  // Air around: its temperature and how well it passes heat, W/(m2 K). Still air 10, a hot fan about 60.
  real airTemperature = 293, airTouch = 10;
  int ice = -1;  // the substance that water turns into
  bool drain = false;  // the floor is a grate
  int most = maxDrops;  // the jet stops when the vessel holds so many
  bool asleep = false;  // still water is a finished answer: nothing to compute until something touches it

  bool open(Vec3 size, real h) {
    count = boiled = frozen = drained = 0;
    owing = 0;
    jet = Jet{};
    airTemperature = 293; airTouch = 10;
    drain = false;
    poured = idle = quiet = unheated = 0;
    turn = 0;
    asleep = drawn = false;
    most = maxDrops;
    cell = h;
    per = 1 / h;
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / h + real(0.5));
    rowY = n[0] + 1;
    rowZ = rowY * (n[1] + 1);
    if ((n[0] + 1) * (n[1] + 1) * (n[2] + 1) > maxCells) { n[0] = n[1] = n[2] = 0; return false; }
    if (Poisson::needed(n) > Poisson::maxCells) { n[0] = n[1] = n[2] = 0; return false; }
    balance.open(n);
    for (int i = 0; i < maxCells; i++) pressure[i] = excess[i] = 0;
    return true;
  }
  real volumeOfDrop() const { return cell * cell * cell / perCell; }
  bool add(Vec3 x, Vec3 v, real temperature) {
    if (count >= maxDrops || !n[0]) return false;
    Drop& d = drop[count++];
    d = Drop{};
    for (int a = 0; a < 3; a++) x[a] = clamp(x[a], edge(), n[a] * cell - edge());
    d.x = x; d.v = v;
    d.temperature = temperature;
    return true;
  }
  void fill(Vec3 lo, Vec3 hi, real temperature) {
    real s = cell / 2;
    for (real z = lo.z + s / 2; z < hi.z; z += s)
      for (real y = lo.y + s / 2; y < hi.y; y += s)
        for (real x = lo.x + s / 2; x < hi.x; x += s)
          add(Vec3{x, y, z} + Vec3{chance() - real(0.5), chance() - real(0.5), chance() - real(0.5)} * (s * real(0.5)), {}, temperature);
  }

  void step(World& w, real dt, real heatPace) {
    if (!n[0]) return;
    // Without water only heat is left to follow, and it is slow.
    idle += dt;
    if (!count && !jet.on && idle < real(0.066)) return;
    const real waited = idle;
    idle = 0;
    if (asleep && !disturbed(w)) {
      if (waited < real(0.05)) { idle = waited; return; }  // only heat goes on, seldom
      drawBodies(w);
      heat(w, (waited + unheated) * heatPace);
      unheated = 0;
      return;
    }
    pour(dt);
    drawBodies(w);
    if (count) {
      move(w, dt);
      if (++turn % 8 == 0) sort();
      if (turn % 2) evenOut(w);  // drops crowd slowly: every second step is enough
      gather();
      project(w, dt);
      scatter(w, dt);
      rest(w, dt);
    }
    unheated += waited;
    if (turn % 3 && count) return;  // heat is slower than motion
    heat(w, unheated * heatPace);
    unheated = 0;
  }

  // --- the surface, for drawing ------------------------------------------------------------------------------------
  // How full of water each eighth of a cell is, 0..255; the surface runs at one half. Water at a wall is counted as if it went on
  // behind it, and matter in water as if it were not there, so the surface reaches walls, corners and bodies exactly.
  static constexpr int maxFine = 900000, maxLoose = 20000;
  unsigned char film[maxFine];
  int fine[3] = {0, 0, 0}, filmed = 0;  // filmed: number of the picture, changes only when the water does
  Vec3 loose[maxLoose];                 // drops too small to be seen in the field
  int looses = 0;

  void draw() {
    if (!n[0]) { fine[0] = looses = 0; return; }
    if (asleep && drawn) return;
    drawn = asleep;
    filmed++;
    const real perHalf = 2 * per;
    for (int a = 0; a < 3; a++) fine[a] = 2 * n[a];
    const int X = 1, Y = fine[0], Z = fine[0] * fine[1], total = Z * fine[2];
    if (total > maxFine) { fine[0] = looses = 0; return; }
    for (int i = 0; i < total; i++) thick[i] = 0;
    auto locate = [&](Vec3 x, real* t) {
      int c[3];
      for (int a = 0; a < 3; a++) { const real q = clamp(x[a] * perHalf - real(0.5), 0, real(fine[a]) - real(1.0005)); c[a] = int(q); t[a] = q - real(c[a]); }
      return c[0] + c[1] * Y + c[2] * Z;
    };
    for (int i = 0; i < count; i++) {
      real t[3];
      real* f = thick + locate(drop[i].x, t);
      const Four part = {(1 - t[1]) * (1 - t[2]), t[1] * (1 - t[2]), (1 - t[1]) * t[2], t[1] * t[2]}, far = part * t[0], near = part - far;
      f[0] += near[0]; f[X] += far[0]; f[Y] += near[1]; f[Y + X] += far[1]; f[Z] += near[2]; f[Z + X] += far[2]; f[Y + Z] += near[3]; f[Y + Z + X] += far[3];
    }
    for (int pass = 0; pass < 3; pass++) blur(thick, Y, Z);
    if (anyBody) {
      for (int k = 0, e = 0; k < fine[2]; k++) for (int j = 0; j < fine[1]; j++) for (int i = 0; i < fine[0]; i++, e++) room[e] = distance[at(i >> 1, j >> 1, k >> 1)] > cell * 2 ? real(1) : clamp(real(0.5) + gap(i, j, k) * perHalf, 0, 1);
      for (int pass = 0; pass < 3; pass++) blur(room, Y, Z);
      for (int e = 0; e < total; e++) thick[e] /= max(room[e], real(0.12));
    }
    for (int e = 0; e < total; e++) film[e] = static_cast<unsigned char>(clamp(thick[e] * real(255) + real(0.5), 0, 255));
    looses = 0;
    for (int i = 0; i < count && looses < maxLoose; i++) {
      real t[3];
      const int e = locate(drop[i].x, t);
      if (max(thick[e], thick[e + X + Y + Z]) < real(0.3)) loose[looses++] = drop[i].x;
    }
  }

 private:
  bool drawn = false;
  // Distance to the nearest body at the middle of an eighth of a cell.
  real gap(int i, int j, int k) const {
    const int c[3] = {i, j, k};
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) { const int own = c[a] >> 1, other = c[a] & 1 ? own + 1 : own - 1; lo[a] = own; hi[a] = other < 0 ? 0 : other >= n[a] ? n[a] - 1 : other; }
    real sum = 0;
    for (int m = 0; m < 8; m++)
      sum += min(distance[at(m & 1 ? hi[0] : lo[0], m & 2 ? hi[1] : lo[1], m & 4 ? hi[2] : lo[2])], cell * 2) * ((m & 1 ? real(0.25) : real(0.75)) * (m & 2 ? real(0.25) : real(0.75)) * (m & 4 ? real(0.25) : real(0.75)));
    return sum;
  }
  // Each value becomes a quarter, a half and a quarter of itself and its neighbours, along all three axes.
  void blur(real* f, int Y, int Z) {
    for (int k = 0; k < fine[2]; k++) for (int j = 0; j < fine[1]; j++) {
      real* r = f + j * Y + k * Z;
      real last = r[0];
      for (int i = 0; i < Y; i++) { const real own = r[i], next = i + 1 < Y ? r[i + 1] : own; r[i] = own * real(0.5) + (last + next) * real(0.25); last = own; }
    }
    for (int k = 0; k < fine[2]; k++) across(f + k * Z, Y, fine[1], Y);
    across(f, Z, fine[2], Z);
  }
  // Rows of `width` numbers that follow each other at `stride`.
  void across(real* f, int stride, int rows, int width) {
    for (int i = 0; i < width; i++) line[i] = f[i];
    for (int j = 0; j < rows; j++) {
      real* __restrict r = f + j * stride;
      real* __restrict line = this->line;
      if (j + 1 == rows) { for (int i = 0; i < width; i++) r[i] = r[i] * real(0.75) + line[i] * real(0.25); break; }
      const real* __restrict next = r + stride;
      for (int i = 0; i < width; i++) { const real own = r[i]; r[i] = own * real(0.5) + (line[i] + next[i]) * real(0.25); line[i] = own; }
    }
  }
  bool disturbed(World& w) {
    bool wake = jet.on || count != sleepers || boiled + frozen != changes;
    for (int b = 0; b < w.bodies && !wake; b++) {
      const Body& body = w.body[b];
      wake = body.alive && !body.fixed && !body.asleep();
    }
    if (!wake) return false;
    asleep = false;
    // Ice that slowly melts or grows is no reason for waves.
    real fastest = jet.on ? real(1) : real(0);
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed) fastest = max(fastest, length(w.body[b].v));
    quiet = fastest < real(0.12) ? real(1.2) : real(0);
    return true;
  }
  // Slow water is slowed more and more, and then stops for good. Real water does the same, only by friction in films thinner than a cell.
  void rest(World& w, real dt) {
    real sum = 0, fastest = 0;
    for (int i = 0; i < count; i++) sum += dot(drop[i].v, drop[i].v);
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed && !w.body[b].asleep()) fastest = max(fastest, length(w.body[b].v) + length(w.body[b].w) * w.body[b].radius);
    const bool slow = !jet.on && sum < count * real(0.06 * 0.06) && fastest < real(0.12);
    quiet = slow ? quiet + dt : max(0, quiet - 3 * dt);
    if (quiet <= 0) return;
    const real keep = exp(-dt * 6 * min(quiet, 2));
    for (int i = 0; i < count; i++) drop[i].v = drop[i].v * keep;
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].ball) w.body[b].v = w.body[b].v * keep, w.body[b].w = w.body[b].w * keep;
    if (quiet < real(1.6)) return;
    asleep = true;
    sleepers = count;
    changes = boiled + frozen;
    for (int i = 0; i < count; i++) drop[i].v = {}, drop[i].slope[0] = drop[i].slope[1] = drop[i].slope[2] = {};
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed) w.body[b].calm = Body::sleepAfter, w.body[b].v = w.body[b].w = w.body[b].push = w.body[b].twist = {};
  }

  static constexpr int none = -1;
  real edge() const { return cell * real(0.02); }
  int at(int i, int j, int k) const { return i + rowY * j + rowZ * k; }
  int stride(int a) const { return a == 0 ? 1 : a == 1 ? rowY : rowZ; }
  int cellOf(Vec3 x) const { return at(along(x.x, 0), along(x.y, 1), along(x.z, 2)); }
  int along(real x, int a) const { return int(clamp(x * per, 0, real(n[a]) - real(0.001))); }
  real chance() { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return static_cast<real>(random & 0xffffff) / 16777216; }

  // --- bodies on the grid ---------------------------------------------------------------------------------------
  // Which body stands in each cell, and which share of every face between cells it covers.
  void drawBodies(World& w) {
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) owner[i] = none, distance[i] = 1e30f;
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) cover[a][i] = 0;
    anyBody = false;
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (!body.alive || (body.ball && body.radius < cell)) continue;
      anyBody = true;
      if (body.ball) { drawShape(b, body.x, body.radius, none, [&](Vec3 x) { return length(x - body.x) - body.radius; }); continue; }
      Mat3 r = body.q.matrix();
      for (int p = body.piece; p >= 0; p = w.piece[p].next) {
        const Piece& s = w.piece[p];
        drawShape(b, body.x + r * s.centre, s.radius, p, [&](Vec3 x) {
          Vec3 q = back(r, x - body.x);
          real most = -1e30f;
          for (int f = 0; f < s.shape.faces; f++) most = max(most, dot(s.shape.face[f].normal, q) - s.shape.face[f].distance);
          return most;
        });
        // A piece thinner than a cell may miss every centre, but it is still there.
        int e = cellOf(body.x + r * s.centre);
        if (owner[e] == none) owner[e] = nearBody[e] = b, ownPiece[e] = p, distance[e] = 0;
      }
    }
  }
  template <class F>
  void drawShape(int b, Vec3 centre, real radius, int p, F&& far) {
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) {
      lo[a] = int(clamp((centre[a] - radius) / cell - 1, 0, n[a]));
      hi[a] = int(clamp((centre[a] + radius) / cell + 1, 0, n[a]));
    }
    for (int k = lo[2]; k <= hi[2]; k++)
      for (int j = lo[1]; j <= hi[1]; j++)
        for (int i = lo[0]; i <= hi[0]; i++) {
          int e = at(i, j, k);
          Vec3 x = Vec3{real(i), real(j), real(k)} * cell;
          real h = cell / 2, d = far(x + Vec3{h, h, h});
          if (d < distance[e]) distance[e] = d, ownPiece[e] = p, nearBody[e] = b;
          if (d < 0) owner[e] = b;
          Vec3 middle[3] = {{0, h, h}, {h, 0, h}, {h, h, 0}};
          for (int a = 0; a < 3; a++) {
            real c = clamp(real(0.5) - far(x + middle[a]) / cell, 0, 1);
            if (c > cover[a][e]) cover[a][e] = c, coverBy[a][e] = b;
          }
        }
  }

  void pour(real dt) {
    if (jet.on && count < most) {
      real speed = length(jet.velocity);
      poured += real(3.1416) * jet.radius * jet.radius * speed * dt / volumeOfDrop();
      Vec3 f = jet.velocity * (1 / speed), a = Polyhedron::unit(cross(f, abs(f.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), b = cross(f, a);
      for (; poured >= 1; poured--) {
        real x, y;
        do x = chance() * 2 - 1, y = chance() * 2 - 1; while (x * x + y * y > 1);
        add(jet.at + (a * x + b * y) * jet.radius + jet.velocity * (chance() * dt), jet.velocity, jet.temperature);
      }
    }
    if (drain)
      for (int i = 0; i < count;) {
        if (drop[i].x.y < cell && chance() < dt * 6) drop[i] = drop[--count], drained++;
        else i++;
      }
  }

  // Drops of one cell lie side by side in memory, so the grid is not read at random.
  void sort() {
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i <= total; i++) list[i] = 0;
    for (int i = 0; i < count; i++) list[cellOf(drop[i].x)]++;
    for (int i = 0, sum = 0; i < total; i++) { int m = list[i]; list[i] = sum; sum += m; }
    for (int i = 0; i < count; i++) sorted[list[cellOf(drop[i].x)]++] = drop[i];
    for (int i = 0; i < count; i++) drop[i] = sorted[i];
  }

  // --- drops -----------------------------------------------------------------------------------------------------
  void move(World& w, real dt) {
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      d.x += d.v * dt;
      for (int a = 0; a < 3; a++) {
        real lo = edge(), hi = n[a] * cell - edge();
        if (d.x[a] < lo) d.x[a] = lo, d.v[a] = max(d.v[a], 0);
        if (d.x[a] > hi) d.x[a] = hi, d.v[a] = min(d.v[a], 0);
      }
      int e = cellOf(d.x);
      if (owner[e] != none) leave(w, d, owner[e], ownPiece[e]);
      d.v += w.gravity.at(d.x) * dt;
    }
  }
  // A drop that got inside a body goes out by the shortest way.
  void leave(World& w, Drop& d, int b, int nearest) {
    const Body& body = w.body[b];
    Vec3 out;
    real deep;
    if (body.ball) {
      out = d.x - body.x;
      real l = length(out) + real(1e-6);
      out = out * (1 / l);
      deep = body.radius - l;
    } else {
      Mat3 r = body.q.matrix();
      Vec3 q = back(r, d.x - body.x);
      deep = -1;
      int f;
      real s = nearest >= 0 && w.piece[nearest].body == b ? World::depth(w.piece[nearest], q, f, 1e29f) : real(0);
      if (s < 0) {
        deep = -s, out = r * w.piece[nearest].shape.face[f].normal;
      } else if (s >= real(1e29f)) {  // deep inside a body of many pieces: against its own motion
        d.v = d.v * real(-0.2);
        d.x += d.v * real(0.016);
        return;
      }
    }
    if (deep <= 0) return;
    d.x += out * min(deep, cell * real(0.5));
    real into = dot(d.v - body.at(d.x - body.x), out);
    if (into < 0) d.v = d.v - out * into;
    for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a], edge(), n[a] * cell - edge());
  }

  typedef real Four __attribute__((vector_size(16)));
  struct Weights { int first; real t[3]; };
  Weights faceWeights(int a, Vec3 x) const {
    Weights w;
    int c[3];
    for (int b = 0; b < 3; b++) {
      real q = x[b] * per - (b == a ? real(0) : real(0.5));
      q = clamp(q, 0, real(n[b]) - (b == a ? real(0.0005) : real(1.0005)));
      c[b] = int(q);
      w.t[b] = q - real(c[b]);
    }
    w.first = at(c[0], c[1], c[2]);
    return w;
  }

  void gather() {
    int total = at(n[0], n[1], n[2]) + 1;
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) speed[a][i] = weight[a][i] = 0;
    for (int i = 0; i < total; i++) crowd[i] = 0, kind[i] = 0;
    const int X = 1, Y = stride(1), Z = stride(2);
    for (int i = 0; i < count; i++) {
      const Drop& d = drop[i];
      kind[cellOf(d.x)] = 1;
      for (int a = 0; a < 3; a++) {
        Weights w = faceWeights(a, d.x);
        const real x = w.t[0], y = w.t[1], z = w.t[2];
        const real base = d.v[a] - (d.slope[a].x * x + d.slope[a].y * y + d.slope[a].z * z);
        const Four part = {(1 - y) * (1 - z), y * (1 - z), (1 - y) * z, y * z};
        const Four value = Four{0, d.slope[a].y, d.slope[a].z, d.slope[a].y + d.slope[a].z} + base;
        const Four near = part * (1 - x), far = part * x, first = near * value, second = far * (value + d.slope[a].x);
        real *u = speed[a] + w.first, *m = weight[a] + w.first;
        const int at[4] = {0, Y, Z, Y + Z};
        for (int q = 0; q < 4; q++) u[at[q]] += first[q], u[at[q] + X] += second[q], m[at[q]] += near[q], m[at[q] + X] += far[q];
      }
      count_(d.x);
    }
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) if (weight[a][i] > 0) speed[a][i] /= weight[a][i];
  }

  // --- pressure ----------------------------------------------------------------------------------------------------
  void project(World& w, real dt) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    // Where each body is about to go by itself: it falls, unless something holds it.
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (!body.alive || body.inverseMass <= 0 || body.asleep()) { coming[b] = {}; continue; }
      coming[b] = w.gravity.at(body.x) * dt + (body.calm > 2 ? body.support : Vec3{});
    }
    // Water next to a body shares the face with it: the heavier the body, the harder it is to move.
    for (int a = 0; a < 3; a++)
      for (int k = 0; k <= n[2]; k++)
        for (int j = 0; j <= n[1]; j++)
          for (int i = 0; i <= n[0]; i++) {
            int e = at(i, j, k), c[3] = {i, j, k};
            before[a][e] = speed[a][e];
            ease[a][e] = 1;
            if (c[a] == 0 || c[a] == n[a]) { ease[a][e] = speed[a][e] = 0; continue; }
            real f = cover[a][e];
            if (f <= real(1e-3)) continue;
            const Body& body = w.body[coverBy[a][e]];
            Vec3 x = Vec3{real(i), real(j), real(k)} * cell;
            for (int b = 0; b < 3; b++) if (b != a) x[b] += cell / 2;
            real u = (body.at(x - body.x) + coming[coverBy[a][e]])[a];
            if (body.inverseMass <= 0) {  // immovable
              ease[a][e] = f > real(0.95) ? 0 : 1 - f;
              speed[a][e] = weight[a][e] > 0 ? f * u + (1 - f) * speed[a][e] : u;
              ease[a][e] = f > real(0.95) ? 0 : 1;
              if (f > real(0.95)) speed[a][e] = u;
              continue;
            }
            real heavy = w.stuff[body.stuff].density / density * f, wet = weight[a][e] > 0 ? 1 - f : 0;
            if (weight[a][e] <= 0) before[a][e] = u;
            speed[a][e] = (heavy * u + wet * speed[a][e]) / (heavy + wet);
            ease[a][e] = 1 / max(heavy + 1 - f, real(0.12));
          }
    // A cell whose centre is above the surface holds no pressure: its drops fly freely. Films on something solid are kept.
    Vec3 g = w.gravity.at(w.size * real(0.5));
    int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, down = g[up] < 0 ? -s[up] : s[up];
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      int e = at(i, j, k), c[3] = {i, j, k};
      if (kind[e] != 1 || crowd[e] >= real(0.5) * perCell) continue;
      bool lies = (g[up] < 0 ? c[up] == 0 : c[up] == n[up] - 1) || owner[e + down] != none || owner[e] != none;
      if (!lies) kind[e] = 0;
    }
    if (anyBody)
      for (int i = 0; i < total; i++) {
        if (kind[i] == 1 || owner[i] == none) continue;
        for (int a = 0; a < 3; a++) if ((i >= s[a] && kind[i - s[a]] == 1) || (i + s[a] < total && kind[i + s[a]] == 1)) kind[i] = 2;
      }
    if (anyBody) floodBodies(w, total);
    // The surface lies where density falls through one half, not on the border of a cell (ghost fluid, Gibou et al. 2002):
    // the nearer it is to the centre, the shorter the way from pressure to none.
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (!kind[e] == !kind[o]) continue;
        int in = kind[e] ? e : o, out = in == e ? o : e;
        if (kind[in] != 1) continue;
        real deep = crowd[in] / perCell - real(0.5), high = real(0.5) - crowd[out] / perCell;
        ease[a][e] /= deep <= 0 ? real(0.1) : clamp(deep / (deep + max(high, 0)), real(0.1), 1);
      }
    solve(pressure, real(0.002) * sqrt(length(w.gravity.at(w.size * real(0.5))) * cell), [&](int e) {
      return -(speed[0][e + s[0]] - speed[0][e] + speed[1][e + s[1]] - speed[1][e] + speed[2][e + s[2]] - speed[2][e]);
    });
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (!kind[e] && !kind[o]) continue;
        real push = pressure[e] - pressure[o];
        speed[a][e] -= ease[a][e] * push;
        real f = cover[a][e];
        if (f <= real(1e-3)) continue;
        Body& body = w.body[coverBy[a][e]];
        if (body.inverseMass <= 0) continue;
        // what the water does to the body: pressure times the volume it covers
        Vec3 x = Vec3{real(i), real(j), real(k)} * cell, p;
        for (int b = 0; b < 3; b++) if (b != a) x[b] += cell / 2;
        p[a] = -push * density * f * cell * cell * cell;
        body.push += p * body.inverseMass;
        body.twist += body.inverseInertia * cross(x - body.x, p);
      }
    for (int b = 0; b < w.bodies; b++) {
      Body& body = w.body[b];
      real held = length(body.support), carried = length(body.push);
      if (carried > held && body.calm > World::floatCalm) body.calm = World::floatCalm;
    }
  }
  // Balances flows between live cells (kind) through faces that conduct by `ease`; empty cells hold zero.
  template <class F>
  void solve(real* answer, real least, F&& given) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    balance.clear();
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      int e = at(i, j, k), b = balance.at(i, j, k);
      balance.answer[b] = 0;
      if (!kind[e]) continue;
      balance.live[b] = 1;
      balance.given[b] = given(e);
      balance.answer[b] = answer[e];
      const int c[3] = {i, j, k};
      for (int a = 0; a < 3; a++) {
        if (c[a] > 0) { if (kind[e - s[a]]) balance.side[a][b] = ease[a][e]; else balance.leak[b] += ease[a][e]; }
        if (c[a] < n[a] - 1 && !kind[e + s[a]]) balance.leak[b] += ease[a][e + s[a]];
      }
    }
    balance.solve(least, 24);
    rounds = balance.sweeps;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) answer[at(i, j, k)] = balance.answer[balance.at(i, j, k)];
  }

  // Moves drops from where they crowd to where they lack, so the volume of water never changes: the density equation
  // div(shift) = density / wanted density - 1, whose solution is a gradient like that of pressure.
  void evenOut(World& w) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) crowd[i] = 0, kind[i] = 0;
    for (int i = 0; i < count; i++) count_(drop[i].x), kind[cellOf(drop[i].x)] = 1;
    for (int a = 0; a < 3; a++)
      for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) {
        int e = at(i, j, k), c[3] = {i, j, k};
        ease[a][e] = c[a] == 0 || c[a] == n[a] ? 0 : max(1 - cover[a][e], 0);
        if (ease[a][e] < real(0.05)) ease[a][e] = 0;
      }
    solve(excess, real(0.01) * cell, [&](int e) {
      int i = e % s[1], j = e / s[1] % (n[1] + 1), k = e / s[2];
      real room = anyBody ? clamp(real(0.5) + distance[e] / (cell * real(1.7)), real(0.05), 1) : real(1);
      real extra = crowd[e] / perCell / room - 1;
      if (extra < 0) {  // only where water ought to be on every side: next to the surface a cell may be half empty
        const int c[3] = {i, j, k};
        for (int side = 0; side < 6; side++) {
          int a = side >> 1, o = side & 1 ? (c[a] < n[a] - 1 ? e + s[a] : -1) : (c[a] > 0 ? e - s[a] : -1);
          if (o >= 0 && owner[o] == none && crowd[o] < real(0.55) * perCell) return real(0);
        }
      }
      return clamp(extra, real(-0.5), real(0.5)) * room * cell;
    });
    for (int a = 0; a < 3; a++) {
      for (int i = 0; i < total; i++) speed[a][i] = 0;
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k);
        speed[a][e] = -ease[a][e] * (excess[e] - excess[e - s[a]]);
      }
    }
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      Vec3 by;
      for (int a = 0; a < 3; a++) by[a] = between(speed[a], faceWeights(a, d.x));
      for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a] + clamp(by[a], -cell / 2, cell / 2), edge(), n[a] * cell - edge());
      int e = cellOf(d.x);
      if (owner[e] != none) leave(w, d, owner[e], ownPiece[e]);
    }
  }
  real between(const real* f, const Weights& q) const {
    const int X = 1, Y = stride(1), Z = stride(2);
    f += q.first;
    const Four near = {f[0], f[Y], f[Z], f[Y + Z]}, far = {f[X], f[Y + X], f[Z + X], f[Y + Z + X]}, c = near + (far - near) * q.t[0];
    const real c0 = c[0] + (c[1] - c[0]) * q.t[1], c1 = c[2] + (c[3] - c[2]) * q.t[1];
    return c0 + (c1 - c0) * q.t[2];
  }
  // How crowded it is around the centres of cells.
  void count_(Vec3 x) {
    const int X = 1, Y = stride(1), Z = stride(2);
    real t[3]; int c[3];
    for (int b = 0; b < 3; b++) { real q = clamp(x[b] * per - real(0.5), 0, real(n[b]) - real(1.0005)); c[b] = int(q); t[b] = q - real(c[b]); }
    real* f = crowd + at(c[0], c[1], c[2]);
    const Four part = {(1 - t[1]) * (1 - t[2]), t[1] * (1 - t[2]), (1 - t[1]) * t[2], t[1] * t[2]}, far = part * t[0], near = part - far;
    f[0] += near[0]; f[X] += far[0]; f[Y] += near[1]; f[Y + X] += far[1]; f[Z] += near[2]; f[Z + X] += far[2]; f[Y + Z] += near[3]; f[Y + Z + X] += far[3];
  }

  // Cells deep inside a wet body belong to the same equation, otherwise its middle would carry no pressure.
  void floodBodies(World& w, int total) {
    static bool wet[World::maxBodies];
    for (int b = 0; b < w.bodies; b++) wet[b] = false;
    for (int i = 0; i < total; i++) if (kind[i] == 2) wet[owner[i]] = true;
    for (int i = 0; i < total; i++) if (!kind[i] && owner[i] != none && wet[owner[i]] && w.body[owner[i]].inverseMass > 0) kind[i] = 2;
  }

  void scatter(World& w, real dt) {
    const int X = 1, Y = stride(1), Z = stride(2);
    real g = length(w.gravity.at(w.size * real(0.5))), pace = sqrt(g * cell);
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      for (int a = 0; a < 3; a++) {
        Weights q = faceWeights(a, d.x);
        const real* f = speed[a] + q.first;
        const real x = q.t[0], y = q.t[1], z = q.t[2];
        const Four near = {f[0], f[Y], f[Z], f[Y + Z]}, far = {f[X], f[Y + X], f[Z + X], f[Y + Z + X]};
        const Four along = far - near, c = near + along * x;
        const real c0 = c[0] + (c[1] - c[0]) * y, c1 = c[2] + (c[3] - c[2]) * y;
        const real a0 = along[0] + (along[1] - along[0]) * y, a1 = along[2] + (along[3] - along[2]) * y;
        d.slope[a] = {a0 + (a1 - a0) * z, (c[1] - c[0]) * (1 - z) + (c[3] - c[2]) * z, c1 - c0};
        d.v[a] = c0 + (c1 - c0) * z;
      }
      // Friction inside water: weak for waves, strong for water that hardly moves, or it would never calm down.
      real s2 = dot(d.v, d.v), slow = clamp(1 - s2 / (pace * pace * real(0.05)), 0, 1);
      d.v = d.v * (1 - dt * (real(0.035) + real(1.2) * slow));
      if (s2 > 400) d.v = d.v * (20 / sqrt(s2));
    }
  }

  // --- heat ----------------------------------------------------------------------------------------------------------
  // Between water and the bodies it washes, between touching bodies, and between bodies and air.
  void heat(World& w, real dt) {
    constexpr real stirred = 2;  // W/(m2 K); water mixes heat far better than it conducts
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) warmth[i] = amount[i] = gain[i] = rush[i] = chill[i] = 0;
    for (int i = 0; i < count; i++) { int e = cellOf(drop[i].x); warmth[e] += drop[i].temperature; rush[e] += length(drop[i].v); amount[e]++; }
    for (int i = 0; i < total; i++) if (amount[i] > 0) warmth[i] /= amount[i], rush[i] /= amount[i];
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      const real most = max(taken[b], given[b]);
      if (most > 0) passing[b] += (min(taken[b], given[b]) / most - passing[b]) * real(0.1);
      blown[b] = taken[b] = given[b] = 0;
      if (!body.alive || body.ball) continue;
      const real k = w.stuff[body.stuff].conductivity;
      for (int p = body.piece; p >= 0; p = w.piece[p].next) {
        const Piece& s = w.piece[p];
        real thin = 1e30f;
        for (int f = 0; f < s.shape.faces; f++) if (s.shape.face[f].neighbour < 0) thin = min(thin, s.shape.face[f].distance - dot(s.shape.face[f].normal, s.centre));
        inside[p] = thin < real(1e29) ? thin / k : real(0);
      }
    }
    real area = cell * cell, piece = density * volumeOfDrop() * heatCapacity;
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (amount[e] > 0 && amount[o] > 0) {
          real most = min(amount[e], amount[o]) * piece / 8, q = clamp(stirred / cell * area * dt * 100, 0, most) * (warmth[o] - warmth[e]);
          gain[e] += q; gain[o] -= q;
          continue;
        }
        int wet = amount[e] > 0 ? e : amount[o] > 0 ? o : -1, dry = wet == e ? o : e;
        if (wet >= 0) {
          if (owner[dry] == none) {  // open surface: water meets the air, unless a sheet thinner than a cell lies between them
            const int skin = distance[wet] < distance[dry] ? wet : dry;
            const int beyond = 2 * wet - dry;  // on the other side of the water
            const bool deep = (c_(beyond, a) >= 0 && c_(beyond, a) < n[a]) && (amount[beyond] > 0 || owner[beyond] != none);
            if (deep && crowd[dry] < real(0.5) * perCell && distance[skin] < cell / 2 && ownPiece[skin] >= 0) {
              blow(w, skin, through(w, skin, airTouch, airTemperature) * area * slant(wet, a, 0) * dt, dry);
              if (owner[wet] != none) continue;  // reckoned below
              if (grow(w, skin, wet, area * slant(wet, a, 0) * dt)) continue;
              const real q = min(through(w, skin, wash(w, skin, wet), warmth[wet]) * area * slant(wet, a, 0) * dt, amount[wet] * piece / 6) * (warmth[wet] - w.body[nearBody[skin]].temperature);
              gain[wet] -= q;
              warm(w, skin, q, wet);
              continue;
            }
            if (crowd[dry] < real(0.5) * perCell) gain[wet] += min(airTouch * area * slant(wet, a, 0) * dt, amount[wet] * piece / 6) * (airTemperature - warmth[wet]);
            continue;
          }
          // the faster water runs along a wall, the more heat it passes: from hundreds in still water to ten thousand under a jet
          if (grow(w, dry, wet, area * slant(dry, a, 1) * dt)) continue;
          real washed = through(w, dry, wash(w, dry, wet), warmth[wet]);
          real q = min(washed * area * slant(dry, a, 1) * dt, amount[wet] * piece / 6) * (warmth[wet] - w.body[owner[dry]].temperature);
          gain[wet] -= q;
          warm(w, dry, q, wet);
          continue;
        }
        if ((owner[e] == none) != (owner[o] == none)) {
          int body = owner[e] == none ? o : e, air = body == e ? o : e;
          if (distance[air] > 0 && (nearBody[air] == owner[body] || distance[air] > cell)) blow(w, body, through(w, body, airTouch, airTemperature) * area * slant(body, a, 1) * dt, air);
        }
        // Two bodies meet through a gap thinner than a cell: the body nearest to either centre is known.
        int p = nearBody[e], q = nearBody[o];
        if (distance[e] > cell || distance[o] > cell || p == q) continue;
        meet(w, e, o, area * dt);
      }
    // Drops and a thin piece of a body in the same cell.
    for (int e = 0; e < total; e++) {
      if (amount[e] <= 0 || owner[e] == none) continue;
      if (grow(w, e, e, area * dt)) continue;
      real q = min(through(w, e, wash(w, e, e), warmth[e]) * area * dt, amount[e] * piece / 6) * (warmth[e] - w.body[owner[e]].temperature);
      gain[e] -= q;
      warm(w, e, q, e);
    }
    for (int i = 0; i < count;) {
      Drop& d = drop[i];
      int e = cellOf(d.x);
      real change = gain[e] / (amount[e] * piece) + (warmth[e] - d.temperature) * real(0.1);
      // melting and boiling points hold the temperature until the hidden heat is paid
      if (d.hidden != 0) {
        real j = d.hidden + change * heatCapacity;
        if (j * d.hidden > 0) d.hidden = j, change = 0; else d.hidden = 0, change = j / heatCapacity;
      }
      d.temperature += change;
      if (d.temperature > boiling) d.hidden += (d.temperature - boiling) * heatCapacity, d.temperature = boiling;
      if (d.temperature < freezing) d.hidden += (d.temperature - freezing) * heatCapacity, d.temperature = freezing;
      if (d.hidden > steamHeat) { d = drop[--count]; boiled++; continue; }
      i++;
    }
    frost(w, total);
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && (w.body[b].warmed != 0 || blown[b] != 0)) take(w, b);
    melt(w);
    join(w);
  }
  // Slush beside ice sorts itself: the cold gathered by all drops of a cell turns some of them to ice completely.
  void frost(World& w, int total) {
    for (int i = 0; i < total; i++) gain[i] = -chill[i], list[i] = -1;
    for (int i = 0; i < count;) {
      Drop& d = drop[i];
      int e = cellOf(d.x);
      if (d.hidden >= 0 && gain[e] >= 0) { i++; continue; }
      if (d.hidden < 0) gain[e] += d.hidden, d.hidden = 0;
      if (gain[e] <= -iceHeat && freeze(w, d, e)) { gain[e] += iceHeat; d = drop[--count]; frozen++; continue; }
      list[e] = i++;
    }
    for (int i = 0; i < total; i++)
      if (gain[i] < 0) {
        if (list[i] >= 0) drop[list[i]].hidden = gain[i];
        else if (nearBody[i] >= 0 && distance[i] < 1e29f) w.body[nearBody[i]].warmed += gain[i] * density * volumeOfDrop();
      }
    if (ice >= 0) sprout(w);
  }
  // Cold water with no ice around starts a floe: crystals run along the cold surface and lock the coldest drops of a patch.
  static constexpr int patch = 5;  // cells
  void sprout(World& w) {
    const Vec3 g = w.gravity.at(w.size * real(0.5));
    const int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, a = up == 0 ? 1 : 0, b = up == 2 ? 1 : 2;
    const int wide = (n[a] + patch - 1) / patch, deep = (n[b] + patch - 1) / patch;
    static real cold[maxPatches], top[maxPatches];
    if (wide * deep > maxPatches) return;
    auto place = [&](Vec3 x) { return along(x[a], a) / patch + wide * (along(x[b], b) / patch); };
    for (int q = 0; q < wide * deep; q++) cold[q] = 0, top[q] = -1e30f;
    for (int i = 0; i < count; i++) if (drop[i].hidden < 0) { int q = place(drop[i].x); cold[q] += drop[i].hidden; top[q] = max(top[q], -dot(drop[i].x, g)); }
    for (int e = 0; e <= at(n[0], n[1], n[2]); e++) if (distance[e] < cell && ownPiece[e] >= 0) {  // ice is here already: it will grow
      const int b_ = nearBody[e], c[3] = {e % stride(1), e / stride(1) % (n[1] + 1), e / stride(2)};
      if (c[a] < n[a] && c[b] < n[b] && w.stuff[w.body[b_].stuff].melting == freezing) cold[c[a] / patch + wide * (c[b] / patch)] = 0;
    }
    for (int q = 0; q < wide * deep; q++) {
      const int i0 = q % wide * patch, j0 = q / wide * patch, i1 = min(i0 + patch, n[a]), j1 = min(j0 + patch, n[b]);
      const real share = real((i1 - i0) * (j1 - j0));
      if (cold[q] > -iceHeat * share * real(0.8)) continue;
      int want = int(-cold[q] / iceHeat), taken = 0;
      Vec3 x, v;
      for (real layer = 0; taken < want && layer < 2; layer += real(0.25))  // the highest first
        for (int i = 0; i < count && taken < want;) {
          Drop& d = drop[i];
          if (place(d.x) != q || -dot(d.x, g) < top[q] - (layer + real(0.25)) * cell * length(g)) { i++; continue; }
          x += d.x, v += d.v, taken++;
          d = drop[--count];
        }
      if (!taken) continue;
      const real gap = cell * real(0.05), volume = taken * volumeOfDrop() * density / w.stuff[ice].density;
      Vec3 half, at_ = x * (real(1) / taken);
      half[a] = (i1 - i0) * cell / 2 - gap; half[b] = (j1 - j0) * cell / 2 - gap;
      half[up] = volume / (8 * half[a] * half[b]);
      at_[a] = real(i0 + i1) / 2 * cell; at_[b] = real(j0 + j1) / 2 * cell;
      at_[up] = clamp(at_[up], half[up], n[up] * cell - half[up]);
      const int o = w.addBox(ice, at_, half, v * (real(1) / taken));
      if (o < 0) continue;
      w.body[o].temperature = freezing - real(0.1);
      frozen += taken;
      // whatever the patch had gathered beyond (or short of) the heat of melting stays with the ice
      for (int i = 0; i < count; i++) if (drop[i].hidden < 0 && place(drop[i].x) == q) drop[i].hidden = 0;
      w.body[o].warmed += (cold[q] + taken * iceHeat) * density * volumeOfDrop();
    }
  }
  // Floes that touch while they are colder than their melting point grow together.
  void join(World& w) {
    for (int k = 0; k < w.contacts; k++) {
      const Contact& c = w.contact[k];
      if (c.b < 0 || c.a == c.b || c.gap > cell * real(0.15)) continue;
      const Body &a = w.body[c.a], &b = w.body[c.b];
      if (!a.alive || !b.alive || a.ball || b.ball || a.stuff != b.stuff || w.stuff[a.stuff].melting != freezing) continue;
      if (max(a.temperature, b.temperature) > freezing - real(0.02)) continue;
      if (w.weld(c.a, c.b, cell * real(0.2))) return;  // the list of contacts is out of date now
    }
  }
  // A drop that has given away its heat of melting grows onto the ice beside it.
  bool freeze(World& w, const Drop& d, int e) {
    int p = ownPiece[e], b = nearBody[e];
    if (distance[e] > cell * real(1.5) || p < 0 || !w.body[b].alive || w.piece[p].body != b) return false;
    const Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    if (s.melting != freezing || body.temperature > freezing) return false;
    int f;
    World::depth(w.piece[p], back(body.q.matrix(), d.x - body.x), f, 1e30f);
    if (f < 0) return false;
    melting[p][f] -= volumeOfDrop() * density / s.density;
    grown[p] += volumeOfDrop();
    return true;
  }
  // Heat reaches the inside of a body through its own thickness: half of it over the conductivity when heat only passes
  // through, a third of that when the body itself soaks it up (both are exact for a plate).
  real depthOf(int b, int p) const { return max(inside[p] * (real(1) / 3 + passing[b] * real(2) / 3), real(1e-7)); }
  // W/(m2 K) between what is outside and the inside. The surface cannot be hotter than its melting point:
  // the heat that does not go in through it melts it, though there may still be frost inside (Stefan's condition).
  real through(const World& w, int e, real touch, real outer) {
    const Body& body = w.body[nearBody[e]];
    const int p = ownPiece[e];
    const real melting_ = w.stuff[body.stuff].melting;
    share = 0;
    if (p < 0) return touch;
    const real r = depthOf(nearBody[e], p), whole = touch * (outer - melting_), in = max(melting_ - body.temperature, 0) / r;
    if (outer <= melting_ || whole <= in) return 1 / (1 / touch + r);
    share = 1 - in / whole;
    return whole / (outer - body.temperature);
  }
  // Heat from the air. A cooling body follows the air without overtaking it, however small it is.
  void blow(World& w, int e, real touch, int air) {
    const Body& body = w.body[nearBody[e]];
    if (share > 0) warm(w, e, touch * (airTemperature - body.temperature), air);
    else blown[nearBody[e]] += touch;
  }
  // Frosty ice takes heat in through itself; warmer water brings some to its surface. If it brings less than the ice takes,
  // the rest comes from water freezing right there, though the water a little farther off is still warm (Stefan's condition).
  bool grow(World& w, int e, int wet, real areaTime) {
    const int b = nearBody[e], p = ownPiece[e];
    if (b < 0 || p < 0 || w.stuff[w.body[b].stuff].melting != freezing || w.body[b].temperature >= freezing) return false;
    const real takes = (freezing - w.body[b].temperature) / depthOf(b, p), brings = min(500 + 4000 * rush[wet], 15000) * max(warmth[wet] - freezing, 0);
    if (takes <= brings) return false;
    const real most = amount[wet] * density * volumeOfDrop() * iceHeat / 4, all = min(takes * areaTime, most), warm_ = min(brings * areaTime, all);
    gain[wet] -= warm_;
    chill[wet] += (all - warm_) / (density * volumeOfDrop());
    w.body[b].warmed += all;
    note(b, all);
    return true;
  }
  real wash(const World&, int, int wet) const { return min(500 + 4000 * rush[wet], 15000); }
  // A slanted surface crosses cells in steps, whose sides together are larger than itself. Counting every step by the
  // cosine of its slope gives back the true area. 0 for how full of water or matter cells are, 1 for distance to bodies.
  real slant(int e, int a, int what) const {
    real q[3], sum = 0;
    for (int b = 0; b < 3; b++) {
      const int c = c_(e, b), lo = c > 0 ? e - stride(b) : e, hi = c < n[b] - 1 ? e + stride(b) : e;
      q[b] = what ? clamp(distance[hi], -cell, cell) - clamp(distance[lo], -cell, cell) : full(hi) - full(lo);
      if (c == 0 || c == n[b] - 1) q[b] *= 2;
      sum += q[b] * q[b];
    }
    return sum > real(1e-12) ? abs(q[a]) / sqrt(sum) : real(1);
  }
  real full(int e) const { return min(crowd[e] / perCell, 1) + 1 - clamp(real(0.5) + distance[e] / cell, 0, 1); }
  int c_(int e, int a) const { return e < 0 ? -1 : a == 0 ? e % stride(1) : a == 1 ? e / stride(1) % (n[1] + 1) : e / stride(2); }
  real share = 0;  // of the heat just reckoned by `through` that melts the surface
  // Two touching bodies: each brings its own depth, the hotter one is `outer` for the other.
  void meet(World& w, int e, int o, real areaTime) {
    if (w.body[nearBody[e]].temperature > w.body[nearBody[o]].temperature) { int t = e; e = o; o = t; }
    const real hot = w.body[nearBody[o]].temperature, cold = w.body[nearBody[e]].temperature;
    const real touch = ownPiece[o] >= 0 ? 1 / (1 / real(2000) + depthOf(nearBody[o], ownPiece[o])) : real(2000);
    const real flow = through(w, e, touch, hot) * areaTime * (hot - cold);
    warm(w, e, flow, o);
    share = 0;
    warm(w, o, -flow, e);
  }
  void note(int b, real joules) { if (joules > 0) taken[b] += joules; else given[b] -= joules; }
  void warm(World& w, int e, real joules, int from) {
    int b = nearBody[e];
    Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    int p = ownPiece[e];
    if (joules > 0 && p >= 0 && share > 0) {
      // The heat enters through the face that looks at its source, and that face retreats.
      int i = from % stride(1), j = from / stride(1) % (n[1] + 1), k = from / stride(2);
      Vec3 x = back(body.q.matrix(), (Vec3{real(i), real(j), real(k)} + Vec3{1, 1, 1} * real(0.5)) * cell - body.x);
      int f;
      World::depth(w.piece[p], x, f, 1e30f);
      if (f >= 0) { melting[p][f] += joules * share / (s.density * s.meltingHeat); joules *= 1 - share; }
    }
    body.warmed += joules;
    note(b, joules);
  }
  void take(World& w, int b) {
    Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    real mass = s.density * w.volumeOf(b);
    if (mass <= 0) return;
    if (blown[b] > 0) {
      const real q = (airTemperature - body.temperature) * mass * s.heatCapacity * (1 - exp(-blown[b] / (mass * s.heatCapacity)));
      body.warmed += q;
      note(b, q);
    }
    body.temperature += body.warmed / (mass * s.heatCapacity);
    body.warmed = 0;
    if (body.temperature <= s.melting) return;
    // What is left over melts the outside, wherever it is open.
    real extra = (body.temperature - s.melting) * mass * s.heatCapacity / (s.density * s.meltingHeat), open = 0;
    body.temperature = s.melting;
    for (int turn = 0; turn < 2; turn++)
      for (int p = body.piece; p >= 0; p = w.piece[p].next)
        for (int f = 0; f < w.piece[p].shape.faces; f++) {
          if (w.piece[p].shape.face[f].neighbour >= 0) continue;
          real a;
          w.piece[p].shape.middle(w.piece[p].shape.face[f], a);
          if (turn) melting[p][f] += extra * a / max(open, real(1e-9)); else open += a;
        }
  }

  // Faces retreat by what has melted behind them and advance by what has frozen onto them.
  void melt(World& w) {
    if (++meltTurn % 2) return;
    const int bodies = w.bodies;
    for (int b = 0; b < bodies; b++) {
      Body& body = w.body[b];
      if (!body.alive || body.ball) continue;
      bool changed = false;
      int gone = 0;
      static int lost[World::maxPieces];
      Mat3 r = body.q.matrix();
      for (int p = body.piece; p >= 0; p = w.piece[p].next) {
        Piece& piece = w.piece[p];
        bool own = false;
        int faces = piece.shape.faces, main = 0;
        for (int f = 0; f < faces; f++) own |= melting[p][f] != 0;
        if (!own) continue;
        Polyhedron shape = Polyhedron::box(Vec3{1, 1, 1} * (2 * piece.radius + length(piece.centre) + real(0.02)));
        static Face old[Polyhedron::maxFaces];
        for (int f = 0; f < faces; f++) {
          old[f] = piece.shape.face[f];
          real a, m = melting[p][f];
          piece.shape.middle(old[f], a);
          melting[p][f] = 0;
          if (m > melting[p][main]) main = f;
          if (a < real(1e-6) || old[f].neighbour >= 0) continue;
          old[f].distance -= clamp(m / a, -real(0.01), piece.radius);
        }
        bool left = true;
        for (int f = 0; f < faces && left; f++) left = shape.cut(old[f].normal, old[f].distance, old[f].neighbour, old[f].fresh);
        real was = piece.volume, now = 0;
        if (left && shape.faces >= 4) { Moments m; m.add(shape); now = m.volume; }
        // The water is what the shape really lost; what it gained was already taken from the drops.
        real ratio = w.stuff[body.stuff].density / density;
        if (now < real(2e-7)) now = 0;
        spill(body, r, piece, old[main], (was - now) * ratio + piece.melted + grown[p] + owing);
        owing = grown[p] = 0;
        changed = true;
        if (now <= 0) { lost[gone++] = p; piece.volume = 0; owing = piece.melted; piece.melted = 0; continue; }
        piece.shape = shape;
        piece.volume = now;
        if (!piece.carved && now < real(0.85) * piece.whole) {
          piece.carved = true;
          for (int k = 0; k < w.bonds; k++) if (w.bond[k].a == p || w.bond[k].b == p) w.expose(w.bond[k], false);
        }
      }
      if (!changed) continue;
      for (int k = 0; k < gone; k++) w.dissolve(lost[k]);
      if (body.piece < 0) { body.alive = false; continue; }
      real v = 0;
      for (int p = body.piece; p >= 0; p = w.piece[p].next) v += w.piece[p].volume;
      if (v < real(3e-6)) {
        for (int p = body.piece; p >= 0; p = w.piece[p].next) owing += w.piece[p].melted + w.piece[p].volume * w.stuff[body.stuff].density / density;
        w.remove(b);
        continue;
      }
      if (gone) w.separate(b); else w.weigh(b);
      body.calm = 0;
    }
  }
  void spill(const Body& body, const Mat3& r, Piece& piece, const Face& f, real volume) {
    real one = volumeOfDrop();
    while (volume > one) {
      volume -= one;
      // a random place on the face
      Vec3 a = piece.shape.vertex[piece.shape.loop[f.first]], x = a;
      if (f.count >= 3) {
        int k = 1 + int(chance() * real(f.count - 2) * real(0.9999));
        Vec3 b = piece.shape.vertex[piece.shape.loop[f.first + k]], c = piece.shape.vertex[piece.shape.loop[f.first + k + 1]];
        real u = chance(), v = chance();
        if (u + v > 1) u = 1 - u, v = 1 - v;
        x = a + (b - a) * u + (c - a) * v;
      }
      add(body.x + r * (x + f.normal * (cell * real(0.15))), body.v, 273.15f);
    }
    piece.melted = volume;
  }

  int owner[maxCells], nearBody[maxCells], ownPiece[maxCells], coverBy[3][maxCells], list[maxCells];
  unsigned char kind[maxCells];  // 0 air, 1 water, 2 body in water
  real distance[maxCells], cover[3][maxCells], speed[3][maxCells], before[3][maxCells], weight[3][maxCells], ease[3][maxCells];
  real crowd[maxCells], excess[maxCells], pressure[maxCells], warmth[maxCells], amount[maxCells], gain[maxCells];
  real rush[maxCells], chill[maxCells];  // chill: J/kg taken straight from freezing, not from warmth
  Poisson balance;
  real thick[maxFine], room[maxFine], line[maxFine / 8];
  Drop sorted[maxDrops];
  int turn = 0, rowY = 1, rowZ = 1;  // steps to the next cell along y and z
  real grown[World::maxPieces] = {};  // m3 of water that froze onto a piece and is not yet in its shape
  real owing = 0;  // m3 of melt too small to be a drop when its piece vanished
  real poured = 0, idle = 0, quiet = 0, unheated = 0;
  int sleepers = 0, changes = 0;
  real melting[World::maxPieces][Polyhedron::maxFaces] = {};
  Vec3 coming[World::maxBodies];
  real blown[World::maxBodies] = {}, inside[World::maxPieces] = {};  // W/K times seconds from the air; m2 K/W from the skin to the heart
  real taken[World::maxBodies] = {}, given[World::maxBodies] = {}, passing[World::maxBodies] = {};  // J of one look; share that only passes through
  bool anyBody = false;
  int meltTurn = 0;
  unsigned random = 90210;
};

}  // namespace stiff
