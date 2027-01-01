// Кусок тела целиком: масса, середина, инерция и общее движение – и как отнять его у блоков, оставив внутри одну дрожь.
#pragma once
#include "body.hpp"
#include "place.hpp"
namespace law {
struct Solid { D mass; V middle; M3 loose; V velocity, spin; };  // loose – обратный момент инерции; всё в осях тела
// own – какие блоки считать.
template <class Own> Solid solidOf(const Body& b, Own&& own) {
  D mass = 0; V c, p, l; M3 i;
  for (int n = 0; n < b.blocks; n++) if (const Block& q = b.block[n]; own(q)) mass += q.mass, c += q.x() * q.mass, p += q.v * q.mass;
  c = c * (1 / mass); p = p * (1 / mass);
  for (int n = 0; n < b.blocks; n++) {  // момент импульса и инерции блока, как он сейчас изогнут: второй момент F·S·Fᵀ, скорость его – Ḟ·S·Fᵀ
    const Block& q = b.block[n];
    if (!own(q)) continue;
    const M3 s = inverse(q.lazy), now = q.f() * s * flip(q.f()), turns = q.df * s * flip(q.f()); const V r = q.x() - c;
    const D all = now.a[0][0] + now.a[1][1] + now.a[2][2] + dot(r, r) * q.mass, at[3] = {r.x, r.y, r.z};
    l += cross(r, q.v - p) * q.mass + V{turns.a[2][1] - turns.a[1][2], turns.a[0][2] - turns.a[2][0], turns.a[1][0] - turns.a[0][1]};
    for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) i.a[u][w] += (u == w ? all : 0) - now.a[u][w] - q.mass * at[u] * at[w];
  }
  const M3 loose = inverse(i);
  return {mass, c, loose, p, loose * l};
}
inline Solid solid(const Body& b, int g) { return solidOf(b, [g](const Block& q) { return q.group == g; }); }
inline Solid solid(const Body& b) { return solidOf(b, [](const Block&) { return true; }); }
inline void strip(Body& b, V middle, V velocity, V spin) {
  const M3 turns = spinning(spin);
  for (int n = 0; n < b.blocks; n++) { Block& q = b.block[n]; q.v = q.v - velocity - cross(spin, q.x() - middle); q.df = q.df - turns * q.f(); }
}
}
