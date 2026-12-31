// Испытания для страницы: до четырёх образцов рядом, каждый в своей машине.
#include "host.hpp"
#include "rigs.hpp"
#include "drawing.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
constexpr int chips = 3;  // чем рисовать камни в бетоне: гранит, как в stuffs у страницы
constexpr int most_ = 7, kinds = 8, room = 140000;  // образцов рядом; веществ, дальше по счёту – сталь машин
struct Bench {
  Large body; Steady run; Puller puller; Presser presser; Cutter cutter; Bender bender; Gun gun; Drawer drawer; Beam beam; Rig* rig; After after; Drawing<> drawing; Scene now;
  V at; D fast; int kind;  // где стоит; во сколько раз показ быстрее опыта; вещество
} bench[most_];
stiff::World world; Slow slow;  // куда падают осколки; чем распрямлять уцелевшее
int benches = 0, stuff[most_], steel; bool flying = false;  // есть ли в мире что-то, пока опыты ещё идут
Corner corner[room];
struct Round { float at[3], radius, turn[4], stuff, heat; } round_[most_];
Pose swollen(const Block& q, D times) { const V x = q.x(), r = q.rest; const M3 f = q.f(); return {r + (x - r) * times, one() + (f - one()) * times}; }  // сдвиг и деформация блока, увеличенные для глаза
V middle(const Bench& b) { return b.at + V{0, b.rig->base(), 0}; }
}
// Сколько образцов и где середина ряда. Дальше – по одному add.
EXPORT void open(float x, float z) {
  benches = 0; flying = false;
  world.open({2 * x, 1, 2 * z}); world.gravity.clear(); world.gravity.add({x, -6.371e6f, z}, 3.982e14f);
  stiff::Stuff s; s.density = iron.density; s.friction = slides; steel = world.addStuff(s);
}
EXPORT void add(int kind, int way, float grain, float pace, float fast, float x, float z, int dice) {
  static const Mix row[kinds] = {iron, lead, rubber, granite, wood, wood, concrete, concrete};  // дерево дважды: вдоль волокон и поперёк; бетон дважды: простой и с прутом
  constexpr int caged = 7;
  Bench& b = bench[benches]; Rig* const rigs[7] = {&b.puller, &b.presser, &b.cutter, &b.bender, &b.gun, &b.drawer, &b.beam}; b.beam.caged = kind == caged; constexpr int bends = 3, shoots = 4;
  b.rig = rigs[way]; b.at = {x, 0, z}; b.fast = fast; b.kind = kind; b.after.open();
  const bool lies = way == bends || way == shoots; const V loads = lies ? V{1, 0, 0} : V{0, 1, 0}, aside = lies ? V{0, 1, 0} : V{1, 0, 0};  // «вдоль» – как лежит брусок: у балки волокна идут по длине, у выстрела – навстречу шару
  b.body.along[0] = kind == 5 ? aside : loads;
  b.rig->open(b.body, b.run, row[kind], pace, grain, unsigned(dice));
  b.drawing.open(b.body, false);
  stiff::Stuff s; const Mix& m = row[kind]; s.density = m.base.density * (1 - m.share) + m.inlay.density * m.share; s.friction = m.base.rubs; s.bounce = 0.1f; stuff[benches] = world.addStuff(s);
Slab p[slabs_]; const int n = b.rig->slabs(p);
  for (int i = 0; i < n; i++) if (b.rig->stays(i)) { const V h = (p[i].high - p[i].low) * D(.5), c = middle(b) + (p[i].low + p[i].high) * D(.5); world.addBox(steel, {c.x, c.y, c.z}, {h.x, h.y, h.z}, {}, true); }
  Barrel rolls[3]; const int r = b.rig->barrels(rolls);
  for (int i = 0; i < r; i++) if (!rolls[i].upright) { const V c = middle(b) + rolls[i].at; const stiff::Polyhedron shape = barrel(rolls[i].radius, rolls[i].half, rolls[i].upright); stiff::Body& o = world.body[world.addLump(steel, &shape, 1, {c.x, c.y, c.z}, {}, {})]; o.fixed = true; o.inverseMass = 0; o.inverseInertia = {}; }
  benches++;
}
// Прожить dt секунд показа. Возвращает 1, пока разрыв не досчитан: звать снова, сколько позволит кадр.
EXPORT int press(int k, float dt, int limit) {
  Bench& b = bench[k];
  if (!b.rig->ended) {
    const int more = b.rig->step(dt * b.fast, limit);
    if (b.fast >= 1) b.after.shed(world, b.body, middle(b), stuff[k]), flying |= b.after.carries();  // у замедленного показа свои часы: там всё ждёт конца опыта
    return more;
  }
  if (!b.after.here) {
    b.rig->finish();
    if (const Ball* o = b.rig->ball()) b.after.take(world, b.body, *o, middle(b), stuff[k], steel); else b.after.take(world, b.body, middle(b), stuff[k]);
    for (int i = 0; i < b.body.blocks; i++) if (b.rig->holds(i)) b.after.pin(world, i);
  }
  b.rig->leave(dt);
  return 0;
}
// Осколки всех образцов живут в одном мире.
EXPORT void fall(float dt) {
  bool any = flying; for (int k = 0; k < benches; k++) any |= bench[k].after.here;
  if (!any) return;
  world.step(dt);
  for (int k = 0; k < benches; k++) if (Bench& b = bench[k]; b.after.here || b.after.carries()) { if (b.after.here) b.after.live(world, slow, dt); b.after.see(world, middle(b), 0, b.now); }
}
EXPORT int parted(int k) { return bench[k].rig->ended; }
EXPORT int split(int k) { D share; return bench[k].body.pieces(share) > 1; }
EXPORT int torn(int k) { return bench[k].body.cracked(); }
EXPORT float travels(int k) { return bench[k].rig->travels(); }
EXPORT float shows(int k) { return bench[k].rig->shows(); }
EXPORT float extra(int k) { return bench[k].rig->extra(); }
EXPORT float top(int k) { return bench[k].rig->base() + bench[k].rig->top(); }
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  int c = 0;
  for (int k = 0; k < benches; k++) {
    Bench& b = bench[k]; const V at = middle(b);
    if (!b.after.here) { for (int i = 0; i < b.body.blocks; i++) if (!b.after.took(i)) b.now.block[i] = swollen(b.body.block[i], b.rig->ended ? D(1) : b.rig->swells()); if (const Ball* o = b.rig->ball()) b.now.ball = o->x(); }
    for (int i = 0; i < b.body.blocks; i++) b.now.block[i].x += b.rig->shift(i) + V{0, at.y, 0};
    c += b.drawing.draw(b.body, b.now, at.x, at.z, float(b.kind), 293, corner + c, room - 144 - c, chips, kinds);
    for (int i = 0; i < b.body.blocks; i++) b.now.block[i].x += (b.rig->shift(i) + V{0, at.y, 0}) * -1;
    Slab p[slabs_]; const int n = b.rig->slabs(p);
    for (int i = 0; i < n && c + 36 <= room; i++) c += slab(corner + c, at + p[i].low, at + p[i].high, kinds);
    Barrel rolls[3]; const int r = b.rig->barrels(rolls);
    for (int i = 0; i < r && c + 400 <= room; i++) c += solid(corner + c, barrel(rolls[i].radius, rolls[i].half, rolls[i].upright), at + rolls[i].at, kinds);
  }
  return c;
}
// Плиты и ножи машин неподвижны и в счёт не идут.
EXPORT int objects() { int n = 0; D share; for (int k = 0; k < benches; k++) n += bench[k].body.pieces(share) + (bench[k].rig->ball() != nullptr); return n; }
EXPORT int particles() { int n = 0; for (int k = 0; k < benches; k++) n += bench[k].body.blocks + (bench[k].rig->ball() != nullptr); return n; }
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls() {
  int n = 0;
  for (int k = 0; k < benches; k++) if (const Ball* o = bench[k].rig->ball()) { const V x = bench[k].now.ball + middle(bench[k]); round_[n++] = {{x.x, x.y, x.z}, float(o->radius), {1, 0, 0, 0}, kinds, 293}; }
  return n;
}
