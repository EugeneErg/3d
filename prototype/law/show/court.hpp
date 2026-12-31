// Как двор выглядит: углы тел и обломков, шары; куда попадает луч. Двор только читает.
#pragma once
#include "../yard.hpp"
#include "drawing.hpp"
namespace law {
struct Round { Vec3 at; float radius; stiff::Quat turn; float look, heat; };
class Court {
 public:
  int corners(Yard& yard, Corner* into, int room) {
    int c = 0;
    for (int k = 0; k < yard.things; k++) if (Yard::Thing& t = yard.thing[k]; t.alive) {
      if (t.fresh) drawing[k].open(t.body, false), t.fresh = false;
      const Place p = yard.where(t);
      for (int i = 0; i < t.body.blocks; i++) now.block[i] = {p.out(t.body.block[i].x()), p.turn * t.body.block[i].f()};
      c += drawing[k].draw(t.body, now, 0, 0, float(t.stuff), 293, into + c, room - c);
    }
    // Обломок – один многогранник, мир знает его целиком.
    for (int k = 0; k < yard.stones; k++) if (const Yard::Stone& s = yard.stone[k]; s.alive) {
      const stiff::Body& b = yard.world.body[s.id]; const Polyhedron& p = yard.world.piece[b.piece].shape; const stiff::Mat3 r = b.q.matrix();
      for (int f = 0; f < p.faces; f++) {
        const stiff::Face& a = p.face[f]; const Vec3 n = r * a.normal;
        for (int t = 1; t + 1 < a.count; t++) for (int u = 0; u < 3 && c < room; u++) {
          const Vec3 own = p.vertex[p.loop[a.first + (u ? t + u - 1 : 0)]], x = b.x + r * own; const V rest = wide(own) + s.middle;
          into[c++] = {{x.x, x.y, x.z}, {n.x, n.y, n.z}, {rest.x, rest.y, rest.z}, float(s.stuff) + (a.fresh ? 0.5f : 0.f), 293};
        }
      }
    }
    return c - c % 3;
  }
  static int balls(const Yard& yard, Round* into) {
    int n = 0; const stiff::World& world = yard.world;
    for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && b.ball) into[n++] = {b.x, b.radius, b.q, float(b.stuff), 293};
    V at; D radius; int stuff;
    if (yard.flying(at, radius, stuff)) into[n++] = {narrow(at), radius, {}, float(stuff), 293};
    return n;
  }
  static Crowd crowd(const Yard& yard) {
    Crowd c; V at; D radius; int stuff, balls = yard.flying(at, radius, stuff), shots = 0;
    for (int k = 0; k < yard.things; k++) if (yard.thing[k].alive) c.objects++, c.particles += yard.thing[k].body.blocks;
    for (int k = 0; k < yard.stones; k++) if (yard.stone[k].alive) c.objects++, c.particles++;
    for (int k = 0; k < yard.shots; k++) shots += yard.shot[k].alive;
    for (int i = 0; i < yard.world.bodies; i++) balls += yard.world.body[i].alive && yard.world.body[i].ball;
    return {c.objects + shots, c.particles + balls};  // остальные шары мира – крупинки: частицы, а не предметы
  }
  // На каком расстоянии луч from + way·t входит в тело или обломок; way – единица. Мимо – отрицательное.
  static D pick(const Yard& yard, V from, V way) {
    D best = -1;
    auto meet = [&](const Polyhedron& p, V y, V go) {
      D in = 0, out = best < 0 ? D(1e9) : best;
      for (int f = 0; f < p.faces; f++) { const V n = wide(p.face[f].normal); const D far = p.face[f].distance - dot(n, y), rate = dot(n, go); if (rate > 0) out = least(out, far / rate); else if (rate < 0) in = most(in, far / rate); else if (far < 0) return; }
      if (in > 0 && in < out) best = in;
    };
    for (int k = 0; k < yard.things; k++) if (const Yard::Thing& t = yard.thing[k]; t.alive) {
      const Place p = yard.where(t); const V y = p.in(from), go = flip(p.turn) * way;
      for (int i = 0; i < t.body.blocks; i++) { const Block& q = t.body.block[i]; const M3 back = inverse(q.f()); meet(t.body.shape[i], back * (y - q.x()), back * go); }
    }
    for (int k = 0; k < yard.stones; k++) if (const Yard::Stone& s = yard.stone[k]; s.alive) { const stiff::Body& b = yard.world.body[s.id]; const M3 home = flip(wide(b.q.matrix())); meet(yard.world.piece[b.piece].shape, home * (from - wide(b.x)), home * way); }
    return best;
  }

 private:
  Drawing<Yard::blocks> drawing[Yard::most_]; Scene now;
};
}
