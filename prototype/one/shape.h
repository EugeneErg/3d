// Форма, которой касаются: жёсткая, шар или часть-тетраэдр. Где она сейчас и за что её держать.
#pragma once
#include "hull.h"
#include "hold.h"
#include "matter.h"
struct Shape {
  const Matter* m; Hull hull; D round = 0, size; Hold who; bool alive = true; // hull жёсткой – в её осях, у части пуст; round – радиус, если шар; size – сторона куба того же объёма
  bool held(const std::vector<Unknown>& u) const { return u[who.who[0]].held; }
  D mass(const std::vector<Unknown>& u) const { D w = 0; for (int k = 0; k < who.many; k++) if (!u[who.who[k]].held) w += u[who.who[k]].mass; return w; }
  Hull placed(const std::vector<Unknown>& u) const {
    if (!who.stiff) { Hull h = tetHull(); for (int k = 0; k < 4; k++) h.corners[k] = u[who.who[k]].at; return h; }
    Hull h = hull; auto& k = u[who.who[0]]; M r = matrix(k.turn); for (V& c : h.corners) c = k.at + mul(r, c); return h;
  }
  Hold hold(const std::vector<Unknown>& u, V p) const {
    Hold h = who; if (h.stiff) { auto& k = u[h.who[0]]; if (round > 0) { h.round = true; h.from = k.turn; h.arm = p - k.at; return h; } h.arm = mul(turned(matrix(k.turn)), p - k.at); return h; }
    V o = u[h.who[0]].at, x = mul(inverse(columns(u[h.who[1]].at - o, u[h.who[2]].at - o, u[h.who[3]].at - o)), p - o);
    h.share[0] = 1 - x.x - x.y - x.z; h.share[1] = x.x; h.share[2] = x.y; h.share[3] = x.z; return h;
  }
};
inline bool meet(const Shape& a, const Hull& ha, const Shape& b, const Hull& hb, const std::vector<Unknown>& u, D reach, Meeting& m) {
  if (a.round > 0) return meetBall(u[a.who.who[0]].at, a.round, hb, reach, m);
  if (b.round <= 0) return meet(ha, hb, reach, m);
  if (!meetBall(u[b.who.who[0]].at, b.round, ha, reach, m)) return false;
  m.out = m.out * -1; for (auto& s : m.spots) std::swap(s.one, s.two); return true;
}
