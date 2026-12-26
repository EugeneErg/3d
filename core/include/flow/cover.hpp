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

  real open(int a, int e) const { return 1 - share[a * N + e]; }

  void lay(const Grid& g, const Matter& m, Rigid& r) {
    grid = &g; rigid = &r; N = g.all;
    for (int e = 0; e < 3 * N; e++) share[e] = 0;
    entries = 0;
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
      for (int k = from[p]; k < to[p]; k++) share[side[k]] += part[k];
    }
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
      for (int k = from[p]; k < to[p]; k++) { const int f = side[k], a = f / N; const Vec3 r = arm(f, q); add(f, part[k], v[a] + cross(w, r)[a]); }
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
        const int f = side[k], a = f / N;
        Vec3 j;
        j[a] = of(f) * part[k];
        push += j; twist += cross(arm(f, q), j);
      }
      act(p, push, twist);
    }
  }

 private:
  const Grid* grid = nullptr;
  int entries = 0, side[most], mark[3 * Grid::most] = {}, first[Rigid::most], follow[Matter::most], from[Rigid::most], to[Rigid::most];
  real part[most];
  Vec3 arm(int f, const Piece& q) const {
    const int a = f / N, e = f % N, k = e / grid->step[2], rest = e % grid->step[2], j = rest / grid->step[1], i = rest % grid->step[1];
    Vec3 x = Vec3{real(i) + real(0.5), real(j) + real(0.5), real(k) + real(0.5)} * grid->h;
    x[a] -= grid->h / 2;
    return x - q.now;
  }
};

}  // namespace flow
