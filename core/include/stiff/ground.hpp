// What loose matter can lie on in a room, whichever way it is pulled. A column along the pull meets walls and shelves, and every stretch of it that is free is a place for sand.
// Stretches that open into one another make one ground, and each ground keeps a heap of its own. Where a ground has no support and the stretch goes on below it, there is a gap.
#pragma once
#include "heap.hpp"

namespace stiff {

class Ground {
 public:
  static constexpr int grounds = 3, blocks = 16, deepest = 4;  // stretches in one column
  struct Block { Vec3 low, high; } block[blocks];
  int many = 0;
  void clear() { many = 0; }
  bool add(Vec3 low, Vec3 high) { if (many == blocks) return false; block[many++] = {low, high}; return true; }

  // The map across the pull. Straight along an axis it is laid along the walls, so nothing of them is cut in steps.
  static Lie lie(Vec3 up, Vec3 size) {
    Lie q; q.up = up; const Vec3 axes[3] = {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}}; int best = 0; for (int k = 1; k < 3; k++) if (abs(dot(axes[k], up)) < abs(dot(axes[best], up)) - real(1e-4)) best = k;
    const Vec3 a = axes[best] - up * dot(axes[best], up); q.right = a * (1 / length(a)); q.fore = cross(q.right, up);
    Vec3 low = {1e9f, 1e9f, 1e9f}; for (int k = 0; k < 8; k++) { const Vec3 x = q.turn(Vec3{k & 1 ? size.x : 0, k & 2 ? size.y : 0, k & 4 ? size.z : 0}); low = {min(low.x, x.x), min(low.y, x.y), min(low.z, x.z)}; }
    q.from = q.back(low); return q;
  }
  // Lays the map for this pull and hands every heap its ground. What they held must have been taken out before.
  void lay(Heap* const* heap, const Lie& q, Vec3 size, real finest) {
    Vec3 far = {0, 0, 0}; for (int k = 0; k < 8; k++) { const Vec3 x = q.in(Vec3{k & 1 ? size.x : 0, k & 2 ? size.y : 0, k & 4 ? size.z : 0}); far = {max(far.x, x.x), max(far.y, x.y), max(far.z, x.z)}; }
    const real d = max(finest, sqrt(far.x * far.z / (Heap::maxColumns - 800))); const int w = int(far.x / d + real(0.5)), l = int(far.z / d + real(0.5)), all = w * l;
    thin = d; for (int e = 0; e < all; e++) { first[e] = 0; slice(q, size, (e % w + real(0.5)) * d, (e / w + real(0.5)) * d, e); }
    for (int g = 0; g < grounds; g++) { Heap& h = *heap[g]; h.lie = q; h.d = d; h.n[0] = w; h.n[1] = l; h.covered = false; for (int e = 0; e < all; e++) h.blank(e); }
    for (int e = 0; e < all; e++) for (int k = 0; k < first[e]; k++) whose[e][k] = -1;
    int next = 0;
    for (int k = 0; k < deepest; k++) for (int e = 0; e < all; e++) if (k < first[e] && whose[e][k] < 0) {  // one ground at a time
      const int mine = next++; int count = 0; list[count++] = e * deepest + k; whose[e][k] = mine; bool taken[grounds] = {};
      for (int c = 0; c < count; c++) {
        const int a = list[c] / deepest, s = list[c] % deepest;
        for (int g = 0; g < grounds; g++) taken[g] |= !heap[g]->none[a];
        around(a, w, l, [&](int b) { const int t = open(a, s, b); if (t >= 0 && open(b, t, a) == s && whose[b][t] < 0) whose[b][t] = mine, list[count++] = b * deepest + t; for (int g = 0; g < grounds; g++) taken[g] |= !heap[g]->none[b]; });
      }
      int g = 0; while (g < grounds && taken[g]) g++; if (g == grounds) continue;  // more nooks than heaps: nothing will lie in this one
      for (int c = 0; c < count; c++) { const int a = list[c] / deepest, s = list[c] % deepest; heap[g]->none[a] = false; heap[g]->floor[a] = low[a][s]; heap[g]->roof[a] = high[a][s]; }
    }
    for (int g = 0; g < grounds; g++) { Heap& h = *heap[g]; int count = 0;
      for (int e = 0; e < all; e++) if (!h.none[e]) list[count++] = e;
      // The support goes on over the gap in thought, as sloped as beside it: what reaches higher than that is open from both sides.
      const int firm = count; auto steps = [&](int a, int step, bool back, bool on) { const bool p = back && !h.none[a - step], q = on && !h.none[a + step]; return q ? h.floor[a + step] - h.floor[a] : p ? h.floor[a] - h.floor[a - step] : real(0); };
      for (int c = 0; c < firm; c++) { const int a = list[c]; lean[a][0] = steps(a, 1, a % w > 0, a % w + 1 < w); lean[a][1] = steps(a, w, a >= w, a + w < all); }
      for (int c = 0; c < count; c++) { const int a = list[c]; around(a, w, l, [&](int b) {
        if (!h.none[b]) return; const real z = h.floor[a] + (b == a + 1 ? lean[a][0] : b == a - 1 ? -lean[a][0] : b == a + w ? lean[a][1] : -lean[a][1]);
        for (int t = 0; t < first[b]; t++) if (low[b][t] < z - d / 8 && high[b][t] > z + d) { h.none[b] = false; h.floor[b] = z; h.roof[b] = high[b][t]; h.wide[b] = -1; lean[b][0] = lean[a][0]; lean[b][1] = lean[a][1]; list[count++] = b; return; } }); }
      h.gaps(); h.number++;
    }
  }

 private:
  template <class F> static void around(int e, int w, int l, F&& f) { const int i = e % w, j = e / w; if (i) f(e - 1); if (i + 1 < w) f(e + 1); if (j) f(e - w); if (j + 1 < l) f(e + w); }
  // The lowest stretch of column b that this stretch of column a opens into.
  int open(int a, int s, int b) const { for (int t = 0; t < first[b]; t++) if (min(high[a][s], high[b][t]) - max(low[a][s], low[b][t]) > slit) return t; return -1; }
  static constexpr real slit = real(1e-3);  // m: nothing passes a crack this thin
  // The part of a line inside a box.
  static bool within(Vec3 x, Vec3 way, Vec3 low, Vec3 high, real& from, real& to) {
    from = -1e9f; to = 1e9f;
    for (int a = 0; a < 3; a++) { if (abs(way[a]) < real(1e-5)) { if (x[a] < low[a] || x[a] > high[a]) return false; continue; } const real p = (low[a] - x[a]) / way[a], q = (high[a] - x[a]) / way[a]; from = max(from, min(p, q)); to = min(to, max(p, q)); }
    return to > from;
  }
  void slice(const Lie& q, Vec3 size, real u, real v, int e) {
    const Vec3 x = q.out({u, 0, v}); real from, to; if (!within(x, q.up, {0, 0, 0}, size, from, to)) return;
    low[e][0] = from; high[e][0] = to; int& n = first[e]; n = 1;
    for (int b = 0; b < many; b++) { real p, r; if (!within(x, q.up, block[b].low, block[b].high, p, r)) continue;
      for (int k = 0; k < n; k++) if (p < high[e][k] && r > low[e][k]) {
        const real end = high[e][k]; const bool under = p > low[e][k] + slit, over = r < end - slit;
        if (under) high[e][k] = p; else if (over) { low[e][k] = r; continue; } else { for (int m = k; m + 1 < n; m++) low[e][m] = low[e][m + 1], high[e][m] = high[e][m + 1]; n--; k--; continue; }
        if (over && n < deepest) { for (int m = n; m > k + 1; m--) low[e][m] = low[e][m - 1], high[e][m] = high[e][m - 1]; low[e][k + 1] = r; high[e][k + 1] = end; n++; k++; }
      }
    }
    for (int k = 0; k < n; k++) if (high[e][k] - low[e][k] < thin) { for (int m = k; m + 1 < n; m++) low[e][m] = low[e][m + 1], high[e][m] = high[e][m + 1]; n--; k--; }  // a corner cut by the map: no place for sand
  }
  real thin = 0;  // m: as wide as a column
  real low[Heap::maxColumns][deepest], high[Heap::maxColumns][deepest]; real lean[Heap::maxColumns][2]; int first[Heap::maxColumns], whose[Heap::maxColumns][deepest], list[Heap::maxColumns * deepest];
};

// Sand moved from one map to another: it stays where it was, and what nothing holds any longer hangs in the air.
class Moving {
 public:
  struct Grain { Vec3 x; real v; };
  // Every heap gives away what it has, in pieces no larger than a column is wide: give(place in the room, volume).
  template <class F> static void take(const Heap& h, F&& give) {
    const real d = h.d;
    for (int e = 0; e < h.n[0] * h.n[1]; e++) if (!h.none[e]) {
      auto part = [&](real from, real much) { if (much <= 0) return; const int k = int(much / d) + 1; for (int c = 0; c < k; c++) for (int s = 0; s < 4; s++) give(h.lie.out({(e % h.n[0] + real(s & 1 ? .75 : .25)) * d, from + much * (c + real(0.5)) / k, (e / h.n[0] + real(s & 2 ? .75 : .25)) * d}), much * d * d / (4 * k)); };
      const real over = h.upon(e); part(h.floor[e], h.high[e] - over); part(h.floor[e] + h.top(e), over); part(h.foot[e], h.air[e]);
    }
  }
  void clear(int all) { for (int g = 0; g < Ground::grounds; g++) for (int e = 0; e < all; e++) much[g][e] = lever[g][e] = 0; }
  // A piece goes to the four columns around it, to the heap whose stretch it is in.
  void put(Heap* const* heap, Vec3 x, real v) {
    const Heap& h = *heap[0]; const Vec3 m = h.lie.in(x); const real p = clamp(m.x / h.d - real(0.5), 0, real(h.n[0]) - real(1.001)), q = clamp(m.z / h.d - real(0.5), 0, real(h.n[1]) - real(1.001)); const int i = int(p), j = int(q), e = i + h.n[0] * j; const real s = p - real(i), t = q - real(j);
    const int to[4] = {e, e + 1, e + h.n[0], e + h.n[0] + 1}; const real part[4] = {(1 - s) * (1 - t), s * (1 - t), (1 - s) * t, s * t}; int own[4]; real all = 0;
    for (int k = 0; k < 4; k++) { own[k] = -1; if (part[k] > 0) own[k] = home(heap, to[k], m.y, h.d); if (own[k] >= 0) all += part[k]; }
    if (all <= 0) { real best = 1e9f; for (int c = 0; c < h.n[0] * h.n[1]; c++) { const real a = (c % h.n[0] + real(0.5)) * h.d - m.x, b = (c / h.n[0] + real(0.5)) * h.d - m.z; if (a * a + b * b < best) if (const int g = home(heap, c, m.y, 1e9f); g >= 0) best = a * a + b * b, own[0] = g, lost = c; } if (best < real(1e8)) lay(own[0], lost, m.y, v); return; }
    for (int k = 0; k < 4; k++) if (own[k] >= 0) lay(own[k], to[k], m.y, v * part[k] / all);
  }
  void settle(Heap* const* heap) {
    for (int g = 0; g < Ground::grounds; g++) { Heap& h = *heap[g]; h.flying = false; h.rush = 0;
      for (int e = 0; e < h.n[0] * h.n[1]; e++) if (much[g][e] > 0) { h.air[e] = much[g][e] / (h.d * h.d); h.foot[e] = max(lever[g][e] / much[g][e] - h.air[e] / 2, h.floor[e]); h.flying = true; }
      h.restless = true; h.number++; }
  }

 private:
  static int home(Heap* const* heap, int e, real y, real off) {  // a little outside is still inside: walls cut columns in steps
    int best = -1; real far = off; for (int g = 0; g < Ground::grounds; g++) { const Heap& h = *heap[g]; if (h.none[e] || h.wide[e] > 0) continue; const real o = max(max(h.floor[e] - y, y - h.roof[e]), 0); if (o < far) far = o, best = g; } return best;
  }
  void lay(int g, int e, real y, real v) { much[g][e] += v; lever[g][e] += v * y; }
  int lost = 0; real much[Ground::grounds][Heap::maxColumns], lever[Ground::grounds][Heap::maxColumns];
};

}  // namespace stiff
