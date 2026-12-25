// Loose matter at rest: a heap is one body of heights, not a crowd of grains. Only what flies is grains; what comes to rest joins
// the heap again (a still and a moving phase, Bouchaud et al. 1994). All it knows of a substance is friction and density.
#pragma once
#include "math.hpp"

namespace stiff {

class Dune {
 public:
  static constexpr int maxColumns = 40000;
  static constexpr real packed = real(0.6);  // share of a heap that is matter, the rest is air between grains
  int n[2] = {0, 0}, stuff = -1;
  real d = real(0.01), slope = real(0.6), density = 1600;  // of the heap, air included
  real high[maxColumns];
  int number = 0;  // changes when the shape does
  bool restless = false;

  void close() { stuff = -1; n[0] = n[1] = 0; restless = false; number++; }
  void open(int which, Vec3 size, real friction, real solid) {
    d = max(real(0.01), sqrt(size.x * size.z / (maxColumns - 800)));
    n[0] = int(size.x / d + real(0.5)); n[1] = int(size.z / d + real(0.5));
    stuff = which; slope = friction; density = solid * packed;
    for (int e = 0; e < n[0] * n[1]; e++) high[e] = 0;
    number++;
  }
  bool here() const { return stuff >= 0; }
  int column(real x, real z) const { return int(clamp(x / d, 0, real(n[0]) - real(0.5))) + n[0] * int(clamp(z / d, 0, real(n[1]) - real(0.5))); }
  real at(real x, real z) const {
    const real p = clamp(x / d - real(0.5), 0, real(n[0]) - real(1.001)), q = clamp(z / d - real(0.5), 0, real(n[1]) - real(1.001));
    const int i = int(p), j = int(q), e = i + n[0] * j;
    const real s = p - real(i), t = q - real(j);
    return (high[e] * (1 - s) + high[e + 1] * s) * (1 - t) + (high[e + n[0]] * (1 - s) + high[e + n[0] + 1] * s) * t;
  }
  Vec3 normal(real x, real z) const { return upright(Vec3{at(x - d, z) - at(x + d, z), 2 * d, at(x, z - d) - at(x, z + d)}); }
  real volume() const { real v = 0; for (int e = 0; e < n[0] * n[1]; e++) v += high[e]; return v * d * d; }

  void cone(Vec3 top, real steep) {
    for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const real x = (i + real(0.5)) * d - top.x, z = (j + real(0.5)) * d - top.z;
      high[i + n[0] * j] = max(high[i + n[0] * j], top.y - steep * sqrt(x * x + z * z));
    }
    number++;
  }
  // Volume dropped at a place.
  void add(real x, real z, real v) {
    const real p = clamp(x / d - real(0.5), 0, real(n[0]) - real(1.001)), q = clamp(z / d - real(0.5), 0, real(n[1]) - real(1.001));
    const int i = int(p), j = int(q), e = i + n[0] * j;
    const real s = p - real(i), t = q - real(j), h = v / (d * d);
    high[e] += h * (1 - s) * (1 - t); high[e + 1] += h * s * (1 - t); high[e + n[0]] += h * (1 - s) * t; high[e + n[0] + 1] += h * s * t;
    restless = true;
  }

  // Where a side is steeper than friction can hold, it slides: down to the slope of moving grains, a little gentler.
  void slide(real dt) {
    if (!restless) return;
    const real hold = slope * d, stop = hold * real(0.93), part = min(dt * 9, real(0.22));
    bool any = false;
    for (int pass = 0; pass < 3; pass++) {
      for (int e = 0; e < n[0] * n[1]; e++) flow[e] = 0;
      for (int axis = 0; axis < 4; axis++) {
        const int di = axis == 1 ? 0 : 1, dj = axis == 0 ? 0 : axis == 3 ? -1 : 1;
        const real far = axis > 1 ? real(1.41421) : real(1), share = axis > 1 ? part * real(0.5) : part;
        for (int j = dj < 0 ? 1 : 0; j < n[1] - (dj > 0); j++) for (int i = 0; i < n[0] - di; i++) {
          const int a = i + n[0] * j, b = a + di + n[0] * dj;
          const real step = high[a] - high[b], size = abs(step);
          if (size <= hold * far + real(0.00002)) continue;
          const real q = min((size - stop * far) * share, (step > 0 ? high[a] : high[b]) * real(0.2));
          if (step > 0) flow[a] -= q, flow[b] += q; else flow[a] += q, flow[b] -= q;
          any = true;
        }
      }
      if (!any) break;
      for (int e = 0; e < n[0] * n[1]; e++) high[e] += flow[e];
    }
    restless = any;
    number++;
  }

  // What a footing bears, Pa: bearing capacity of soil without cohesion (Terzaghi, Meyerhof). Deeper and wider bear more.
  real bears(real deep, real wide, real g) const {
    const real sine = slope / sqrt(1 + slope * slope), nq = exp(real(3.1416) * slope) * (1 + sine) / (1 - sine), ny = 2 * (nq + 1) * slope;
    return density * g * (nq * max(deep, 0) + ny * wide / 2);
  }

  struct Corner { Vec3 at, normal; } corner[maxColumns * 6];
  int corners = 0, drawnNumber = -1;
  void draw() {
    if (drawnNumber == number) return;
    drawnNumber = number;
    corners = 0;
    if (!here()) return;
    auto h = [&](int i, int j) { return high[(i < 0 ? 0 : i >= n[0] ? n[0] - 1 : i) + n[0] * (j < 0 ? 0 : j >= n[1] ? n[1] - 1 : j)]; };
    auto point = [&](int i, int j) {
      const real a = h(i - 1, j - 1), b = h(i, j - 1), c = h(i - 1, j), e = h(i, j);
      return Corner{{real(i) * d, (a + b + c + e) / 4 - real(0.001), real(j) * d}, upright(Vec3{(a + c - b - e) / (2 * d), 1, (a + b - c - e) / (2 * d)})};
    };
    for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const Corner c[4] = {point(i, j), point(i + 1, j), point(i, j + 1), point(i + 1, j + 1)};
      if (c[0].at.y <= 0 && c[1].at.y <= 0 && c[2].at.y <= 0 && c[3].at.y <= 0) continue;
      static constexpr int order[6] = {0, 2, 1, 1, 2, 3};
      for (int k : order) corner[corners++] = c[k];
    }
  }

 private:
  static Vec3 upright(Vec3 v) { return v * (1 / sqrt(dot(v, v))); }
  real flow[maxColumns];
};

}  // namespace stiff
