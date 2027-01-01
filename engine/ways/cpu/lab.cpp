// Испытания ядра: до семи образцов рядом, каждый в своей машине (prototype/law/rigs.hpp). Здесь – вход и выход: поставить, нажать, прочитать датчик и отдать тела картинке.
#include "../../../prototype/law/show/host.hpp"
#include "../../../prototype/law/rigs.hpp"
#include "shelf.hpp"
using namespace law;
namespace {
constexpr int most_ = 7, kinds = 8, chips = kinds, machine = kinds + 1;  // образцов рядом; веществ; дальше по счёту – камни в бетоне и сталь машин и прутьев
struct Bench {
  Large body; Steady run; Puller puller; Presser presser; Cutter cutter; Bender bender; Gun gun; Drawer drawer; Beam beam; Rig* rig; After after; Scene now;
  V at; D fast; int kind;  // где стоит; во сколько раз показ быстрее опыта; вещество
} bench[most_];
stiff::World world; Slow slow; Shelf shelf;  // куда падают осколки; чем распрямлять уцелевшее
int benches = 0, stuff[most_], steel, look[machine + 1]; bool flying = false;  // есть ли в мире что-то, пока опыты ещё идут
Pose swollen(const Block& q, D times) { const V x = q.x(), r = q.rest; const M3 f = q.f(); return {r + (x - r) * times, one() + (f - one()) * times}; }  // сдвиг и деформация блока, увеличенные для глаза
V middle(const Bench& b) { return b.at + V{0, b.rig->base(), 0}; }
}
// Комната и где середина ряда. Дальше – по одному add.
EXPORT void open(float x, float z) {
  benches = 0; flying = false;
  world.open({2 * x, 1, 2 * z}); world.gravity.clear(); world.gravity.add({x, -6.371e6f, z}, 3.982e14f);
  stiff::Stuff s; s.density = iron.density; s.friction = slides; steel = world.addStuff(s);
}
// Под каким номером вещество what знает картинка.
EXPORT void paint(int what, int kind) { look[what] = kind; }
EXPORT void add(int kind, int way, float grain, float pace, float fast, float x, float z, int dice) {
  static const Mix row[kinds] = {iron, lead, rubber, granite, wood, wood, concrete, concrete};  // дерево дважды: вдоль волокон и поперёк; бетон дважды: простой и с прутом
  constexpr int across = 5, caged = 7, bends = 3, shoots = 4;
  Bench& b = bench[benches]; Rig* const rigs[7] = {&b.puller, &b.presser, &b.cutter, &b.bender, &b.gun, &b.drawer, &b.beam}; b.beam.caged = kind == caged;
  b.rig = rigs[way]; b.at = {x, 0, z}; b.fast = fast; b.kind = kind; b.after.open();
  const bool lies = way == bends || way == shoots; const V loads = lies ? V{1, 0, 0} : V{0, 1, 0}, aside = lies ? V{0, 1, 0} : V{1, 0, 0};  // «вдоль» – как лежит брусок: у балки волокна идут по длине, у выстрела – в торец
  b.body.along[0] = kind == across ? aside : loads;
  b.rig->open(b.body, b.run, row[kind], pace, grain, unsigned(dice));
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
// Разложить образцы и машины для картинки. Возвращает, сколько их.
EXPORT int lay() {
  shelf.clear();
  for (int k = 0; k < benches; k++) {
    Bench& b = bench[k]; const V at = middle(b);
    if (!b.after.here) { for (int i = 0; i < b.body.blocks; i++) if (!b.after.took(i)) b.now.block[i] = swollen(b.body.block[i], b.rig->ended ? D(1) : b.rig->swells()); if (const Ball* o = b.rig->ball()) b.now.ball = o->x(); }
    shelf.body(b.body, {one(), at}, [&](int i) { Pose p = b.now.block[i]; p.x += b.rig->shift(i); return p; }, [&](int i) { const int stone = b.body.block[i].stone; return look[stone > 0 ? chips : stone < 0 ? machine : b.kind]; });
    Slab p[slabs_]; const int n = b.rig->slabs(p);
    for (int i = 0; i < n; i++) { const V h = (p[i].high - p[i].low) * D(.5), c = (p[i].low + p[i].high) * D(.5); shelf.convex(stiff::Polyhedron::box(narrow(h)), at + c, {}, look[machine], c); }
    Barrel rolls[3]; const int r = b.rig->barrels(rolls);
    for (int i = 0; i < r; i++) shelf.convex(barrel(rolls[i].radius, rolls[i].half, rolls[i].upright), at + rolls[i].at, {}, look[machine], rolls[i].at);
    if (const Ball* o = b.rig->ball()) shelf.ball(at + b.now.ball, {}, o->radius, look[machine]);
  }
  return shelf.filled;
}
EXPORT int laid() { return shelf.sides; }
EXPORT const void* records() { return shelf.record; }
EXPORT const void* planes() { return shelf.plane; }
EXPORT const void* rests() { return shelf.rest; }
EXPORT const void* seams() { return shelf.seam; }
// Плиты и ножи машин неподвижны и в счёт не идут.
EXPORT int objects() { int n = 0; D share; for (int k = 0; k < benches; k++) n += bench[k].body.pieces(share) + (bench[k].rig->ball() != nullptr); return n; }
EXPORT int particles() { int n = 0; for (int k = 0; k < benches; k++) n += bench[k].body.blocks + (bench[k].rig->ball() != nullptr); return n; }
