// Удар кончился: каждый кусок летит и вертится целиком, дрожь внутри уже не считаем.
// Об пол и друг о друга здесь не стукаются: дальше куски должен вести мир жёстких тел.
#pragma once
#include "body.hpp"
namespace law {
inline void coast(Body& body, D by) {
  D share; body.pieces(share);
  for (int g = 0; g < body.blocks; g++) if (body.block[g].group == g) {
    D all = 0; V c, p, l; M3 i;
    auto each = [&](auto act) { for (int k = 0; k < body.blocks; k++) if (body.block[k].group == g) act(body.block[k]); };
    each([&](Block& b) { all += b.mass; c += b.x * b.mass; p += b.v * b.mass; });
    c = c * (1 / all); p = p * (1 / all);
    each([&](Block& b) {
      const M3 s = inverse(b.lazy, det(b.lazy)); const V r = b.x - c;  // момент второго порядка блока, поворот формы мал по сравнению с точностью здесь
      const D own = (s.a[0][0] + s.a[1][1] + s.a[2][2]) * 2 / 3, rr = dot(r, r) * b.mass + own, q[3] = {r.x, r.y, r.z};
      l += cross(r, b.v - p) * b.mass + V{b.df.a[2][1] - b.df.a[1][2], b.df.a[0][2] - b.df.a[2][0], b.df.a[1][0] - b.df.a[0][1]} * (own / 2);
      for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) i.a[u][w] += (u == w ? rr : 0) - b.mass * q[u] * q[w];
    });
    const V turn = inverse(i, det(i)) * l;
    M3 spin; spin.a[0][1] = -turn.z; spin.a[0][2] = turn.y; spin.a[1][0] = turn.z; spin.a[1][2] = -turn.x; spin.a[2][0] = -turn.y; spin.a[2][1] = turn.x;
    each([&](Block& b) {
      b.v = p + cross(turn, b.x - c); b.df = spin * b.f; b.x += b.v * by;
      for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) b.f.a[u][w] += b.df.a[u][w] * by;
    });
  }
  for (int k = 0; k < body.obstacles; k++) body.around[k]->move(by);
  body.time += by;
}
}
