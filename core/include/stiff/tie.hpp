// Two bodies held together at a point: ice that has frozen on to something else. Three such points apart from each other hold them rigidly.
// Solved together with contacts, by the same small steps: the pull is whatever keeps both places together.
#pragma once
#include "body.hpp"
namespace stiff {
struct Tie { int a, b; Vec3 at, to; Vec3 ra, rb; Mat3 heavy; };  // at – in the frame of a, to – in the frame of b; the rest is worked out here

template <int Max, int Bodies> class Ties {
 public:
  Tie tie[Max]; int count = 0;
  void clear() { for (int i = 0; i < count; i++) group[tie[i].a] = group[tie[i].b] = 0; count = 0; }
  void add(int a, int b, Vec3 at, Vec3 to) {
    if (count == Max) return; Tie& t = tie[count++]; t = Tie{}; t.a = a; t.b = b; t.at = at; t.to = to; const int p = top(a), q = top(b); if (p != q) group[p] = q + 1;
  }
  // Who speaks for the lump this body is held in; itself, if it is on its own.
  int top(int a) const { while (group[a]) a = group[a] - 1; return a; }
  // Whatever is held together in one lump, directly or through others, does not collide within it: contacts would push against the ties without end.
  bool hold(int a, int b) const { return b >= 0 && count > 0 && top(a) == top(b); }
  // Held together, they sleep and wake together.
  void rouse(Body* body) { for (int i = 0; i < count; i++) { Body &a = body[tie[i].a], &b = body[tie[i].b]; if (!a.fixed && !b.fixed) a.calm = b.calm = min(a.calm, b.calm); } }
  // Where the places are now, and how heavy they feel. Anew at every small step: a crumb a millimetre across turns by a radian in a few of them.
  void aim(const Body* body) {
    for (int i = 0; i < count; i++) {
      Tie& t = tie[i]; const Body &a = body[t.a], &b = body[t.b]; t.ra = a.q.matrix() * t.at; t.rb = b.q.matrix() * t.to;
      Vec3 k[3]; for (int c = 0; c < 3; c++) { Vec3 e; e[c] = 1; k[c] = e * (a.inverseMass + b.inverseMass) + cross(a.inverseInertia * cross(t.ra, e), t.ra) + cross(b.inverseInertia * cross(t.rb, e), t.rb); }
      const real d = dot(k[0], cross(k[1], k[2])); const real u = d > 0 ? 1 / d : 0;
      const Vec3 p = cross(k[1], k[2]) * u, q = cross(k[2], k[0]) * u, r = cross(k[0], k[1]) * u; t.heavy = {{{p.x, q.x, r.x}, {p.y, q.y, r.y}, {p.z, q.z, r.z}}};
    }
  }
  // h – the small step; what has drifted apart is brought back over a few of them.
  void solve(Body* body, real h, bool relax) {
    for (int round = 0; round < rounds; round++) for (int i = 0; i < count; i++) {
      Tie& t = tie[i]; Body &a = body[t.a], &b = body[t.b]; const Vec3 off = a.x + t.ra - b.x - t.rb;
      const Vec3 miss = a.v + cross(a.w, t.ra) - b.v - cross(b.w, t.rb) + off * (relax ? 0 : back / h), push = t.heavy * miss * -1;
      a.v += push * a.inverseMass; a.w += a.inverseInertia * cross(t.ra, push); b.v = b.v - push * b.inverseMass; b.w = b.w - b.inverseInertia * cross(t.rb, push);
    }
  }

 private:
  static constexpr int rounds = 2; static constexpr real back = 0.2f;  // rounds of the solver in a small step; share of the drift taken back in one
  int group[Bodies] = {};  // another body of the same lump, counted from one; 0 – it speaks for the lump itself
};
}
