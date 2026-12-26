// Cells of the vessel. Speeds live on the sides of cells, all else in their middles (Harlow and Welch 1965).
#pragma once
#include "substance.hpp"

namespace flow {

struct Grid {
  static constexpr int most = 70000;
  int n[3] = {0, 0, 0}, step[3] = {1, 1, 1}, all = 0;
  real h = 0.01f;

  bool open(Vec3 size, real cell) {
    h = cell;
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / cell + real(0.5));
    step[0] = 1; step[1] = n[0] + 1; step[2] = step[1] * (n[1] + 1);
    all = step[2] * (n[2] + 1);
    return all <= most && n[0] > 0 && n[1] > 0 && n[2] > 0;
  }
  int at(int i, int j, int k) const { return i + step[1] * j + step[2] * k; }
  int cellOf(Vec3 x) const { int c[3]; for (int a = 0; a < 3; a++) c[a] = int(clamp(x[a] / h, 0, real(n[a]) - real(0.01))); return at(c[0], c[1], c[2]); }
  Vec3 size() const { return Vec3{real(n[0]), real(n[1]), real(n[2])} * h; }
  template <class F>
  void cells(F&& f) const {
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) { const int c[3] = {i, j, k}; f(at(i, j, k), c); }
  }
  // Sides across axis a, those on the walls too.
  template <class F>
  void sides(int a, F&& f) const {
    for (int k = 0; k < n[2] + (a == 2); k++) for (int j = 0; j < n[1] + (a == 1); j++) for (int i = 0; i < n[0] + (a == 0); i++) { const int c[3] = {i, j, k}; f(at(i, j, k), c); }
  }
  // Eight neighbours of a place among points shifted by `off` cells, and how near each is.
  struct Near { int first; real t[3]; };
  Near near(Vec3 x, const real* off, const int* count) const {
    Near r;
    int c[3];
    for (int a = 0; a < 3; a++) {
      const real s = clamp(x[a] / h - off[a], 0, real(count[a] - 1) - real(1e-4));
      c[a] = count[a] > 1 ? int(s) : 0; r.t[a] = count[a] > 1 ? s - c[a] : 0;
    }
    r.first = at(c[0], c[1], c[2]);
    return r;
  }
  Near side(int a, Vec3 x) const { real off[3] = {0.5f, 0.5f, 0.5f}; int count[3] = {n[0], n[1], n[2]}; off[a] = 0; count[a]++; return near(x, off, count); }
  Near middle(Vec3 x) const { const real off[3] = {0.5f, 0.5f, 0.5f}; return near(x, off, n); }
  template <class F>
  void eight(const Near& q, F&& f) const {
    for (int m = 0; m < 8; m++) {
      const int e = q.first + (m & 1) + (m >> 1 & 1) * step[1] + (m >> 2) * step[2];
      const real w = (m & 1 ? q.t[0] : 1 - q.t[0]) * (m & 2 ? q.t[1] : 1 - q.t[1]) * (m & 4 ? q.t[2] : 1 - q.t[2]);
      if (w > 0) f(e, w);
    }
  }
};

}  // namespace flow
