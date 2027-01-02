// Loose matter at rest: a heap is one body of heights, not a crowd of grains. Only what flies is grains; what comes to rest joins
// the heap again (a still and a moving phase, Bouchaud et al. 1994). All it knows of a substance is friction and density.
#pragma once
#include "math.hpp"

namespace stiff {

class Heap {
 public:
  static constexpr int maxColumns = 40000;
  static constexpr real packed = real(0.6);  // share of a heap that is matter, the rest is air between grains
  int n[2] = {0, 0}, stuff = -1;
  real d = real(0.01), slope = real(0.6), smooth = real(0.6), density = 1600;  // smooth: friction on the floor under it; density of the heap, air included
  bool flies = true;  // whether a blow throws grains into the air; if not, all of them go to the rim
  real base = 0;  // height of the support over the floor of the room, m: a floor, a shelf
  real wide[maxColumns];  // where there is no support under a column: how wide the gap is, m (four areas by the edge around); elsewhere 0
  real coarse = 0;  // size of a grain, m: what passes a gap is narrower than it by a grain
  real high[maxColumns];
  real wet[maxColumns];  // water between the grains, m of height; the pores are full at `pores` times the height of sand
  static constexpr real pores = 1 - packed, sticks = real(900);  // Pa: cohesion that films of water give to damp grains
  int body = -1;  // stands for the heap where water asks what it touches
  real soaked(int e) const { return high[e] > real(1e-4) ? clamp(wet[e] / (pores * high[e]), 0, 1) : real(0); }
  // Dry grains do not stick, drowned ones do not either: only films between grains hold them together.
  static real films(real full) { return clamp(full / real(0.08), 0, 1) * clamp((1 - full) / real(0.12), 0, 1); }
  real water() const { real v = 0; for (int e = 0; e < n[0] * n[1]; e++) v += wet[e]; return v * d * d; }
  int number = 0, rest_ = 0;  // changes when the shape does
  bool restless = false, covered = false;

  void close() { stuff = body = -1; n[0] = n[1] = 0; restless = false; number++; }
  void open(int which, Vec3 size, real friction, real solid, real finest = real(0.01)) {
    smooth = friction;
    d = max(finest, sqrt(size.x * size.z / (maxColumns - 800)));
    n[0] = int(size.x / d + real(0.5)); n[1] = int(size.z / d + real(0.5));
    stuff = which; slope = friction; density = solid * packed;
    for (int e = 0; e < n[0] * n[1]; e++) high[e] = wet[e] = wide[e] = pace[0][e] = pace[1][e] = under[e] = above[e] = 0;
    number++;
  }
  bool here() const { return stuff >= 0; }
  int column(real x, real z) const { return int(clamp(x / d, 0, real(n[0]) - real(0.5))) + n[0] * int(clamp(z / d, 0, real(n[1]) - real(0.5))); }
  // Height of what bears at a place: under a body, the sand beneath it.
  real at(real x, real z) const {
    const real p = clamp(x / d - real(0.5), 0, real(n[0]) - real(1.001)), q = clamp(z / d - real(0.5), 0, real(n[1]) - real(1.001));
    const int i = int(p), j = int(q), e = i + n[0] * j;
    const real s = p - real(i), t = q - real(j);
    return base + (beneath(e) * (1 - s) + beneath(e + 1) * s) * (1 - t) + (beneath(e + n[0]) * (1 - s) + beneath(e + n[0] + 1) * s) * t;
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
  // A block of grains standing on what is there already; from and to are corners, only the height between them counts.
  void pile(Vec3 from, Vec3 to) {
    for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const real x = (i + real(0.5)) * d, z = (j + real(0.5)) * d; if (x > from.x && x < to.x && z > from.z && z < to.z) high[i + n[0] * j] += to.y - from.y;
    }
    restless = true; number++;
  }
  // Volume that comes down in a round stream.
  void sow(real x, real z, real radius, real v) {
    radius = max(radius, 2 * d);  // heights know nothing finer; on one column it would stand as a needle
    int many = 0;
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const real u = (i + real(0.5)) * d - x, w = (j + real(0.5)) * d - z; if (u * u + w * w > radius * radius) continue;
      if (pass) high[i + n[0] * j] += v / (real(many) * d * d); else many++;
    }
    if (!many) add(x, z, v);
    restless = true; number++;
  }
  // How far a ray goes before it meets the heap or the floor under it; none - 0.
  real meets(Vec3 from, Vec3 way) const {
    real t = 0; const real step = d / 2;
    for (int k = 0; k < 4000; k++, t += step) { const Vec3 x = from + way * t; const bool over = x.x >= 0 && x.z >= 0 && x.x <= n[0] * d && x.z <= n[1] * d; if (over && lies(x.x, x.z) && x.y <= base + surface(column(x.x, x.z)) && x.y > base - step) return t; }
    return 0;
  }
  // Columns without support: held(x, z) says whether there is one. Each gap is measured whole.
  template <class F> void support(F&& held) {
    const int w = n[0], l = n[1];
    for (int j = 0; j < l; j++) for (int i = 0; i < w; i++) wide[i + w * j] = held((i + real(0.5)) * d, (j + real(0.5)) * d) ? real(0) : real(-1);
    for (int s = 0; s < w * l; s++) if (wide[s] == -1) {
      int many = 0, edge = 0; list[many++] = s; wide[s] = -2;
      for (int k = 0; k < many; k++) { const int e = list[k], i = e % w, j = e / w; const int to[4] = {i ? e - 1 : -1, i + 1 < w ? e + 1 : -1, j ? e - w : -1, j + 1 < l ? e + w : -1}; for (int q : to) if (q < 0 || wide[q] == 0) edge++; else if (wide[q] == -1) wide[q] = -2, list[many++] = q; }
      for (int k = 0; k < many; k++) wide[list[k]] = 4 * d * many / edge;
    }
  }
  // Is there anything to lie on at this place: a support or sand over a gap.
  bool lies(real x, real z) const { const int e = column(x, z); return wide[e] == 0 || high[e] > speck; }
  // What falls through the gaps. Grains pass at a speed set by the width alone, however much lies above: an arch over the gap carries the rest (Beverloo 1961, by Mankoc et al. 2007).
  static constexpr real passes = real(0.58) * 4 / real(3.14159265), narrows = real(1.4);
  template <class F> void drain(real dt, real g, F&& fell) {  // fell(x, z, volume, speed, area)
    for (int e = 0; e < n[0] * n[1]; e++) if (wide[e] > 0 && high[e] > 0) {
      const real free = max(1 - narrows * coarse / wide[e], 0), v = passes * sqrt(g * wide[e]), q = min(high[e], v * free * free * sqrt(free) * dt); if (q <= 0) continue;
      wet[e] *= 1 - q / high[e]; high[e] -= q; restless = true; number++; fell((e % n[0] + real(0.5)) * d, (e / n[0] + real(0.5)) * d, q * d * d, v, d * d);
    }
  }
  // Volume dropped at a place.
  void add(real x, real z, real v) {
    const real p = clamp(x / d - real(0.5), 0, real(n[0]) - real(1.001)), q = clamp(z / d - real(0.5), 0, real(n[1]) - real(1.001));
    const int i = int(p), j = int(q), e = i + n[0] * j;
    const real s = p - real(i), t = q - real(j), h = v / (d * d);
    high[e] += h * (1 - s) * (1 - t); high[e + 1] += h * s * (1 - t); high[e + n[0]] += h * (1 - s) * t; high[e + n[0] + 1] += h * s * t;
    restless = true;
  }

  // A body lies in the heap: in column e it takes the room from `low` to `top`. high[] counts only sand: first what is beneath the body, the rest lies on it.
  void clear() { if (covered) for (int e = 0; e < n[0] * n[1]; e++) under[e] = above[e] = 0; covered = false; }
  void cover(int e, real low, real top) { under[e] = low; above[e] = top; covered = true; }
  real upon(int e) const { const real q = high[e] - under[e]; return above[e] > 0 && q > speck ? q : real(0); }
  real beneath(int e) const { return high[e] - upon(e); }
  real surface(int e) const { const real q = upon(e); return q > 0 ? above[e] + q : high[e]; }

  // A slope starts to run a degree or two steeper than it stops at, so heaps go in separate slides and come to real rest (Jaeger, Liu and Nagel 1989, from memory).
  static constexpr real still = real(1e-3);  // m/s: a layer that creeps less than its own grain in a second has stopped
  static constexpr real speck = real(1e-5);  // m: a layer this thin is no layer
  static constexpr real wakes = real(1.05);

  // The moving layer: where a side is steeper than friction can hold, sand runs down it with a speed of its own and dry friction stops it (Savage and Hutter 1989).
  // So a column falls down and runs out as in experiments (docs/models/slide.cpp), and a heap at rest costs nothing. pull is the gravity here, as it lies to the floor: what goes along the
  // floor drives sand down a tilted one.
  void slide(real dt, Vec3 pull) {
    const real g = -pull.y; if (!restless || g <= 0) return;
    const int w = n[0], l = n[1];
    const real sine = slope / sqrt(1 + slope * slope); squeeze = (1 - sine) / (1 + sine);
    for (int e = 0; e < w * l; e++) {
      const real full = soaked(e); loose[e] = full > real(0.95) ? real(0.5) : real(1); stand[e] = 0;  // buoyancy takes half of the weight that friction lives on
      if (full <= 0) continue;
      const int i = e % w, j = e / w;  // how high a cut in damp sand stands by itself; a needle one column wide has nothing to lean on
      const real across = min(max(i ? high[e - 1] : real(0), i + 1 < w ? high[e + 1] : real(0)), max(j ? high[e - w] : real(0), j + 1 < l ? high[e + w] : real(0)));
      stand[e] = 4 * sticks / (density * g) * films(full) * (high[e] > across + d ? real(0.1) : real(1));
    }
    Area here_ = {0, w, 0, l};  // one look over everything, then only where sand runs and two columns around: nothing else can start
    while (dt > 0 && restless) {
      real top = 0, fast = 0;
      here_.each([&](int i, int j) { const int e = i + w * j; top = max(top, high[e]); fast = max(fast, max(abs(pace[0][e]), abs(pace[1][e]))); });
      const real step = min(dt, real(0.3) * d / (sqrt(g * top) + fast + real(1e-6))); dt -= step;
      Area runs = {w, 0, l, 0};
      here_.each([&](int i, int j) { const int e = i + w * j; next[0][e] = i ? hurry(0, i, j, step, g, pull.x, pull.z) : 0; next[1][e] = j ? hurry(1, i, j, step, g, pull.z, pull.x) : 0; if (next[0][e] != 0 || next[1][e] != 0) runs.take(i, j); });
      here_.each([&](int i, int j) { const int e = i + w * j; pace[0][e] = next[0][e]; pace[1][e] = next[1][e]; });
      restless = runs.i1 > 0;
      if (!restless) break;
      here_ = runs.wider(2, w, l);
      run(step, here_);
      number++;
    }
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

 private:
  // Columns from (i0, j0) up to but not including (i1, j1).
  struct Area {
    int i0, i1, j0, j1;
    template <class F> void each(F&& f) const { for (int j = j0; j < j1; j++) for (int i = i0; i < i1; i++) f(i, j); }
    void take(int i, int j) { i0 = i < i0 ? i : i0; i1 = i >= i1 ? i + 1 : i1; j0 = j < j0 ? j : j0; j1 = j >= j1 ? j + 1 : j1; }
    Area wider(int by, int w, int l) const { return {i0 > by ? i0 - by : 0, i1 + by < w ? i1 + by : w, j0 > by ? j0 - by : 0, j1 + by < l ? j1 + by : l}; }
  };
  // How high a neighbour looks to sand as high as `own`. One full up to a body: what is higher than the body runs over it, what is beside leans on it.
  real seen(int e, real own) const {
    if (above[e] <= 0 || high[e] < under[e] - speck || high[e] > under[e] + speck) return surface(e);
    return own > above[e] ? above[e] : own > under[e] ? own : high[e];
  }
  bool shut(int e, real own) const { return above[e] > 0 && own <= above[e] && high[e] >= under[e] - speck; }
  // Speed through the side between column (i, j) and the one before it along `axis`, a step later: carried motion, the slope, then friction.
  real hurry(int axis, int i, int j, real dt, real g, real down, real aside) const {
    const int w = n[0], l = n[1], own = axis ? w : 1, side = axis ? 1 : w, r = i + w * j, k = r - own, at_ = axis ? j : i, to = axis ? l : w, cross = axis ? i : j, far = axis ? w : l;
    const real v = pace[axis][r], hk = surface(k), hr = surface(r), sk = seen(k, hr), sr = seen(r, hk);
    if (max(high[k], high[r]) < real(1e-5)) return 0;
    const bool left = cross > 0, right = cross + 1 < far;
    // a heap nobody moves is asked only whether it stands
    const real steep = (sr - sk) / d, tilt = ((right ? seen(k + side, hk) + seen(r + side, hr) : hk + hr) - (left ? seen(k - side, hk) + seen(r - side, hr) : hk + hr)) / (d * (left && right ? 4 : 2));
    const real bend = 1 + steep * steep + tilt * tilt, hold = slope * min(loose[k], loose[r]) + min(stand[k], stand[r]) / d;
    const real* q = pace[1 - axis]; const real over = real(0.25) * (q[k] + q[r] + (right ? q[k + side] + q[r + side] : 0));
    // Either the surface runs over sand at rest, or the whole depth slides on the floor: then the slope pushes only as hard as grains press sideways (Rankine).
    // What is furthest from rest happens.
    real lean = steep - down / g, sway = tilt - aside / g, grip = hold;
    const real low = squeeze * steep - down / g, lie = squeeze * tilt - aside / g, floor_ = min(slope, smooth) * min(loose[k], loose[r]);
    if (sqrt(low * low + lie * lie) - floor_ > sqrt(lean * lean + sway * sway) - hold) lean = low, sway = lie, grip = floor_;
    if (v * v + over * over < still * still && lean * lean + sway * sway <= grip * grip * (wakes * wakes)) return 0;
    real carried = 0;
    const real mid = real(0.5) * (high[k] + high[r]);
    if (mid > real(1e-4)) {  // motion is carried with its sand (Stelling and Duinmeijer 2003)
      const real after = at_ + 1 < to ? pace[axis][r + own] : 0, before = at_ > 1 ? pace[axis][k] : 0;
      auto pass = [&](real u, int from, int into) { return u * (u > 0 ? high[from] : high[into]); };
      const real here_ = pass(v, k, r), out = (here_ + (at_ + 1 < to ? pass(after, r, r + own) : 0)) / 2, in = ((at_ > 1 ? pass(before, k - own, k) : 0) + here_) / 2;
      carried = ((out * (out > 0 ? v : after) - in * (in > 0 ? before : v)) - v * (out - in)) / (mid * d) + (over > 0 ? over * (left ? v - pace[axis][r - side] : 0) : over * (right ? pace[axis][r + side] - v : 0)) / d;
    }
    const real push = g * dt / bend, x = v - carried * dt - lean * push, y = over - sway * push, size = sqrt(x * x + y * y);
    const real drag = push * grip;
    const real u = size > drag ? x * (1 - drag / size) : real(0);
    return u != 0 && shut(u > 0 ? r : k, u > 0 ? hk : hr) ? real(0) : u;
  }
  // Sand goes where its speed takes it, and no column gives more than it has; water goes with its sand.
  void run(real dt, const Area& where) {
    const int w = n[0];
    where.each([&](int i, int j) { const int e = i + w * j; take[e] = flow[e] = bring[e] = 0; });
    auto each = [&](auto&& f) { where.each([&](int i, int j) { for (int a = 0; a < 2; a++) { const int r = i + w * j, k = r - (a ? w : 1); const real u = pace[a][r]; if (u != 0) f(u > 0 ? k : r, u > 0 ? r : k, abs(u) * dt / d); } }); };
    each([&](int from, int, real part) { take[from] += part; });
    each([&](int from, int to, real part) { part /= max(take[from], real(1)); const real over = upon(from), has = over > 0 ? over : high[from], level = surface(from); real q = has * part;
      if (above[to] > 0 && level <= above[to]) q = min(q, max(under[to] - high[to], 0) / 4);  // room left beneath the body, shared by four sides
      const real m = high[from] > 0 ? wet[from] * q / high[from] : real(0); flow[from] -= q; flow[to] += q; bring[from] -= m; bring[to] += m; });
    where.each([&](int i, int j) { const int e = i + w * j; high[e] = max(high[e] + flow[e], 0), wet[e] = max(wet[e] + bring[e], 0); });
  }
 protected:
  static Vec3 upright(Vec3 v) { return v * (1 / sqrt(dot(v, v))); }
 private:
  real squeeze = 1;  // share of the weight above that grains press sideways with
  real flow[maxColumns], take[maxColumns], bring[maxColumns], stand[maxColumns], loose[maxColumns], pace[2][maxColumns], next[2][maxColumns], under[maxColumns], above[maxColumns];
  int list[maxColumns];  // pace: through the side before a column, m/s
};

}  // namespace stiff
