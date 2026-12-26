// Tension below the size of a cell. A thread or a bead finer than a cell is drawn in by tension in no time, sqrt(rho d^3 / s), and the
// flow in the cells cannot show it. What tension does is make the border smaller; so two parcels of different matter that lie side by side
// change places when each gets more of its own around it, no sooner than a ripple of their size would bring them over, sqrt(s / (rho d)).
// Volume stays where it was, mass and momentum are kept.
#pragma once
#include "parcels.hpp"

namespace flow {

class Cohesion {
 public:
  int swaps = 0;

  void draw(const Grid& g, const Fields& f, Matter& m, real dt) {
    swaps = 0;
    if (m.substances < 2) return;
    for (int e = 0; e < g.all; e++) head[e] = -1;
    for (int i = 0; i < m.count; i++) { const int e = g.cellOf(m.parcel[i].x); next[i] = head[e]; head[e] = i; }
    const real one = 1 / (g.h * g.h * g.h);
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      near[i] = g.middle(p.x);
      room[i] = m.volume(p) * one;
      edge[i] = false;
      // is anything else about?
      g.eight(near[i], [&](int e, real) { edge[i] = edge[i] || f.full[e] - f.share[p.what][e] > real(0.02); });
      if (edge[i]) for (int k = 0; k < m.substances; k++) seen[k][i] = look(g, f.share[k], near[i]);
    }
    turn = !turn;
    for (int q = 0; q < m.count; q++) {
      const int i = turn ? q : m.count - 1 - q;
      Parcel& p = m.parcel[i];
      if (!edge[i] || p.piece || p.flies) continue;
      const Grid::Near here = near[i];
      const real vp = room[i], own = seen[p.what][i] - overlap(here, here) * vp;
      // over a way d a ripple comes in time dt with the chance u dt / d
      const real luck = max(chance(), real(1e-4));
      int best = -1;
      real gain = 0;
      real strong = 0;
      for (int k = 0; k < m.substances; k++) if (k != p.what) strong = max(strong, m.substance[k].tension);
      const real way = sqrt(1 / (m.of(p).liquid * g.h / 2)) * dt / luck, most = min(g.h, way * sqrt(m.of(p).tension + strong));
      int lo[3], hi[3];
      for (int a = 0; a < 3; a++) lo[a] = int(max(p.x[a] - most, 0) / g.h), hi[a] = int(min((p.x[a] + most) / g.h, real(g.n[a]) - real(0.01)));
      for (int z = lo[2]; z <= hi[2]; z++) for (int y = lo[1]; y <= hi[1]; y++) for (int x = lo[0]; x <= hi[0]; x++) {
        const int cell_ = g.at(x, y, z);
        if (f.full[cell_] - f.share[p.what][cell_] <= real(0.02)) continue;
        for (int j = head[cell_]; j >= 0; j = next[j]) {
          const Parcel& o = m.parcel[j];
          if (o.what == p.what || !edge[j] || o.piece || o.flies) continue;
          const Vec3 d = o.x - p.x;
          const real reach = min(g.h, way * sqrt(m.of(p).tension + m.of(o).tension));
          if (dot(d, d) > reach * reach) continue;
          // what surrounds each place, without the two themselves
          const Grid::Near there = near[j];
          const real vo = room[j], both = overlap(here, there);
          const real mine = seen[p.what][j] - both * vp - own;
          const real its = seen[o.what][i] - both * vo - (seen[o.what][j] - overlap(there, there) * vo);
          if (mine + its > gain) gain = mine + its, best = j;
        }
      }
      if (best < 0) continue;
      Parcel& o = m.parcel[best];
      const Vec3 had = p.v * p.mass + o.v * o.mass;
      swap(p.x, o.x); swap(p.v, o.v);
      for (int a = 0; a < 3; a++) swap(p.lean[a], o.lean[a]);
      const Vec3 lacks = (had - p.v * p.mass - o.v * o.mass) * (1 / (p.mass + o.mass));
      p.v += lacks; o.v += lacks;
      swap(near[i], near[best]); for (int k = 0; k < m.substances; k++) swap(seen[k][i], seen[k][best]);
      edge[i] = edge[best] = false;  // enough for one step
      swaps++;
    }
  }

 private:
  int head[Grid::most], next[Matter::most];
  Grid::Near near[Matter::most];
  real room[Matter::most], seen[Matter::kinds][Matter::most];
  bool edge[Matter::most];
  bool turn = false;
  unsigned seed = 88172645u;
  real chance() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return real(seed & 0xffffff) / 16777216; }
  template <class T>
  static void swap(T& a, T& b) { const T t = a; a = b; b = t; }
  static real look(const Grid& g, const real* f, const Grid::Near& q) { real s = 0; g.eight(q, [&](int e, real w) { s += w * f[e]; }); return s; }
  // Sum over cells of the shares two places have in them.
  static real overlap(const Grid::Near& a, const Grid::Near& b) { if (a.first != b.first) return 0; real s = 1; for (int c = 0; c < 3; c++) s *= a.t[c] * b.t[c] + (1 - a.t[c]) * (1 - b.t[c]); return s; }
};

}  // namespace flow
