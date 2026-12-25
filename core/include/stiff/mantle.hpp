// A heap that has no floor: loose matter lying around a body and held by its pull. Heights are measured along the pull, that is
// along rays from the core, on the six faces of a cube blown up to a ball. The same two laws as for a heap on a floor: a side
// steeper than friction can hold slides, and what comes to rest on it becomes part of it.
#pragma once
#include "math.hpp"

namespace stiff {

struct Mantle {
  static constexpr int N = 32, cells = 6 * N * N, tips = 6 * (N + 1) * (N + 1), maxPairs = 2 * cells + 8;
  static constexpr real packed = real(0.6);

  // --- the net, one for all ---
  struct Net {
    Vec3 way[cells];
    real solid[cells];  // the solid angle of a cell
    short a[maxPairs], b[maxPairs];
    real angle[maxPairs];
    int pairs;
    short round[tips][4];
    char rounds[tips];
    bool made;
  };
  static inline Net net = {};
  static real tangent(real a) { return cosine(a - real(1.5707963)) / cosine(a); }
  static real arc(real x) {  // atan for |x| <= 1
    real a = real(0.7853982) * x - x * (abs(x) - 1) * (real(0.2447) + real(0.0663) * abs(x));
    for (int k = 0; k < 2; k++) a -= (tangent(a) - x) / (1 + x * x);
    return a;
  }
  static Vec3 place(int face, real p, real q) {  // p and q run from 0 to N
    const int a = face / 2;
    Vec3 v;
    v[a] = face & 1 ? real(-1) : real(1);
    v[(a + 1) % 3] = tangent((p / N * 2 - 1) * real(0.7853982));
    v[(a + 2) % 3] = tangent((q / N * 2 - 1) * real(0.7853982));
    return v * (1 / length(v));
  }
  static int where(Vec3 v, real& p, real& q) {
    int a = 0;
    for (int k = 1; k < 3; k++) if (abs(v[k]) > abs(v[a])) a = k;
    const real s = 1 / max(abs(v[a]), real(1e-20));
    p = (arc(clamp(v[(a + 1) % 3] * s, -1, 1)) / real(0.7853982) + 1) * N / 2;
    q = (arc(clamp(v[(a + 2) % 3] * s, -1, 1)) / real(0.7853982) + 1) * N / 2;
    return a * 2 + (v[a] < 0);
  }
  static int cellAt(Vec3 v) {
    real p, q;
    const int f = where(v, p, q);
    return f * N * N + int(clamp(p, 0, N - real(0.01))) + N * int(clamp(q, 0, N - real(0.01)));
  }
  static void make() {
    if (net.made) return;
    net.made = true;
    net.pairs = 0;
    for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
      const int e = f * N * N + i + N * j;
      net.way[e] = place(f, i + real(0.5), j + real(0.5));
      const Vec3 a = place(f, real(i), real(j)), b = place(f, real(i + 1), real(j)), c = place(f, real(i), real(j + 1)), d = place(f, real(i + 1), real(j + 1));
      net.solid[e] = (length(cross(b - a, c - a)) + length(cross(b - d, c - d))) / 2;
    }
    real all = 0;
    for (int e = 0; e < cells; e++) all += net.solid[e];
    for (int e = 0; e < cells; e++) net.solid[e] *= real(12.566371) / all;
    for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
      const int e = f * N * N + i + N * j;
      const real to[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
      for (int k = 0; k < 4; k++) {
        const int o = cellAt(place(f, i + real(0.5) + to[k][0], j + real(0.5) + to[k][1]));
        if (o <= e || net.pairs >= maxPairs) continue;
        net.a[net.pairs] = short(e); net.b[net.pairs] = short(o); net.angle[net.pairs++] = length(net.way[e] - net.way[o]);
      }
    }
    for (int f = 0; f < 6; f++) for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
      const int t = f * (N + 1) * (N + 1) + i + (N + 1) * j;
      net.rounds[t] = 0;
      for (int k = 0; k < 4; k++) {
        const short o = short(cellAt(place(f, i + (k & 1 ? real(0.3) : real(-0.3)), j + (k & 2 ? real(0.3) : real(-0.3)))));
        bool had = false;
        for (int m = 0; m < net.rounds[t]; m++) had |= net.round[t][m] == o;
        if (!had) net.round[t][int(net.rounds[t]++)] = o;
      }
    }
  }

  // --- one heap ---
  int body = -1, stuff = -1;
  real core = 0, slope = real(0.6), density = 1600, top = 0;  // density with the air between grains; top: the largest radius
  real high[cells];  // outer radius along every ray
  real tip[tips];
  bool restless = false;
  int number = 0;

  void open(int body_, int stuff_, real core_, real friction, real solid) {
    make();
    body = body_; stuff = stuff_; core = core_; slope = friction; density = solid * packed;
    for (int e = 0; e < cells; e++) high[e] = core;
    restless = false;
    settle();
  }
  static real cube(real x) { return x * x * x; }
  static real root(real x) {  // to the last digit, or sand is lost little by little
    if (x <= real(1e-30)) return 0;
    double r = exp(log(x) / 3);
    for (int k = 0; k < 2; k++) r -= (r * r * r - x) / (3 * r * r);
    return real(r);
  }
  real volume() const { double v = 0; for (int e = 0; e < cells; e++) v += net.solid[e] * (cube(high[e]) - cube(core)); return real(v / 3); }
  // Smooth heights at the corners of cells, one value for all faces that share a corner.
  void settle() {
    top = core;
    for (int e = 0; e < cells; e++) top = max(top, high[e]);
    for (int t = 0; t < tips; t++) { real s = 0; for (int k = 0; k < net.rounds[t]; k++) s += high[net.round[t][k]]; tip[t] = s / real(net.rounds[t]); }
    number++;
  }
  real at(Vec3 v) const {
    real p, q;
    const int f = where(v, p, q), i = int(clamp(p, 0, N - real(0.01))), j = int(clamp(q, 0, N - real(0.01))), t = f * (N + 1) * (N + 1) + i + (N + 1) * j;
    p -= i; q -= j;
    return (tip[t] * (1 - p) + tip[t + 1] * p) * (1 - q) + (tip[t + N + 1] * (1 - p) + tip[t + N + 2] * p) * q;
  }
  Vec3 normal(Vec3 v) const {
    const Vec3 s = Polyhedron::unit(cross(v, abs(v.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), t = cross(v, s);
    const real e = real(1.6) / N, r = at(v);
    return Polyhedron::unit(v - s * ((at(v + s * e) - at(v - s * e)) / (2 * e * r)) - t * ((at(v + t * e) - at(v - t * e)) / (2 * e * r)));
  }
  // Matter laid down in a direction, spread over what a grain of it covers.
  void add(Vec3 v, real much, real wide) {
    const int own = cellAt(v);
    const real r = max(high[own], real(0.001)), spread = min(wide / r, real(1.2)), cell = real(1.5708) / N;
    if (spread < cell) high[own] = root(cube(r) + 3 * much / net.solid[own]);
    else {
      const real edge = 1 - spread * spread / 2;
      real all = 0;
      for (int e = 0; e < cells; e++) if (dot(net.way[e], v) > edge) all += net.solid[e];
      const real part = 3 * much / max(all, real(1e-6));
      for (int e = 0; e < cells; e++) if (dot(net.way[e], v) > edge) high[e] = root(cube(high[e]) + part);
    }
    restless = true;
  }
  void slide(real dt) {
    if (!restless) return;
    static real flow[cells];
    const real part = min(dt * 9, real(0.2));
    bool any = false;
    for (int pass = 0; pass < 3; pass++) {
      for (int e = 0; e < cells; e++) flow[e] = 0;
      bool moved = false;
      for (int k = 0; k < net.pairs; k++) {
        const int a = net.a[k], b = net.b[k];
        const real step = high[a] - high[b], far = net.angle[k] * (high[a] + high[b]) / 2, size = abs(step);
        if (size <= slope * far + real(0.00002)) continue;
        const int from = step > 0 ? a : b;
        const real depth = min((size - slope * real(0.93) * far) * part, max(high[from] - core, 0) * real(0.2)), v = depth * high[from] * high[from] * net.solid[from];
        if (v <= 0) continue;
        flow[a] += step > 0 ? -v : v; flow[b] += step > 0 ? v : -v;
        moved = true;
      }
      if (!moved) break;
      any = true;
      for (int e = 0; e < cells; e++) if (flow[e] != 0) high[e] = max(root(max(cube(high[e]) + 3 * flow[e] / net.solid[e], 0)), core);
    }
    restless = any;
    settle();
  }
};

}  // namespace stiff
