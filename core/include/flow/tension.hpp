// Borders pull themselves together. Each substance, and air, brings its part g to the tension of its border, so that between a and b it is
// g_a + g_b (Smith, Solis and Chopp 2002). Between two liquids the force on a cubic metre is g k grad c, c the share of that substance and k
// the curvature (Brackbill, Kothe and Zemach 1992); the gradient is taken over the same sides as that of pressure, so in a drop at rest both
// cancel. On the surface with air there is nothing beyond to push at: there the tension is the pressure (g_a + g_b) k that the surface
// lends to the liquid under it (Laplace). What a wall is wetted by lies behind it.
#pragma once
#include "parcels.hpp"

namespace flow {

class Tension {
 public:
  real air = 0.0285f;  // the part of air: 0.072 N/m with water, 0.030 with wax
  int wets = 0;        // glass is wetted by this substance
  real skin[3][Grid::most] = {};  // pressure under the surface where it crosses a line between two cells, Pa

  void pull(const Grid& g, Fields& f, const Matter& m, real dt) {
    const real wall = wets >= 0 ? 1 : 0;  // is anything but air behind the glass
    for (int e = 0; e < g.all; e++) whole[e] = min(f.full[e], 1);
    even(g, whole, wall);
    for (int e = 0; e < g.all; e++) wide[e] = whole[e];
    even(g, wide, wall);
    for (int e = 0; e < g.all; e++) far[e] = wide[e];
    bend(g, wall);
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      skin[a][e] = 0;
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a], in = f.level[e] >= real(0.5) ? e : o;
      if ((f.level[e] >= real(0.5)) == (f.level[o] >= real(0.5))) return;
      real part = air;
      for (int k = 0; k < m.substances; k++) part += m.substance[k].tension * f.share[k][in] / f.full[in];
      skin[a][e] = part * between(e, o);
    });
    if (m.substances < 2) return;
    for (int k = 0; k < m.substances; k++) {
      const real part = m.substance[k].tension, behind = k == wets ? 1 : 0;
      if (part == 0) continue;
      // The share of a substance in what matter there is, so that the surface with air is no border here.
      // Solids are as the glass: wetted by one liquid. What has set of a substance is wetted by its own melt.
      for (int e = 0; e < g.all; e++) color[e] = f.share[k][e] / max(f.full[e], 1);
      if (behind > 0) for (int j = 0; j < m.substances; j++) if (m.substance[j].tension == 0) for (int e = 0; e < g.all; e++) color[e] += f.share[j][e] / max(f.full[e], 1);
      even(g, color, behind);
      for (int e = 0; e < g.all; e++) far[e] = color[e];
      even(g, far, behind);
      for (int e = 0; e < g.all; e++) color[e] = whole[e] > real(0.01) ? color[e] / whole[e] : real(0), far[e] = wide[e] > real(0.01) ? far[e] / wide[e] : real(-1);
      bend(g, wall > 0 ? behind : real(-1));
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        if (c[a] == 0 || c[a] == g.n[a]) return;
        const int o = e - g.step[a];
        const real rho = f.density(a, e), d = color[e] - color[o];
        if (rho <= 0 || whole[e] <= real(0.01) || whole[o] <= real(0.01)) return;
        f.speed[a][e] += dt * part * between(e, o) * d / (g.h * rho);
      });
    }
  }

 private:
  real whole[Grid::most], wide[Grid::most], color[Grid::most], far[Grid::most], spare[Grid::most], curve[Grid::most], weight[Grid::most];
  // Curvature belongs to the border: each side is trusted as far as the border passes through it.
  real between(int e, int o) const { const real u = weight[e], w = weight[o]; return u + w > 0 ? (curve[e] * u + curve[o] * w) / (u + w) : real(0); }
  // One round of 1 2 1 along each axis.
  void even(const Grid& g, real* c, real behind) {
    for (int a = 0; a < 3; a++) {
      g.cells([&](int e, const int* q) { spare[e] = c[e] / 2 + ((q[a] ? c[e - g.step[a]] : behind) + (q[a] + 1 < g.n[a] ? c[e + g.step[a]] : behind)) / 4; });
      g.cells([&](int e, const int*) { c[e] = spare[e]; });
    }
  }
  void bend(const Grid& g, real behind) {
    // curvature = - div (grad c / |grad c|), from second differences of the smoothed share
    g.cells([&](int e, const int* q) {
      const int i = q[0], j = q[1], k = q[2];
      const real c = far[e];
      curve[e] = weight[e] = 0;
      if (c < 0) return;
      // below zero: nothing is known there, and the border is taken to go on as it does here
      auto at = [&](int x, int y, int z) { const real v = x < 0 || y < 0 || z < 0 || x >= g.n[0] || y >= g.n[1] || z >= g.n[2] ? behind : far[g.at(x, y, z)]; return v < 0 ? c : v; };
      const real px = at(i + 1, j, k), mx = at(i - 1, j, k), py = at(i, j + 1, k), my = at(i, j - 1, k), pz = at(i, j, k + 1), mz = at(i, j, k - 1);
      const real x = (px - mx) / 2, y = (py - my) / 2, z = (pz - mz) / 2, l2 = x * x + y * y + z * z, l = sqrt(l2);
      if (l < real(0.01)) return;
      const real xx = px + mx - 2 * c, yy = py + my - 2 * c, zz = pz + mz - 2 * c;
      const real xy = (at(i + 1, j + 1, k) + at(i - 1, j - 1, k) - at(i + 1, j - 1, k) - at(i - 1, j + 1, k)) / 4;
      const real xz = (at(i + 1, j, k + 1) + at(i - 1, j, k - 1) - at(i + 1, j, k - 1) - at(i - 1, j, k + 1)) / 4;
      const real yz = (at(i, j + 1, k + 1) + at(i, j - 1, k - 1) - at(i, j + 1, k - 1) - at(i, j - 1, k + 1)) / 4;
      curve[e] = -(xx * (y * y + z * z) + yy * (x * x + z * z) + zz * (x * x + y * y) - 2 * (x * y * xy + x * z * xz + y * z * yz)) / (l2 * l * g.h);
      weight[e] = l2;
    });
  }
};

}  // namespace flow
