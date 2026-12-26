// How pieces of solid stand among the cells: what share of each side they take. Through it liquid and solids act on each other, both ways
// with the same numbers, so what one gains in momentum the other loses (Batty, Bertails and Bridson 2007).
#pragma once
#include "rigid.hpp"

namespace flow {

class Cover {
 public:
  static constexpr int most = 4 * Grid::most;
  int N = 1;  // sides across the next axis begin so far on
  real share[3 * Grid::most];  // of sides taken by all pieces together, not above one
  Rigid* rigid = nullptr;

  real stone[Grid::most] = {};  // share of a cell that fixed pieces take
  // The way that a parcel of liquid gets of the one it would go: not into a cell that is solid through and through.
  Vec3 way(const Grid& g, Vec3 x, Vec3 by) const {
    if (stone[g.cellOf(x)] > real(0.9)) return x + by;
    for (int a = 0; a < 3; a++) { Vec3 to = x; to[a] += by[a]; if (stone[g.cellOf(to)] <= real(0.9)) x = to; }
    return x;
  }

  real open(int a, int e) const { return 1 - share[a * N + e]; }

  void lay(const Grid& g, const Matter& m, Rigid& r) {
    grid = &g; rigid = &r; N = g.all;
    for (int e = 0; e < 3 * N; e++) share[e] = 0;
    entries = 0;
    for (int e = 0; e < g.all; e++) stone[e] = 0;
    for (int p = 0; p < r.pieces; p++) first[p] = -1;
    if (!r.pieces) return;
    for (int i = 0; i < m.count; i++) if (const int p = m.parcel[i].piece) follow[i] = first[p - 1], first[p - 1] = i;
    const real one = 1 / (g.h * g.h * g.h);
    for (int p = 0; p < r.pieces; p++) {
      from[p] = entries;
      for (int i = first[p]; i >= 0; i = follow[i]) {
        const real v = m.volume(m.parcel[i]) * one;
        for (int a = 0; a < 3; a++) g.eight(g.side(a, m.parcel[i].x), [&](int e, real w) {
          const int f = a * N + e;
          int at = mark[f];
          if (at < from[p] || at >= entries || side[at] != f) { if (entries >= most) return; at = mark[f] = entries++; side[at] = f; part[at] = 0; }
          part[at] += w * v;
        });
      }
      to[p] = entries;
      if (!r.piece[p].fixed) for (int k = from[p]; k < to[p]; k++) way_[k] = arm(side[k], r.piece[p]), axis[k] = side[k] / N;
      for (int k = from[p]; k < to[p]; k++) share[side[k]] += part[k];
    }
    // A side of a cell that is full of a fixed solid is shut, however thin the wall.
    for (int i = 0; i < m.count; i++) if (const int p = m.parcel[i].piece) if (r.piece[p - 1].fixed) stone[g.cellOf(m.parcel[i].x)] += m.volume(m.parcel[i]) * one;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { real s = share[a * N + e]; if (c[a] < g.n[a]) s = max(s, stone[e]); if (c[a]) s = max(s, stone[e - g.step[a]]); share[a * N + e] = s; });
    for (int e = 0; e < 3 * N; e++) if (share[e] > 1) share[e] = 1;
  }
  // Speeds of pieces on the sides they take, each times its share, are added to `flow`. `u`: speed and spin of a piece.
  template <class Of, class To>
  void spread(Of&& of, To&& add) const {
    for (int p = 0; p < rigid->pieces; p++) {
      const Piece& q = rigid->piece[p];
      if (!q.used || q.fixed) continue;
      Vec3 v, w;
      of(p, v, w);
      for (int k = from[p]; k < to[p]; k++) { const Vec3 r = way_[k]; const int a = axis[k]; add(side[k], part[k], a == 0 ? v.x + w.y * r.z - w.z * r.y : a == 1 ? v.y + w.z * r.x - w.x * r.z : v.z + w.x * r.y - w.y * r.x); }
    }
  }
  // What acts on the sides, each times the share of a piece, amounts to a push and a twist of the piece.
  template <class From, class Act>
  void collect(From&& of, Act&& act) const {
    for (int p = 0; p < rigid->pieces; p++) {
      const Piece& q = rigid->piece[p];
      if (!q.used || q.fixed) continue;
      Vec3 push, twist;
      for (int k = from[p]; k < to[p]; k++) {
        const Vec3 r = way_[k];
        const real j = of(side[k]) * part[k];
        if (axis[k] == 0) push.x += j, twist.y += r.z * j, twist.z -= r.y * j;
        else if (axis[k] == 1) push.y += j, twist.z += r.x * j, twist.x -= r.z * j;
        else push.z += j, twist.x += r.y * j, twist.y -= r.x * j;
      }
      act(p, push, twist);
    }
  }

 private:
  const Grid* grid = nullptr;
  int entries = 0, side[most], mark[3 * Grid::most] = {}, first[Rigid::most], follow[Matter::most], from[Rigid::most], to[Rigid::most];
  real part[most];
  Vec3 way_[most];   // from the middle of the piece to the side
  unsigned char axis[most];
  Vec3 arm(int f, const Piece& q) const {
    const int a = f / N, e = f % N, k = e / grid->step[2], rest = e % grid->step[2], j = rest / grid->step[1], i = rest % grid->step[1];
    Vec3 x = Vec3{real(i) + real(0.5), real(j) + real(0.5), real(k) + real(0.5)} * grid->h;
    x[a] -= grid->h / 2;
    return x - q.now;
  }
};

}  // namespace flow
