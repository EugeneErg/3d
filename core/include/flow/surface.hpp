// The skin of a substance for drawing. No physics here: only where matter is, smoothed over a cell.
#pragma once
#include "parcels.hpp"

namespace flow {

class Surface {
 public:
  static constexpr int most = 700000;
  // Calls corner(place, outward normal), three for each triangle. `fine` points to a cell; `is(parcel)`: whose skin.
  template <class Is, class Corner>
  void draw(const Grid& g, const Matter& m, int fine, Is&& is, Corner&& corner) {
    const real s = g.h / fine;
    int n[3];
    for (int a = 0; a < 3; a++) n[a] = g.n[a] * fine + 3;  // a point on each wall and one behind it
    const int Y = n[0], Z = n[0] * n[1], all = Z * n[2];
    if (all > most) return;
    for (int e = 0; e < all; e++) f[e] = 0;
    const real reach = real(fine) * real(1.6);  // parcels stand unevenly: over a cell and a half that is not seen
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!is(p)) continue;
      const real v = m.volume(p) / (g.h * g.h * g.h);
      real w[3][16];
      int lo[3], many[3];
      for (int a = 0; a < 3; a++) {
        const real x = p.x[a] / s;
        lo[a] = max(int(x - reach) + 1, 0);
        const int hi = min(int(x + reach), n[a] - 3);
        many[a] = hi - lo[a] + 1;
        for (int k = 0; k < many[a]; k++) { const real d = abs(lo[a] + k - x) / reach, near = min(lo[a] + k, n[a] - 3 - lo[a] - k) / reach; w[a][k] = part(d) / inside(near); }
      }
      for (int k = 0; k < many[2]; k++) for (int j = 0; j < many[1]; j++) {
        const real b = w[2][k] * w[1][j] * v;
        real* to = f + (lo[0] + 1) + Y * (lo[1] + j + 1) + Z * (lo[2] + k + 1);
        for (int q = 0; q < many[0]; q++) to[q] += b * w[0][q];
      }
    }
    const int go[3] = {1, Y, Z};
    const Vec3 size = g.size();
    for (int k = 0; k + 1 < n[2]; k++) for (int j = 0; j + 1 < n[1]; j++) for (int i = 0; i + 1 < n[0]; i++) {
      const int e = i + Y * j + Z * k;
      int in = 0;
      for (int c = 0; c < 8; c++) in += f[e + (c & 1) + (c >> 1 & 1) * Y + (c >> 2) * Z] > real(0.5);
      if (!in || in == 8) continue;
      Vec3 sum, slope;
      int cuts = 0;
      for (int a = 0; a < 3; a++) for (int c = 0; c < 4; c++) {
        const int p = (a + 1) % 3, q = (a + 2) % 3, base = e + go[p] * (c & 1) + go[q] * (c >> 1);
        const real one = f[base], two = f[base + go[a]];
        slope[a] += one - two;
        if ((one > real(0.5)) == (two > real(0.5))) continue;
        Vec3 x;
        x[p] = real(c & 1); x[q] = real(c >> 1); x[a] = (real(0.5) - one) / (two - one);
        sum += x; cuts++;
      }
      Vec3 at = (Vec3{real(i - 1), real(j - 1), real(k - 1)} + sum * (1 / real(cuts))) * s;
      slope = slope * (1 / (length(slope) + real(1e-9)));
      for (int a = 0; a < 3; a++) {  // against the glass matter is as flat as the glass
        if (at[a] <= 0 || at[a] >= size[a]) { const real to = at[a] <= 0 ? real(-1) : real(1); if (slope[a] * to > real(0.5)) slope = Vec3{}, slope[a] = to; }
        at[a] = clamp(at[a], 0, size[a]);
      }
      mid[e] = at; lean[e] = slope;
    }
    for (int k = 1; k + 1 < n[2]; k++) for (int j = 1; j + 1 < n[1]; j++) for (int i = 1; i + 1 < n[0]; i++) {
      const int e = i + Y * j + Z * k;
      const bool first = f[e] > real(0.5);
      for (int a = 0; a < 3; a++) {
        if (first == (f[e + go[a]] > real(0.5))) continue;
        side(e, go[(a + 1) % 3], go[(a + 2) % 3], first, corner);
      }
    }
    // the layer of points behind the lower walls holds nothing: edges that leave it are looked at too
    for (int a = 0; a < 3; a++) {
      const int p = (a + 1) % 3, q = (a + 2) % 3;
      for (int u = 1; u + 1 < n[p]; u++) for (int v = 1; v + 1 < n[q]; v++) { const int e = u * go[p] + v * go[q]; if (f[e + go[a]] > real(0.5)) side(e, go[p], go[q], false, corner); }
    }
  }

 private:
  real f[most];
  Vec3 mid[most], lean[most];
  static real part(real d) { return d >= 1 ? real(0) : (1 - d * d) * (1 - d * d) * real(0.9375); }  // its whole over -1..1 is one
  static real inside(real d) { if (d >= 1) return 1; const real x = d > 0 ? d : real(0); return real(0.5) + real(0.9375) * (x - 2 * x * x * x / 3 + x * x * x * x * x / 5); }
  template <class Corner>
  void side(int e, int p, int q, bool first, Corner&& corner) const {
    const int four[4] = {e - p - q, e - q, e, e - p};
    static constexpr int order[2][6] = {{0, 2, 1, 0, 3, 2}, {0, 1, 2, 0, 2, 3}};
    for (int m : order[first]) corner(mid[four[m]], lean[four[m]]);
  }
  static int max(int a, int b) { return a > b ? a : b; }
  static int min(int a, int b) { return a < b ? a : b; }
  static real max(real a, real b) { return a > b ? a : b; }
  static real min(real a, real b) { return a < b ? a : b; }
};

}  // namespace flow
