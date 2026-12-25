// Background grid: the place where pieces of matter exchange momentum. Rebuilt every substep.
#pragma once
#include "math.hpp"

namespace matter {

typedef float Float4 __attribute__((vector_size(16)));

// Quadratic B-spline weights of the 3x3x3 nodes around a point.
struct Stencil {
  int base[3];
  Vec3 offset;        // from the base node to the point, in cells
  real weight[3][3];  // [axis][node]

  Stencil(Vec3 x, real inverseSpacing) {
    for (int a = 0; a < 3; a++) {
      real q = x[a] * inverseSpacing;
      base[a] = static_cast<int>(q - real(0.5));
      real f = q - static_cast<real>(base[a]);
      offset[a] = f;
      weight[a][0] = real(0.5) * (real(1.5) - f) * (real(1.5) - f);
      weight[a][1] = real(0.75) - (f - 1) * (f - 1);
      weight[a][2] = real(0.5) * (f - real(0.5)) * (f - real(0.5));
    }
  }
};

template <int MaxNodes>
struct Grid {
  int size[3] = {0, 0, 0};
  real spacing = 1;
  Float4 node[MaxNodes];  // momentum (then velocity) xyz, mass w
  real grip[MaxNodes];    // mass * dry friction of whatever touches the wall here

  // Most of the vessel is empty, so only the lines of nodes (along z) reached by matter are visited.
  static constexpr int maxLines = 16384;
  int line[maxLines], lineCount = 0;
  bool active[maxLines] = {};

  bool resize(int nx, int ny, int nz, real dx) {
    if (nx * ny * nz > MaxNodes || nx * ny > maxLines) return false;
    for (int i = 0; i < maxLines; i++) active[i] = false;
    lineCount = 0;
    size[0] = nx; size[1] = ny; size[2] = nz;
    spacing = dx;
    return true;
  }
  int index(int i, int j, int k) const { return k + size[2] * (j + size[1] * i); }
  void clear() {
    for (int l = 0; l < lineCount; l++) active[line[l]] = false;
    lineCount = 0;
  }
  // First node of a line; a line met for the first time since clear() is wiped.
  Float4* reach(int i, int j) {
    int l = j + size[1] * i, first = l * size[2];
    if (!active[l]) {
      active[l] = true;
      line[lineCount++] = l;
      for (int k = first; k < first + size[2]; k++) node[k] = Float4{}, grip[k] = 0;
    }
    return node + first;
  }
};

}  // namespace matter
