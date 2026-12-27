// Matter does not shrink: pressure is what it takes to keep it so. div(dt / rho grad p) = div u, p = 0 where there is no matter; the
// surface lies where the room that solids leave in a cell is half full (ghost fluid, Gibou et al. 2002). Pieces of solid move under the same
// pressure in the same solution, and so does gas where there is any, open to the room above: what floats and what sinks, and how fast, is not said anywhere (Batty et al. 2007).
#pragma once
#include "cover.hpp"
#include "gas.hpp"
#include "solver.hpp"

namespace flow {

class Pressure {
 public:
  real p[Grid::most] = {};  // Pa
  int rounds = 0;
  bool wet[Grid::most];     // cells of liquid
  bool inside[Grid::most];  // cells that bear pressure: these, and those of gas

  void close() { for (real& q : p) q = 0; for (real& q : apart) q = 0; }

  // Which cells are of liquid.
  void look(const Grid& g, const Fields& f) { borders(g, f); }
  // What pressure was a step ago is a good guess at what it is. `skin`: what the surface itself lends, on the sides it crosses.
  void lean(const Grid& g, Fields& f, const Cover& s, real dt, const real (*skin)[Grid::most], Gas* air = nullptr) {
    borders(g, f);
    gas = air && air->on ? air : nullptr;
    if (gas) {
      g.cells([&](int e, const int*) { if (!wet[e] && f.firm[e] < real(0.98)) inside[e] = true; });
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { if (c[a] && c[a] < g.n[a] && (wet[e] || wet[e - g.step[a]]) && f.mass[a][e] <= 0) f.speed[a][e] = gas->speed[a][e]; if (c[a] && c[a] < g.n[a] && inside[e] != inside[e - g.step[a]]) gas->speed[a][e] = 0; });
    }
    weigh(g, s, [&](int a, int e) {
      const int o = e - g.step[a];
      if (gas && inside[e] != inside[o]) return real(0);  // what bears no pressure there is solid
      if (!gas) { const real r = f.density(a, e); return r > 0 ? dt / (r * g.h * g.h) : real(0); }
      const real light = (gas->rho[e] + gas->rho[o]) / 2;
      if (!wet[e] && !wet[o]) return dt / (max(light, real(0.05)) * g.h * g.h);
      const real r = f.density(a, e) > 0 ? f.density(a, e) : max(f.heavy[e], f.heavy[o]);
      if (wet[e] && wet[o]) return r > 0 ? dt / (r * g.h * g.h) : real(0);
      const int in = wet[e] ? e : o, out = in == e ? o : e;
      const real deep = f.level[in] - real(0.5), high = real(0.5) - f.level[out], part = max(deep / max(deep + high, real(1e-3)), real(0.05));
      return dt / ((part * max(r, 1) + (1 - part) * gas->rho[out]) * g.h * g.h);
    }, dt);
    for (int e = 0; e < g.all; e++) if (!inside[e]) p[e] = 0;
    press(g, f, s, p, dt, skin);
  }
  // Takes from the flow what would squeeze or stretch matter. `last`: only what viscosity has disturbed since the first time.
  void project(const Grid& g, Fields& f, const Cover& s, real dt, bool last = false) {
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) flux[a * g.all + e] = (gas && !wet[e] && !(e >= g.step[a] && wet[e - g.step[a]]) ? gas->speed[a][e] : f.speed[a][e]) * s.open(a, e);
    s.spread([&](int q, Vec3& v, Vec3& w) { v = s.rigid->piece[q].v; w = s.rigid->piece[q].w; }, [&](int k, real part, real v) { flux[k] += part * v; });
    g.cells([&](int e, const int* c) {
      real out = 0;
      if (inside[e]) for (int a = 0; a < 3; a++) out += (c[a] + 1 < g.n[a] ? flux[a * g.all + e + g.step[a]] : real(0)) - (c[a] ? flux[a * g.all + e] : real(0));
      if (gas && inside[e] && !wet[e] && c[1] + 1 == g.n[1]) out += gas->speed[1][e + g.step[1]];
      wants[e] = -out / g.h + (gas && inside[e] ? gas->swell[e] : real(0));
    });
    for (int e = 0; e < g.all; e++) more[e] = 0;
    run(g, more, real(0.0002) / dt, &s, dt);  // a part in five thousand of a cell's volume in a step
    press(g, f, s, more, dt, nullptr);
    if (!last) for (int e = 0; e < g.all; e++) p[e] += more[e];
    if (gas) for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { if (c[a] == 0 || c[a] == g.n[a]) { if (!c[a] || a != 1) gas->speed[a][e] = 0; } else if (wet[e] || wet[e - g.step[a]]) gas->speed[a][e] = f.speed[a][e]; else if (!inside[e] || !inside[e - g.step[a]]) gas->speed[a][e] = 0; });  // pores too small to count are shut
  }
  // Parcels stand a little closer here and further there than the volume of matter allows, since they are carried with errors. The same
  // law for places instead of speeds: moves them so that each cell holds what it can (Kugelstadt et al. 2019). A free surface keeps
  // what it has.
  void space(const Grid& g, Fields& f, const Cover& s, Matter& m) {
    borders(g, f);
    weigh(g, s, [&](int, int) { return 1 / (g.h * g.h); }, 0);
    g.cells([&](int e, const int* c) {
      real more = f.full[e] - 1;
      if (inside[e] && more < 0) for (int a = 0; a < 3; a++) if ((c[a] && !inside[e - g.step[a]]) || (c[a] + 1 < g.n[a] && !inside[e + g.step[a]])) more = 0;
      wants[e] = inside[e] ? more : real(0);
    });
    run(g, apart, real(0.01), nullptr, 0);
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { shift.speed[a][e] = c[a] == 0 || c[a] == g.n[a] ? real(0) : -side[a][e] * (apart[e] - apart[e - g.step[a]]) * g.h; });
    for (int i = 0; i < m.count; i++) if (!m.parcel[i].piece) m.parcel[i].x = s.way(g, m.parcel[i].x, shift.flow(g, m.parcel[i].x));
  }

 private:
  void press(const Grid& g, Fields& f, const Cover& s, const real* by, real dt, const real (*skin)[Grid::most]) const {
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a] || side[a][e] == 0) return;
      const int o = e - g.step[a];
      const real lent = skin && wet[e] != wet[o] ? skin[a][e] : real(0);
      const real step = bare[a][e] * ((inside[e] ? by[e] : real(0)) + (wet[e] ? real(0) : lent) - (inside[o] ? by[o] : real(0)) - (wet[o] ? real(0) : lent)) * g.h;
      if (gas && !wet[e] && !wet[o]) gas->speed[a][e] -= step; else f.speed[a][e] -= step;
    });
    if (gas) for (int k = 0; k < g.n[2]; k++) for (int i = 0; i < g.n[0]; i++) { const int e = g.at(i, g.n[1] - 1, k); if (inside[e] && !wet[e]) gas->speed[1][e + g.step[1]] += lid(g, e, dt) * by[e] * g.h; }
    s.collect([&](int k) { return lift(g, k, by) * g.h * g.h * dt; }, [&](int q, Vec3 j, Vec3 l) { Piece& r = s.rigid->piece[q]; r.v += j * (1 / r.mass); r.w += r.turned(l); });
  }
  // Between the gas under the brim and the room.
  real lid(const Grid& g, int e, real dt) const { return 2 * dt / (max(gas->rho[e], real(0.05)) * g.h * g.h); }
  // Pressure on the lower cell of a side less that on the upper one: what pushes a solid that takes this side.
  real lift(const Grid& g, int k, const real* by) const {
    const int a = k < g.all ? 0 : k < 2 * g.all ? 1 : 2, e = k - a * g.all, o = e - g.step[a];
    return (rim_[k] != 1 && inside[o] ? by[o] : real(0)) - (rim_[k] != 2 && inside[e] ? by[e] : real(0));
  }
  static constexpr int pad = 8000;  // a layer of cells beyond the first and the last, always nought
  real side[3][Grid::most] = {}, bare[3][Grid::most] = {}, flux[3 * Grid::most], heavy[Grid::most], sum[Grid::most], wants[Grid::most], apart[Grid::most] = {}, more[Grid::most], pivot[Grid::most], rim0[pad] = {}, half[Grid::most + pad] = {}, low[3][Grid::most], has[Grid::most];
  Vec3 push[Rigid::most], twist[Rigid::most];
  Solver<Grid::most> solver;
  struct Shift : Fields {} shift;

  Gas* gas = nullptr;
  unsigned char rim_[3 * Grid::most];  // is a side on a wall: 1 the lower, 2 the upper
  int laid[3] = {0, 0, 0};
  void borders(const Grid& g, const Fields& f) {
    if (laid[0] != g.n[0] || laid[1] != g.n[1] || laid[2] != g.n[2]) { for (int a = 0; a < 3; a++) laid[a] = g.n[a], g.sides(a, [&](int e, const int* c) { rim_[a * g.all + e] = c[a] == 0 ? 1 : c[a] == g.n[a] ? 2 : 0; }); }
    gas = nullptr; for (int e = 0; e < g.all; e++) inside[e] = wet[e] = false; g.cells([&](int e, const int*) { inside[e] = wet[e] = f.level[e] >= real(0.5) && f.full[e] - f.firm[e] > real(0.001); }); own = &f; }
  const Fields* own = nullptr;
  void shutPore(const Grid& g, int e) {
    inside[e] = false;
    for (int a = 0; a < 3; a++) for (int up = 0; up < 2; up++) {
      const int f = up ? e + g.step[a] : e, o = up ? f : e - g.step[a];
      if (o >= 0 && side[a][f] != 0) sum[o] = max(sum[o] - side[a][f], 0), sum[e] -= side[a][f], side[a][f] = bare[a][f] = 0;
    }
  }
  template <class Row>
  static void rows(const Grid& g, Row&& row, bool back = false) {
    if (!back) { for (int k = 0; k < g.n[2]; k++) for (int j = 0; j < g.n[1]; j++) row(g.at(0, j, k), g.at(g.n[0], j, k)); return; }
    for (int k = g.n[2] - 1; k >= 0; k--) for (int j = g.n[1] - 1; j >= 0; j--) row(g.at(0, j, k), g.at(g.n[0], j, k));
  }
  template <class W>
  void weigh(const Grid& g, const Cover& by, W&& w, real dt) {
    for (int e = 0; e < g.all; e++) sum[e] = heavy[e] = 0;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      side[a][e] = bare[a][e] = 0;
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a];
      if (!inside[e] && !inside[o]) return;
      if (gas && dt > 0 && !wet[e] && !wet[o] && by.open(a, e) < Gas::chink) return;
      real s = w(a, e);
      if (!gas && inside[e] != inside[o]) {
        const int in = inside[e] ? e : o, out = in == e ? o : e;
        const real deep = own->level[in] - real(0.5), high = real(0.5) - own->level[out];
        s /= max(deep / max(deep + high, real(1e-3)), real(0.05));
      }
      bare[a][e] = s; s *= dt > 0 ? by.open(a, e) : max(by.open(a, e), real(0.05));
      side[a][e] = s;
      if (inside[e]) sum[e] += s;
      if (inside[o]) sum[o] += s;
    });
    if (dt > 0) by.spread([&](int q, Vec3& v, Vec3& w) { v = Vec3{1, 1, 1} * (dt / by.rigid->piece[q].mass); w = {}; }, [&](int k, real part, real v) { const int e = k % g.all, o = e - g.step[k / g.all]; heavy[e] += part * part * v * g.h; if (o >= 0) heavy[o] += part * part * v * g.h; });
    if (gas && dt > 0) for (int k = 0; k < g.n[2]; k++) for (int i = 0; i < g.n[0]; i++) { const int e = g.at(i, g.n[1] - 1, k); if (inside[e] && !wet[e]) sum[e] += lid(g, e, dt); }
    // A pore with next to no way out is a part of the solid around it: what is in it goes nowhere and presses on nothing.
    if (dt > 0) g.cells([&](int e, const int*) { if (inside[e] && own->firm[e] > 0 && sum[e] * (wet[e] || !gas ? own->heavy[e] : gas->rho[e]) * g.h * g.h < dt / 10) shutPore(g, e); });
    // An incomplete factor of the same matrix leads the search (Bridson 2008).
    g.cells([&](int e, const int*) {
      pivot[e] = 0;
      if (!inside[e]) return;
      real d = sum[e] + heavy[e], fill = 0;
      for (int a = 0; a < 3; a++) {
        const int o = e - g.step[a];
        if (o < 0 || !inside[o] || side[a][e] == 0) continue;
        const real s = side[a][e] * pivot[o];
        d -= s * s;
        for (int b = 0; b < 3; b++) if (b != a) { const int q = o + g.step[b]; if (inside[q]) fill += side[a][e] * side[b][q] * pivot[o] * pivot[o]; }
      }
      d -= real(0.97) * fill;
      if (d < real(0.25) * (sum[e] + heavy[e])) d = sum[e] + heavy[e];
      pivot[e] = d > 0 ? 1 / sqrt(d) : real(0);
    });
  }
  void run(const Grid& g, real* x, real least, const Cover* by, real dt) {
    const int Y = g.step[1], Z = g.step[2];
    for (int e = 0; e < g.all; e++) { has[e] = inside[e]; if (!inside[e]) x[e] = wants[e] = 0; }
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) low[a][e] = e >= g.step[a] ? side[a][e] * pivot[e - g.step[a]] : real(0);
    solver.solve(g.all, x, wants,
      [&](const real* v, real* y) {
        rows(g, [&](int from, int to) {
          const real *s0 = side[0], *s1 = side[1], *s2 = side[2];
          for (int e = from; e < to; e++) y[e] = has[e] * (sum[e] * v[e] - s0[e + 1] * v[e + 1] - s0[e] * v[e - 1] - s1[e + Y] * v[e + Y] - s1[e] * v[e - Y] - s2[e + Z] * v[e + Z] - s2[e] * v[e - Z]);
        });
        if (!by) return;
        by->collect([&](int k) { return lift(g, k, v) * g.h * g.h * dt; }, [&](int q, Vec3 j, Vec3 l) { const Piece& r = by->rigid->piece[q]; push[q] = j * (1 / r.mass); twist[q] = r.turned(l); });
        by->spread([&](int q, Vec3& a, Vec3& b) { a = push[q]; b = twist[q]; }, [&](int k, real part, real u) {
          if (rim_[k]) return;
          const int a = k < g.all ? 0 : k < 2 * g.all ? 1 : 2, e = k - a * g.all, o = e - g.step[a];
          if (inside[e]) y[e] -= part * u / g.h;
          if (inside[o]) y[o] += part * u / g.h;
        });
      },
      [&](const real* r, real* z) {
        rows(g, [&](int from, int to) {
          real last = 0;
          for (int e = from; e < to; e++) half[e] = last = (r[e] + low[0][e] * last + low[1][e] * half[e - Y] + low[2][e] * half[e - Z]) * pivot[e];
        });
        rows(g, [&](int from, int to) {
          real last = 0;
          for (int e = to - 1; e >= from; e--) z[e] = last = (half[e] + (side[0][e + 1] * last + side[1][e + Y] * z[e + Y] + side[2][e + Z] * z[e + Z]) * pivot[e]) * pivot[e];
        }, true);
      },
      [&](const real* r) { real m = 0; for (int e = 0; e < g.all; e++) m = max(m, abs(r[e])); return m / least; }, 400);
    rounds = solver.rounds;
  }
};

}  // namespace flow
