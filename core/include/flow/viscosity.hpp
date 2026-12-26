// Neighbouring layers drag each other: stress = viscosity x (grad u + its transpose). Solved for the speeds at the end of the step, all three
// components at once, so any thickness is stable (Batty and Bridson 2008). Liquid holds on to walls and to pieces of solid, which are solved
// for along with it: on a side that a piece takes the speed is that of the piece. No braking of motion as such.
#pragma once
#include "cover.hpp"
#include "solver.hpp"

namespace flow {

class Viscosity {
 public:
  int rounds = 0;

  void drag(const Grid& g, Fields& f, const Cover& s, real dt) {
    const int N = g.all;
    // Between layers of different stuff stress is the same and the thinner one gives way: 1 / viscosity is what is averaged. Air carries
    // next to nothing: only the share that matter takes counts.
    const real thinnest = real(0.05);  // a film between solids is not resolved below a twentieth of a cell
    auto thick = [&](real fluid, real full, real firm) { return fluid > 0 ? full * min(full, 1) / (fluid * max(thinnest / max(full - firm, real(1e-9)), 1)) : real(0); };
    // sides where a piece says how fast matter goes, there being no liquid
    by = &s;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) { const int k = a * N + e; led[k] = f.mass[a][e] <= 0 && s.share[k] > real(0.5); has[k] = f.mass[a][e] > 0 || led[k]; }
    for (int e = 0; e < g.all; e++) along[e] = 0;
    // Where there is no matter there is no speed to be dragged by.
    auto is = [&](int a, int e, int) { return has[a * N + e]; };
    g.cells([&](int e, const int* c) { bool both = true; for (int a = 0; a < 3; a++) both = both && (c[a] == 0 || is(a, e, 0)) && (c[a] + 1 == g.n[a] || is(a, e + g.step[a], 0)); if (both) along[e] = 2 * dt * g.h * thick(f.fluid[e], f.full[e], f.firm[e]); });
    for (int a = 0; a < 3; a++) {
      const int b = (a + 1) % 3, c = (a + 2) % 3;  // edges along c, between sides a and b
      for (int e = 0; e < g.all; e++) edge[c][e] = 0;
      int q[3];
      for (q[c] = 0; q[c] < g.n[c]; q[c]++) for (q[b] = 0; q[b] <= g.n[b]; q[b]++) for (q[a] = 0; q[a] <= g.n[a]; q[a]++) {
        const int e = g.at(q[0], q[1], q[2]);
        real fluid = 0, full = 0, firm = 0;
        int cells = 0;
        for (int m = 0; m < 4; m++) {
          const int i = q[a] - (m & 1), j = q[b] - (m >> 1);
          if (i < 0 || j < 0 || i >= g.n[a] || j >= g.n[b]) continue;
          const int o = e - (m & 1) * g.step[a] - (m >> 1) * g.step[b];
          fluid += f.fluid[o]; full += f.full[o]; firm += f.firm[o]; cells++;
        }
        const bool wall = q[a] == 0 || q[a] == g.n[a] || q[b] == 0 || q[b] == g.n[b];
        const bool all = (q[b] == g.n[b] || q[a] == 0 || q[a] == g.n[a] || is(a, e, 0)) && (q[b] == 0 || q[a] == 0 || q[a] == g.n[a] || is(a, e - g.step[b], 0)) && (q[a] == g.n[a] || q[b] == 0 || q[b] == g.n[b] || is(b, e, 0)) && (q[a] == 0 || q[b] == 0 || q[b] == g.n[b] || is(b, e - g.step[a], 0));
        edge[c][e] = cells && all ? dt * g.h * thick(fluid / cells, full / cells, firm / cells) * (wall ? 2 : 1) : real(0);  // a wall is half a cell away
      }
    }
    list(g);
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) { x[a * N + e] = f.speed[a][e]; b_[a * N + e] = 0; ease[a * N + e] = 0; mass[a * N + e] = hold[a * N + e] = 0; }
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* q) {
      if (q[a] == 0 || q[a] == g.n[a] || f.mass[a][e] <= 0) { x[a * N + e] = 0; return; }
      const int b = (a + 1) % 3, c = (a + 2) % 3;
      mass[a * N + e] = f.mass[a][e];
      if (s.share[a * N + e] > 0) { const int o = e - g.step[a]; hold[a * N + e] = 8 * dt * g.h * min(s.share[a * N + e], 1) * thick((f.fluid[e] + f.fluid[o]) / 2, (f.full[e] + f.full[o]) / 2, (f.firm[e] + f.firm[o]) / 2); }  // half of what is left of a side from it to the middle of the liquid
      b_[a * N + e] = f.mass[a][e] * f.speed[a][e];
      ease[a * N + e] = 1 / (f.mass[a][e] + hold[a * N + e] + along[e] + along[e - g.step[a]] + edge[c][e] + edge[c][e + g.step[b]] + edge[b][e] + edge[b][e + g.step[c]]);
    });
    const int bodies = s.rigid->pieces, all = 3 * N + 6 * bodies;
    for (int q = 0; q < bodies; q++) {
      const Piece& r = s.rigid->piece[q];
      const bool free = r.used && !r.fixed;
      const Vec3 v = free ? r.v : Vec3{}, w = free ? r.w : Vec3{}, l = free ? r.inertia.full() * r.w : Vec3{};
      for (int c = 0; c < 3; c++) x[3 * N + 6 * q + c] = v[c], x[3 * N + 6 * q + 3 + c] = w[c], b_[3 * N + 6 * q + c] = v[c] * r.mass, b_[3 * N + 6 * q + 3 + c] = l[c];
    }
    // a residue against what each thing weighs is a speed
    auto light = [&](const real* r, real* z) {
      for (int e = 0; e < 3 * N; e++) z[e] = r[e] * ease[e];
      for (int q = 0; q < bodies; q++) {
        const Piece& k = s.rigid->piece[q];
        const bool free = k.used && !k.fixed;
        const real *a = r + 3 * N + 6 * q;
        const Vec3 w = free ? k.turned({a[3], a[4], a[5]}) : Vec3{};
        for (int c = 0; c < 3; c++) z[3 * N + 6 * q + c] = free ? a[c] / k.mass : real(0), z[3 * N + 6 * q + 3 + c] = w[c];
      }
    };
    solver.solve(all, x, b_, [&](const real* v, real* y) { apply(g, v, y); }, light,
      [&](const real* r) { light(r, spare); real m = 0; for (int e = 0; e < 3 * N; e++) m = max(m, abs(spare[e])); for (int e = 3 * N; e < all; e++) m = max(m, abs(spare[e]) * ((e - 3 * N) % 6 < 3 ? 1 : g.h)); return m / real(1e-5); }, 400);
    for (int q = 0; q < bodies; q++) { Piece& r = s.rigid->piece[q]; if (r.used && !r.fixed) for (int c = 0; c < 3; c++) r.v[c] = x[3 * N + 6 * q + c], r.w[c] = x[3 * N + 6 * q + 3 + c]; }
    rounds = solver.rounds;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* q) { if (q[a] && q[a] < g.n[a] && f.mass[a][e] > 0) f.speed[a][e] = x[a * N + e]; });
  }

 private:
  static constexpr int Size = 3 * Grid::most + 6 * Rigid::most;
  real along[Grid::most], edge[3][Grid::most], x[Size], b_[Size], ease[3 * Grid::most], mass[3 * Grid::most], hold[3 * Grid::most], spare[Size];
  mutable real field[3 * Grid::most], drags[3 * Grid::most], drags2[3 * Grid::most];
  bool led[3 * Grid::most], has[3 * Grid::most];
  const Cover* by = nullptr;
  Solver<Size> solver;

  // Most of the vessel holds no liquid: only cells and rims of cells that drag are gone through.
  struct Rim { int at; unsigned char axis, has; real weight; } rim[3 * Grid::most];
  int middle[Grid::most], middles = 0, rims = 0;
  void list(const Grid& g) {
    middles = rims = 0;
    g.cells([&](int e, const int*) { if (along[e] > 0) middle[middles++] = e; });
    for (int a = 0; a < 3; a++) {
      const int b = (a + 1) % 3, c = (a + 2) % 3;
      int q[3];
      for (q[2] = 0; q[2] < g.n[2] + (c != 2); q[2]++) for (q[1] = 0; q[1] < g.n[1] + (c != 1); q[1]++) for (q[0] = 0; q[0] < g.n[0] + (c != 0); q[0]++) {
        const int e = g.at(q[0], q[1], q[2]);
        if (edge[c][e] > 0) rim[rims++] = {e, (unsigned char)a, (unsigned char)((q[b] > 0) | (q[b] < g.n[b]) << 1 | (q[a] > 0) << 2 | (q[a] < g.n[a]) << 3), edge[c][e]};
      }
    }
  }
  void apply(const Grid& g, const real* given, real* out) const {
    const int N = g.all, bodies = by->rigid->pieces;
    // the speed on every side: of the liquid, or of what has taken its place
    for (int e = 0; e < 3 * N; e++) field[e] = drags[e] = 0;
    by->spread([&](int q, Vec3& a, Vec3& b) { const real* u = given + 3 * N + 6 * q; a = {u[0], u[1], u[2]}; b = {u[3], u[4], u[5]}; }, [&](int k, real part, real u) { field[k] += part * u / by->share[k]; });
    for (int e = 0; e < 3 * N; e++) {
      const real d = hold[e] * (given[e] - field[e]);
      out[e] = mass[e] * given[e] + d;
      drags[e] = -d;
      if (!led[e]) field[e] = given[e];
    }
    const real* v = field;
    real* y = drags2;
    for (int e = 0; e < 3 * N; e++) y[e] = 0;
    for (int q = 0; q < middles; q++) {
      const int e = middle[q];
      for (int a = 0; a < 3; a++) {
        const real *u = v + a * N, t = along[e] * (u[e + g.step[a]] - u[e]);
        y[a * N + e + g.step[a]] += t; y[a * N + e] -= t;
      }
    }
    for (int q = 0; q < rims; q++) {
      const Rim& r = rim[q];
      const int a = r.axis, b = (a + 1) % 3, e = r.at, A = g.step[a], B = g.step[b];
      const real *u = v + a * N, *w = v + b * N;
      real *yu = y + a * N, *yw = y + b * N;
      const bool u0 = r.has & 1, u1 = r.has & 2, w0 = r.has & 4, w1 = r.has & 8;  // beyond a wall there is no speed
      const real t = r.weight * ((u1 ? u[e] : 0) - (u0 ? u[e - B] : 0) + (w1 ? w[e] : 0) - (w0 ? w[e - A] : 0));
      if (u1) yu[e] += t;
      if (u0) yu[e - B] -= t;
      if (w1) yw[e] += t;
      if (w0) yw[e - A] -= t;
    }
    for (int e = 0; e < 3 * N; e++) { if (led[e]) drags[e] += y[e], out[e] = 0; else out[e] = mass[e] > 0 ? out[e] + y[e] : real(0); if (by->share[e] > 0) drags[e] /= by->share[e]; }
    for (int q = 0; q < 6 * bodies; q++) out[3 * N + q] = 0;
    by->collect([&](int k) { return drags[k]; }, [&](int q, Vec3 j, Vec3 l) {
      const Piece& r = by->rigid->piece[q];
      const real* u = given + 3 * N + 6 * q;
      const Vec3 w = r.inertia.full() * Vec3{u[3], u[4], u[5]};
      for (int c = 0; c < 3; c++) out[3 * N + 6 * q + c] = r.mass * u[c] + j[c], out[3 * N + 6 * q + 3 + c] = w[c] + l[c];
    });
  }
};

}  // namespace flow
