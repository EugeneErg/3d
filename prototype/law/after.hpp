// После удара: куски и шар становятся телами мира жёстких тел. Там пол, столкновения и покой; гнуться и рваться они больше не могут.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "pose.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
class After {
 public:
  bool here = false;
  // Место тела в мире – place; stuff – номер его вещества.
  void take(stiff::World& world, Body& b, V place, int stuff) {
    static Polyhedron part[Body::maxBlocks]; static int own[Body::maxBlocks];
    D share; b.pieces(share);
    for (int g = 0; g < b.blocks; g++) if (b.block[g].group == g) {
      D mass = 0; V c, p, l; M3 i; int n = 0;
      auto each = [&](auto act) { for (int k = 0; k < b.blocks; k++) if (b.block[k].group == g) act(b.block[k], k); };
      each([&](Block& q, int k) { own[k] = n++; mass += q.mass; c += q.x() * q.mass; p += q.v * q.mass; });
      c = c * (1 / mass); p = p * (1 / mass);
      each([&](Block& q, int k) {
        // Момент импульса и инерция блока, как он сейчас изогнут: второй момент F·S·Fᵀ, скорость его – Ḟ·S·Fᵀ.
        const M3 s = inverse(q.lazy), now = q.f() * s * flip(q.f()), turns = q.df * s * flip(q.f()); const V r = q.x() - c;
        const D wide = now.a[0][0] + now.a[1][1] + now.a[2][2] + dot(r, r) * q.mass, at[3] = {r.x, r.y, r.z};
        l += cross(r, q.v - p) * q.mass + V{turns.a[2][1] - turns.a[1][2], turns.a[0][2] - turns.a[2][0], turns.a[1][0] - turns.a[0][1]};
        for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) i.a[u][w] += (u == w ? wide : 0) - now.a[u][w] - q.mass * at[u] * at[w];
        Polyhedron& s_ = part[own[k]];
        s_ = b.shape[k];
        const M3 up = upturned(q.f());
        for (int v = 0; v < s_.vertices; v++) s_.vertex[v] = narrow(r + q.f() * wide_(s_.vertex[v]));
        for (int f = 0; f < s_.faces; f++) {
          stiff::Face& a = s_.face[f];
          V n_ = up * wide_(a.normal); n_ = n_ * (1 / len(n_));
          a.normal = narrow(n_); a.distance = dot(a.normal, s_.vertex[s_.loop[a.first]]);
          if (a.neighbour >= 0 && b.block[a.neighbour].group != g) a.neighbour = -1, a.fresh = true;
        }
      });
      for (int k = 0; k < n; k++) for (int f = 0; f < part[k].faces; f++) if (int& o = part[k].face[f].neighbour; o >= 0) o = own[o];
      const int id = world.addLump(stuff, part, n, narrow(c + place), narrow(p), narrow(inverse(i) * l));
      each([&](Block& q, int k) { carrier[k] = id; stood[k] = {q.x() + place - wide_(world.body[id].x), q.f()}; });
    }
    round = -1; here = true; blocks = b.blocks;
  }
  // То же вместе с шаром; steel – его вещество.
  void take(stiff::World& world, Body& b, const Ball& ball, V place, int stuff, int steel) {
    take(world, b, place, stuff);
    const int id = world.addBall(steel, narrow(ball.x() + place), ball.radius, narrow(ball.v));
    world.body[id].inverseMass = 1 / ball.mass;
    round = id;
  }
  // Где блоки сейчас: каждый едет на своём теле.
  void see(const stiff::World& world, V place, double time, Scene& out) const {
    for (int k = 0; k < blocks; k++) {
      const stiff::Body& b = world.body[carrier[k]];
      const stiff::Mat3 r = b.q.matrix();
      M3 turn; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) turn.a[u][w] = r(u, w);
      out.block[k] = {wide_(b.x) - place + turn * stood[k].x, turn * stood[k].f};
    }
    if (round >= 0) out.ball = wide_(world.body[round].x) - place;
    out.time = time;
  }

 private:
  static V wide_(Vec3 v) { return {v.x, v.y, v.z}; }
  int carrier[Body::maxBlocks], round = -1, blocks = 0;
  Pose stood[Body::maxBlocks];
};
}
