// Разрезать кусок на неровные блоки одного размера. Размер – точность счёта, вещество его не задаёт.
#pragma once
#include "stiff/world.hpp"
namespace strike {
// Случайные места не ближе размера блока друг к другу: сколько влезет.
inline int scatter(const stiff::Polyhedron& shape, stiff::real size, unsigned& dice, stiff::Vec3* seed, int room) {
  using namespace stiff;
  Vec3 lo = {1e30f, 1e30f, 1e30f}, hi = lo * -1;
  for (int v = 0; v < shape.vertices; v++) for (int a = 0; a < 3; a++) lo[a] = min(lo[a], shape.vertex[v][a]), hi[a] = max(hi[a], shape.vertex[v][a]);
  auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return real(dice & 0xffffff) / 16777216; };
  int seeds = 0;
  for (int missed = 0; missed < 3000 && seeds < room;) {
    const Vec3 x = {lo.x + (hi.x - lo.x) * chance(), lo.y + (hi.y - lo.y) * chance(), lo.z + (hi.z - lo.z) * chance()};
    bool good = true;
    for (int f = 0; f < shape.faces && good; f++) good = dot(shape.face[f].normal, x) < shape.face[f].distance - size / 4;
    for (int o = 0; o < seeds && good; o++) { const Vec3 d = seed[o] - x; good = dot(d, d) > size * size; }
    if (good) seed[seeds++] = x, missed = 0; else missed++;
  }
  return seeds;
}
}
