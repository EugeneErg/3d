// Твёрдое ядра: тела летают, сталкиваются, мнутся, колются и крошатся. Считает двор (engine/solid/yard.hpp), здесь – только вход и выход:
// поставить, бросить, прожить и отдать тела картинке той же записью, какой их рисует ядро (body/body.wgsl).
#include "host.hpp"
#include "shelf.hpp"
#include "soak.hpp"
#include "../../solid/stuffs.hpp"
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
// Вещество номер what; kind – под каким номером его знает картинка; melts – когда плавится, К. Следом заводится его песок. Возвращает номер для put и hurl.
EXPORT int stuff(int what, int kind, float density, float melts) {
  if (made + 2 > stiff::World::maxStuff) return -1; const int k = made; Matter& m = matter[k] = matterOf(what); m.density = density;
  for (int sand = 0; sand < 2; sand++) { stiff::Stuff s; s.density = m.density; s.melting = melts; s.friction = m.rubs; s.bounce = sand ? 0.1f : 0.3f; s.rolling = sand ? 0.3f : 0; look[made++] = kind; world.addStuff(s); }
  return k;
}
// Вещество, которого закон ещё не знает: тела из него бывают, но не мнутся и не колются.
EXPORT int plain(int kind, float density, float rubs, float melts) { if (made == stiff::World::maxStuff) return -1; stiff::Stuff s; s.density = density; s.melting = melts; s.friction = rubs; s.bounce = 0.3f; look[made] = kind; world.addStuff(s); return made++; }
EXPORT void calm() { world.gravity.clear(); }
// core – до какого расстояния от места масса размазана ровно: внутри тянет слабее.
EXPORT int pull(float x, float y, float z, float strength, float core) { return world.gravity.add({x, y, z}, strength, core); }
// Крышка: толстая, чтобы быстрый осколок не проскочил за шаг.
EXPORT void roof(float x, float y, float z) { world.addBox(world.pane, {x / 2, y + 1, z / 2}, {x, 1, z}, {}, true); fence(x / 2, y, z / 2, 0, -1, 0); }
// Брусок: вещество, половины сторон, середина, скорость; fine и rough – до какого размера дробить у того края, которым он летит вперёд, и вдали от него, м.
EXPORT int put(int stuff, float hx, float hy, float hz, float x, float y, float z, float vx, float vy, float vz, float fine, float rough, int dice, float warm) {
  const int from = from_++; auto face = [](float v, float h) { return v > 0 ? h : v < 0 ? -h : 0; };
  const int k = yard.add(matter[stuff], stuff, stuff + 1, {hx, hy, hz}, {{face(vx, hx), hy + face(vy, hy), face(vz, hz)}, fine, rough}, unsigned(dice), from); if (k < 0) return -1;
  yard.put(from, {one(), {x, y - hy, z}}, {vx, vy, vz}); soaked.riders.enroll(k, warm); return from;
}
// Брусок из вещества, которого закон не знает: сразу из клеток.
EXPORT int pack(int stuff, float hx, float hy, float hz, float x, float y, float z, float step, float warm) { const int b = world.addIce(stuff, {x, y, z}, {hx, hy, hz}, step, 0, false); if (b < 0) return -1; soaked.riders.enroll(Folk::grains + b, warm, {hx, hy, hz}); return b; }
EXPORT int hurl(int stuff, float x, float y, float z, float radius, float vx, float vy, float vz, float fine, float warm) { const int k = yard.fling(stuff, {x, y, z}, radius, {vx, vy, vz}, fine); if (k >= 0) soaked.riders.enroll(Folk::shots + k, warm); return k >= 0; }
// Сыпучее лежит кучей: тело, у которого форма – высоты над полом (core/include/stiff/dune.hpp). Плотность насыпи, трение зёрен друг о друга и о пол; finest – шаг высот, м.
// Летучих песчинок пока нет: всё, что выбил шар, ложится в вал.
// coarse – размер зерна, м: в дыру шире зёрен проходит меньше. Полки ставят раньше (block).
EXPORT int heap(int kind, float density, float heaps, float slides, float finest, float coarse) {
  if (made == stiff::World::maxStuff) return -1; stiff::Stuff s; s.density = density; s.friction = heaps; look[made] = kind;
  world.sand(world.addStuff(s), heaps, slides, density, finest, coarse);
  return made++;
}
// Стеклянная полка: брусок внутри комнаты. Ставят раньше кучи.
EXPORT int block(float ax, float ay, float az, float bx, float by, float bz) { world.addBox(world.pane, {(ax + bx) / 2, (ay + by) / 2, (az + bz) / 2}, {(bx - ax) / 2, (by - ay) / 2, (bz - az) / 2}, {}, true); return world.ground.add({ax, ay, az}, {bx, by, bz}) ? 0 : -1; }
// Столб стоит на самой высокой опоре не выше своего низа.
EXPORT void pile(float ax, float ay, float az, float bx, float by, float bz) { const float x = (ax + bx) / 2, z = (az + bz) / 2; stiff::Heap* on = &world.dune; float best = -1; world.heaps([&](stiff::Heap& h) { const float f = h.floor[h.column(x, z)]; if (!h.none[h.column(x, z)] && f <= ay + 1e-4f && f > best) best = f, on = &h; }); on->pile({ax, ay, az}, {bx, by, bz}); }
// Льётся сверху: источник номер source, откуда, радиус, скорость и сколько м³ за это время, с.
EXPORT int pour(int source, float x, float y, float z, float speed, float volume, float seconds) {
  if (world.round()) { const int home = world.drawn({x, y, z}); const stiff::Vec3 d = stiff::Vec3{x, y, z} - world.orb[home].middle; const float far = length(d); return far > 0 && world.fall.leave(-1 - source, 0, far, 0, speed, volume, seconds, world.ray(world.orb[home], d * (1 / far)), home); }
  const stiff::Vec3 m = world.dune.lie.in({x, y, z}); return world.fall.leave(-1 - source, m.x, m.y, m.z, speed, volume, seconds, world.dune.lie); }
EXPORT float meets(float x, float y, float z, float wx, float wy, float wz) { float near = 0; world.heaps([&](stiff::Heap& h) { const float t = h.meets(h.lie.in({x, y, z}), h.lie.turn({wx, wy, wz})); if (t > 0 && (near == 0 || t < near)) near = t; }); for (const stiff::Orb& o : world.orb) if (o.on) { const float t = o.meets({x, y, z}, {wx, wy, wz}); if (t > 0 && (near == 0 || t < near)) near = t; } return near; }
// Сколько сыпучего всего и сколько над опорой номер k, м³ (ноль – пол); высота кучи на полу, м; движется ли хоть одна.
EXPORT double heaped() { double v = world.fall.volume(); world.heaps([&](stiff::Heap& h) { v += h.volume(); }); for (const stiff::Orb& o : world.orb) v += o.volume(); for (const stiff::Flight& f : world.flight) v += f.volume(); return v; }
EXPORT double lies(int k) { int i = 0; double v = 0; world.heaps([&](stiff::Heap& h) { if (i++ == k) v = h.volume(); }); return v; }
EXPORT float height(float x, float z) { return world.dune.surface(world.dune.column(x, z)); }
EXPORT int sliding() { bool on = world.fall.volume() > 0; world.heaps([&](stiff::Heap& h) { on |= h.restless || h.flying; }); for (const stiff::Orb& o : world.orb) on |= o.on && o.restless; for (const stiff::Flight& f : world.flight) on |= f.on; return on; }
EXPORT double live(double seconds, int steps) { const double was = yard.clock; yard.go(was + seconds, steps); return yard.clock - was; }
EXPORT int busy() { return yard.busy; }
static M3 turnOf(const stiff::Lie& lie) { M3 turn; for (int i = 0; i < 3; i++) { const V a = wide(i == 0 ? lie.right : i == 1 ? lie.up : lie.fore); turn.a[0][i] = a.x; turn.a[1][i] = a.y; turn.a[2][i] = a.z; } return turn; }
// Струя сыпучего: через каждый шаг вниз от источника – где её середина и какого она радиуса; ноль – здесь её нет.
static void strand(const stiff::Fall::Stream& s, float g, const stiff::Quat& way, const M3& turn) {
  static constexpr int rows = 96; static float row[rows][3]; using stiff::Fall; const float age = float(world.fall.clock - Fall::at(s, 0).from); const Fall::Portion first = Fall::moved(Fall::at(s, 0), age); stiff::Heap* under = world.round() ? nullptr : world.below(first.x, s.y, first.z); if (!under && !world.round()) return; const float ground = under ? under->level(under->column(first.x, first.z)) : world.orb[s.home].at(s.lie.up);
  const float far = stiff::min(Fall::deep(s, age, g), s.y - ground), step = far / (rows - 1); if (far <= 0) return;
  for (int k = 0, p = 0; k < rows; k++) {  // порции по порядку: первая – ниже всех
    const float y = step * (rows - 1 - k); while (p < s.many && Fall::deep(s, float(world.fall.clock - Fall::at(s, p).to), g) > y) p++;
    float* r = row[rows - 1 - k]; r[0] = r[1] = r[2] = 0; if (p == s.many) continue; const Fall::Portion& q = Fall::at(s, p); if (Fall::deep(s, float(world.fall.clock - q.from), g) < y - step) continue; { const Fall::Portion there = Fall::moved(q, Fall::past(s, y, g)); r[0] = there.x; r[1] = there.z; } r[2] = Fall::radius(s, q, y, g);
  }
  shelf.strand(wide(s.lie.from), way, turn, s.y, step, rows, row, look[world.dune.stuff], float(world.fall.clock), s.v, g);
}
// Разложить тела для картинки. Возвращает, сколько их.
EXPORT int lay() {
  shelf.clear();
  soaked.folk.each([&](int k) {
    const int kind = look[soaked.folk.stuff(k)], id = soaked.folk.body(k); shelf.warmth = soaked.riders.warmth(k);
    if (k < Folk::stones) { show(yard.thing[k]); return; }
    if (k < Folk::shots) { const stiff::Body& b = world.body[id]; shelf.convex(world.piece[b.piece].shape, wide(b.x), b.q, kind, yard.stone[k - Folk::stones].middle); return; }
    if (soaked.folk.lumpy(k)) { const stiff::Body& b = world.body[id]; const stiff::Lump& l = world.frozen.lump[b.lump]; shelf.cells(wide(b.x), b.q, b.radius + 2 * l.h, kind, l.n, wide(l.corner), l.h, [&](int i) { return world.frozen.soft[l.first + i]; }); return; }
    if (id >= 0) { const stiff::Body& b = world.body[id]; shelf.ball(wide(b.x), b.q, b.radius, kind); return; }
    V at; D radius; int stuff; if (yard.flying(at, radius, stuff)) shelf.ball(at, {}, radius, kind);
  });
  shelf.warmth = 0;
  const V room = wide(world.size); const stiff::Lie& lie = world.dune.lie; const M3 turn = turnOf(lie);
  const stiff::Quat way = quatOf(turn); const float g = -lie.turn(world.gravity.at(world.size * .5f)).y;
  world.heaps([&](const stiff::Heap& q) {
    shelf.heap(wide(lie.from), way, turn, room, q.n, q.d, [&](int e, float& low, float& top) { if (q.none[e]) return false; low = q.floor[e]; top = q.level(e); return true; }, look[q.stuff], q.number);
    if (q.flying) shelf.heap(wide(lie.from), way, turn, room, q.n, q.d, [&](int e, float& low, float& top) { if (q.none[e]) return false; const bool is = q.air[e] > 0; low = is ? q.foot[e] : q.floor[e]; top = is ? low + q.air[e] : low; return true; }, look[q.stuff], q.number);
  });
  if (world.dune.here() && (g > 0 || world.round())) for (const stiff::Fall::Stream& s : world.fall.stream) if (s.many) { const M3 m = turnOf(s.lie); strand(s, world.round() ? length(world.gravity.at(s.lie.out({0, s.y * .6f, 0}))) : g, quatOf(m), m); }
  for (const stiff::Orb& o : world.orb) if (o.on) { shelf.orb(o, room, look[world.dune.stuff]); }
  for (const stiff::Flight& f : world.flight) if (f.on) shelf.flight(f, room, look[world.dune.stuff]);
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
EXPORT const void* points() { return soaked.riders.point; }
EXPORT int spread() { return soaked.riders.spread; }
EXPORT int moved() { const bool m = soaked.riders.moved; soaked.riders.moved = false; return m; }
// Частицы тепла. births – скольких завести, born – где и каких, mated – с какого номера завели; states – что стало с каждой точкой, warmed – прочесть; strays – застывшие сами, joined – прицепить столько.
Riders::Stray stray[4096]; float state[Riders::most_][2];
EXPORT int births() { return soaked.riders.births; }
EXPORT const void* born() { for (int i = 0; i < soaked.riders.births; i++) soaked.riders.born[i][4] = float(look[int(soaked.riders.born[i][4])]); return soaked.riders.born; }
EXPORT void mated(int first, int many) { soaked.riders.mated(first, many); }
EXPORT void* states() { return state; }
EXPORT void warmed() { soaked.riders.hear(state); }
EXPORT void* strays() { return stray; }
EXPORT void joined(int many) { soaked.riders.join(stray, many); }
// Взять тело, которое поставили последним, и вести его с такой скоростью.
EXPORT void hold() { soaked.riders.hold(soaked.riders.last()); }
EXPORT void lead(float x, float y, float z) { soaked.lead({x, y, z}); }
