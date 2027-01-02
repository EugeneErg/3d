// Sand let go and not yet down: it keeps the shape it had, and every part of it falls straight to the point, each from its own distance. Parts at one distance fall alike, so the shape then and now
// differ by one curve: how far from the point a part is that began so far from it. Grains do not push each other on the way; where they come to the heap they are let go to it (Orb::takes).
#pragma once
#include "orb.hpp"

namespace stiff {

class Flight {
 public:
  static constexpr int most = 60000, knots = 96, rows = 64;
  bool on = false; int n[3] = {0, 0, 0}; real h = 1, full[most] = {}; Vec3 corner, middle;  // share of every cell that is sand; corner of the lattice from the middle
  // Lattice for what is within this box (from the middle), no finer than `finest`. One cell is left empty all around.
  void open(Vec3 middle_, Vec3 low, Vec3 high, real finest) {
    middle = middle_; const Vec3 wide = high - low; h = max(finest, real(exp(log(max(wide.x * wide.y * wide.z, real(1e-9)) / (most * real(0.5))) / 3)));
    for (;; h *= real(1.05)) { int all = 1; for (int a = 0; a < 3; a++) all *= n[a] = int(wide[a] / h + real(0.999)) + 2; if (all <= most) break; }
    for (int a = 0; a < 3; a++) corner[a] = low[a] - h * (1 + (n[a] - 2 - wide[a] / h) / 2); for (real& v : full) v = 0;
    far = 0; for (int a = 0; a < 3; a++) { const real q = max(abs(low[a]), abs(high[a])) + 2 * h; far += q * q; } far = sqrt(far); for (int k = 0; k <= knots; k++) place[k] = far * k / knots, rush[k] = 0; on = true;
  }
  void put(Vec3 x, real v) {  // to the eight cells around
    int c[3]; real f[3]; for (int a = 0; a < 3; a++) { const real g = clamp((x[a] - corner[a]) / h - real(0.5), 0, n[a] - real(1.001)); c[a] = int(g); f[a] = g - c[a]; }
    for (int k = 0; k < 8; k++) { real s = v / (h * h * h); int o[3]; for (int a = 0; a < 3; a++) { const int up = k >> a & 1; o[a] = c[a] + up; s *= up ? f[a] : 1 - f[a]; } full[at(o[0], o[1], o[2])] += s; }
  }
  int at(int x, int y, int z) const { return x + n[0] * (y + n[1] * z); }
  Vec3 from(int i) const { return corner + Vec3{i % n[0] + real(0.5), i / n[0] % n[1] + real(0.5), real(i / (n[0] * n[1])) + real(0.5)} * h; }
  // Where the part that began at this distance is now, and how fast it goes.
  real now(real r, const real* q) const { const real g = clamp(r / far * knots, 0, knots - real(0.001)); const int k = int(g); return q[k] + (q[k + 1] - q[k]) * (g - k); }
  real now(real r) const { return now(r, place); }
  // The other way: what is at this distance now began at.
  real began(real r) const { int a = 0, b = knots; if (r >= place[b]) return far + r - place[b]; while (b - a > 1) { const int m = (a + b) / 2; if (place[m] <= r) a = m; else b = m; } return far / knots * (a + (r - place[a]) / max(place[b] - place[a], real(1e-9))); }
  double volume() const { double v = 0; if (on) for (int i = 0; i < n[0] * n[1] * n[2]; i++) v += double(full[i]) * h * h * h; return v; }
  template <class F> void each(F&& give) const { if (on) for (int i = 0; i < n[0] * n[1] * n[2]; i++) if (full[i] > 0) { const Vec3 x = from(i); const real r = length(x); give(middle + x * (r > 0 ? now(r) / r : real(0)), full[i] * h * h * h); } }
  // Box around what still flies, from the middle.
  void box(Vec3& low, Vec3& high) const { low = Vec3{1e9f, 1e9f, 1e9f}; high = low * real(-1); for (int i = 0; i < n[0] * n[1] * n[2]; i++) if (full[i] > 0) { const Vec3 q = from(i); const real r = length(q); const Vec3 x = q * (now(r) / max(r, real(1e-9))); for (int a = 0; a < 3; a++) low[a] = min(low[a], x[a] - h), high[a] = max(high[a], x[a] + h); } }
  void live(real dt, Orb& o) {
    if (!on) return; for (int k = 1; k <= knots; k++) { const real r = place[k]; rush[k] += o.gm * r / cube_(max(r, o.core)) * dt; place[k] = max(r - rush[k] * dt, place[k - 1]); }
    bool left = false; for (int i = 0; i < n[0] * n[1] * n[2]; i++) if (full[i] > 0) {
      const Vec3 x = from(i); const real r = length(x), is = now(r), fast = now(r, rush); int there = 0;
      for (int k = 0; k < 8; k++) way[k] = Orb::cellAt(x + Vec3{k & 1 ? h : -h, k & 2 ? h : -h, k & 4 ? h : -h} * real(0.25)), there += is <= o.high[way[k]];
      if (there < 4) { left = true; continue; }  // the cell comes in when its middle does
      for (int k = 0; k < 8; k++) o.takes(way[k], full[i] * h * h * h / 8, fast); full[i] = 0;
    }
    o.settle(); on = left;
  }

 private:
  static real cube_(real x) { return x * x * x; }
  real far = 1, place[knots + 1], rush[knots + 1]; int way[8];
};

}  // namespace stiff
