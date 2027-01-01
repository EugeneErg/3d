// Жители двора одним списком: бруски закона, обломки, брошенные шары, песчинки и тела из клеток – подтаявшие и намёрзшие. Кто их ведёт, мир или закон, здесь спрятано.
#pragma once
#include "../../../prototype/law/yard.hpp"
#include "shelf.hpp"
namespace law {
class Folk {
 public:
  // Место в списке у каждого одно, пока он жив: сначала бруски, за ними обломки, шары и тела мира – у них место по номеру в мире.
  static constexpr int stones = Yard::most_, shots = stones + Yard::stones_, grains = shots + Yard::shots_, all = grains + stiff::World::maxBodies;
  Yard& yard; stiff::World& world;
  explicit Folk(Yard& y) : yard(y), world(y.world) {}

  // Порядок тот же, в каком тела раскладывает картинке lay (law.cpp): по нему видеокарта находит блоки тела.
  template <class Do> void each(Do&& act) const {
    static bool thrown[stiff::World::maxBodies]; static int shot[stiff::World::maxBodies]; for (int i = 0; i < world.bodies; i++) thrown[i] = false;
    for (int k = 0; k < yard.shots; k++) if (yard.shot[k].alive && yard.shot[k].id >= 0) thrown[yard.shot[k].id] = true, shot[yard.shot[k].id] = k;
    for (int k = 0; k < yard.things; k++) if (yard.thing[k].alive) act(k);
    for (int k = 0; k < yard.stones; k++) if (yard.stone[k].alive) act(stones + k);
    for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && (b.ball || b.lump >= 0)) act(thrown[i] ? shots + shot[i] : grains + i);
    for (int k = 0; k < yard.shots; k++) if (yard.shot[k].alive && yard.shot[k].id < 0) act(shots + k);
  }
  bool alive(int k) const {
    if (k < stones) return yard.thing[k].alive; if (k < shots) return yard.stone[k - stones].alive; if (k < grains) return yard.shot[k - shots].alive;
    const stiff::Body& b = world.body[k - grains]; return k - grains < world.bodies && b.alive && (b.ball || b.lump >= 0);
  }
  // Номер тела в мире; –1 – его сейчас ведёт закон.
  int body(int k) const { return k < stones ? yard.thing[k].id : k < shots ? yard.stone[k - stones].id : k < grains ? yard.shot[k - shots].id : k - grains; }
  bool lumpy(int k) const { return k >= grains && world.body[k - grains].lump >= 0; }
  int blocks(int k) const { return k < stones ? yard.thing[k].body.blocks : 1; }
  int stuff(int k) const { if (k < stones) return yard.thing[k].stuff; if (k < shots) return yard.stone[k - stones].stuff; if (k < grains) return yard.shot[k - shots].stuff; return world.body[k - grains].stuff; }
  // От какого бруска: его кусками могут стать только они. –1 – сам по себе.
  int from(int k) const { return k < stones ? yard.thing[k].from : k < shots ? yard.stone[k - stones].from : -1; }
  Yard::Motion moving(int k) const {
    if (k < stones) return yard.moving(yard.thing[k]); const int id = body(k); if (id >= 0) return {wide(world.body[id].v), wide(world.body[id].w)};
    return yard.moving(yard.shot[k - shots]);
  }
  void urge(int k, const Yard::Motion& off) {
    if (k < stones) yard.urge(yard.thing[k], off); else if (k >= shots && k < grains) yard.urge(yard.shot[k - shots], off);
    else { world.body[body(k)].v += narrow(off.velocity); world.body[body(k)].w += narrow(off.spin); }
  }
  // Оси, в которых тело помнит себя: у бруска и обломка – оси целого бруска, у остальных – свои, от середины.
  Place axes(int k) const {
    if (k < stones) return yard.where(yard.thing[k]);
    const int id = body(k); if (id < 0) { V at; D r; int s; yard.flying(at, r, s); return {one(), at}; }
    const stiff::Body& b = world.body[id]; if (k >= shots) return {wide(b.q.matrix()), wide(b.x)};
    const Yard::Stone& s = yard.stone[k - stones]; const M3 turn = wide(b.q.matrix()) * s.turn; return {turn, wide(b.x) - turn * s.middle};
  }
  // Весомость куска целиком. middle – середина в его осях.
  struct Weight { D mass, bulk; V middle; M3 loose; };
  Weight weight(int k) const {
    if (k < stones) { const Body& b = yard.thing[k].body; const Solid s = solid(b); return {s.mass, s.mass / b.m.density, s.middle, s.loose}; }
    const D density = world.stuff[stuff(k)].density;
    if (k < shots) { const Yard::Stone& s = yard.stone[k - stones]; stiff::Moments m; m.add(s.shape); return {m.volume * density, m.volume, s.middle, wide(stiff::inverse(m.inertia() * density).full())}; }
    const int id = body(k);
    if (lumpy(k)) { const stiff::Moments m = world.frozen.moments(world.body[id].lump); return {m.volume * density, m.volume, {}, wide(stiff::inverse(m.inertia() * density).full())}; }
    D r; if (id >= 0) r = world.body[id].radius; else { V at; int s; yard.flying(at, r, s); } const D bulk = D(4.18879) * r * r * r, mass = bulk * density; return {mass, bulk, {}, one() * (1 / (D(0.4) * mass * r * r))};
  }
};
}
