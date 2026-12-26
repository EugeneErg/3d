// Borders pull themselves together. Each substance, and air, brings its part g to the tension of its border, so that between a and b it is
// g_a + g_b (Smith, Solis and Chopp 2002); the force on a cubic metre is g k grad c, c the share of that substance and k its curvature
// (Brackbill, Kothe and Zemach 1992). The gradient is taken over the same sides as that of pressure, so in a drop at rest both cancel.
// What a wall is wetted by lies behind it.
#pragma once
#include "parcels.hpp"

namespace flow {

class Tension {
 public:
  real air = 0.0285f;  // the part of air: 0.072 N/m with water, 0.030 with wax
  int wets = 0;        // glass is wetted by this substance

  void pull(const Grid& g, Fields& f, const Matter& m, real dt) {
    for (int k = 0; k <= m.substances; k++) {
      const real part = k < m.substances ? m.substance[k].tension : air;
      if (part == 0) continue;
      const real behind = k == wets ? 1 : 0;
      if (k < m.substances) for (int e = 0; e < g.all; e++) color[e] = min(f.share[k][e], 1); else for (int e = 0; e < g.all; e++) color[e] = max(1 - f.full[e], 0);
      even(g, color, behind);
      for (int e = 0; e < g.all; e++) far[e] = color[e];
      even(g, far, behind);
      bend(g, behind);
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        if (c[a] == 0 || c[a] == g.n[a]) return;
        const int o = e - g.step[a];
        const real rho = f.density(a, e), d = color[e] - color[o];
        if (rho <= 0 || abs(d) < real(1e-4)) return;
        // curvature belongs to the border: each side is trusted as far as the border passes through it
        const real u = weight[e], w = weight[o], k_ = u + w > 0 ? (curve[e] * u + curve[o] * w) / (u + w) : real(0);
        f.speed[a][e] += dt * part * k_ * d / (g.h * rho);
      });
    }
  }

 private:
  real color[Grid::most], far[Grid::most], spare[Grid::most], curve[Grid::most], weight[Grid::most];
  // One round of 1 2 1 along each axis.
  void even(const Grid& g, real* c, real behind) {
    for (int a = 0; a < 3; a++) {
      g.cells([&](int e, const int* q) { spare[e] = c[e] / 2 + ((q[a] ? c[e - g.step[a]] : behind) + (q[a] + 1 < g.n[a] ? c[e + g.step[a]] : behind)) / 4; });
      g.cells([&](int e, const int*) { c[e] = spare[e]; });
    }
  }
  void bend(const Grid& g, real behind) {
    auto at = [&](int i, int j, int k) { return i < 0 || j < 0 || k < 0 || i >= g.n[0] || j >= g.n[1] || k >= g.n[2] ? behind : far[g.at(i, j, k)]; };
    // curvature = - div (grad c / |grad c|), from second differences of the smoothed share
    g.cells([&](int e, const int* q) {
      const int i = q[0], j = q[1], k = q[2];
      const real c = far[e], px = at(i + 1, j, k), mx = at(i - 1, j, k), py = at(i, j + 1, k), my = at(i, j - 1, k), pz = at(i, j, k + 1), mz = at(i, j, k - 1);
      const real x = (px - mx) / 2, y = (py - my) / 2, z = (pz - mz) / 2, l2 = x * x + y * y + z * z, l = sqrt(l2);
      curve[e] = 0; weight[e] = 0;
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
