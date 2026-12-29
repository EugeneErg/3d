// Разбить брусок или шар на тетраэдры. Углы сдвинуты случайно, чтобы у трещины не было любимых плоскостей.
#pragma once
#include <array>
#include <random>
#include <vector>
#include "../trials/math.h"
struct Mesh { std::vector<V> corners; std::vector<std::array<int, 4>> cells; };
inline Mesh carve(V size, D h, bool ball, int seed) { // середина – в нуле; у шара размер – диаметр
  const D L[3] = {size.x, size.y, size.z}; int n[3]; for (int k = 0; k < 3; k++) n[k] = std::max(2, (int)std::lround(L[k] / h));
  std::mt19937 dice(seed); std::uniform_real_distribution<D> u(-0.18, 0.18); Mesh m; std::vector<V> all; const D R = L[0] / 2; auto id = [&](int i, int j, int k) { return (k * (n[1] + 1) + j) * (n[0] + 1) + i; };
  auto put = [&](int q, int a) { D shift = q && q < n[a] ? u(dice) : 0; return L[a] / n[a] * (q + shift) - L[a] / 2; };
  for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) { V p; p.x = put(i, 0); p.y = put(j, 1); p.z = put(k, 2); if (ball && std::fabs(len(p) - R) < 0.18 * h) p = p * (R / len(p)); all.push_back(p); }
  static const int CUT[2][5][4] = {{{0, 1, 2, 4}, {3, 2, 1, 7}, {5, 4, 7, 1}, {6, 7, 4, 2}, {1, 2, 4, 7}}, {{1, 3, 0, 5}, {2, 0, 3, 6}, {4, 5, 6, 0}, {7, 6, 5, 3}, {0, 3, 5, 6}}};
  std::vector<int> name(all.size(), -1);
  for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) for (auto& s : CUT[(i + j + k) & 1]) {
    std::array<int, 4> c; V mid; for (int q = 0; q < 4; q++) c[q] = id(i + (s[q] & 1), j + (s[q] >> 1 & 1), k + (s[q] >> 2)), mid += all[c[q]] * 0.25;
    D six = dot(all[c[1]] - all[c[0]], cross(all[c[2]] - all[c[0]], all[c[3]] - all[c[0]])); if (six < 0) std::swap(c[2], c[3]);
    if (ball && (len(mid) > R || std::fabs(six) < 0.12 * h * h * h)) continue;
    for (int& q : c) { if (name[q] < 0) name[q] = (int)m.corners.size(), m.corners.push_back(all[q]); q = name[q]; } m.cells.push_back(c);
  }
  return m;
}
