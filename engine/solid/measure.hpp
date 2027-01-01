// Что можно измерить у тела линейкой после удара. Одно и то же для страницы и для проверок.
#pragma once
#include "body.hpp"
namespace law {
// Высота самого бруска, а не его верха над полом: он подпрыгивает.
inline D height(const Body& b) {
  D top = -9, low = 9;
  for (int i = 0; i < b.blocks; i++) for (int v = 0; v < b.shape[i].vertices; v++) { const D y = b.block[i].place(wide(b.shape[i].vertex[v])).y; top = most(top, y); low = least(low, y); }
  return top - low;
}
// Вмятина: насколько середина верхней грани ниже её краёв, м. half – половины сторон бруска.
inline D dent(const Body& b, V half) {
  D mid = 0, edge = 0, mids = 0, edges = 0;
  for (int k = 0; k < b.outer; k++) {
    const Skin& s = b.skin[k];
    const V r = s.at + b.block[s.block].rest;
    if (r.y < 2 * half.y * 0.999) continue;
    const D far = root(r.x * r.x + r.z * r.z) / half.x, y = b.block[s.block].place(s.at).y;
    if (far < 0.12) mid += y * s.area, mids += s.area; else if (far > 0.8) edge += y * s.area, edges += s.area;
  }
  return mids > 0 && edges > 0 ? edge / edges - mid / mids : 0;
}
// Самое узкое место бруска: какая доля сечения поперёк way там осталась.
inline D narrow(const Body& b, V way) {
  D left = 1;
  for (int k = 0; k < b.blocks; k++) { const M3 f = b.block[k].f(); left = least(left, det(f) / len(f * way)); }
  return left;
}
constexpr float taper = 0.01f;  // концы образца на растяжение шире середины на 1 %: столько и разрешает ASTM E8, чтобы шейка не села у захвата
}
