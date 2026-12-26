// Neighbouring layers drag each other: stress = viscosity x (grad u + its transpose). Solved for the speeds at the end of the step, all three
// components at once, so any thickness is stable (Batty and Bridson 2008). Liquid holds on to walls. No braking of motion as such.
#pragma once
#include "parcels.hpp"
#include "solver.hpp"

namespace flow {

class Viscosity {
 public:
  int rounds = 0;

  void drag(const Grid& g, Fields& f, real dt) {
    const int N = Grid::most;
    // Between layers of different stuff stress is the same and the thinner one gives way: 1 / viscosity is what is averaged. Air carries
    // next to nothing: only the share that matter takes counts.
    auto thick = [&](real fluid, real full) { return fluid > 0 ? full * min(full, 1) / fluid : real(0); };
    real most = 0;
    for (int e = 0; e < g.all; e++) along[e] = 0;
    // Where there is no matter there is no speed to be dragged by.
    auto is = [&](int a, int e, int c) { return c >= 0 && f.mass[a][e] > 0; };
    g.cells([&](int e, const int* c) { bool both = true; for (int a = 0; a < 3; a++) both = both && (c[a] == 0 || f.mass[a][e] > 0) && (c[a] + 1 == g.n[a] || f.mass[a][e + g.step[a]] > 0); if (both) along[e] = 2 * dt * g.h * thick(f.fluid[e], f.full[e]); most = max(most, along[e]); });
    for (int a = 0; a < 3; a++) {
      const int b = (a + 1) % 3, c = (a + 2) % 3;  // edges along c, between sides a and b
      for (int e = 0; e < g.all; e++) edge[c][e] = 0;
      int q[3];
      for (q[c] = 0; q[c] < g.n[c]; q[c]++) for (q[b] = 0; q[b] <= g.n[b]; q[b]++) for (q[a] = 0; q[a] <= g.n[a]; q[a]++) {
        const int e = g.at(q[0], q[1], q[2]);
        real fluid = 0, full = 0;
        int cells = 0;
        for (int m = 0; m < 4; m++) {
          const int i = q[a] - (m & 1), j = q[b] - (m >> 1);
          if (i < 0 || j < 0 || i >= g.n[a] || j >= g.n[b]) continue;
          const int o = e - (m & 1) * g.step[a] - (m >> 1) * g.step[b];
          fluid += f.fluid[o]; full += f.full[o]; cells++;
        }
        const bool wall = q[a] == 0 || q[a] == g.n[a] || q[b] == 0 || q[b] == g.n[b];
        const bool all = (q[b] == g.n[b] || q[a] == 0 || q[a] == g.n[a] || is(a, e, 0)) && (q[b] == 0 || q[a] == 0 || q[a] == g.n[a] || is(a, e - g.step[b], 0)) && (q[a] == g.n[a] || q[b] == 0 || q[b] == g.n[b] || is(b, e, 0)) && (q[a] == 0 || q[b] == 0 || q[b] == g.n[b] || is(b, e - g.step[a], 0));
        edge[c][e] = cells && all ? dt * g.h * thick(fluid / cells, full / cells) * (wall ? 2 : 1) : real(0);  // a wall is half a cell away
      }
    }
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) { x[a * N + e] = f.speed[a][e]; b_[a * N + e] = 0; ease[a * N + e] = 0; mass[a * N + e] = 0; }
    real light = 1e30f;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* q) {
      if (q[a] == 0 || q[a] == g.n[a] || f.mass[a][e] <= 0) { x[a * N + e] = 0; return; }
      const int b = (a + 1) % 3, c = (a + 2) % 3;
      mass[a * N + e] = f.mass[a][e];
      light = min(light, f.mass[a][e]);
      b_[a * N + e] = f.mass[a][e] * f.speed[a][e];
      ease[a * N + e] = 1 / (f.mass[a][e] + along[e] + along[e - g.step[a]] + edge[c][e] + edge[c][e + g.step[b]] + edge[b][e] + edge[b][e + g.step[c]]);
    });
    solver.solve(3 * N, x, b_, [&](const real* v, real* y) { apply(g, v, y); }, [&](const real* r, real* z) { for (int e = 0; e < 3 * N; e++) z[e] = r[e] * ease[e]; },
      [&](const real* r) { real m = 0; for (int e = 0; e < 3 * N; e++) m = max(m, abs(r[e]) * ease[e]); return m / real(1e-5); }, 400);
    rounds = solver.rounds;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* q) { if (q[a] && q[a] < g.n[a] && f.mass[a][e] > 0) f.speed[a][e] = x[a * N + e]; });
  }

 private:
  real along[Grid::most], edge[3][Grid::most], x[3 * Grid::most], b_[3 * Grid::most], ease[3 * Grid::most], mass[3 * Grid::most];
  Solver<3 * Grid::most> solver;

  void apply(const Grid& g, const real* v, real* y) const {
    const int N = Grid::most;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) y[a * N + e] = mass[a * N + e] * v[a * N + e];
    g.cells([&](int e, const int*) {
      for (int a = 0; a < 3; a++) {
        const real *u = v + a * N, t = along[e] * (u[e + g.step[a]] - u[e]);
        y[a * N + e + g.step[a]] += t; y[a * N + e] -= t;
      }
    });
    for (int a = 0; a < 3; a++) {
      const int b = (a + 1) % 3, c = (a + 2) % 3, A = g.step[a], B = g.step[b];
      const real *u = v + a * N, *w = v + b * N;
      real *yu = y + a * N, *yw = y + b * N;
      int q[3];
      for (q[c] = 0; q[c] < g.n[c]; q[c]++) for (q[b] = 0; q[b] <= g.n[b]; q[b]++) for (q[a] = 0; q[a] <= g.n[a]; q[a]++) {
        const int e = g.at(q[0], q[1], q[2]);
        const bool u0 = q[b] > 0, u1 = q[b] < g.n[b], w0 = q[a] > 0, w1 = q[a] < g.n[a];  // beyond a wall there is no speed
        const real t = edge[c][e] * ((u1 ? u[e] : 0) - (u0 ? u[e - B] : 0) + (w1 ? w[e] : 0) - (w0 ? w[e - A] : 0));
        if (u1) yu[e] += t;
        if (u0) yu[e - B] -= t;
        if (w1) yw[e] += t;
        if (w0) yw[e - A] -= t;
      }
    }
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) if (mass[a * N + e] <= 0) y[a * N + e] = 0;
  }
};

}  // namespace flow
