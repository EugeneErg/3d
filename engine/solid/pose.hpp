// Где что стоит в один миг: всё, что нужно, чтобы нарисовать. Ни скоростей, ни сил.
#pragma once
#include "body.hpp"
namespace law {
struct Pose { V x; M3 f; V place(V at) const { return x + f * at; } };
struct Scene { Pose block[Body::maxBlocks]; V ball; double time = 0; };
inline void between(const Scene& a, const Scene& b, int blocks, double time, Scene& out) {
  const D w = b.time > a.time ? most(0, least(1, D((time - a.time) / (b.time - a.time)))) : 0;
  for (int k = 0; k < blocks; k++) { out.block[k].x = a.block[k].x + (b.block[k].x - a.block[k].x) * w; out.block[k].f = a.block[k].f + (b.block[k].f - a.block[k].f) * w; }
  out.ball = a.ball + (b.ball - a.ball) * w;
  out.time = time;
}
}
