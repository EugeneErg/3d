// Matter does not shrink: pressure is what it takes to keep it so. div(dt / rho grad p) = div u, p = 0 where there is no matter; the
// surface lies where a cell is half full, between the middles of cells (ghost fluid, Gibou et al. 2002).
#pragma once
#include "parcels.hpp"
#include "solver.hpp"

namespace flow {

class Pressure {
 public:
  real p[Grid::most] = {};  // Pa
  int rounds = 0;
  bool inside[Grid::most];  // cells that bear pressure

  void close() { for (real& q : p) q = 0; for (real& q : apart) q = 0; }

  // Pressure stands on what it was a step ago; layers then drag each other under it, and what is left to correct is only its change
  // (Van Kan 1986). In steady flow nothing is, however thick the liquid. `skin`: what the surface itself lends, on the sides it crosses.
  void lean(const Grid& g, Fields& f, real dt, const real (*skin)[Grid::most]) {
    borders(g, f);
    weigh(g, [&](int a, int e) { const real r = f.density(a, e); return r > 0 ? dt / (r * g.h * g.h) : real(0); });
    for (int e = 0; e < g.all; e++) if (!inside[e]) p[e] = 0;
    press(g, f, p, skin);
  }
  // Takes from the flow what would squeeze or stretch matter.
  void project(const Grid& g, Fields& f, real dt) {
    g.cells([&](int e, const int*) {
      real out = 0;
      if (inside[e]) for (int a = 0; a < 3; a++) out += f.speed[a][e + g.step[a]] - f.speed[a][e];
      wants[e] = -out / g.h;
    });
    for (int e = 0; e < g.all; e++) more[e] = 0;
    run(g, more, real(0.0002) / dt);  // a part in five thousand of a cell's volume in a step
    press(g, f, more, nullptr);
    for (int e = 0; e < g.all; e++) p[e] += more[e];
  }
  // Parcels stand a little closer here and further there than the volume of matter allows, since they are carried with errors. The same
  // law for places instead of speeds: moves them so that each cell holds what it can (Kugelstadt et al. 2019). A free surface keeps
  // what it has.
  void space(const Grid& g, Fields& f, Matter& m) {
    borders(g, f);
    weigh(g, [&](int, int) { return 1 / (g.h * g.h); });
    g.cells([&](int e, const int* c) {
      real more = f.full[e] - 1;
      if (inside[e] && more < 0) for (int a = 0; a < 3; a++) if ((c[a] && !inside[e - g.step[a]]) || (c[a] + 1 < g.n[a] && !inside[e + g.step[a]])) more = 0;
      wants[e] = inside[e] ? more : real(0);
    });
    run(g, apart, real(0.01));
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { shift.speed[a][e] = c[a] == 0 || c[a] == g.n[a] ? real(0) : -side[a][e] * (apart[e] - apart[e - g.step[a]]) * g.h; });
    for (int i = 0; i < m.count; i++) m.parcel[i].x += shift.flow(g, m.parcel[i].x);
  }

 private:
  void press(const Grid& g, Fields& f, const real* by, const real (*skin)[Grid::most]) const {
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a];
      const real out = skin && inside[e] != inside[o] ? skin[a][e] : real(0);
      f.speed[a][e] -= side[a][e] * ((inside[e] ? by[e] : out) - (inside[o] ? by[o] : out)) * g.h;
    });
  }

  real side[3][Grid::most], sum[Grid::most], wants[Grid::most], apart[Grid::most] = {}, more[Grid::most], pivot[Grid::most], half[Grid::most];
  Solver<Grid::most> solver;
  struct Shift : Fields {} shift;

  void borders(const Grid& g, const Fields& f) { for (int e = 0; e < g.all; e++) inside[e] = false; g.cells([&](int e, const int*) { inside[e] = f.full[e] >= real(0.5); }); own = &f; }
  const Fields* own = nullptr;
  template <class W>
  void weigh(const Grid& g, W&& w) {
    for (int e = 0; e < g.all; e++) sum[e] = 0;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      side[a][e] = 0;
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a];
      if (!inside[e] && !inside[o]) return;
      real s = w(a, e);
      if (inside[e] != inside[o]) {
        const int in = inside[e] ? e : o, out = in == e ? o : e;
        const real deep = own->full[in] - real(0.5), high = real(0.5) - own->full[out];
        s /= max(deep / max(deep + high, real(1e-3)), real(0.05));
      }
      side[a][e] = s;
      if (inside[e]) sum[e] += s;
      if (inside[o]) sum[o] += s;
    });
    // An incomplete factor of the same matrix leads the search (Bridson 2008).
    g.cells([&](int e, const int*) {
      pivot[e] = 0;
      if (!inside[e]) return;
      real d = sum[e], fill = 0;
      for (int a = 0; a < 3; a++) {
        const int o = e - g.step[a];
        if (o < 0 || !inside[o] || side[a][e] == 0) continue;
        const real s = side[a][e] * pivot[o];
        d -= s * s;
        for (int b = 0; b < 3; b++) if (b != a) { const int q = o + g.step[b]; if (inside[q]) fill += side[a][e] * side[b][q] * pivot[o] * pivot[o]; }
      }
      d -= real(0.97) * fill;
      if (d < real(0.25) * sum[e]) d = sum[e];
      pivot[e] = d > 0 ? 1 / sqrt(d) : real(0);
    });
  }
  void run(const Grid& g, real* x, real least) {
    for (int e = 0; e < g.all; e++) if (!inside[e]) x[e] = wants[e] = 0;
    solver.solve(g.all, x, wants,
      [&](const real* v, real* y) {
        for (int e = 0; e < g.all; e++) y[e] = 0;
        g.cells([&](int e, const int*) {
          if (!inside[e]) return;
          real s = sum[e] * v[e];
          for (int a = 0; a < 3; a++) { s -= side[a][e + g.step[a]] * v[e + g.step[a]]; if (e >= g.step[a]) s -= side[a][e] * v[e - g.step[a]]; }
          y[e] = s;
        });
      },
      [&](const real* r, real* z) {
        for (int e = 0; e < g.all; e++) half[e] = z[e] = 0;
        g.cells([&](int e, const int*) {
          if (!inside[e]) return;
          real t = r[e];
          for (int a = 0; a < 3; a++) { const int o = e - g.step[a]; if (o >= 0) t += side[a][e] * pivot[o] * half[o]; }
          half[e] = t * pivot[e];
        });
        for (int k = g.n[2] - 1; k >= 0; k--) for (int j = g.n[1] - 1; j >= 0; j--) for (int i = g.n[0] - 1; i >= 0; i--) {
          const int e = g.at(i, j, k);
          if (!inside[e]) continue;
          real t = half[e];
          for (int a = 0; a < 3; a++) t += side[a][e + g.step[a]] * pivot[e] * z[e + g.step[a]];
          z[e] = t * pivot[e];
        }
      },
      [&](const real* r) { real m = 0; for (int e = 0; e < g.all; e++) m = max(m, abs(r[e])); return m / least; }, 400);
    rounds = solver.rounds;
  }
};

}  // namespace flow
