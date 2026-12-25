// Water that cannot be compressed. Pieces of water carry motion, a grid makes sure that as much flows in as out.
// Zhu and Bridson 2005 (FLIP), Jiang et al. 2015 (APIC). Stiff bodies enter the same pressure equation
// with their own mass and volume, so water carries, pushes and holds them (Archimedes is not written anywhere).
#pragma once
#include "world.hpp"

namespace stiff {

class Water {
 public:
  static constexpr int maxDrops = 90000, maxCells = 130000, perCell = 8;
  static constexpr real density = 1000, heatCapacity = 4186, boiling = 373.15f, steamHeat = 2.26e6f, freezing = 273.15f, iceHeat = 3.34e5f;

  struct Drop { Vec3 x, v; Vec3 slope[3]; real temperature, hidden; };  // hidden: J/kg on the way to steam (+) or to ice (-)
  int count = 0;
  Drop drop[maxDrops];
  real cell = 0.02f;
  int n[3] = {0, 0, 0};
  int boiled = 0, frozen = 0, drained = 0;
  struct Jet { bool on = false; Vec3 at, velocity; real radius = 0.02f, temperature = 290; } jet;
  // Air around: its temperature and how well it passes heat, W/(m2 K). Still air 10, a hot fan about 60.
  real airTemperature = 293, airTouch = 10;
  bool drain = false;  // the floor is a grate
  int most = maxDrops;  // the jet stops when the vessel holds so many
  bool asleep = false;  // still water is a finished answer: nothing to compute until something touches it

  bool open(Vec3 size, real h) {
    count = boiled = frozen = drained = 0;
    owing = 0;
    jet = Jet{};
    airTemperature = 293; airTouch = 10;
    drain = false;
    poured = idle = quiet = 0;
    asleep = false;
    most = maxDrops;
    cell = h;
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / h + real(0.5));
    if ((n[0] + 1) * (n[1] + 1) * (n[2] + 1) > maxCells) { n[0] = n[1] = n[2] = 0; return false; }
    for (int i = 0; i < maxCells; i++) pressure[i] = 0;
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
      heat(w, waited * heatPace);
      return;
    }
    pour(dt);
    drawBodies(w);
    if (count) {
      move(w, dt);
      gather();
      project(w, dt);
      scatter(w, dt);
      level(w);
      rest(w, dt);
    }
    heat(w, waited * heatPace);
  }

 private:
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
  int at(int i, int j, int k) const { return i + (n[0] + 1) * (j + (n[1] + 1) * k); }
  int stride(int a) const { return a == 0 ? 1 : a == 1 ? n[0] + 1 : (n[0] + 1) * (n[1] + 1); }
  int cellOf(Vec3 x) const { return at(along(x.x, 0), along(x.y, 1), along(x.z, 2)); }
  int along(real x, int a) const { return int(clamp(x / cell, 0, real(n[a]) - real(0.001))); }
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

  struct Weights { int first; real t[3]; };
  Weights faceWeights(int a, Vec3 x) const {
    Weights w;
    int c[3];
    for (int b = 0; b < 3; b++) {
      real q = x[b] / cell - (b == a ? real(0) : real(0.5));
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
        real base = d.v[a] - (d.slope[a].x * w.t[0] + d.slope[a].y * w.t[1] + d.slope[a].z * w.t[2]);
        for (int m = 0; m < 8; m++) {
          int u = m & 1, v = m >> 1 & 1, s = m >> 2, e = w.first + u * X + v * Y + s * Z;
          real q = (u ? w.t[0] : 1 - w.t[0]) * (v ? w.t[1] : 1 - w.t[1]) * (s ? w.t[2] : 1 - w.t[2]);
          speed[a][e] += q * (base + d.slope[a].x * u + d.slope[a].y * v + d.slope[a].z * s);
          weight[a][e] += q;
        }
      }
      // how crowded it is around the centres of cells
      real t[3]; int c[3];
      for (int b = 0; b < 3; b++) { real q = clamp(d.x[b] / cell - real(0.5), 0, real(n[b]) - real(1.0005)); c[b] = int(q); t[b] = q - real(c[b]); }
      int f = at(c[0], c[1], c[2]);
      for (int m = 0; m < 8; m++) crowd[f + (m & 1) * X + (m >> 1 & 1) * Y + (m >> 2) * Z] += ((m & 1) ? t[0] : 1 - t[0]) * ((m >> 1 & 1) ? t[1] : 1 - t[1]) * ((m >> 2) ? t[2] : 1 - t[2]);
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
    if (anyBody)
      for (int i = 0; i < total; i++) {
        if (kind[i] == 1 || owner[i] == none) continue;
        for (int a = 0; a < 3; a++) if ((i >= s[a] && kind[i - s[a]] == 1) || (i + s[a] < total && kind[i + s[a]] == 1)) kind[i] = 2;
      }
    if (anyBody) floodBodies(w, total);
    // A half-filled cell under the free surface: the surface is where the water ends, not where the cell does.
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        bool inHere = kind[e] == 1 && !kind[o], inThere = kind[o] == 1 && !kind[e];
        if (!inHere && !inThere) continue;
        real in = crowd[inHere ? e : o] / perCell - real(0.5), out = crowd[inHere ? o : e] / perCell - real(0.5);
        real t = in <= real(0.02) ? real(0.5) : out >= 0 ? real(1) : in / (in - out);
        ease[a][e] /= clamp(real(0.5) + real(0.5) * t, real(0.35), 1);
      }
    int cells = 0;
    for (int half = 0; half < 2; half++)
      for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = (j + k + half) & 1; i < n[0]; i += 2) {
        int e = at(i, j, k);
        if (!kind[e]) { pressure[e] = 0; continue; }
        list[cells++] = e;
        real d = speed[0][e + s[0]] - speed[0][e] + speed[1][e + s[1]] - speed[1][e] + speed[2][e + s[2]] - speed[2][e];
        if (kind[e] == 1) {  // too crowded: spread; too thin deep inside: gather
          real solid = 0;
          if (anyBody) for (int a = 0; a < 3; a++) solid += (cover[a][e] + cover[a][e + s[a]]) / 6;
          real extra = crowd[e] / perCell - max(1 - solid, 0);
          bool deep = (!i || kind[e - s[0]]) && (i == n[0] - 1 || kind[e + s[0]]) && (!j || kind[e - s[1]]) && (j == n[1] - 1 || kind[e + s[1]]) &&
                      (!k || kind[e - s[2]]) && (k == n[2] - 1 || kind[e + s[2]]);
          if (extra > 0) d -= min(extra, real(0.5)) * cell / dt * real(0.12);
          else if (deep && solid < real(0.05)) d -= max(extra, real(-0.3)) * cell / dt * real(0.12);
        }
        excess[e] = d;
      }
    for (int pass = 0; pass < 36; pass++) {
      real over = pass < 2 ? real(1.2) : real(1.82);
      for (int q = 0; q < cells; q++) {
        int e = list[q];
        real a = ease[0][e], b = ease[0][e + s[0]], c = ease[1][e], d = ease[1][e + s[1]], f = ease[2][e], g = ease[2][e + s[2]], sum = a + b + c + d + f + g;
        if (sum < real(1e-5)) { pressure[e] = 0; continue; }
        real flow = b * pressure[e + s[0]] + d * pressure[e + s[1]] + g * pressure[e + s[2]];
        if (a > 0) flow += a * pressure[e - s[0]];
        if (c > 0) flow += c * pressure[e - s[1]];
        if (f > 0) flow += f * pressure[e - s[2]];
        pressure[e] += over * ((flow - excess[e]) / sum - pressure[e]);
      }
    }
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
        const real *v = speed[a] + q.first, *o = before[a] + q.first;
        auto mix = [&](const real* f, Vec3* slope) {
          real x = q.t[0], y = q.t[1], z = q.t[2];
          real c00 = f[0] + (f[X] - f[0]) * x, c10 = f[Y] + (f[Y + X] - f[Y]) * x, c01 = f[Z] + (f[Z + X] - f[Z]) * x, c11 = f[Y + Z] + (f[Y + Z + X] - f[Y + Z]) * x;
          real c0 = c00 + (c10 - c00) * y, c1 = c01 + (c11 - c01) * y;
          if (slope) {
            slope->z = c1 - c0;
            slope->y = (c10 - c00) * (1 - z) + (c11 - c01) * z;
            real a0 = f[X] - f[0], a1 = f[Y + X] - f[Y], a2 = f[Z + X] - f[Z], a3 = f[Y + Z + X] - f[Y + Z];
            slope->x = (a0 + (a1 - a0) * y) * (1 - z) + (a2 + (a3 - a2) * y) * z;
          }
          return c0 + (c1 - c0) * z;
        };
        real now = mix(v, &d.slope[a]), was = mix(o, nullptr);
        d.v[a] = real(0.95) * (d.v[a] + now - was) + real(0.05) * now;
      }
      // Friction inside water: weak for waves, strong for water that hardly moves, or it would never calm down.
      real s2 = dot(d.v, d.v), slow = clamp(1 - s2 / (pace * pace * real(0.05)), 0, 1);
      d.v = d.v * (1 - dt * (real(0.035) + real(1.2) * slow));
      if (s2 > 400) d.v = d.v * (20 / sqrt(s2));
    }
  }

  // The grid does not see bumps smaller than a cell, so calm water settles to the common height by itself.
  void level(World& w) {
    Vec3 g = w.gravity.at(w.size * real(0.5));
    int up = abs(g.y) > abs(g.x) && abs(g.y) > abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, a = up == 0 ? 1 : 0, b = up == 2 ? 1 : 2;
    real sign = g[up] > 0 ? real(-1) : real(1), pace2 = length(g) * cell;
    int wide = n[a], deep = n[b];
    if (wide * deep > maxColumns) return;
    auto column = [&](Vec3 x) { return along(x[a], a) + wide * along(x[b], b); };
    for (int i = 0; i < wide * deep; i++) top[i] = -1e9f, stir[i] = many[i] = 0;
    for (int i = 0; i < count; i++) if (crowd[cellOf(drop[i].x)] > real(0.3) * perCell) { int c = column(drop[i].x); top[c] = max(top[c], sign * drop[i].x[up]); }
    for (int i = 0; i < count; i++) { int c = column(drop[i].x); if (sign * drop[i].x[up] > top[c] - real(1.5) * cell) stir[c] += dot(drop[i].v, drop[i].v), many[c]++; }
    for (int i = 0; i < wide * deep; i++) even[i] = top[i];
    for (int pass = 0; pass < 3; pass++) {
      for (int j = 0; j < deep; j++) for (int i = 0; i < wide; i++) {
        int c = i + wide * j;
        real sum = 0, k = 0;
        if (top[c] > -1e8f)
          for (int v = -2; v <= 2; v++) for (int u = -2; u <= 2; u++) {
            if (i + u < 0 || j + v < 0 || i + u >= wide || j + v >= deep) continue;
            real t = even[i + u + wide * (j + v)];
            if (t > -1e8f && abs(t - top[c]) < real(1.2) * cell) sum += t, k++;
          }
        next[c] = k > 0 ? sum / k : even[c];
      }
      for (int i = 0; i < wide * deep; i++) even[i] = next[i];
    }
    for (int i = 0; i < count; i++) {
      int c = column(drop[i].x);
      real under = top[c] - sign * drop[i].x[up];
      if (top[c] < -1e8f || many[c] < 1 || under < 0 || under > 3 * cell) continue;
      real calm = clamp(real(1.5) - stir[c] / many[c] / (pace2 * real(0.06)), 0, 1);
      real by = clamp(even[c] - top[c], -cell / 2, cell / 2) * real(0.25) * calm * (1 - under / (3 * cell));
      drop[i].x[up] = clamp(drop[i].x[up] + sign * by, edge(), n[up] * cell - edge());
    }
  }

  // --- heat ----------------------------------------------------------------------------------------------------------
  // Between water and the bodies it washes, between touching bodies, and between bodies and air.
  void heat(World& w, real dt) {
    constexpr real touching = 2000, stirred = 2;  // W/(m2 K); water mixes heat far better than it conducts
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) warmth[i] = amount[i] = gain[i] = rush[i] = 0;
    for (int i = 0; i < count; i++) { int e = cellOf(drop[i].x); warmth[e] += drop[i].temperature; rush[e] += length(drop[i].v); amount[e]++; }
    for (int i = 0; i < total; i++) if (amount[i] > 0) warmth[i] /= amount[i], rush[i] /= amount[i];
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
          if (owner[dry] == none) continue;
          // the faster water runs along a wall, the more heat it passes: from hundreds in still water to ten thousand under a jet
          real washed = min(500 + 4000 * rush[wet], 15000);
          real q = min(washed * area * dt, amount[wet] * piece / 6) * (warmth[wet] - w.body[owner[dry]].temperature);
          gain[wet] -= q;
          warm(w, dry, q, wet);
          continue;
        }
        if ((owner[e] == none) != (owner[o] == none)) {
          int body = owner[e] == none ? o : e, air = body == e ? o : e;
          if (distance[air] > 0 && (nearBody[air] == owner[body] || distance[air] > cell)) warm(w, body, airTouch * area * dt * (airTemperature - w.body[owner[body]].temperature), air);
        }
        // Two bodies meet through a gap thinner than a cell: the body nearest to either centre is known.
        int p = nearBody[e], q = nearBody[o];
        if (distance[e] > cell || distance[o] > cell || p == q) continue;
        real flow = touching * area * dt * (w.body[q].temperature - w.body[p].temperature);
        warm(w, e, flow, o);
        warm(w, o, -flow, e);
      }
    // Drops and a thin piece of a body in the same cell.
    for (int e = 0; e < total; e++) {
      if (amount[e] <= 0 || owner[e] == none) continue;
      real q = min(min(500 + 4000 * rush[e], 15000) * 2 * area * dt, amount[e] * piece / 6) * (warmth[e] - w.body[owner[e]].temperature);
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
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && w.body[b].warmed != 0) take(w, b);
    melt(w);
  }
  // Slush beside ice sorts itself: the cold gathered by all drops of a cell turns some of them to ice completely.
  void frost(World& w, int total) {
    for (int i = 0; i < total; i++) gain[i] = 0, list[i] = -1;
    for (int i = 0; i < count;) {
      Drop& d = drop[i];
      int e = cellOf(d.x);
      if (d.hidden >= 0 || distance[e] > cell * real(1.5)) { i++; continue; }
      gain[e] += d.hidden;
      d.hidden = 0;
      if (gain[e] <= -iceHeat && freeze(w, d, e)) { gain[e] += iceHeat; d = drop[--count]; frozen++; continue; }
      list[e] = i++;
    }
    for (int i = 0; i < total; i++)
      if (gain[i] < 0) {
        if (list[i] >= 0) drop[list[i]].hidden = gain[i];
        else if (nearBody[i] >= 0 && distance[i] < 1e29f) w.body[nearBody[i]].warmed += gain[i] * density * volumeOfDrop();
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
  void warm(World& w, int e, real joules, int from) {
    int b = nearBody[e];
    Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    int p = ownPiece[e];
    if (joules > 0 && p >= 0 && body.temperature >= s.melting) {
      // The heat enters through the face that looks at its source, and that face retreats.
      int i = from % stride(1), j = from / stride(1) % (n[1] + 1), k = from / stride(2);
      Vec3 x = back(body.q.matrix(), (Vec3{real(i), real(j), real(k)} + Vec3{1, 1, 1} * real(0.5)) * cell - body.x);
      int f;
      World::depth(w.piece[p], x, f, 1e30f);
      if (f >= 0) { melting[p][f] += joules / (s.density * s.meltingHeat); return; }
    }
    body.warmed += joules;
  }
  void take(World& w, int b) {
    Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    real mass = s.density * w.volumeOf(b);
    if (mass <= 0) return;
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
    if (++meltTurn % 6) return;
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

  static constexpr int maxColumns = 20000;
  int owner[maxCells], nearBody[maxCells], ownPiece[maxCells], coverBy[3][maxCells], list[maxCells];
  unsigned char kind[maxCells];  // 0 air, 1 water, 2 body in water
  real distance[maxCells], cover[3][maxCells], speed[3][maxCells], before[3][maxCells], weight[3][maxCells], ease[3][maxCells];
  real crowd[maxCells], excess[maxCells], pressure[maxCells], warmth[maxCells], amount[maxCells], gain[maxCells];
  real top[maxColumns], even[maxColumns], next[maxColumns], stir[maxColumns], many[maxColumns];
  real rush[maxCells];
  real grown[World::maxPieces] = {};  // m3 of water that froze onto a piece and is not yet in its shape
  real owing = 0;  // m3 of melt too small to be a drop when its piece vanished
  real poured = 0, idle = 0, quiet = 0;
  int sleepers = 0, changes = 0;
  real melting[World::maxPieces][Polyhedron::maxFaces] = {};
  Vec3 coming[World::maxBodies];
  bool anyBody = false;
  int meltTurn = 0;
  unsigned random = 90210;
};

}  // namespace stiff
