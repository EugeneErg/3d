// Разбить брусок или шар на тетраэдры. Углы сдвинуты случайно, чтобы у трещины не было любимых плоскостей.
#pragma once
#include <array>
#include <random>
#include <vector>
#include "math.h"
struct Mesh { std::vector<V> corners; std::vector<std::array<int, 4>> cells; };
inline Mesh carve(V size, D h, bool ball, int seed) { // середина – в нуле; у шара размер – диаметр
  const D L[3] = {size.x, size.y, size.z}; int n[3]; for (int k = 0; k < 3; k++) n[k] = std::max(2, (int)std::lround(L[k] / h));
  std::mt19937 dice(seed); std::uniform_real_distribution<D> u(-0.18, 0.18); Mesh m; std::vector<V> all; auto id = [&](int i, int j, int k) { return (k * (n[1] + 1) + j) * (n[0] + 1) + i; };
  auto put = [&](int q, int a) { D shift = q && q < n[a] ? u(dice) : 0; return 2 * (q + shift) / n[a] - 1; };
  for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) {
    V p; p.x = put(i, 0); p.y = put(j, 1); p.z = put(k, 2); V q{p.x * p.x, p.y * p.y, p.z * p.z};
    if (ball) p = {p.x * std::sqrt(1 - q.y / 2 - q.z / 2 + q.y * q.z / 3), p.y * std::sqrt(1 - q.z / 2 - q.x / 2 + q.z * q.x / 3), p.z * std::sqrt(1 - q.x / 2 - q.y / 2 + q.x * q.y / 3)}; // куб, надутый до шара: снаружи гладко, ступенек нет
    all.push_back({p.x * L[0] / 2, p.y * L[1] / 2, p.z * L[2] / 2});
  }
  static const int CUT[2][5][4] = {{{0, 1, 2, 4}, {3, 2, 1, 7}, {5, 4, 7, 1}, {6, 7, 4, 2}, {1, 2, 4, 7}}, {{1, 3, 0, 5}, {2, 0, 3, 6}, {4, 5, 6, 0}, {7, 6, 5, 3}, {0, 3, 5, 6}}};
  std::vector<int> name(all.size(), -1);
  for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) for (auto& s : CUT[(i + j + k) & 1]) {
    std::array<int, 4> c; for (int q = 0; q < 4; q++) c[q] = id(i + (s[q] & 1), j + (s[q] >> 1 & 1), k + (s[q] >> 2));
    D six = dot(all[c[1]] - all[c[0]], cross(all[c[2]] - all[c[0]], all[c[3]] - all[c[0]])); if (six < 0) std::swap(c[2], c[3]);
    for (int& q : c) { if (name[q] < 0) name[q] = (int)m.corners.size(), m.corners.push_back(all[q]); q = name[q]; } m.cells.push_back(c);
  }
  return m;
}
