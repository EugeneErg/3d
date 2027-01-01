// Обломки в один блок: лежат и летят в мире жёстких тел, от удара колются дальше, пока не станут песком (crumb.hpp).
#pragma once
#include "ground.hpp"
namespace law {
class Rubble {
 public:
  int crumbled = 0;  // сколько измельчилось в песчинки
  explicit Rubble(Ground& g) : on(g), world(g.world) {}

  // Поставить обломок: p – место осей его бруска.
  void lay(Ground::Stone& s, const Place& p, const Ground::Motion& m) {
    static Polyhedron one_; one_ = s.shape;
    for (int v = 0; v < one_.vertices; v++) one_.vertex[v] = narrow(p.turn * wide(one_.vertex[v]));
    for (int e = 0; e < one_.faces; e++) one_.face[e].normal = narrow(p.turn * wide(one_.face[e].normal));
    s.turn = p.turn;
    s.id = world.addLump(s.stuff, &one_, 1, narrow(p.out(s.middle)), narrow(m.velocity), narrow(m.spin));
  }
  // Что почувствовали обломки за шаг мира: самый быстрый удар каждой пары и его энергия. Она делится по податливости: мягкому достаётся больше.
  void feel() {
    static int whose[stiff::World::maxBodies];
    for (int i = 0; i < world.bodies; i++) whose[i] = -1;
    bool any = false;
    for (int k = 0; k < on.stones; k++) if (on.stone[k].alive) whose[on.stone[k].id] = k, any = true;
    if (!any) return;
    static D got[Ground::stones_]; static V along[Ground::stones_]; for (int k = 0; k < on.stones; k++) got[k] = 0;
    for (int i = 0; i < world.contacts;) {
      const stiff::Contact& c = world.contact[i]; D into = 0, bears = 0;  // bears – какая масса упирается: угол, попавший мимо середины, больше раскручивает, чем давит
      int j = i;
      for (; j < world.contacts && world.contact[j].a == c.a && world.contact[j].b == c.b; j++) if (const stiff::Contact& at = world.contact[j]; at.total > 0 && at.approach > into) into = at.approach, bears = at.normalMass;
      const int p = whose[c.a], q = c.b < 0 ? -1 : whose[c.b];
      if ((p >= 0 || q >= 0) && into > 0) {
        const stiff::Body& a = world.body[c.a];
        const D joules = into * into * bears / 2, own = springy(a.stuff), other = c.b >= 0 ? springy(world.body[c.b].stuff) : on.walls ? on.wall[0].elastic : D(1e30);  // стены у комнаты одинаковые
        auto feels = [&](int k, D share) { if (k >= 0 && joules * share > got[k]) got[k] = joules * share, along[k] = wide(c.normal); };
        feels(p, other / (own + other)); feels(q, own / (own + other));
      }
      i = j;
    }
    for (int k = 0, now = on.stones; k < now; k++) if (on.stone[k].alive && got[k] > 0 && on.stone[k].crumb.hit(got[k]) && on.stone[k].crumb.parts(on.matter[on.stone[k].stuff], got[k])) cleave(on.stone[k], got[k], along[k]);
  }

 private:
  Ground& on; stiff::World& world;
  D springy(int stuff) const { const Matter& m = on.matter[stuff]; return young(m); }  // модуль Юнга
  // Обломок лопнул от joules вдоль way (в осях мира). Сжатое рвётся поперёк: трещина идёт вдоль силы и поперёк самого длинного, что осталось (Hiramatsu и Oka).
  // Раскол забрал свою работу, остаток – половинкам поровну: хватит и на них – расколются тоже. Так размер осколков выходит из энергии удара.
  void cleave(Ground::Stone& s, D joules, V way) {
    const stiff::Body b = world.body[s.id]; const Ground::Motion m{wide(b.v), wide(b.w)};
    s.turn = wide(b.q.matrix()) * s.turn;
    world.remove(s.id); s.id = -1;
    split(s, {s.turn, wide(b.x) - s.turn * s.middle}, m, wide(b.x), joules, flip(s.turn) * way);
  }
  // s – обломок, которого сейчас нет в мире; hub – вокруг чего он вращался; way – в осях бруска.
  void split(Ground::Stone& s, const Place& p, const Ground::Motion& m, V hub, D joules, V way) {
    auto rest = [&](Ground::Stone& one_) {
      const V x = p.out(one_.middle), v = m.velocity + cross(m.spin, x - hub);
      if (one_.crumb.dust()) { world.addBall(on.dust_[one_.stuff], narrow(x), power(one_.crumb.volume / D(4.18879), D(1) / 3), narrow(v)); one_.alive = false; crumbled++; }
      else lay(one_, p, {v, m.spin});
    };
    int k = 0; while (k < on.stones && on.stone[k].alive) k++;
    V tip; for (int v = 0; v < s.shape.vertices; v++) { const V r = wide(s.shape.vertex[v]), side = r - way * dot(r, way); if (dot(side, side) > dot(tip, tip)) tip = side; }
    if (k == Ground::stones_ || s.crumb.dust() || dot(tip, tip) == 0) { rest(s); return; }
    if (k == on.stones) on.stones++;
    const D left = (joules - s.crumb.holds) / 2;
    Ground::Stone& other = on.stone[k]; other = s; const V n = tip * (1 / len(tip));
    s.shape.cut(narrow(n), 0, -1, true); other.shape.cut(narrow(n * -1), 0, -1, true);
    Ground::Stone* const both[2] = {&s, &other};
    for (Ground::Stone* half : both) {
      stiff::Moments all; all.add(half->shape); const Vec3 c = all.centre();
      half->shape.move(c * -1); half->middle += wide(c); half->crumb.open(on.matter[s.stuff], all.volume);
    }
    for (Ground::Stone* half : both) if (half->crumb.hit(left) && half->crumb.parts(on.matter[s.stuff], left)) split(*half, p, m, hub, left, way); else rest(*half);
  }
};
}
