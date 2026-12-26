// The skin of matter for drawing. No physics here: only where parcels are. A place is outside when it is farther from the mean of the parcels
// around than a skin would be (Zhu and Bridson 2005); so a flat top is flat, and a lone parcel is a drop of its own size.
#pragma once
#include "rigid.hpp"

namespace flow {

class Surface {
 public:
  static constexpr int most = 700000;
  // A box of points with spacing s from `lo`; sides given in `glass` are walls, behind which matter goes on as in a mirror.
  // `each(add)` calls add(place, volume) for every parcel. `corner(place, outward normal)`: three for each triangle.
  template <class Each, class Settle, class Corner>
  bool draw(Vec3 lo, Vec3 size, real s, real h, bool glass, Each&& each, Settle&& settle, Corner&& corner) {
    int n[3];
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / s + real(0.5)) + 3;  // a point on each wall and one behind it
    const int Y = n[0], Z = n[0] * n[1], all = Z * n[2];
    if (all > most) return false;
    for (int e = 0; e < all; e++) all_[e] = Four{};
    // Deep inside, a block of a cell from any that is not full, there is no skin; and matter two more blocks from it does not reach to where one may be.
    int b[3];
    for (int a = 0; a < 3; a++) b[a] = int(size[a] / h + (glass ? real(0.5) : real(1)));
    const int blocks = b[0] * b[1] * b[2];
    auto block = [&](Vec3 x) { int c[3]; for (int a = 0; a < 3; a++) c[a] = max(min(int((x[a] - lo[a]) / h), b[a] - 1), 0); return c[0] + b[0] * (c[1] + b[1] * c[2]); };
    if (blocks <= tiles) {
      for (int e = 0; e < blocks; e++) load[e] = 0;
      each([&](Vec3 x, real volume) { load[block(x)] += volume / (h * h * h); });
      for (int e = 0; e < blocks; e++) deep[e] = load[e] > real(0.35);
      for (int turn = 0; turn < 3; turn++) { for (int a = 0; a < 3; a++) {
        const int go = a == 0 ? 1 : a == 1 ? b[0] : b[0] * b[1];
        for (int e = 0; e < blocks; e++) {
          const int c = a == 0 ? e % b[0] : a == 1 ? e / b[0] % b[1] : e / (b[0] * b[1]);
          was[e] = deep[e] && (c == 0 ? glass : deep[e - go]) && (c + 1 >= b[a] ? glass : deep[e + go]);
        }
        for (int e = 0; e < blocks; e++) deep[e] = was[e];
      }
      if (!turn) for (int e = 0; e < blocks; e++) filled[e] = deep[e]; }
    } else for (int e = 0; e < tiles; e++) deep[e] = false;
    const real reach = h * real(1.6), far = reach / s, one = 1 / (h * h * h), less = 1 / (far * far);
    auto splat = [&](Vec3 at, real v) {  // in steps of the box
      int from[3], till[3];
      for (int a = 0; a < 3; a++) { from[a] = max(int(at[a] - far) + (at[a] - far > 0), -1); till[a] = min(int(at[a] + far), n[a] - 2); if (at[a] + far < 0) return; }
      for (int k = from[2]; k <= till[2]; k++) for (int j = from[1]; j <= till[1]; j++) {
        const real y = j - at.y, z = k - at.z, yz = y * y + z * z;
        if (yz >= far * far) continue;
        const int row = (from[0] + 1) + Y * (j + 1) + Z * (k + 1);
        const real across = stiff::sqrt(far * far - yz);
        const int first = max(from[0], int(at.x - across) + (at.x - across > 0)), last = min(till[0], int(at.x + across));
        for (int i = first; i <= last; i++) {
          const real x = i - at.x, u = 1 - (x * x + yz) * less, w = v * u * u * u;
          all_[row + i - from[0]] += Four{x, y, z, 1} * w;
        }
      }
    };
    each([&](Vec3 x, real volume) {
      if (blocks <= tiles && deep[block(x)]) return;
      const Vec3 at = (x - lo) * (1 / s);
      const real v = volume * one;
      splat(at, v);
      if (!glass) return;
      int walls = 0;
      Vec3 other = at;
      for (int a = 0; a < 3; a++) { const real end = real(n[a] - 3); if (at[a] < far) other[a] = -at[a], walls |= 1 << a; else if (end - at[a] < far) other[a] = 2 * end - at[a], walls |= 1 << a; }
      for (int c = 1; c < 8; c++) if ((c & walls) == c) splat({c & 1 ? other.x : at.x, c & 2 ? other.y : at.y, c & 4 ? other.z : at.z}, v);
    });
    const real full = real(1.5667) / (real(1.6) * real(1.6) * real(1.6));  // of the weight over a ball where all is matter
    for (int e = 0; e < all; e++) {
      const real sum = all_[e][3];
      if (sum <= 0) { f[e] = -1; continue; }
      const real mean = sum * full, t = min(mean * real(2.5), real(1));
      f[e] = (real(0.31) + real(0.084) * t) * h / s - stiff::sqrt(all_[e][0] * all_[e][0] + all_[e][1] * all_[e][1] + all_[e][2] * all_[e][2]) / sum;
    }
    if (blocks <= tiles) for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) if (filled[block(lo + Vec3{real(i - 1), real(j - 1), real(k - 1)} * s)]) f[i + Y * j + Z * k] = 1;
    const int go[3] = {1, Y, Z};
    // behind the walls there is nothing to be seen
    if (glass) for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) if (!i || !j || !k || i == n[0] - 1 || j == n[1] - 1 || k == n[2] - 1) f[i + Y * j + Z * k] = -1;
    for (int k = 0; k + 1 < n[2]; k++) for (int j = 0; j + 1 < n[1]; j++) for (int i = 0; i + 1 < n[0]; i++) {
      const int e = i + Y * j + Z * k;
      int in = 0;
      for (int c = 0; c < 8; c++) in += f[e + (c & 1) + (c >> 1 & 1) * Y + (c >> 2) * Z] > 0;
      if (!in || in == 8) continue;
      Vec3 mean, slope;
      int cuts = 0;
      for (int a = 0; a < 3; a++) for (int c = 0; c < 4; c++) {
        const int p = (a + 1) % 3, q = (a + 2) % 3, base = e + go[p] * (c & 1) + go[q] * (c >> 1);
        const real one_ = f[base], two = f[base + go[a]];
        slope[a] += one_ - two;
        if ((one_ > 0) == (two > 0)) continue;
        Vec3 x;
        x[p] = real(c & 1); x[q] = real(c >> 1); x[a] = one_ / (one_ - two);
        mean += x; cuts++;
      }
      Vec3 at = lo + (Vec3{real(i - 1), real(j - 1), real(k - 1)} + mean * (1 / real(cuts))) * s;
      slope = slope * (1 / (length(slope) + real(1e-9)));
      if (glass) for (int a = 0; a < 3; a++) {  // against the glass matter is as flat as the glass
        if (at[a] <= lo[a] || at[a] >= lo[a] + size[a]) { const real way = at[a] <= lo[a] ? real(-1) : real(1); if (slope[a] * way > real(0.5)) slope = Vec3{}, slope[a] = way; }
        at[a] = clamp(at[a], lo[a], lo[a] + size[a]);
      }
      settle(at, slope);
      mid[e] = at; lean[e] = slope;
    }
    for (int k = 0; k + 1 < n[2]; k++) for (int j = 0; j + 1 < n[1]; j++) for (int i = 0; i + 1 < n[0]; i++) {
      const int e = i + Y * j + Z * k, at[3] = {i, j, k};
      const bool first = f[e] > 0;
      for (int a = 0; a < 3; a++) {
        if (first == (f[e + go[a]] > 0) || !at[(a + 1) % 3] || !at[(a + 2) % 3]) continue;
        side(e, go[(a + 1) % 3], go[(a + 2) % 3], first, corner);
      }
    }
    return true;
  }

 private:
  static constexpr int tiles = 80000;
  real load[tiles];
  bool deep[tiles], was[tiles], filled[tiles];
  typedef real Four __attribute__((vector_size(16)));
  Four all_[most];  // weighted way to parcels, and the weight
  real f[most];
  Vec3 mid[most], lean[most];
  template <class Corner>
  void side(int e, int p, int q, bool first, Corner&& corner) const {
    const int four[4] = {e - p - q, e - q, e, e - p};
    static constexpr int order[2][6] = {{0, 2, 1, 0, 3, 2}, {0, 1, 2, 0, 2, 3}};
    for (int m : order[first]) corner(mid[four[m]], lean[four[m]]);
  }
  static int max(int a, int b) { return a > b ? a : b; }
  static int min(int a, int b) { return a < b ? a : b; }
  static real min(real a, real b) { return a < b ? a : b; }
};

}  // namespace flow
