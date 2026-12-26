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
  real wet[maxColumns];  // water between the grains, m of height; the pores are full at `pores` times the height of sand
  static constexpr real pores = 1 - packed, sticks = real(900);  // Pa: cohesion that films of water give to damp grains
  int body = -1;  // stands for the heap where water asks what it touches
  real soaked(int e) const { return high[e] > real(1e-4) ? clamp(wet[e] / (pores * high[e]), 0, 1) : real(0); }
  // Dry grains do not stick, drowned ones do not either: only films between grains hold them together.
  static real films(real full) { return clamp(full / real(0.08), 0, 1) * clamp((1 - full) / real(0.12), 0, 1); }
  real water() const { real v = 0; for (int e = 0; e < n[0] * n[1]; e++) v += wet[e]; return v * d * d; }
  int number = 0, rest_ = 0;  // changes when the shape does
  bool restless = false;

  void close() { stuff = body = -1; n[0] = n[1] = 0; restless = false; number++; }
  void open(int which, Vec3 size, real friction, real solid) {
    d = max(real(0.01), sqrt(size.x * size.z / (maxColumns - 800)));
    n[0] = int(size.x / d + real(0.5)); n[1] = int(size.z / d + real(0.5));
    stuff = which; slope = friction; density = solid * packed;
    for (int e = 0; e < n[0] * n[1]; e++) high[e] = wet[e] = 0;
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
    const real hold = slope * d, stop = hold * real(0.93), cliff = 4 * sticks / (density * real(9.81)), part = min(dt * 9, real(0.22));
    bool any = false;
    for (int e = 0; e < n[0] * n[1]; e++) {
      const real full = soaked(e);
      stand[e] = cliff * films(full);         // how high a cut in it stands by itself
      // a needle one column wide has nothing to lean on
      const int i = e % n[0], j = e / n[0];
      const real near = max(max(i ? high[e - 1] : high[e], i + 1 < n[0] ? high[e + 1] : high[e]), max(j ? high[e - n[0]] : high[e], j + 1 < n[1] ? high[e + n[0]] : high[e]));
      const real across = min(max(i ? high[e - 1] : real(0), i + 1 < n[0] ? high[e + 1] : real(0)), max(j ? high[e - n[0]] : real(0), j + 1 < n[1] ? high[e + n[0]] : real(0)));
      if (high[e] > min(near, across) + d) stand[e] *= real(0.1);
      loose[e] = full > real(0.95) ? real(0.5) : real(1);  // buoyancy takes half of the weight that friction lives on
    }
    for (int pass = 0; pass < 3; pass++) {
      for (int e = 0; e < n[0] * n[1]; e++) flow[e] = 0;
      for (int axis = 0; axis < 4; axis++) {
        const int di = axis == 1 ? 0 : 1, dj = axis == 0 ? 0 : axis == 3 ? -1 : 1;
        const real far = axis > 1 ? real(1.41421) : real(1), share = axis > 1 ? part * real(0.5) : part;
        for (int j = dj < 0 ? 1 : 0; j < n[1] - (dj > 0); j++) for (int i = 0; i < n[0] - di; i++) {
          const int a = i + n[0] * j, b = a + di + n[0] * dj;
          const real step = high[a] - high[b], size = abs(step);
          const real sticky = min(stand[a], stand[b]), ease = min(loose[a], loose[b]);
          if (size <= hold * far * ease + sticky + real(0.00002)) continue;
          const real q = min((size - stop * far * ease - sticky) * share, (step > 0 ? high[a] : high[b]) * real(0.2));
          if (step > 0) flow[a] -= q, flow[b] += q; else flow[a] += q, flow[b] -= q;
          any = true;
        }
      }
      if (!any) break;
      for (int e = 0; e < n[0] * n[1]; e++) if (flow[e] < 0) take[e] = wet[e] * -flow[e] / max(high[e], real(1e-6)); else take[e] = 0;
      real given = 0, taken = 0;
      for (int e = 0; e < n[0] * n[1]; e++) { high[e] += flow[e]; if (flow[e] > 0) given += flow[e]; taken += take[e]; }
      if (given > 0) for (int e = 0; e < n[0] * n[1]; e++) wet[e] += flow[e] > 0 ? taken * flow[e] / given : -take[e];  // water goes with its sand
    }
    restless = any;
    number++;
  }

  // Water creeps from full pores to emptier ones; the level it stands at evens out like that of a very slow pool.
  void seep(real dt) {
    if (++rest_ % 6) return;
    const real part = min(dt * 6 * real(3e-4) / (d * d), real(0.2));
    bool any = false;
    for (int e = 0; e < n[0] * n[1]; e++) flow[e] = 0;
    for (int axis = 0; axis < 2; axis++) for (int j = 0; j < n[1] - axis; j++) for (int i = 0; i < n[0] - 1 + axis; i++) {
      const int a = i + n[0] * j, b = a + (axis ? n[0] : 1);
      if (wet[a] + wet[b] <= real(1e-6) || high[a] < real(0.001) || high[b] < real(0.001)) continue;
      real q = (wet[a] - wet[b]) * part;
      if (q > 0) q = min(q, max(pores * high[b] - wet[b], 0) / 4); else q = -min(-q, max(pores * high[a] - wet[a], 0) / 4);
      flow[a] -= q; flow[b] += q;
      any |= abs(q) > real(1e-7);
    }
    if (!any) return;
    for (int e = 0; e < n[0] * n[1]; e++) wet[e] += flow[e];
    restless = true;
    number++;
  }

  // What a footing bears, Pa: bearing capacity of soil without cohesion (Terzaghi, Meyerhof). Deeper and wider bear more.
  real bears(real deep, real wide, real g, real full = 0) const {
    const real sine = slope / sqrt(1 + slope * slope), nq = exp(real(3.1416) * slope) * (1 + sine) / (1 - sine), ny = 2 * (nq + 1) * slope;
    const real drowned = full > real(0.95) ? real(0.5) : real(1);
    return density * g * drowned * (nq * max(deep, 0) + ny * wide / 2) + sticks * films(full) * (nq - 1) / slope;
  }

  static constexpr int maxCorners = maxColumns * 7;
  struct Corner { Vec3 at, normal; } corner[maxCorners];
  int corners = 0, drawnNumber = -1;
  void draw() {
    if (drawnNumber == number) return;
    drawnNumber = number;
    corners = 0;
    if (!here()) return;
    auto h = [&](int i, int j) { return high[(i < 0 ? 0 : i >= n[0] ? n[0] - 1 : i) + n[0] * (j < 0 ? 0 : j >= n[1] ? n[1] - 1 : j)]; };
    auto point = [&](int i, int j) {
      const real a = h(i - 1, j - 1), b = h(i, j - 1), c = h(i - 1, j), e = h(i, j);
      // the longer the normal, the wetter the sand: it is darker then
      const real damp = soaked((i > 0 ? i - 1 : 0) + n[0] * (j > 0 ? j - 1 : 0));
      return Corner{{real(i) * d, (a + b + c + e) / 4 - real(0.001), real(j) * d}, upright(Vec3{(a + c - b - e) / (2 * d), 1, (a + b - c - e) / (2 * d)}) * (1 + clamp(damp * 3, 0, 1))};
    };
    for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const Corner c[4] = {point(i, j), point(i + 1, j), point(i, j + 1), point(i + 1, j + 1)};
      if (c[0].at.y <= 0 && c[1].at.y <= 0 && c[2].at.y <= 0 && c[3].at.y <= 0) continue;
      static constexpr int order[6] = {0, 2, 1, 1, 2, 3};
      for (int t = 0; t < 6 && corners + 6 <= maxCorners; t += 3) {
        const Corner q[3] = {c[order[t]], c[order[t + 1]], c[order[t + 2]]};
        if (q[0].at.y >= 0 && q[1].at.y >= 0 && q[2].at.y >= 0) { for (const Corner& o : q) corner[corners++] = o; continue; }
        // where the layer runs out it is cut along the floor, or its edge would go in steps
        Corner cut[4];
        int left = 0;
        for (int m = 0; m < 3; m++) {
          const Corner &a = q[m], &b = q[(m + 1) % 3];
          if (a.at.y >= 0) cut[left++] = a;
          if ((a.at.y >= 0) != (b.at.y >= 0)) { const real f = a.at.y / (a.at.y - b.at.y); cut[left++] = {a.at + (b.at - a.at) * f, a.normal + (b.normal - a.normal) * f}; }
        }
        for (int m = 1; m + 1 < left; m++) corner[corners++] = cut[0], corner[corners++] = cut[m], corner[corners++] = cut[m + 1];
      }
    }
  }

 private:
  static Vec3 upright(Vec3 v) { return v * (1 / sqrt(dot(v, v))); }
  real flow[maxColumns], take[maxColumns], stand[maxColumns], loose[maxColumns];
};

}  // namespace stiff
