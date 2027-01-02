// Loose matter at rest: a heap is one body of heights, not a crowd of grains. Only what flies is grains; what comes to rest joins
// the heap again (a still and a moving phase, Bouchaud et al. 1994). All it knows of a substance is friction and density.
#pragma once
#include "math.hpp"

namespace stiff {

// Where the map of heights lies: columns go along `up`, against the pull; i runs along `right`, j along `fore`.
struct Lie {
  Vec3 from = {0, 0, 0}, right = {1, 0, 0}, up = {0, 1, 0}, fore = {0, 0, 1};
  Vec3 turn(Vec3 v) const { return {dot(v, right), dot(v, up), dot(v, fore)}; }
  Vec3 in(Vec3 x) const { return turn(x - from); }
  Vec3 back(Vec3 v) const { return right * v.x + up * v.y + fore * v.z; }
  Vec3 out(Vec3 x) const { return from + back(x); }
};

class Heap {
 public:
  static constexpr int maxColumns = 40000;
  static constexpr real packed = real(0.6);  // share of a heap that is matter, the rest is air between grains
  int n[2] = {0, 0}, stuff = -1;
  real d = real(0.01), slope = real(0.6), smooth = real(0.6), density = 1600;  // smooth: friction on the floor under it; density of the heap, air included
  bool flies = true;  // whether a blow throws grains into the air; if not, all of them go to the rim
  Lie lie;
  real floor[maxColumns], roof[maxColumns];  // where a column begins and ends, m along `up`: what bears it may be a floor, a wall, a corner, a shelf
  bool none[maxColumns];  // no such column here
  real air[maxColumns], foot[maxColumns], rush = 0;  // sand that lost its support: how much, where its lower end is, how fast all of it falls
  bool flying = false;
  real wide[maxColumns];  // where there is no support under a column: how wide the gap is, m (four areas by the edge around); elsewhere 0
  int mouth[maxColumns];  // one number for all columns of one gap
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
    for (int e = 0; e < n[0] * n[1]; e++) high[e] = wet[e] = wide[e] = pace[0][e] = pace[1][e] = under[e] = above[e] = floor[e] = air[e] = 0, roof[e] = 1e9f, none[e] = false;
    lie = {}; rush = 0; flying = false; number++;
  }
  // An empty column that is not there: a map is laid anew from these.
  void blank(int e) { high[e] = wet[e] = wide[e] = pace[0][e] = pace[1][e] = under[e] = above[e] = floor[e] = air[e] = 0; roof[e] = 1e9f; none[e] = true; }
  real top(int e) const { return above[e]; }  // of the body in this column
  bool here() const { return stuff >= 0; }
  int column(real x, real z) const { return int(clamp(x / d, 0, real(n[0]) - real(0.5))) + n[0] * int(clamp(z / d, 0, real(n[1]) - real(0.5))); }
  // Height of what bears at a place: under a body, the sand beneath it.
  real at(real x, real z) const {
    const real p = clamp(x / d - real(0.5), 0, real(n[0]) - real(1.001)), q = clamp(z / d - real(0.5), 0, real(n[1]) - real(1.001));
    const int i = int(p), j = int(q), e = i + n[0] * j;
    const real s = p - real(i), t = q - real(j);
    real sum = 0, all = 0; const int to[4] = {e, e + 1, e + n[0], e + n[0] + 1}; const real part[4] = {(1 - s) * (1 - t), s * (1 - t), (1 - s) * t, s * t};
    for (int k = 0; k < 4; k++) if (!none[to[k]]) all += part[k], sum += part[k] * (floor[to[k]] + beneath(to[k]));
    return all > real(1e-3) ? sum / all : real(-1e9);
  }
  Vec3 normal(real x, real z) const { return upright(Vec3{at(x - d, z) - at(x + d, z), 2 * d, at(x, z - d) - at(x, z + d)}); }
  real volume() const { real v = 0; for (int e = 0; e < n[0] * n[1]; e++) v += high[e] + air[e]; return v * d * d; }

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
      const real u = (i + real(0.5)) * d - x, w = (j + real(0.5)) * d - z; if (u * u + w * w > radius * radius || none[i + n[0] * j]) continue;
      if (pass) high[i + n[0] * j] += v / (real(many) * d * d); else many++;
    }
    if (!many) add(x, z, v);
    restless = true; number++;
  }
  // Sand a body of this radius has pushed out from under itself lies down around it as low as it can: a ring with the slope of rest outside, no higher than its volume needs.
  // free(x, z) says whether a column is not this body's own.
  template <class F> void rim(real x, real z, real radius, real v, F&& free) {
    const real need = v / (d * d);
    for (real far = 2 * radius + 4 * d;; far *= 2) {
      const int a0 = side((x - far) / d, 0), a1 = side((x + far) / d, 0), c0 = side((z - far) / d, 1), c1 = side((z + far) / d, 1); int many = 0; real low = 1e9f, top = 0;
      for (int j = c0; j <= c1; j++) for (int i = a0; i <= a1; i++) {
        const real u = (i + real(0.5)) * d - x, w = (j + real(0.5)) * d - z, r = sqrt(u * u + w * w); const int e = i + n[0] * j; if (r > far || none[e] || !free(u + x, w + z)) continue;
        list[many] = e; drop[many++] = slope * max(r - radius, 0); low = min(low, level(e)); top = max(top, level(e) + slope * r);
      }
      const bool all = !a0 && !c0 && a1 == n[0] - 1 && c1 == n[1] - 1;
      auto room = [&](int k, real level) { const int e = list[k]; const real to = level - drop[k] - floor[e]; return above[e] <= 0 ? max(to - high[e], 0) : to <= above[e] ? max(min(to, under[e]) - high[e], 0) : max(under[e] + to - above[e] - high[e], 0); };
      auto takes = [&](real level) { real sum = 0; for (int k = 0; k < many; k++) sum += room(k, level); return sum; };
      if (!all && (!many || takes(low + slope * (far - radius)) < need)) continue;  // the ring would reach beyond: look wider
      real from = low, to = top + need; for (int k = 0; k < 40; k++) { const real mid = (from + to) / 2; if (takes(mid) < need) from = mid; else to = mid; }
      const real whole = takes(to); if (whole <= 0) { add(x, z, v); return; }
      for (int k = 0; k < many; k++) drop[k] = room(k, to);
      for (int k = 0; k < many; k++) high[list[k]] += drop[k] * (need / whole);
      return;
    }
  }
  // How far a ray goes before it meets the heap or the floor under it; none - 0.
  real meets(Vec3 from, Vec3 way) const {  // both as the map lies
    real t = 0; const real step = d / 2;
    for (int k = 0; k < 4000; k++, t += step) { const Vec3 x = from + way * t; const bool over = x.x >= 0 && x.z >= 0 && x.x <= n[0] * d && x.z <= n[1] * d; if (over && lies(x.x, x.z) && x.y <= level(column(x.x, x.z)) && x.y > floor[column(x.x, x.z)] - step) return t; }
    return 0;
  }
  // Columns marked with wide = -1 have no support: each gap is measured whole.
  void gaps() {
    const int w = n[0], l = n[1];
    for (int s = 0; s < w * l; s++) if (wide[s] == -1) {
      int many = 0, edge = 0; list[many++] = s; wide[s] = -2;
      for (int k = 0; k < many; k++) { const int e = list[k], i = e % w, j = e / w; const int to[4] = {i ? e - 1 : -1, i + 1 < w ? e + 1 : -1, j ? e - w : -1, j + 1 < l ? e + w : -1}; for (int q : to) if (q < 0 || wide[q] == 0) edge++; else if (wide[q] == -1) wide[q] = -2, list[many++] = q; }
      for (int k = 0; k < many; k++) wide[list[k]] = 4 * d * many / edge, mouth[list[k]] = s;
    }
  }
  // What hangs in the air falls, all with one speed; what has come down lies.
  void drop_(real dt, real g) {
    if (!flying) return; rush += g * dt; flying = false;
    for (int e = 0; e < n[0] * n[1]; e++) if (air[e] > 0) { foot[e] -= rush * dt; if (foot[e] <= level(e)) high[e] += air[e], air[e] = 0, restless = true; else flying = true; }
    if (!flying) rush = 0; number++;
  }
  // Is there anything to lie on at this place: a support or sand over a gap.
  bool lies(real x, real z) const { const int e = column(x, z); return !none[e] && (wide[e] == 0 || high[e] > speck); }
  // What falls through the gaps. Grains pass at a speed set by the width alone, however much lies above: an arch over the gap carries the rest (Beverloo 1961, by Mankoc et al. 2007).
  static constexpr real passes = real(0.58) * 4 / real(3.14159265), narrows = real(1.4);
  template <class F> void drain(real dt, real g, F&& fell) {  // fell(column, volume, speed)
    for (int e = 0; e < n[0] * n[1]; e++) if (wide[e] > 0 && high[e] > film) {
      const real free = max(1 - narrows * coarse / wide[e], 0), v = passes * sqrt(g * wide[e]), q = min(high[e], v * free * free * sqrt(free) * dt); if (q <= 0) continue;
      wet[e] *= 1 - q / high[e]; high[e] -= q; restless = true; number++; fell(e, q * d * d, v);
    }
  }
  // How fast sand comes into a column from the sides, along the map.
  real enters(int e, int axis) const { const int i = axis ? e / n[0] : e % n[0]; const real far = i + 1 < n[axis] ? pace[axis][e + (axis ? n[0] : 1)] : real(0); return max(pace[axis][e], 0) + min(far, 0); }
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
// Told from below upwards: one that lies on another holds the whole height with it; one still above the sand holds nothing.
  void cover(int e, real low, real top) { if (above[e] > 0) { if (low <= above[e] + d) above[e] = max(above[e], top); } else if (low <= high[e] + d) under[e] = low, above[e] = top, covered = true; }
  real upon(int e) const { const real q = high[e] - under[e]; return above[e] > 0 && q > speck ? q : real(0); }
  real beneath(int e) const { return high[e] - upon(e); }
  real moves(int e) const { const real q = upon(e); return q > 0 ? q : high[e]; }  // what of it can run: over a body only what lies on it
  real surface(int e) const { const real q = upon(e); return q > 0 ? above[e] + q : high[e]; }

  real level(int e) const { return floor[e] + surface(e); }

  // A slope starts to run a degree or two steeper than it stops at, so heaps go in separate slides and come to real rest (Jaeger, Liu and Nagel 1989, from memory).
  static constexpr real still = real(1e-3);  // m/s: a layer that creeps less than its own grain in a second has stopped
  static constexpr real lull = real(0.5);    // s
  static constexpr real film = real(1e-4);   // m: a layer thinner than the finest sand does not run, it is dust on what it lies
  static constexpr real speck = real(1e-5);  // m: a layer this thin is no layer
  static constexpr real wakes = real(1.05);

  // The moving layer: where a side is steeper than friction can hold, sand runs down it with a speed of its own and dry friction stops it (Savage and Hutter 1989).
  // So a column falls down and runs out as in experiments (docs/models/slide.cpp), and a heap at rest costs nothing. pull is the gravity here, as it lies to the floor: what goes along the
  // floor drives sand down a tilted one.
  void slide(real dt, Vec3 pull) {
    const real g = -pull.y; if (!restless) { watched = 0; return; } if (g <= 0) return;
    if (watched <= 0) for (int e = 0; e < n[0] * n[1]; e++) was[e] = high[e];
    watched += dt;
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
    if (watched < lull) return;
    // As with bodies: a shape that has not changed by a grain of dust for so long is at rest.
    watched = 0; real most = 0; for (int e = 0; e < n[0] * n[1]; e++) most = max(most, abs(high[e] - was[e]));
    if (most < film) { restless = false; for (int e = 0; e < n[0] * n[1]; e++) pace[0][e] = pace[1][e] = 0; }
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
    if (above[e] <= 0 || high[e] < under[e] - film || high[e] > under[e] + speck) return level(e);
    own -= floor[e]; return floor[e] + (own > above[e] ? above[e] : own > under[e] ? own : high[e]);
  }
  bool shut(int e, real own) const { return above[e] > 0 && own - floor[e] <= above[e] && high[e] >= under[e] - film; }
  // What pushes a whole depth down a floor of this slope when it grows thicker by `more` along the way. At rest grains press sideways as rest needs, within what Rankine lets them;
  // on the move as weakly as they can, unless they must hold up what comes down behind them.
  real thrust(real fall, real more, bool rests) const {
    const real weak = fall + squeeze * more; if (!rests) return fall * more < 0 ? fall + more : weak; const real strong = fall + more / squeeze; return weak * strong <= 0 ? 0 : abs(weak) < abs(strong) ? weak : strong;
  }
  // Slope of what carries the sand from one column to the next: of the floor where the layer is thin, of sand at rest where it is deep.
  real bed(int a, int b) const { const real h = real(0.5) * (high[a] + high[b]), deep = h / (h + 4 * d); return (floor[b] - floor[a] + deep * (high[b] - high[a])) / d; }
  static real turned(real a, real b) { return max((1 + a * b) / sqrt((1 + a * a) * (1 + b * b)), 0); }
  // Speed through the side between column (i, j) and the one before it along `axis`, a step later: carried motion, the slope, then friction.
  real hurry(int axis, int i, int j, real dt, real g, real down, real aside) const {
    const int w = n[0], l = n[1], own = axis ? w : 1, side = axis ? 1 : w, r = i + w * j, k = r - own, at_ = axis ? j : i, to = axis ? l : w, cross = axis ? i : j, far = axis ? w : l;
    const real v = pace[axis][r], hk = level(k), hr = level(r), sk = seen(k, hr), sr = seen(r, hk);
    if (none[k] || none[r] || max(high[k], high[r]) < real(1e-5)) return 0;
    const bool left = cross > 0 && !none[k - side] && !none[r - side], right = cross + 1 < far && !none[k + side] && !none[r + side];
    // a heap nobody moves is asked only whether it stands
    const real across_ = d * (left && right ? 4 : 2), fall = (floor[r] - floor[k]) / d, roll = ((right ? floor[k + side] + floor[r + side] : floor[k] + floor[r]) - (left ? floor[k - side] + floor[r - side] : floor[k] + floor[r])) / across_;
    const real steep = (sr - sk) / d, tilt = ((right ? seen(k + side, hk) + seen(r + side, hr) : hk + hr) - (left ? seen(k - side, hk) + seen(r - side, hr) : hk + hr)) / (d * (left && right ? 4 : 2));
    const real bend = sqrt((1 + steep * steep + tilt * tilt) * (1 + fall * fall + roll * roll)), mid = real(0.5) * (moves(k) + moves(r)), beside = (left ? 0 : 1) + (right ? 0 : 1);
    const real walls = beside * smooth * squeeze * mid / (2 * d);  // rubs on a wall beside it: grains press sideways over the whole depth (Janssen)
    const real hold = slope * min(loose[k], loose[r]) + min(stand[k], stand[r]) / d + walls;
    const real* q = pace[1 - axis]; const real over = real(0.25) * (q[k] + q[r] + (right ? q[k + side] + q[r + side] : 0));
    // Either the surface runs over sand at rest, or the whole depth slides on the floor: then the slope pushes only as hard as grains press sideways (Rankine).
    // What is furthest from rest happens.
    real lean = steep - down / g, sway = tilt - aside / g, grip = hold;
    const real fast = v * v + over * over; const bool rests = fast < still * still;
    const real low = thrust(fall - down / g, steep - fall, rests), lie_ = thrust(roll - aside / g, tilt - roll, rests), floor_ = min(slope, smooth) * min(loose[k], loose[r]) + walls;
    if (sqrt(low * low + lie_ * lie_) - floor_ > sqrt(lean * lean + sway * sway) - hold) lean = low, sway = lie_, grip = floor_;
    const real stays = fast == 0 ? wakes : fast < still * still ? (1 + wakes) / 2 : real(0);  // what has just started is let go on; what only creeps stops before it gets down to the angle of rest
    if (stays > 0 && lean * lean + sway * sway <= grip * grip * (stays * stays)) return 0;
    real carried = 0;
    if (mid > speck) {  // motion is carried with its sand (Stelling and Duinmeijer 2003): what comes in brings its own speed, and never more than there is to mix with
      auto pass = [&](real u, int from, int into) { return u * (u > 0 ? moves(from) : moves(into)); };
      const real after = at_ + 1 < to ? pace[axis][r + own] : 0, before = at_ > 1 ? pace[axis][k] : 0, here_ = pass(v, k, r);
      const real back_ = max(-(here_ + (at_ + 1 < to ? pass(after, r, r + own) : 0)) / 2, 0) / (mid * d), ahead = max(((at_ > 1 ? pass(before, k - own, k) : 0) + here_) / 2, 0) / (mid * d), one = left ? (max(q[k], 0) * moves(k - side) + max(q[r], 0) * moves(r - side)) / (2 * mid * d) : real(0), two = right ? (max(-q[k + side], 0) * moves(k + side) + max(-q[r + side], 0) * moves(r + side)) / (2 * mid * d) : real(0), all = back_ + ahead + one + two;
      // Where the floor bends, it takes from the blow all that went into it: after a right angle nothing is left.
      const real on = at_ + 1 < to ? bed(r, r + own) : fall, from_ = at_ > 1 ? bed(k - own, k) : fall, here_bed = bed(k, r);
      carried = (back_ * (v - after * turned(on, here_bed)) + ahead * (v - before * turned(from_, here_bed)) + (left ? one * (v - pace[axis][r - side]) : real(0)) + (right ? two * (v - pace[axis][r + side]) : real(0))) / max(all * dt, 1);
    }
    const real push = g * dt / bend, x = v - carried * dt - lean * push, y = over - sway * push, size = sqrt(x * x + y * y);
    const real drag = push * grip;
    const real u = size > drag ? x * (1 - drag / size) : real(0);
    return abs(u) < real(1e-6) || moves(u > 0 ? k : r) < film || shut(u > 0 ? r : k, u > 0 ? hk : hr) ? real(0) : u;
  }
  // Sand goes where its speed takes it, and no column gives more than it has; water goes with its sand.
  void run(real dt, const Area& where) {
    const int w = n[0];
    where.each([&](int i, int j) { const int e = i + w * j; take[e] = flow[e] = bring[e] = 0; });
    auto each = [&](auto&& f) { where.each([&](int i, int j) { for (int a = 0; a < 2; a++) { const int r = i + w * j, k = r - (a ? w : 1); const real u = pace[a][r]; if (u != 0) f(u > 0 ? k : r, u > 0 ? r : k, abs(u) * dt / d); } }); };
    each([&](int from, int, real part) { take[from] += part; });
    each([&](int from, int to, real part) { part /= max(take[from], real(1)); const real from_ = level(from) - floor[to]; real q = moves(from) * part;
      if (above[to] > 0 && from_ <= above[to]) q = min(q, max(under[to] - high[to], 0) / 4);  // room left beneath the body, shared by four sides
      q = min(q, max(roof[to] - level(to), 0) / 4);
      const real m = high[from] > 0 ? wet[from] * q / high[from] : real(0); flow[from] -= q; flow[to] += q; bring[from] -= m; bring[to] += m; });
    where.each([&](int i, int j) { const int e = i + w * j; high[e] = max(high[e] + flow[e], 0), wet[e] = max(wet[e] + bring[e], 0); });
  }
 protected:
  static Vec3 upright(Vec3 v) { return v * (1 / sqrt(dot(v, v))); }
 private:
  real squeeze = 1;  // share of the weight above that grains press sideways with
  real flow[maxColumns], take[maxColumns], bring[maxColumns], stand[maxColumns], loose[maxColumns], pace[2][maxColumns], next[2][maxColumns], under[maxColumns], above[maxColumns];
  real was[maxColumns], watched = 0;  // the shape half a second ago, and since when
  int list[maxColumns]; real drop[maxColumns];
  int side(real q, int a) const { return int(clamp(q, 0, real(n[a] - 1))); }  // pace: through the side before a column, m/s
};

}  // namespace stiff
