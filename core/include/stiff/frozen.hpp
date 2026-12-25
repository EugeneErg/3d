// Ice as a lattice of small cells: how much of a cell is ice, and how cold it is there. Heat, a jet or new frost change cells,
// not whole faces, so a hole is as thin as the jet that made it.
#pragma once
#include "polyhedron.hpp"
#include "skin.hpp"

namespace stiff {

struct Lump {
  int body = -1;             // -1: free
  int n[3] = {0, 0, 0};
  int first = 0, total = 0;  // its cells in the common store
  Vec3 corner;               // of the lattice, in the frame of the body
  real h = 0.01f;
  bool changed = true;       // shape no longer fits the skin
  int knob = 0, knobs = 0;   // a few points of its surface, for contacts
  int at(int i, int j, int k) const { return first + i + n[0] * (j + n[1] * k); }
  bool holds(int i, int j, int k) const { return i >= 0 && j >= 0 && k >= 0 && i < n[0] && j < n[1] && k < n[2]; }
  Vec3 middle(int i, int j, int k) const { return corner + Vec3{i + real(0.5), j + real(0.5), k + real(0.5)} * h; }
};

class Frozen {
 public:
  static constexpr int maxLumps = 240, maxCells = 2000000, maxKnobs = maxLumps * 360, maxCorners = 420000, perLump = 360;
  Lump lump[maxLumps];
  real fill[maxCells], warm[maxCells];  // share of ice, 0..1; degrees, never above zero
  real soft[maxCells];                  // the same share, smoothed: the shape that is seen and touched
  struct Knob { Vec3 at, normal; } knob[maxKnobs];
  struct Corner { Vec3 at, normal; } corner[maxCorners];
  int cornerFirst[maxLumps] = {}, corners[maxLumps] = {}, number = 0;  // number changes when any skin does

  void clear() { for (Lump& l : lump) l = Lump{}; used = 0; number++; }

  int create(int body, const int* n, real h, Vec3 at) {
    const int total = n[0] * n[1] * n[2];
    int l = 0;
    while (l < maxLumps && lump[l].body >= 0) l++;
    if (l == maxLumps) return -1;
    if (used + total > maxCells) pack();
    if (used + total > maxCells) return -1;
    Lump& o = lump[l];
    o = Lump{};
    o.body = body; o.h = h; o.corner = at; o.first = used; o.total = total;
    for (int a = 0; a < 3; a++) o.n[a] = n[a];
    used += total;
    for (int e = o.first; e < o.first + total; e++) fill[e] = warm[e] = soft[e] = 0;
    corners[l] = 0;
    return l;
  }
  void release(int l) { lump[l] = Lump{}; corners[l] = 0; number++; }

  // Room for growth: the lattice is widened on every side that ice has reached.
  bool widen(int l) {
    const Lump was = lump[l];
    int lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0};
    bool any = false;
    for (int k = 0; k < was.n[2]; k++) for (int j = 0; j < was.n[1]; j++) for (int i = 0; i < was.n[0]; i++) {
      const int c[3] = {i, j, k};
      bool edge = false;
      for (int a = 0; a < 3; a++) edge |= c[a] < 2 || c[a] >= was.n[a] - 2;
      if (!edge || fill[was.at(i, j, k)] <= 0) continue;
      for (int a = 0; a < 3; a++) { if (c[a] < 2) lo[a] = 6, any = true; if (c[a] >= was.n[a] - 2) hi[a] = 6, any = true; }
    }
    if (!any) return true;
    int n[3];
    for (int a = 0; a < 3; a++) n[a] = was.n[a] + lo[a] + hi[a];
    const int l2 = create(was.body, n, was.h, was.corner - Vec3{real(lo[0]), real(lo[1]), real(lo[2])} * was.h);
    if (l2 < 0) return false;
    const Lump &from = lump[l], &to = lump[l2];
    for (int k = 0; k < from.n[2]; k++) for (int j = 0; j < from.n[1]; j++) for (int i = 0; i < from.n[0]; i++) {
      const int a = from.at(i, j, k), b = to.at(i + lo[0], j + lo[1], k + lo[2]);
      fill[b] = fill[a]; warm[b] = warm[a]; soft[b] = soft[a];
    }
    lump[l] = to;
    lump[l].changed = true;
    lump[l2] = Lump{};
    corners[l2] = 0;
    return true;
  }

  // Gives back the empty part of the lattice.
  void crop(int l) {
    const Lump was = lump[l];
    int lo[3] = {was.n[0], was.n[1], was.n[2]}, hi[3] = {-1, -1, -1};
    for (int k = 0; k < was.n[2]; k++) for (int j = 0; j < was.n[1]; j++) for (int i = 0; i < was.n[0]; i++) {
      if (fill[was.at(i, j, k)] <= 0) continue;
      const int c[3] = {i, j, k};
      for (int a = 0; a < 3; a++) lo[a] = c[a] < lo[a] ? c[a] : lo[a], hi[a] = c[a] > hi[a] ? c[a] : hi[a];
    }
    int n[3], total = 1;
    for (int a = 0; a < 3; a++) { if (hi[a] < 0) return; n[a] = hi[a] - lo[a] + 9; total *= n[a]; }
    if (total * 3 > was.total * 2) return;
    // The new lattice fits in the place of the old one: every cell moves down or stays.
    Lump to = was;
    for (int a = 0; a < 3; a++) to.n[a] = n[a], to.corner[a] = was.corner[a] + real(lo[a] - 4) * was.h;
    to.total = total;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int x = i + lo[0] - 4, y = j + lo[1] - 4, z = k + lo[2] - 4, b = to.at(i, j, k);
      const bool in = was.holds(x, y, z);
      spare[b - to.first] = in ? fill[was.at(x, y, z)] : real(0);
      cold[b - to.first] = in ? warm[was.at(x, y, z)] : real(0);
    }
    for (int e = 0; e < total; e++) fill[to.first + e] = spare[e], warm[to.first + e] = cold[e];
    to.changed = true;
    lump[l] = to;
  }
  // Mean temperature, degrees below melting.
  real chill(int l) const {
    real mass = 0, sum = 0;
    for (int e = lump[l].first; e < lump[l].first + lump[l].total; e++) mass += fill[e], sum += fill[e] * warm[e];
    return mass > 0 ? sum / mass : real(0);
  }
  real volume(int l) const {
    real v = 0;
    for (int e = lump[l].first; e < lump[l].first + lump[l].total; e++) v += fill[e];
    return v * lump[l].h * lump[l].h * lump[l].h;
  }
  Moments moments(int l) const {
    const Lump& o = lump[l];
    const real cell = o.h * o.h * o.h, own = o.h * o.h / 12;
    Moments m;
    for (int k = 0; k < o.n[2]; k++) for (int j = 0; j < o.n[1]; j++) for (int i = 0; i < o.n[0]; i++) {
      const real v = fill[o.at(i, j, k)] * cell;
      if (v <= 0) continue;
      const Vec3 x = o.middle(i, j, k);
      m.volume += v;
      m.first += x * v;
      m.second = m.second + Sym3{x.x * x.x + own, x.y * x.y + own, x.z * x.z + own, x.x * x.y, x.x * x.z, x.y * x.z} * v;
    }
    return m;
  }

  // Share of ice at a point of the body's frame: one half is the surface, one is inside.
  real full(const Lump& o, Vec3 x) const {
    int c[3];
    real t[3];
    for (int a = 0; a < 3; a++) {
      const real q = (x[a] - o.corner[a]) / o.h - real(0.5);
      if (q < real(-1) || q > real(o.n[a])) return 0;
      c[a] = int(q + 1) - 1;
      t[a] = q - real(c[a]);
    }
    real sum = 0;
    for (int m = 0; m < 8; m++) {
      const int i = c[0] + (m & 1), j = c[1] + (m >> 1 & 1), k = c[2] + (m >> 2);
      if (o.holds(i, j, k)) sum += soft[o.at(i, j, k)] * ((m & 1 ? t[0] : 1 - t[0]) * (m >> 1 & 1 ? t[1] : 1 - t[1]) * (m >> 2 ? t[2] : 1 - t[2]));
    }
    return sum;
  }
  Vec3 outward(const Lump& o, Vec3 x) const {
    Vec3 g;
    for (int a = 0; a < 3; a++) { Vec3 d; d[a] = o.h; g[a] = full(o, x - d) - full(o, x + d); }
    const real l = length(g);
    return l > real(1e-5) ? g * (1 / l) : Vec3{0, 1, 0};
  }
  // Distance from the surface, good to a few cells: negative inside.
  real gap(const Lump& o, Vec3 x, Vec3& out) const {
    const real f = full(o, x);
    if (f <= 0) return 1e30f;
    out = outward(o, x);
    if (f < real(0.98)) return (real(0.5) - f) * 2 * o.h;
    for (int step = 1; step < 8; step++) if (full(o, x + out * (o.h * step)) < real(0.5)) return -o.h * (step - real(0.5));
    return -o.h * 8;
  }

  // Smooths the shape and draws a new skin around it.
  void dress(int l) {
    Lump& o = lump[l];
    for (int e = o.first; e < o.first + o.total; e++) soft[e] = fill[e];
    const int step[3] = {1, o.n[0], o.n[0] * o.n[1]};
    for (int a = 0; a < 3; a++)
      for (int k = 0; k < (a == 2 ? 1 : o.n[2]); k++) for (int j = 0; j < (a == 1 ? 1 : o.n[1]); j++) for (int i = 0; i < (a == 0 ? 1 : o.n[0]); i++) {
        real* f = soft + o.at(i, j, k);
        real last = 0;
        for (int c = 0; c < o.n[a]; c++) { real& own = f[c * step[a]]; const real was = own, next = c + 1 < o.n[a] ? f[(c + 1) * step[a]] : real(0); own = was * real(0.7) + (last + next) * real(0.15); last = was; }
      }
    // The skins of all lumps share one store; this one is written anew at the end, and the rest move down when it is full.
    int put = 0;
    for (int m = 0; m < maxLumps; m++) if (m != l) put = max(put, corners[m] ? cornerFirst[m] + corners[m] : 0);
    if (put > maxCorners / 2) put = gather(l);
    cornerFirst[l] = put;
    int c = put;
    skin.wrap(o.n, false, [&](int i, int j, int k) { return soft[o.at(i, j, k)]; }, [&](Vec3 at, Vec3 normal) { if (c < maxCorners) corner[c++] = {o.corner + at * o.h, normal}; });
    c -= (c - put) % 3;
    corners[l] = c - put;
    knobsOf(l, put, c);
    o.changed = false;
    number++;
  }

 private:
  // The farthest point of the skin in each box of a coarse lattice: corners and rims come first, they are what a body stands on.
  void knobsOf(int l, int from, int to) {
    Lump& o = lump[l];
    o.knob = l * perLump;
    o.knobs = 0;
    if (from == to) return;
    Vec3 lo = corner[from].at, hi = lo;
    for (int c = from; c < to; c++) for (int a = 0; a < 3; a++) lo[a] = min(lo[a], corner[c].at[a]), hi[a] = max(hi[a], corner[c].at[a]);
    static int best[8 * 8 * 8 * 6];
    static real worth[8 * 8 * 8 * 6];
    // A small splinter needs points as well: with boxes larger than itself it had a single one, hung on it and spun for ever.
    real size = min(o.h * 3, max(max(hi.x - lo.x, hi.y - lo.y), hi.z - lo.z) * real(0.26));
    int n[3];
    for (;; size *= real(1.25)) {
      for (int a = 0; a < 3; a++) n[a] = int((hi[a] - lo[a]) / size) + 1;
      if (2 * (n[0] * n[1] + n[1] * n[2] + n[2] * n[0]) <= perLump && n[0] * n[1] * n[2] <= 8 * 8 * 8 * 6) break;
    }
    const int boxes = n[0] * n[1] * n[2];
    const Vec3 centre = (lo + hi) * real(0.5);
    for (int b = 0; b < boxes; b++) best[b] = -1, worth[b] = -1;
    for (int c = from; c < to; c++) {
      const Vec3 x = corner[c].at, d = x - centre;
      int b = 0;
      for (int a = 2; a >= 0; a--) b = b * n[a] + min(int((x[a] - lo[a]) / size), n[a] - 1);
      const real far = dot(d, d);
      if (far > worth[b]) worth[b] = far, best[b] = c;
    }
    for (int b = 0; b < boxes && o.knobs < perLump; b++) if (best[b] >= 0) knob[o.knob + o.knobs++] = {corner[best[b]].at, corner[best[b]].normal};
  }
  int gather(int except) {
    int put = 0;
    for (;;) {
      int next = -1;
      for (int m = 0; m < maxLumps; m++) if (m != except && corners[m] && cornerFirst[m] >= put && (next < 0 || cornerFirst[m] < cornerFirst[next])) next = m;
      if (next < 0) return put;
      for (int c = 0; c < corners[next]; c++) corner[put + c] = corner[cornerFirst[next] + c];
      cornerFirst[next] = put;
      put += corners[next];
    }
  }
  void pack() {
    int put = 0;
    for (;;) {
      int next = -1;
      for (int m = 0; m < maxLumps; m++) if (lump[m].body >= 0 && lump[m].first >= put && (next < 0 || lump[m].first < lump[next].first)) next = m;
      if (next < 0) break;
      Lump& o = lump[next];
      for (int e = 0; e < o.total; e++) fill[put + e] = fill[o.first + e], warm[put + e] = warm[o.first + e], soft[put + e] = soft[o.first + e];
      o.first = put;
      put += o.total;
    }
    used = put;
  }

  int used = 0;
  real spare[maxCells], cold[maxCells];
  Skin<24000> skin;
};

}  // namespace stiff
