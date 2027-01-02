// Loose matter drawn to a point: columns run along rays from it, so a heap has no floor and comes out round. Same laws as for a heap on a floor (heap.hpp): what is steeper than friction can hold runs
// with a speed of its own, what rests costs nothing. A wall or the pull of another mass ends a ray; beyond a shelf it starts again.
#pragma once
#include "heap.hpp"

namespace stiff {

class Orb {
 public:
  static constexpr int N = 40, cells = 6 * N * N, tips = 6 * (N + 1) * (N + 1);
  // --- the net of rays, one for all: a cube blown up to a ball, cells of one angle. Sides of a cell: +p, +q, -p, -q; the one across is `side ^ 2` ---
  struct Net { Vec3 way[cells], along[cells][2]; real solid[cells], angle[cells][4], width[cells][4]; short to[cells][4]; unsigned char back[cells][4]; short round[tips][4]; char rounds[tips]; bool made; };
  static inline Net net = {};
  static constexpr real eighth = real(0.7853981634);
  static real tangent(real a) { return cosine(a - real(1.5707963)) / cosine(a); }
  static real arc(real x) { real a = eighth * x - x * (abs(x) - 1) * (real(0.2447) + real(0.0663) * abs(x)); for (int k = 0; k < 2; k++) a -= (tangent(a) - x) / (1 + x * x); return a; }  // atan for |x| <= 1
  static Vec3 unit(Vec3 v) { return v * (1 / length(v)); }
  static Vec3 place(int face, real p, real q) { const int a = face / 2; Vec3 v; v[a] = face & 1 ? real(-1) : real(1); v[(a + 1) % 3] = tangent((p / N * 2 - 1) * eighth); v[(a + 2) % 3] = tangent((q / N * 2 - 1) * eighth); return unit(v); }
  static int where(Vec3 v, real& p, real& q) {
    int a = 0; for (int k = 1; k < 3; k++) if (abs(v[k]) > abs(v[a])) a = k; const real s = 1 / max(abs(v[a]), real(1e-20));
    p = (arc(clamp(v[(a + 1) % 3] * s, -1, 1)) / eighth + 1) * N / 2; q = (arc(clamp(v[(a + 2) % 3] * s, -1, 1)) / eighth + 1) * N / 2; return a * 2 + (v[a] < 0);
  }
  static int cellAt(Vec3 v) { real p, q; const int f = where(v, p, q); return f * N * N + int(clamp(p, 0, N - real(0.01))) + N * int(clamp(q, 0, N - real(0.01))); }
  static void make() {
    if (net.made) return; net.made = true; real all = 0;
    for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
      const int e = f * N * N + i + N * j; net.way[e] = place(f, i + real(0.5), j + real(0.5)); Vec3 c[4]; for (int k = 0; k < 4; k++) c[k] = place(f, real(i + (k & 1)), real(j + (k >> 1)));
      net.solid[e] = (length(cross(c[1] - c[0], c[2] - c[0])) + length(cross(c[1] - c[3], c[2] - c[3]))) / 2; all += net.solid[e];
      net.width[e][0] = length(c[3] - c[1]); net.width[e][1] = length(c[3] - c[2]); net.width[e][2] = length(c[2] - c[0]); net.width[e][3] = length(c[1] - c[0]); net.along[e][0] = unit(c[1] + c[3] - c[0] - c[2]); net.along[e][1] = unit(c[2] + c[3] - c[0] - c[1]);
      const real step[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; for (int k = 0; k < 4; k++) net.to[e][k] = short(cellAt(place(f, i + real(0.5) + step[k][0], j + real(0.5) + step[k][1])));
    }
    for (int e = 0; e < cells; e++) { net.solid[e] *= real(12.566371) / all; for (int k = 0; k < 4; k++) { const int o = net.to[e][k]; net.angle[e][k] = length(net.way[o] - net.way[e]); for (int m = 0; m < 4; m++) if (net.to[o][m] == e) net.back[e][k] = (unsigned char)m; } }
    for (int f = 0; f < 6; f++) for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
      const int t = f * (N + 1) * (N + 1) + i + (N + 1) * j; net.rounds[t] = 0;
      for (int k = 0; k < 4; k++) { const short o = short(cellAt(place(f, i + (k & 1 ? real(0.3) : real(-0.3)), j + (k & 2 ? real(0.3) : real(-0.3))))); bool had = false; for (int m = 0; m < net.rounds[t]; m++) had |= net.round[t][m] == o; if (!had) net.round[t][int(net.rounds[t]++)] = o; }
    }
  }
  static real cube(real x) { return x * x * x; }
  static real root(real x) { if (x <= real(1e-30)) return 0; double r = exp(log(x) / 3); for (int k = 0; k < 2; k++) r -= (r * r * r - x) / (3 * r * r); return real(r); }

  // --- one heap ---
  bool on = false; Vec3 middle; real gm = 0, core = 0; real slope = real(0.7), density = 1600; int number = 0; bool restless = false, flying = false;
  real bed[cells], roof[cells], high[cells];      // from where and how far a ray is open; how far along it sand lies
  real air[cells], foot[cells], rush[cells];     // sand coming down along the ray: volume, its lower end, speed
  void open(Vec3 at_, real gm_, real core_, real friction, real packed_) { make(); held = false; on = true; middle = at_; gm = gm_; core = core_; slope = friction; density = packed_; for (int e = 0; e < cells; e++) bed[e] = high[e] = air[e] = foot[e] = rush[e] = under[e] = above[e] = 0, speed[e][0] = speed[e][1] = speed[e][2] = speed[e][3] = 0; drift = owed = {}; restless = flying = false; watched = 0; number++; }
  // What of the ray is open. A heap that has a shelf to lie on is not free to move as a whole.
  void stretch(int e, real from, real to) { bed[e] = high[e] = from; roof[e] = max(from, to); held |= from > 0; }
  real room(int e, real from, real to) const { return net.solid[e] * (cube(to) - cube(from)) / 3; }
  double volume() const { double v = 0; if (on) for (int e = 0; e < cells; e++) v += double(net.solid[e]) * (double(cube(high[e])) - cube(bed[e])) / 3 + air[e]; return v; }
  // Smooth over the corners of cells. Of what lies, or of what falls: both ends; where falling sand ends sideways, it comes to an edge.
  void corner(int t, bool falls, real& low, real& top) const {
    low = top = 0; int many = 0; for (int k = 0; k < net.rounds[t]; k++) { const int e = net.round[t][k]; if (falls) { if (air[e] <= 0) continue; low += foot[e]; top += end(e); many++; } else low += bed[e], top += high[e], many++; } if (many) low /= real(many), top /= real(many); if (falls && many < net.rounds[t]) low = top = (low + top) / 2;
  }
  real end(int e) const { return root(cube(foot[e]) + 3 * air[e] / net.solid[e]); }
  real at(Vec3 v) const {  // smooth height in a direction
    real p, q; const int f = where(v, p, q); p = clamp(p, 0, N - real(0.001)); q = clamp(q, 0, N - real(0.001)); const int i = int(p), j = int(q), t = f * (N + 1) * (N + 1) + i + (N + 1) * j; p -= i; q -= j;
    real a, b, c, d, n; corner(t, false, n, a); corner(t + 1, false, n, b); corner(t + N + 1, false, n, c); corner(t + N + 2, false, n, d); return (a * (1 - p) + b * p) * (1 - q) + (c * (1 - p) + d * p) * q;
  }
  // Volume that comes down in this direction within a circle of this radius.
  void sow(Vec3 v, real wide, real much) {
    const int own = cellAt(v); const real r = max(high[own], real(0.005)), spread = max(wide / r, 4 * eighth / N * real(1.1)); real all = 0; const real edge = spread < 2 ? 1 - spread * spread / 2 : real(-1);
    for (int pass = 0; pass < 2; pass++) for (int e = 0; e < cells; e++) if (dot(net.way[e], v) > edge && high[e] < roof[e]) { if (!pass) all += net.solid[e]; else grow(e, much * net.solid[e] / all); }
    if (all <= 0) for (int e = 0; e < cells; e++) if (high[e] < roof[e]) { grow(e, much * net.solid[e]); all += net.solid[e]; if (e == cells - 1) break; }
    restless = true; number++;
  }
  // How far a ray of sight goes before it meets the heap; none - 0.
  real meets(Vec3 from, Vec3 way) const { real t = 0; from = from - middle; for (int k = 0; k < 400; k++) { const Vec3 x = from + way * t; const real r = length(x), over = r - (r > 0 ? at(x * (1 / r)) : real(0)); if (over < real(1e-3)) return t; t += max(over * real(0.5), real(5e-4)); if (t > 20) return 0; } return 0; }
  void grow(int e, real v) { high[e] = max(root(max(cube(high[e]) + 3 * v / net.solid[e], 0)), bed[e]); }
  // A body pushed this much aside: it lies down around as low as it can, no steeper than it rests. free(e): not under the body itself.
  template <class F> void rim(Vec3 v, real radius, real much, F&& free) {
    real low = 1e9f, top = 0; int many = 0; for (int e = 0; e < cells; e++) if (high[e] < roof[e] && free(e)) { const real far = length(net.way[e] - v) * max(high[e], real(0.01)); list[many] = e; drop[many++] = slope * max(far - radius, 0); low = min(low, high[e]); top = max(top, high[e] + slope * far); }
    if (!many) return; auto takes = [&](int k, real level) { const int e = list[k]; const real to = min(level - drop[k], above[e] > 0 ? under[e] : roof[e]); return to > high[e] ? room(e, high[e], to) : real(0); };
    real from = low, to = top + root(much) * 4; double all = 0; for (int k = 0; k < 40; k++) { const real mid = (from + to) / 2; all = 0; for (int m = 0; m < many; m++) all += takes(m, mid); if (all < much) from = mid; else to = mid; }
    all = 0; for (int m = 0; m < many; m++) all += takes(m, to); if (all <= 0) return; for (int m = 0; m < many; m++) if (const real q = takes(m, to); q > 0) grow(list[m], real(q * (much / all))); restless = true; number++;
  }
  // Sand hung on rays: pieces of it, and how far they are on the whole (volume times distance). A ray that only grazes the sand gets less of it than a cell is wide: that is no shape but the net showing, and it goes to the neighbour that has most.
  void hang(const real* lever) {
    flying = true; for (int e = 0; e < cells; e++) if (air[e] > 0) { const real mid = lever[e] / air[e]; drop[e] = air[e] / (net.solid[e] * max(mid * mid, real(1e-5))); foot[e] = clamp(mid - drop[e] / 2, bed[e], max(roof[e] - drop[e], high[e])); } else drop[e] = 0;
    for (int e = 0; e < cells; e++) if (air[e] > 0 && drop[e] < foot[e] * 2 * eighth / N) { int to = -1; for (int s = 0; s < 4; s++) { const int o = net.to[e][s]; if (drop[o] > drop[e] && (to < 0 || drop[o] > drop[to])) to = o; } if (to >= 0) air[to] += air[e], air[e] = foot[e] = drop[e] = 0; }
  }
  void clear() { for (int e = 0; e < cells; e++) under[e] = above[e] = 0; }
  void cover(int e, real low, real top) { if (high[e] <= top) under[e] = max(low, 0), above[e] = top; }

  // pull(x) is the pull at a place in the room.
  template <class Pull> void live(real dt, Pull&& pull) {
    if (!on) return;
    if (flying) {
      flying = false; number++;
      for (int e = 0; e < cells; e++) if (air[e] > 0) { const real g = -dot(pull(middle + net.way[e] * max(foot[e], real(1e-3))), net.way[e]); rush[e] += max(g, 0) * dt; foot[e] -= rush[e] * dt; if (foot[e] <= high[e]) { grow(e, air[e]); air[e] = rush[e] = 0; restless = true; } else flying = true; }
    }
    if (!restless) { watched = 0; return; }
    if (watched <= 0) for (int e = 0; e < cells; e++) was[e] = high[e];
    watched += dt; number++; for (int e = 0; e < cells; e++) weight[e] = pull(middle + net.way[e] * max(high[e], real(1e-3)));
    if (!held) shift(dt); real left = dt; int turns = 0;
    while (left > 0 && turns++ < 40) { const real step = min(left, stride()); left -= step; run(step); }
    if (watched < Heap::lull) return; watched = 0; real most = 0; for (int e = 0; e < cells; e++) most = max(most, abs(high[e] - was[e]));
    if (most < 2 * Heap::film && length(drift) < 4 * Heap::still) { restless = false; drift = {}; for (int e = 0; e < cells; e++) for (real& u : speed[e]) u = 0; }
  }

 private:
  // Nothing holds such a heap but the pull itself, so it cannot lie aside of the point: what all its sand is drawn with to this point moves it as a whole. Grains rub, so it does not swing: it comes to the middle the shortest way.
  void shift(real dt) {
    Vec3 force; double mass = 0, far = 0; real g = 0; for (int e = 0; e < cells; e++) { const real v = net.solid[e] * cube(high[e]) / 3; if (v <= 0) continue; const real q = gm * high[e] / cube(max(high[e], core)); force += net.way[e] * (-q * v * real(0.75)); mass += v; far += v * high[e]; g += q * v; }  // inside a ball the pull grows as the distance: three quarters of that at its skin on average
    if (mass <= 0) return; force = force * real(1 / mass); g /= real(mass); const real wide = real(far / mass); if (g <= 0) return; const real calm = 2 * sqrt(g / max(wide, real(1e-3)));
    if (length(force) < true_ * g && length(drift) < Heap::still) { drift = {}; return; }  // near enough to the middle
    drift = (drift + force * dt) * (1 / (1 + calm * dt)); owed += drift * dt; if (length(owed) < wide * 2 * eighth / N / 2) return;  // by half a cell at once: every move smooths the heap a little
    const Vec3 move = owed; owed = {};
    for (int e = 0; e < cells; e++) { const Vec3 w = net.way[e]; const real r = high[e]; Vec3 x = w * max(r, real(1e-4)) - move; const real there = at(unit(x)), on_ = dot(move, w); drop[e] = clamp(on_ + sqrt(max(there * there - dot(move, move) + on_ * on_, 0)), 0, roof[e]); if (above[e] > 0) drop[e] = min(drop[e], max(under[e], r)); }
    double now = 0, open_ = 0; for (int e = 0; e < cells; e++) { const double v = double(net.solid[e]) * cube(drop[e]) / 3; now += v; if (drop[e] < roof[e] && drop[e] > 0 && above[e] <= 0) open_ += v; }
    if (open_ <= 0) return; const real fit = real(1 + (mass - now) / open_); if (fit < real(0.5)) return; for (int e = 0; e < cells; e++) { high[e] = drop[e]; if (drop[e] < roof[e] && drop[e] > 0 && above[e] <= 0) high[e] = root(cube(drop[e]) * fit); }
  }
  real stride() const { real s = 1; for (int e = 0; e < cells; e++) if (high[e] - bed[e] > Heap::speck) { real u = 0; for (real q : speed[e]) u = max(u, abs(q)); s = min(s, real(0.3) * max(high[e], real(0.01)) * 2 * eighth / N / (sqrt(length(weight[e]) * high[e]) + u + real(1e-6))); } return max(s, real(2e-4)); }
  real seen(int e, real own) const { if (own < bed[e] && lies(e) < Heap::film) return own; const real most = above[e] > 0 ? under[e] : roof[e]; return own > high[e] && high[e] >= most - Heap::film && (above[e] <= 0 || own <= above[e]) ? own : high[e]; }
  real lies(int e) const { return high[e] - bed[e]; }
  void run(real dt) {
    // What every cell has on the whole: how the surface leans and where its sand goes.
    for (int e = 0; e < cells; e++) for (int a = 0; a < 2; a++) { const int p = net.to[e][a], q = net.to[e][a ^ 2]; lean[e][a] = (seen(p, high[e]) - seen(q, high[e])) / (max(high[e], real(0.002)) * (net.angle[e][a] + net.angle[e][a ^ 2])); goes[e][a] = (speed[e][a] - speed[e][a ^ 2]) / 2; }
    for (int e = 0; e < cells; e++) for (int s = 0; s < 4; s++) { const int o = net.to[e][s]; if (o < e) continue; const real u = hurry(e, s, o, dt); next[e][s] = u; next[o][net.back[e][s]] = -u; }
    for (int e = 0; e < cells; e++) { gain[e] = 0; real out = 0; for (int s = 0; s < 4; s++) { speed[e][s] = next[e][s]; if (speed[e][s] > 0) out += speed[e][s] * net.width[e][s]; } give[e] = min(1, net.solid[e] * high[e] * real(0.9) / max(out * dt, real(1e-20))); }  // no cell gives more than it has
    for (int e = 0; e < cells; e++) for (int s = 0; s < 4; s++) if (speed[e][s] > 0) {  // the sand turns about the point as a wedge: the deeper, the slower
      const int o = net.to[e][s]; const real under_ = max(bed[e], min(bed[o], high[e])); const real wants = speed[e][s] * net.width[e][s] * (cube(high[e]) - cube(under_)) / max(high[e], Heap::speck) * dt / 3; real v = wants * give[e]; const real most = above[o] > 0 ? under[o] : roof[o]; v = min(v, most > high[o] ? room(o, high[o], most) / 4 : above[o] > 0 && high[e] > above[o] ? v : real(0)); gain[e] -= v; gain[o] += v; if (v < wants) speed[e][s] *= v / wants, speed[o][net.back[e][s]] = -speed[e][s];  // what is not let through has hit something and stopped
    }
    for (int e = 0; e < cells; e++) if (gain[e] != 0) grow(e, gain[e]);
  }
  // Speed through a side a step later: as Heap::hurry, on the ball.
  real hurry(int k, int s, int r, real dt) const {
    const real hk = high[k], hr = high[r]; if (max(lies(k), lies(r)) < Heap::speck) return 0; const real v = speed[k][s], far = net.angle[k][s] * max((hk + hr) / 2, real(0.002)); const int across = s ^ 2, beyond = net.back[k][s] ^ 2;
    const Vec3 n = unit(net.way[r] - net.way[k]), up = unit(net.way[r] + net.way[k]), side = cross(up, n), pull = (weight[k] + weight[r]) * real(0.5); const real g = -dot(pull, up); if (g <= 0) return 0;
    auto cast = [&](const real (&q)[cells][2]) { Vec3 w; for (int a = 0; a < 2; a++) w += net.along[k][a] * (q[k][a] / 2) + net.along[r][a] * (q[r][a] / 2); return dot(w, side); };
    const real steep = (seen(r, hk) - seen(k, hr)) / far - dot(pull, n) / g, tilt = cast(lean) - dot(pull, side) / g, over = cast(goes), fast = v * v + over * over;
    const real stays = fast == 0 ? Heap::wakes : fast < Heap::still * Heap::still ? (1 + Heap::wakes) / 2 : real(0); if (stays > 0 && steep * steep + tilt * tilt <= slope * slope * stays * stays) return 0;
    const real before = -speed[k][across], after = speed[r][beyond], in = max(before, 0) / far, out = max(-after, 0) / far, carried = (in * (v - before) + out * (v - after)) / max((in + out) * dt, 1);
    const real push = g * dt / sqrt(1 + steep * steep + tilt * tilt), x = v - carried * dt - steep * push, y = over - tilt * push, size = sqrt(x * x + y * y), drag = push * slope, u = size > drag ? x * (1 - drag / size) : real(0);
    return abs(u) < real(1e-6) || (u > 0 ? lies(k) : lies(r)) < Heap::film ? real(0) : u;
  }
  static constexpr real true_ = real(0.02);  // share of the pull that may be left over: how exact the middle is
  bool held = false; Vec3 drift, owed; real under[cells], above[cells], speed[cells][4], next[cells][4], lean[cells][2], goes[cells][2], gain[cells], give[cells], was[cells], drop[cells], watched = 0; Vec3 weight[cells]; int list[cells];
};

}  // namespace stiff
