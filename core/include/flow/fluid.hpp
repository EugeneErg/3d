// The laws together: where matter is, what acts on it, what it answers. Each law is a class of its own and knows nothing of the others.
#pragma once
#include "pressure.hpp"
#include "tension.hpp"
#include "cohesion.hpp"
#include "viscosity.hpp"
#include "heat.hpp"
#include "rigid.hpp"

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
  Rigid rigid;
  Vec3 gravity = {0, -9.81f, 0};
  real pace = 1;  // how many times faster than in life heat goes; motion always goes as in life
  int steps = 0;

  bool open(Vec3 size, real cell) { matter.count = matter.substances = 0; pressure.close(); rigid.close(); heat = Heat{}; steps = 0; return grid.open(size, cell); }
  int know(const Substance& s) { matter.substance[matter.substances] = s; return matter.substances++; }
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

  // Goes on for so long; the steps are as long as the motion allows.
  void run(real time) {
    while (time > real(1e-6)) {
      const real dt = min(time, longest());
      step(dt);
      time -= dt;
    }
  }
  real longest() const {
    real fast = real(1e-6), sharp = 0, light = 1e30f;
    for (int i = 0; i < matter.count; i++) fast = max(fast, dot(matter.parcel[i].v, matter.parcel[i].v));
    for (int k = 0; k < matter.substances; k++) sharp = max(sharp, matter.substance[k].tension + tension.air), light = min(light, matter.substance[k].liquid);
    // no parcel passes more than a cell and a half; a ripple of tension as short as two cells passes no more than one of them
    const real ripple = sharp > 0 ? sqrt(light * grid.h * grid.h * grid.h / (real(6.2832) * sharp)) : real(1);
    return min(real(1.0 / 60), min(real(1.5) * grid.h / sqrt(fast), ripple));
  }

  void step(real dt) {
    carry(dt);
    fields.fill(grid, matter);
    pressure.space(grid, fields, matter);
    walls();
    rigid.hold(grid, matter);
    fields.fill(grid, matter);
    cohesion.draw(grid, fields, matter, dt);
    fields.gather(grid, matter);
    for (int a = 0; a < 3; a++) for (int e = 0; e < grid.all; e++) if (fields.mass[a][e] > 0) fields.speed[a][e] += gravity[a] * dt;
    tension.pull(grid, fields, matter, dt);
    shut();
    // Weight alone, not yet borne by pressure, would have the walls hold up water at rest.
    pressure.lean(grid, fields, dt, tension.skin);
    viscosity.drag(grid, fields, dt);
    pressure.project(grid, fields, dt);
    beyond(dt);
    fields.scatter(grid, matter);
    heat.flow(grid, fields, matter, dt * pace);
    rigid.knit(grid, matter);
    rigid.hold(grid, matter);
    steps++;
  }

  double energy() const {
    double e = 0;
    for (int i = 0; i < matter.count; i++) { const Parcel& p = matter.parcel[i]; e += p.mass * (dot(p.v, p.v) / 2 - dot(gravity, p.x)); }
    return e;
  }

 private:
  unsigned seed = 2463534242u;
  bool known[3][Grid::most], wet[Grid::most];
  real chance() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return real(seed & 0xffffff) / 16777216; }

  // Parcels go with the flow of the last step, through its middle (Runge and Kutta); pieces go as rigid bodies do.
  void carry(real dt) {
    for (int i = 0; i < matter.count; i++) {
      Parcel& p = matter.parcel[i];
      if (p.piece || p.flies || !steps) { p.x += p.v * dt; continue; }
      p.x += fields.flow(grid, p.x + p.v * (dt / 2)) * dt;
    }
    walls();
  }
  void walls() {
    const Vec3 size = grid.size();
    const real edge = grid.h * real(0.01);
    for (int i = 0; i < matter.count; i++) for (int a = 0; a < 3; a++) matter.parcel[i].x[a] = clamp(matter.parcel[i].x[a], edge, size[a] - edge);
  }
  void shut() { for (int a = 0; a < 3; a++) grid.sides(a, [&](int e, const int* c) { if (c[a] == 0 || c[a] == grid.n[a]) fields.speed[a][e] = 0; }); }
  // A parcel in a cell that bears pressure, or beside one, is of the liquid and goes with it: on sides that pressure has not touched the
  // flow is as on the nearest that it has. Any other flies, and nothing but weight acts on it.
  void beyond(real dt) {
    shut();
    for (int e = 0; e < grid.all; e++) wet[e] = false;
    grid.cells([&](int e, const int* c) { bool is = pressure.inside[e]; for (int a = 0; a < 3 && !is; a++) is = (c[a] && pressure.inside[e - grid.step[a]]) || (c[a] + 1 < grid.n[a] && pressure.inside[e + grid.step[a]]); wet[e] = is; });
    for (int i = 0; i < matter.count; i++) {
      Parcel& p = matter.parcel[i];
      const bool was = p.flies;
      p.flies = !wet[grid.cellOf(p.x)];
      if (!p.flies) continue;
      if (!was) p.v = fields.flow(grid, p.x); else p.v += gravity * dt;
      for (Vec3& l : p.lean) l = {};
    }
    for (int a = 0; a < 3; a++) {
      int count[3] = {grid.n[0], grid.n[1], grid.n[2]};
      count[a]++;
      grid.sides(a, [&](int e, const int* c) { known[a][e] = c[a] == 0 || c[a] == grid.n[a] || pressure.inside[e] || pressure.inside[e - grid.step[a]]; });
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
  }
};

}  // namespace flow
