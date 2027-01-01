// После удара: куски и шар становятся телами мира жёстких тел. Там пол, столкновения и покой; рваться они больше не могут.
// Уцелевшее целиком ещё дрожит и распрямляется в полёте: резина обязана вернуть форму.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "pose.hpp"
#include "slow.hpp"
#include "solid.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
class After {
 public:
  bool here = false;
  After() { open(); }
  void open() { here = lively = false; round = -1; for (int& c : carrier) c = -1; }
  // Опыт ещё идёт, а часть блоков уже вышла из счёта: они уезжают в мир сразу.
  void shed(stiff::World& world, Body& b, V place, int stuff_) {
    body = &b; stuff = stuff_; bool any = false;
    for (int k = 0; k < b.blocks; k++) any |= b.block[k].gone && carrier[k] < 0;
    if (!any) return;
    D share; b.pieces(share);
    for (int g = 0; g < b.blocks; g++) if (b.block[g].group == g && b.block[g].gone && carrier[g] < 0) { each(b, g, [](Block& q, int) { q.v = q.flew; q.df = q.reeled; }); const Solid s = solid(b, g); give(world, g, s, {one(), place}, s.velocity, s.spin); each(b, g, [](Block& q, int) { q.v = {}; q.df = {}; }); }
  }
  // Место тела в мире – place; stuff – номер его вещества.
  void take(stiff::World& world, Body& b, V place, int stuff_) {
    for (int k = 0; k < b.blocks; k++) if (carrier[k] < 0) b.block[k].reclaim();
    D share; const int parts = b.pieces(share);
    body = &b; stuff = stuff_; round = -1; here = true; stride = 1; lively = false;
    for (int g = 0; g < b.blocks; g++) if (b.block[g].group == g && carrier[g] < 0) {
      const Solid s = solid(b, g);
      give(world, g, s, {one(), place}, s.velocity, s.spin);
      if (parts == 1) { strip(b, s.middle, s.velocity, s.spin); lively = trembles(); }
    }
  }
  // То же вместе с шаром; steel – его вещество.
  void take(stiff::World& world, Body& b, const Ball& ball, V place, int stuff_, int steel) {
    take(world, b, place, stuff_);
    const int id = world.addBall(steel, narrow(ball.x() + place), ball.radius, narrow(ball.v));
    world.body[id].inverseMass = 1 / ball.mass;
    round = id;
  }
  // Кусок, в котором блок k, держит захват: дальше он стоит на месте.
  void pin(stiff::World& world, int k) { stiff::Body& o = world.body[carrier[k]]; o.fixed = true; o.inverseMass = 0; o.inverseInertia = {}; o.v = o.w = {}; }
  // Дрожь за dt секунд – в осях летящего тела; slow – чем её считать, один на всех. Мир узнаёт новую форму, когда она успокоится.
  void live(stiff::World& world, Slow& slow, D dt) {
    if (!lively) return;
    if (!slow.quiver(*body, least(dt, stride))) { stride = least(dt, stride) / 4; return; }  // не далось: форма отстанет от полёта, но кадр не ждёт
    stride *= 2;
    const Solid s = solid(*body, body->block[0].group);
    strip(*body, s.middle, s.velocity, s.spin);
    for (int k = 0; k < body->blocks; k++) stood[k] = {body->block[k].x() - s.middle, body->block[k].f()};
    if (trembles()) return;
    lively = false;
    const stiff::Body o = world.body[carrier[0]]; const M3 r = turned(o);
    world.remove(carrier[0]);
    give(world, body->block[0].group, s, {r, wide_(o.x) - r * s.middle}, wide_(o.v), wide_(o.w));
  }
  // Где блоки сейчас: каждый едет на своём теле.
  void see(const stiff::World& world, V place, double time, Scene& out) const {
    for (int k = 0; k < body->blocks; k++) if (carrier[k] >= 0) {
      const stiff::Body& b = world.body[carrier[k]]; const M3 turn = turned(b);
      out.block[k] = {wide_(b.x) - place + turn * stood[k].x, turn * stood[k].f};
    }
    if (round >= 0) out.ball = wide_(world.body[round].x) - place;
    out.time = time;
  }

  bool took(int k) const { return carrier[k] >= 0; }
  bool carries() const { if (body) for (int k = 0; k < body->blocks; k++) if (took(k)) return true; return false; }

 private:
  Body* body = nullptr; bool lively = false; D stride = 1;  // дрожит ли ещё; самый длинный шаг, который удаётся, с
  int carrier[Body::maxBlocks] = {}, round = -1, stuff = 0;
  Pose stood[Body::maxBlocks];

  static V wide_(Vec3 v) { return {v.x, v.y, v.z}; }
  static M3 turned(const stiff::Body& b) { const stiff::Mat3 r = b.q.matrix(); M3 t; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) t.a[u][w] = r(u, w); return t; }
  template <class Act> static void each(Body& b, int g, Act act) { for (int k = 0; k < b.blocks; k++) if (b.block[k].group == g) act(b.block[k], k); }
  bool trembles() const {
    double joules = 0; D volume = 0;
    for (int k = 0; k < body->blocks; k++) joules += body->block[k].energy(body->of(k), body->along), volume += body->block[k].volume;
    return marks(body->m, D(joules), volume);
  }
  // Кусок g – телом в мир; at – где его оси.
  void give(stiff::World& world, int g, const Solid& s, const Place& at, V velocity, V spin) {
    static Polyhedron part[Body::maxBlocks]; static int own[Body::maxBlocks];
    Body& b = *body; int n = 0;
    each(b, g, [&](Block&, int k) { own[k] = n++; });
    each(b, g, [&](Block& q, int k) {
      Polyhedron& o = part[own[k]]; o = b.shape[k];
      const M3 f = at.turn * q.f(), up = upturned(f); const V r = at.turn * (q.x() - s.middle);
      for (int v = 0; v < o.vertices; v++) o.vertex[v] = narrow(r + f * wide_(o.vertex[v]));
      for (int w = 0; w < o.faces; w++) {
        stiff::Face& a = o.face[w];
        V flat = up * wide_(a.normal); flat = flat * (1 / len(flat));
        a.normal = narrow(flat); a.distance = dot(a.normal, o.vertex[o.loop[a.first]]);
        if (a.neighbour >= 0) { if (b.block[a.neighbour].group != g) a.neighbour = -1, a.fresh = true; else a.neighbour = own[a.neighbour]; }
      }
    });
    const int id = world.addLump(stuff, part, n, narrow(at.out(s.middle)), narrow(velocity), narrow(spin));
    each(b, g, [&](Block& q, int k) { carrier[k] = id; const V x = at.out(q.x()) - wide_(world.body[id].x); stood[k] = {x, at.turn * q.f()}; });
  }
};
}
