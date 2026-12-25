// The surface of a field given at the centres of cells, as triangles: surface nets (Gibson 1998). One vertex for each cube of
// eight centres that the surface crosses, at the mean of the crossings; a quad for each pair of centres it parts.
#pragma once
#include "math.hpp"

namespace stiff {

template <int MaxSide>
class Skin {
 public:
  // value(i, j, k) is asked only inside the grid; the surface runs at one half. With `flush`, matter at the border of the grid is
  // taken to end exactly there with a flat side and sharp edges, as water does at a wall.
  // corner(place, normal): three calls make a triangle; places are in cells from the corner of the grid.
  template <class V, class C>
  void wrap(const int* n, bool flush, V&& value, C&& corner) {
    const int wide = n[0] + 1, deep = n[1] + 1;
    if (wide * deep > MaxSide) return;
    auto at = [&](int i, int j, int k) { return i < 0 || j < 0 || k < 0 || i >= n[0] || j >= n[1] || k >= n[2] ? real(0) : value(i, j, k); };
    auto near = [&](int i, int j, int k) { return value(i < 0 ? 0 : i >= n[0] ? n[0] - 1 : i, j < 0 ? 0 : j >= n[1] ? n[1] - 1 : j, k < 0 ? 0 : k >= n[2] ? n[2] - 1 : k); };
    for (int k = -1; k < n[2]; k++) {
      Vertex* now = layer[(k + 1) & 1];
      Vertex* was = layer[k & 1];
      for (int j = -1; j < n[1]; j++) for (int i = -1; i < n[0]; i++) {
        real v[8];
        int in = 0;
        for (int m = 0; m < 8; m++) v[m] = at(i + (m & 1), j + (m >> 1 & 1), k + (m >> 2)), in += v[m] > real(0.5);
        Vertex& p = now[i + 1 + wide * (j + 1)];
        if (in != 0 && in != 8) {
          Vec3 sum;
          int cuts = 0;
          static constexpr int edge[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
          for (auto& e : edge) {
            const real a = v[e[0]], b = v[e[1]];
            if ((a > real(0.5)) == (b > real(0.5))) continue;
            const real t = (real(0.5) - a) / (b - a);
            Vec3 x = {real(e[0] & 1), real(e[0] >> 1 & 1), real(e[0] >> 2)};
            x[e[1] - e[0] == 1 ? 0 : e[1] - e[0] == 2 ? 1 : 2] += t;
            sum += x;
            cuts++;
          }
          p.at = sum * (real(1) / cuts) + Vec3{i + real(0.5), j + real(0.5), k + real(0.5)};
          if (flush) {
            const int c[3] = {i, j, k};
            for (int a = 0; a < 3; a++) { if (c[a] < 0) p.at[a] = 0; if (c[a] == n[a] - 1) p.at[a] = real(n[a]); }
            for (int m = 0; m < 8; m++) v[m] = near(i + (m & 1), j + (m >> 1 & 1), k + (m >> 2));
          }
          p.slope = {v[0] - v[1] + v[2] - v[3] + v[4] - v[5] + v[6] - v[7], v[0] + v[1] - v[2] - v[3] + v[4] + v[5] - v[6] - v[7], v[0] + v[1] + v[2] + v[3] - v[4] - v[5] - v[6] - v[7]};
          const real l = length(p.slope);
          p.slope = l > real(1e-6) ? p.slope * (1 / l) : Vec3{0, 1, 0};
        }
        // Edges between centres that end at (i, j, k)+1 corner of this cube and have all four cubes around them ready.
        const int x = i + 1, y = j + 1;
        auto quad = [&](real a, real b, const Vertex& p0, const Vertex& p1, const Vertex& p2, const Vertex& p3, int axis, bool border) {
          const bool first = a > real(0.5);
          if (first == (b > real(0.5))) return;
          const Vertex* q[4] = {&p0, &p1, &p2, &p3};
          Vec3 flat;
          flat[axis] = first ? real(1) : real(-1);
          static constexpr int turn[2][6] = {{0, 1, 2, 0, 2, 3}, {0, 2, 1, 0, 3, 2}};
          for (int c : turn[first ? 0 : 1]) corner(q[c]->at, border ? flat : q[c]->slope);
        };
        if (j >= 0 && k >= 0) quad(at(i, j, k), at(i + 1, j, k), was[x + wide * (y - 1)], was[x + wide * y], now[x + wide * y], now[x + wide * (y - 1)], 0, flush && (i < 0 || i == n[0] - 1));
        if (i >= 0 && k >= 0) quad(at(i, j, k), at(i, j + 1, k), was[x - 1 + wide * y], now[x - 1 + wide * y], now[x + wide * y], was[x + wide * y], 1, flush && (j < 0 || j == n[1] - 1));
        if (i >= 0 && j >= 0) quad(at(i, j, k), at(i, j, k + 1), now[x - 1 + wide * (y - 1)], now[x + wide * (y - 1)], now[x + wide * y], now[x - 1 + wide * y], 2, flush && (k < 0 || k == n[2] - 1));
      }
    }
  }

 private:
  struct Vertex { Vec3 at, slope; } layer[2][MaxSide];
};

}  // namespace stiff
