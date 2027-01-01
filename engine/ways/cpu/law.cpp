// Твёрдое ядра: тела летают, сталкиваются, мнутся, колются и крошатся. Считает двор (prototype/law/yard.hpp), здесь – только вход и выход:
// поставить, бросить, прожить и отдать тела картинке той же записью, какой их рисует ядро (body/body.wgsl).
#include "../../../prototype/law/show/host.hpp"
#include "shelf.hpp"
#include "soak.hpp"
#include "../../../prototype/law/stuffs.hpp"
using namespace law;
namespace {
stiff::World world; Yard yard{world}; Soak soaked{yard};
Shelf shelf; int look[stiff::World::maxStuff], made = 0, from_ = 0;
// Вещества по номеру: порядок знает страница (law.ts).
const Matter& matterOf(int k) { static const Matter all[] = {granite, ice, glass, iron, lead, rubber, wood}; return all[k]; }
Matter matter[stiff::World::maxStuff];  // те же вещества с плотностью, какую назвала страница: она у ядра одна на всех

void show(const Yard::Thing& t) { shelf.body(t.body, yard.where(t), [&](int k) { const Block& q = t.body.block[k]; return Pose{q.x(), q.f()}; }, [&](int) { return look[t.stuff]; }); }
}
// Комната high от начала осей; песок и шар бывают из тех же веществ, что тела.
EXPORT void begin(float x, float y, float z) {
  world.open({x, y, z}); world.gravity.clear(); yard.clear(); soaked.open(0); made = from_ = 0; shelf.clear();
  stiff::Stuff wall; wall.density = glass.density; wall.young = pane::young; wall.friction = glass.rubs; wall.bounce = 0.3f; look[made++] = 0; world.pane = world.addStuff(wall);
}
// Стенка: точка на ней и куда она смотрит. Пружинит, но не ломается.
EXPORT void fence(float x, float y, float z, float nx, float ny, float nz) { if (yard.walls < 8) yard.wall[yard.walls++] = {{x, y, z}, {nx, ny, nz}, D(pane::young / (1 - pane::poisson * pane::poisson)), glass.rubs}; }
// Вещество номер what; kind – под каким номером его знает картинка. Следом заводится его песок. Возвращает номер для put и hurl.
EXPORT int stuff(int what, int kind, float density) {
  if (made + 2 > stiff::World::maxStuff) return -1; const int k = made; Matter& m = matter[k] = matterOf(what); m.density = density;
  for (int sand = 0; sand < 2; sand++) { stiff::Stuff s; s.density = m.density; s.friction = m.rubs; s.bounce = sand ? 0.1f : 0.3f; s.rolling = sand ? 0.3f : 0; look[made++] = kind; world.addStuff(s); }
  return k;
}
EXPORT void calm() { world.gravity.clear(); }
EXPORT int pull(float x, float y, float z, float strength) { return world.gravity.add({x, y, z}, strength); }
// Крышка: толстая, чтобы быстрый осколок не проскочил за шаг.
EXPORT void roof(float x, float y, float z) { world.addBox(world.pane, {x / 2, y + 1, z / 2}, {x, 1, z}, {}, true); fence(x / 2, y, z / 2, 0, -1, 0); }
// Брусок: вещество, половины сторон, середина, скорость; fine и rough – до какого размера дробить у того края, которым он летит вперёд, и вдали от него, м.
EXPORT int put(int stuff, float hx, float hy, float hz, float x, float y, float z, float vx, float vy, float vz, float fine, float rough, int dice) {
  const int from = from_++; auto face = [](float v, float h) { return v > 0 ? h : v < 0 ? -h : 0; };
  if (yard.add(matter[stuff], stuff, stuff + 1, {hx, hy, hz}, {{face(vx, hx), hy + face(vy, hy), face(vz, hz)}, fine, rough}, unsigned(dice), from) < 0) return -1;
  yard.put(from, {one(), {x, y - hy, z}}, {vx, vy, vz}); return from;
}
EXPORT int hurl(int stuff, float x, float y, float z, float radius, float vx, float vy, float vz, float fine) { return yard.fling(stuff, {x, y, z}, radius, {vx, vy, vz}, fine); }
EXPORT double live(double seconds, int steps) { const double was = yard.clock; yard.go(was + seconds, steps); return yard.clock - was; }
EXPORT int busy() { return yard.busy; }
// Разложить тела для картинки. Возвращает, сколько их.
EXPORT int lay() {
  shelf.clear();
  for (int k = 0; k < yard.things; k++) if (yard.thing[k].alive) show(yard.thing[k]);
  for (int k = 0; k < yard.stones; k++) if (const Yard::Stone& s = yard.stone[k]; s.alive) { const stiff::Body& b = world.body[s.id]; shelf.convex(world.piece[b.piece].shape, wide(b.x), b.q, look[s.stuff], s.middle); }
  for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && b.ball) shelf.ball(wide(b.x), b.q, b.radius, look[b.stuff]);
  V at; D radius; int stuff; if (yard.flying(at, radius, stuff)) shelf.ball(at, {}, radius, look[stuff]);
  return shelf.filled;
}
EXPORT int laid() { return shelf.sides; }
EXPORT const void* records() { return shelf.record; }
EXPORT const void* planes() { return shelf.plane; }
EXPORT const void* rests() { return shelf.rest; }
EXPORT const void* seams() { return shelf.seam; }
// Сколько едет целиком и сколько в них частей.
EXPORT int objects() { int n = 0; for (int k = 0; k < yard.things; k++) n += yard.thing[k].alive; for (int k = 0; k < yard.stones; k++) n += yard.stone[k].alive; for (int k = 0; k < yard.shots; k++) n += yard.shot[k].alive; return n; }
EXPORT int parts(int from) { return yard.parts(from); }
EXPORT int whole(int from) { return yard.whole(from); }
// Насколько брусок смят: дальше всего ушедшая точка кожи самого большого его куска, м.
EXPORT float crushed(int from) {
  const Yard::Thing* t = nullptr; for (int i = 0; i < yard.things; i++) if (const Yard::Thing& q = yard.thing[i]; q.alive && q.from == from && (!t || q.body.blocks > t->body.blocks)) t = &q;
  D far = 0; if (t) for (int i = 0; i < t->body.outer; i++) { const Skin& s = t->body.skin[i]; const Block& q = t->body.block[s.block]; far = most(far, len(q.place(s.at) - q.rest - s.at)); }
  return far;
}
// Вода. bathe – вокруг вода, точки тел стоят не реже step, м; heard – ответ видеокарты лежит в hulks; eve – кадр начинается; told – прожито столько секунд, в hulks и points то, что видеокарте нужно.
EXPORT void bathe(float step) { soaked.open(step); }
EXPORT void heard() { soaked.hear(); }
EXPORT void eve() { soaked.start(); }
EXPORT int told(double lived) { soaked.tell(lived); return soaked.many; }
// Всё, что едет целиком: место, масса, скорость, вещество.
float rolls[Soak::hulks][8];
EXPORT int roll() { int n = 0; soaked.roll([&](V at, D mass, V v, int stuff) { if (n == Soak::hulks) return; float* r = rolls[n++]; r[0] = at.x; r[1] = at.y; r[2] = at.z; r[3] = mass; r[4] = v.x; r[5] = v.y; r[6] = v.z; r[7] = float(look[stuff]); }); return n; }
EXPORT const void* rolled() { return rolls; }
EXPORT void* hulks() { return soaked.hulk; }
EXPORT const void* points() { return soaked.spread(); }
EXPORT int spread() { return soaked.laid; }
EXPORT int moved() { return soaked.moved; }
