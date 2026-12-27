// The laws together: where matter is, what acts on it, what it answers. Each law is a class of its own and knows nothing of the others.
#pragma once
#include "pressure.hpp"
#include "tension.hpp"
#include "cohesion.hpp"
#include "viscosity.hpp"
#include "heat.hpp"
#include "boil.hpp"
#include "react.hpp"
#include "glow.hpp"
#include "touch.hpp"

namespace flow {

class Fluid {
 public:
  Grid grid;
  Matter matter;
  Fields fields;
  Pressure pressure;
  Tension tension;
  Cohesion cohesion;
  Viscosity viscosity;
  Heat heat;
  Gas gas;
  Boil boil;
  React react;
  Glow glow;
  Rigid rigid;
  Cover cover;
  Touch touch;
  Vec3 gravity = {0, -9.81f, 0};
  real pace = 1;  // how many times faster than in life heat goes; motion always goes as in life
  int steps = 0;
  real age = 0;  // s since the scene was opened
  // A stream out of a nozzle.
  struct Spout { bool on = false; int what = 0; real warmth = 293, radius = 0.01f, speed = 1, owes = 0; Vec3 at, way = {0, -1, 0}; } spout;
  // An electric heater inside a body, with a thermostat.
  struct Heater { real watts = 0, upTo = 0; } heater[8];
  int heaters = 0;
  struct Torch { bool on = false; Vec3 at; real watts = 3000; Vec3 way = {0, -1, 0}; real wide = 0.01f; } torch;  // a gas burner held at a place

  bool open(Vec3 size, real cell) { matter.count = matter.substances = 0; pressure.close(); rigid.close(); gas.close(); boil.close(); heat.close(); steps = 0; spout = Spout{}; torch = Torch{}; heaters = 0; return grid.open(size, cell); }
  int know(const Substance& s) { matter.substance[matter.substances] = s; matter.substances++; matter.blend(); return matter.substances - 1; }
  // Eight parcels to a cell.
  void fill(Vec3 lo, Vec3 hi, int what, real warmth, Vec3 v = {}) { fill(lo, hi, what, warmth, v, [](Vec3) { return true; }); }
  template <class In>
  void fill(Vec3 lo, Vec3 hi, int what, real warmth, Vec3 v, In&& in) {
    const real s = grid.h / 2;
    const Substance& m = matter.substance[what];
    const real own = m.heatAt(warmth), mass = m.density(own) * s * s * s;
    for (real z = lo.z + s / 2; z < hi.z; z += s) for (real y = lo.y + s / 2; y < hi.y; y += s) for (real x = lo.x + s / 2; x < hi.x; x += s) {
      if (matter.count >= Matter::most || !in(Vec3{x, y, z})) continue;
      Parcel& p = matter.parcel[matter.count++];
      p = Parcel{};
      const Vec3 off = Vec3{chance() - real(0.5), chance() - real(0.5), chance() - real(0.5)} * (s * real(0.4));  // no lattice in matter
      p.x = Vec3{x, y, z} + off; p.v = v; p.mass = mass; p.heat = own; p.what = what;
    }
  }
  // Bodies of matter that is solid when so warm, one piece from the start. Their parcels know where the true skin is.
  bool box(Vec3 lo, Vec3 hi, int what, real warmth, Vec3 v = {}, bool fixed = false) {
    return body(lo, hi, what, warmth, v, fixed, [&](Parcel& p, Vec3 s) {
      int sides = 0;
      for (int a = 0; a < 3; a++) { const bool low = p.x[a] - lo[a] < s[a], high = hi[a] - p.x[a] < s[a]; if (low || high) p.out[a] = low && !high ? -s[a] / 2 : s[a] / 2, sides++; }
      p.skin = sides == 0 ? 0 : sides == 1 ? 1 : 3;
      return real(1);
    });
  }
  bool ball(Vec3 centre, real radius, int what, real warmth, Vec3 v = {}, bool fixed = false) {
    const Vec3 all = Vec3{radius, radius, radius};
    return body(centre - all, centre + all, what, warmth, v, fixed, [&](Parcel& p, Vec3 s) {
      constexpr int fine = 6;
      Vec3 sum;
      int in = 0;
      for (int k = 0; k < fine * fine * fine; k++) {
        const Vec3 x = p.x + Vec3{((k % fine + real(0.5)) / fine - real(0.5)) * s.x, ((k / fine % fine + real(0.5)) / fine - real(0.5)) * s.y, ((k / (fine * fine) + real(0.5)) / fine - real(0.5)) * s.z};
        if (dot(x - centre, x - centre) < radius * radius) in++, sum += x;
      }
      if (in < 4) return real(0);
      p.x = sum * (1 / real(in));
      const Vec3 r = p.x - centre;
      const real l = length(r);
      if (radius - l < s.x * real(1.2) && l > 0) p.out = r * ((radius - l) / l), p.skin = 1;
      return real(in) / (fine * fine * fine);
    });
  }
  // Puts a heater into all parcels from this one on.
  void wire(int from, real watts, real upTo) { if (heaters >= 8) return; heater[heaters++] = {watts, upTo}; for (int i = from; i < matter.count; i++) matter.parcel[i].heater = heaters; }
  // `part(parcel, sides)`: what share of its little box is of the body.
  template <class Part>
  bool body(Vec3 lo, Vec3 hi, int what, real warmth, Vec3 v, bool fixed, Part&& part) {
    const Substance& m = matter.substance[what];
    const real own = m.heatAt(warmth);
    int n[3], all = 1;
    Vec3 s;
    for (int a = 0; a < 3; a++) n[a] = max(int((hi[a] - lo[a]) / (grid.h / 2) + real(0.5)), 1), s[a] = (hi[a] - lo[a]) / n[a], all *= n[a];
    if (!m.rigid(own) || matter.count + all > Matter::most) return false;
    const int to = rigid.fresh();
    if (to < 0) return false;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      Parcel& p = matter.parcel[matter.count];
      p = Parcel{};
      p.x = lo + Vec3{(i + real(0.5)) * s.x, (j + real(0.5)) * s.y, (k + real(0.5)) * s.z};
      const real share = part(p, s);
      if (share <= 0) continue;
      p.v = v; p.mass = m.density(own) * s.x * s.y * s.z * share; p.heat = own; p.what = what; p.bolted = fixed;
      rigid.join(matter, matter.count++, to);
    }
    return true;
  }
  static int max(int a, int b) { return a > b ? a : b; }
  static real max(real a, real b) { return a > b ? a : b; }

  // Goes on for so long; the steps are as long as the motion allows.
  void run(real time) {
    while (time > real(1e-6)) {
      const real dt = min(time, longest());
      step(dt);
      time -= dt;
    }
  }
  real longest() const {
    real fast = real(1e-6), slow = 1e30f;
    for (int i = 0; i < matter.count; i++) if (!matter.parcel[i].flies) fast = max(fast, dot(matter.parcel[i].v, matter.parcel[i].v));  // one that flies takes small steps by itself
    // no parcel passes more than three cells; a ripple of tension as short as two cells passes no more than one of them: both sides of the
    // border swing, w^2 = s k^3 / (rho1 + rho2)
    for (int k = 0; k < matter.substances; k++) for (int j = -1; j < k; j++) {
      const Substance& p = matter.substance[k];
      const real s = p.tension + (j < 0 ? tension.air : matter.substance[j].tension);
      if (p.tension > 0 && s > 0 && p.melts < 5000 && (j < 0 || matter.substance[j].tension > 0)) slow = min(slow, (p.liquid + (j < 0 ? real(0) : matter.substance[j].liquid)) / s);
    }
    const real ripple = sqrt(min(slow, real(1e8)) * grid.h * grid.h * grid.h / real(6.2832));
    // the shortest wave that cells show, two of them long, swings by no more than about a radian: w^2 = g pi / h
    const real swing = real(1.2) / sqrt(max(length(gravity), real(0.01)) * real(3.1416) / grid.h);
    return min(min(swing, real(1.0 / 40)), min(3 * grid.h / sqrt(fast), ripple));
  }

  void step(real dt) {
    pour(dt);
    warm(dt * pace);
    rigid.measure(grid, matter);
    carry(dt);
    fields.fill(grid, matter);
    cover.lay(grid, matter, rigid);
    pressure.space(grid, fields, cover, matter);
    walls();
    fields.fill(grid, matter);
    cohesion.draw(grid, fields, matter, dt);
    fields.gather(grid, matter);
    if (rigid.pieces) { skirt(); fields.film(grid, [&](int a, int e) { return cover.share[a * grid.all + e]; }, [&](int a, int e) { return led[a * grid.all + e]; }); }
    for (int a = 0; a < 3; a++) for (int e = 0; e < grid.all; e++) if (fields.mass[a][e] > 0) fields.speed[a][e] += gravity[a] * dt;
    for (int p = 0; p < rigid.pieces; p++) if (!rigid.piece[p].fixed) rigid.piece[p].v += gravity * dt;
    touch.find(grid, matter, rigid);
    tension.pull(grid, fields, matter, dt);
    shut();
    if (gas.on) {
      pressure.look(grid, fields);
      if (!gas.started) gas.open(grid, fields, matter, pressure.wet);
      gas.ready(grid, fields, matter, pressure.wet, dt);
      gas.flowOn(grid, dt);
      gas.drive(grid, gravity, dt);
      gas.shut(grid, cover);
    }
    // Weight alone, not yet borne by pressure and by what lies below, would have the walls hold up water at rest.
    pressure.lean(grid, fields, cover, dt, tension.skin, &gas);
    pressure.project(grid, fields, cover, dt);
    touch.brace(rigid, dt);
    viscosity.drag(grid, fields, cover, dt);
    pressure.project(grid, fields, cover, dt, true);
    beyond(dt);
    fields.scatter(grid, matter);
    touch.go(rigid, dt, length(gravity));
    rigid.place(matter);
    if (steps && heat.touch > 0) glow.pass(grid, fields, matter, heat, &gas, dt * pace, dt);
    heat.flow(grid, fields, matter, dt * pace, &gas, length(gravity), tension.air);
    if (gas.on) {
      gas.shut(grid, cover);
      boil.change(grid, fields, matter, gas, heat, max(length(gravity), real(0.01)), dt * pace, pace);
      react.go(grid, matter, gas, heat, rigid, max(length(gravity), real(0.01)), dt * pace, pace);
      const real g_ = length(gravity);
      gas.carry(grid, fields, cover, matter, pressure.wet, g_ > 0 ? gravity * (-1 / g_) : Vec3{}, bubble(g_), dt);
      gas.gave(dt, [&](int e, real j) { heat.lent[e] += j * pace; });
      gas.fire(grid, matter, length(gravity), dt);
      if (torch.on) gas.burner(grid, cover, torch.at, torch.way, torch.wide, torch.watts, dt);
      gas.cloud(grid, matter);
    }
    rigid.knit(grid, matter);
    steps++;
    age += dt;
  }

  // How fast a bubble of a few millimetres goes up through the liquid: 1.53 (g s / rho)^(1/4) (Harmathy 1960).
  real bubble(real g_) const {
    real best = 0;
    for (int k = 0; k < matter.substances; k++) if (matter.substance[k].boils > 0) best = max(best, g_ * (matter.substance[k].tension + tension.air) / matter.substance[k].liquid);
    return real(1.53) * sqrt(sqrt(best));
  }
  double energy() const {
    double e = 0;
    for (int i = 0; i < matter.count; i++) { const Parcel& p = matter.parcel[i]; e += p.mass * (dot(p.v, p.v) / 2 - dot(gravity, p.x)); }
    return e;
  }

 private:
  unsigned seed = 2463534242u;
  void pour(real dt) {
    if (!spout.on) return;
    const Substance& m = matter.substance[spout.what];
    const real own = m.heatAt(spout.warmth), s = grid.h / 2, each = s * s * s;
    spout.owes += real(3.14159) * spout.radius * spout.radius * spout.speed * dt / each;
    const Vec3 side = abs(spout.way.y) > real(0.7) ? Vec3{1, 0, 0} : Vec3{0, 1, 0}, u = cross(spout.way, side) * (1 / length(cross(spout.way, side))), v = cross(spout.way, u);
    for (; spout.owes >= 1 && matter.count < Matter::most; spout.owes -= 1) {
      real a, b;
      do a = chance() * 2 - 1, b = chance() * 2 - 1; while (a * a + b * b > 1);
      Parcel& p = matter.parcel[matter.count++];
      p = Parcel{};
      p.x = spout.at + (u * a + v * b) * spout.radius + spout.way * (spout.speed * dt * chance());
      p.v = spout.way * spout.speed; p.mass = m.density(own) * each; p.heat = own; p.what = spout.what; p.flies = true;
    }
  }
  void warm(real dt) {
    for (int k = 0; k < heaters; k++) {
      const Heater& q = heater[k];
      real mass = 0, t = 0;
      for (int i = 0; i < matter.count; i++) if (matter.parcel[i].heater == k + 1) mass += matter.parcel[i].mass, t += matter.parcel[i].mass * matter.warmth(matter.parcel[i]);
      if (mass <= 0 || t / mass >= q.upTo) continue;
      for (int i = 0; i < matter.count; i++) if (matter.parcel[i].heater == k + 1) matter.parcel[i].heat += q.watts * dt / mass;
      heat.given += q.watts * dt;
    }
  }
  bool known[3][Grid::most], wet[Grid::most];
  real chance() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return real(seed & 0xffffff) / 16777216; }

  // Parcels go with the flow of the last step, through its middle (Runge and Kutta); pieces go as rigid bodies do.
  void carry(real dt) {
    if (rigid.pieces) rigid.list(grid, matter);
    for (int i = 0; i < matter.count; i++) {
      Parcel& p = matter.parcel[i];
      if (p.piece) continue;
      if (p.flies) {
        const int parts = 1 + int(length(p.v) * dt / (grid.h * real(0.6)));
        for (int k = 0; k < parts; k++) p.x = cover.way(grid, p.x, p.v * (dt / parts)), keepOut(p);
        continue;
      }
      if (!steps) { p.x += p.v * dt; continue; }
      const int parts = 1 + int(length(p.v) * dt / grid.h);
      const real h = dt / parts;
      for (int k = 0; k < parts; k++) { p.x = cover.way(grid, p.x, fields.flow(grid, p.x + fields.flow(grid, p.x) * (h / 2)) * h); if (parts > 1) keepOut(p); }
    }
    walls();
  }
  // Liquid does not get into solids and glass. A drop that flies strikes them and does not spring back; what it loses the piece gains.
  void walls() {
    if (rigid.pieces) rigid.list(grid, matter);
    for (int i = 0; i < matter.count; i++) if (!matter.parcel[i].piece) keepOut(matter.parcel[i]);
  }
  void keepOut(Parcel& p) {
    const Vec3 size = grid.size();
    const real edge = grid.h * real(0.01), half = grid.h / 4;
    {
      const real off = p.flies ? half : edge;
      for (int a = 0; a < 3; a++) {
        if (p.x[a] < off) { p.x[a] = off; if (p.flies && p.v[a] < 0) p.v[a] = 0; }
        else if (p.x[a] > size[a] - off) { p.x[a] = size[a] - off; if (p.flies && p.v[a] > 0) p.v[a] = 0; }
      }
      if (!rigid.pieces || fields.firm[grid.cellOf(p.x)] <= 0) return;
      real deep;
      Vec3 out;
      int whose = 0;
      if (!touch.feel(grid, matter, rigid, p.x, deep, out, whose) || deep < -off) return;
      p.x = cover.way(grid, p.x, out * (deep + off));
      if (!p.flies) return;
      Piece& q = rigid.piece[whose];
      const Vec3 r = p.x - q.now;
      const real in = dot(p.v - q.at(r), out);
      if (in < 0) { p.v += out * -in; if (!q.fixed) q.push(r, out * (in * p.mass)); }
    }
  }
  void shut() { for (int a = 0; a < 3; a++) grid.sides(a, [&](int e, const int* c) { if (c[a] == 0 || c[a] == grid.n[a]) fields.speed[a][e] = 0; }); }
  // A parcel in a cell that bears pressure, or beside one, is of the liquid and goes with it: on sides that pressure has not touched the
  // flow is as on the nearest that it has. Any other flies: no pressure acts on it.
  void beyond(real dt) {
    shut();
    for (int e = 0; e < grid.all; e++) wet[e] = false;
    grid.cells([&](int e, const int* c) { bool is = pressure.wet[e]; for (int a = 0; a < 3 && !is; a++) is = (c[a] && pressure.wet[e - grid.step[a]]) || (c[a] + 1 < grid.n[a] && pressure.wet[e + grid.step[a]]); wet[e] = is; });
    for (int i = 0; i < matter.count; i++) {
      Parcel& p = matter.parcel[i];
      if (p.piece) { p.flies = false; continue; }
      // a quarter of a cell over the surface nothing holds it any more
      real deep = 0;
      grid.eight(grid.middle(p.x), [&](int e, real w) { deep += w * fields.level[e]; });
      p.flies = deep < real(0.25) || !wet[grid.cellOf(p.x)];
      if (!p.flies) continue;
      // drops that share a cell strike each other and go on together, one alone keeps its own way
      for (int a = 0; a < 3; a++) {
        const Grid::Near q = grid.side(a, p.x);
        const real own = p.v[a] + gravity[a] * dt;
        real u = 0;
        // where the liquid beside it is borne by pressure, it is not
        grid.eight(q, [&](int e, real w) { const bool borne = pressure.wet[e] || (e >= grid.step[a] && pressure.wet[e - grid.step[a]]); u += w * (borne ? own : fields.speed[a][e]); });
        p.v[a] = u; p.lean[a] = {};
      }
    }
    skirt();
    for (int a = 0; a < 3; a++) {
      int count[3] = {grid.n[0], grid.n[1], grid.n[2]};
      count[a]++;
      grid.sides(a, [&](int e, const int* c) { known[a][e] = c[a] == 0 || c[a] == grid.n[a] || ((pressure.wet[e] || pressure.wet[e - grid.step[a]]) && fields.mass[a][e] > 0); });
      for (int pass = 0; pass < 3; pass++) {
        static bool had[Grid::most];
        for (int e = 0; e < grid.all; e++) had[e] = known[a][e];
        grid.sides(a, [&](int e, const int* c) {
          if (had[e]) return;
          real sum = 0;
          int all = 0;
          for (int b = 0; b < 3; b++) { if (c[b] && had[e - grid.step[b]]) sum += fields.speed[a][e - grid.step[b]], all++; if (c[b] + 1 < count[b] && had[e + grid.step[b]]) sum += fields.speed[a][e + grid.step[b]], all++; }
          if (all) fields.speed[a][e] = sum / all, known[a][e] = true;
        });
      }
    }
    hug();
  }
  // Through the skin of a piece liquid goes no faster than the piece itself; along it, as it likes.
  void skirt() {
    for (int e = 0; e < 3 * grid.all; e++) led[e] = 0;
    cover.spread([&](int q, Vec3& v, Vec3& w) { v = rigid.piece[q].v; w = rigid.piece[q].w; }, [&](int k, real part, real u) { led[k] += part * u; });
  }
  void hug() {
    auto firm = [&](int i, int j, int k) { return fields.firm[grid.at(clampTo(i, grid.n[0]), clampTo(j, grid.n[1]), clampTo(k, grid.n[2]))]; };
    for (int a = 0; a < 3; a++) grid.sides(a, [&](int e, const int* c) {
      const real s = cover.share[a * grid.all + e];
      if (s <= 0 || c[a] == 0 || c[a] == grid.n[a]) return;
      Vec3 n;
      for (int b = 0; b < 3; b++) {
        int p[3] = {c[0], c[1], c[2]}, q[3] = {c[0], c[1], c[2]};
        if (b == a) q[b]--; else p[b]++, q[b]--;
        n[b] = firm(p[0], p[1], p[2]) - firm(q[0], q[1], q[2]);
        if (b != a) { p[a]--; q[a]--; n[b] = (n[b] + firm(p[0], p[1], p[2]) - firm(q[0], q[1], q[2])) / 4; }
      }
      const real l = dot(n, n), across = l > real(1e-6) ? n[a] * n[a] / l : real(1), w = s * across;
      fields.speed[a][e] = (1 - w) * fields.speed[a][e] + w * led[a * grid.all + e] / s;
    });
  }
  static int clampTo(int i, int n) { return i < 0 ? 0 : i >= n ? n - 1 : i; }
  real led[3 * Grid::most];
};

}  // namespace flow
