// Два бруска для страницы: их бросают друг в друга, сколько хочет человек, с той формой, какая осталась. Считается вживую.
#include "host.hpp"
#include "../yard.hpp"
#include "drawing.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
stiff::World world; Yard yard{world};
constexpr int room = 240000, kinds = 4;
Corner corner[room];
struct Round { Vec3 at; float radius; stiff::Quat turn; float look, heat; } round_[stiff::World::maxBodies];
Drawing<48> drawing[Yard::most_];
Scene now;
constexpr Vec3 hall{0.96f, 0.6f, 0.7f}, half{0.12f, 0.04f, 0.04f};  // м, комната и полуразмеры бруска
V middle(int k) { return {k ? -half.x : half.x, half.y, 0}; }      // середина бруска в его осях
// Самый крупный остаток бруска k.
const Yard::Thing* chief(int k) {
  const Yard::Thing* best = nullptr;
  for (int i = 0; i < yard.things; i++) if (const Yard::Thing& t = yard.thing[i]; t.alive && t.from == k && (!best || t.body.blocks > best->body.blocks)) best = &t;
  return best;
}
}
// Новые бруски из веществ a и b; притяжение – масса Земли в стороне (x, y, z), ноль – её нет.
EXPORT void open(int a, int b, float x, float y, float z, int dice) {
  const Matter row[kinds] = {iron, lead, brisk(rubber), granite};
  world.open(hall);
  if (const D far = len(V{x, y, z}); far > 0) world.gravity.add(hall * 0.5f + Vec3{x, y, z} * (6.371e6f / far), 3.982e14f);
  for (int sand = 0; sand < 2; sand++) for (const Matter& m : row) {
    stiff::Stuff s; s.density = m.density; s.friction = m.rubs; s.bounce = sand ? 0.1f : 0.3f; s.rolling = sand ? 0.3f : 0; world.addStuff(s);
  }
  // Комната – обычное стекло, только не ломается. Её видят оба: мир жёстких тел и закон.
  constexpr float young = 7e10f, sideways = 0.22f, slides = 0.4f;
  stiff::Stuff glass; glass.density = 2500; glass.young = young; glass.friction = slides; glass.bounce = 0.3f;
  world.pane = world.addStuff(glass);
  world.addBox(world.pane, {hall.x / 2, hall.y + 1, hall.z / 2}, {hall.x, 1, hall.z}, {}, true);  // потолок: притяжение бывает и к нему. Толстый, чтобы быстрый осколок не проскочил за шаг
  yard.clear();
  for (int a = 0; a < 3; a++) for (int far = 0; far < 2; far++) {
    float n[3] = {}, x[3] = {}; n[a] = far ? -1 : 1; x[a] = far ? hall[a] : 0;
    yard.wall[yard.walls++] = {{x[0], x[1], x[2]}, {n[0], n[1], n[2]}, young / (1 - sideways * sideways), slides};
  }
  for (int k = 0; k < 2; k++) yard.add(row[k ? b : a], k ? b : a, kinds + (k ? b : a), half, {{middle(k).x, middle(k).y, 0}, 0.022f, 0.035f}, unsigned(dice + 911 * k), k);
}
// Бросить, каждый со скоростью speed, м/с. how: 0 – навстречу торцами, 1 – второй стоит боком, 2 – врозь, в стены, чуть наклонно: ровно торцом не попадёт никто.
EXPORT void hurl(float speed, int how) {
  for (int k = 0; k < 2; k++) {
    Place p;
    if (k && how == 1) p.turn = {}, p.turn.a[0][2] = p.turn.a[1][1] = 1, p.turn.a[2][0] = -1;
    if (how == 2) { constexpr float c = 0.9848f, s = 0.1736f; const float to = k ? s : -s; p.turn.a[0][0] = p.turn.a[1][1] = c; p.turn.a[0][1] = -to; p.turn.a[1][0] = to; }  // 10°
    const bool away = how == 2;
    p.at = V{away ? (k ? 0.62f : 0.34f) : k ? 0.75f : 0.21f, k ? 0.33f : 0.31f, away ? (k ? 0.5f : 0.2f) : 0.35f} - p.turn * middle(k);
    yard.put(k, p, {(k ? -speed : speed) * (away ? -1 : 1), 0, 0});
  }
}
// Прожить один такт, но не больше seconds; на закон – не больше steps его шагов. Вернуть, сколько прожили.
EXPORT double live(double seconds, int steps) { const double was = yard.clock; yard.go(was + seconds, steps); return yard.clock - was; }
EXPORT int busy() { return yard.busy; }
EXPORT int blows() { return yard.blows; }
EXPORT double told() { return yard.told; }
EXPORT double extra() { return yard.extra; }
EXPORT int parts(int k) { return yard.parts(k); }
EXPORT int whole(int k) { return yard.whole(k); }  // ещё не раскололся
EXPORT int crumbled() { return yard.crumbled; }
// Насколько брусок смят: дальше всего ушедшая точка кожи, м.
EXPORT float crushed(int k) {
  const Yard::Thing* t = chief(k); D far = 0;
  if (t) for (int i = 0; i < t->body.outer; i++) { const Skin& s = t->body.skin[i]; const Block& q = t->body.block[s.block]; far = most(far, len(q.place(s.at) - q.rest - s.at)); }
  return far;
}
EXPORT float at(int k, int axis) {
  V m;
  if (const Yard::Thing* t = chief(k)) m = yard.where(*t).out(t->body.block[0].x());
  else for (int i = 0; i < yard.stones; i++) if (yard.stone[i].alive && yard.stone[i].from == k) { m = V{world.body[yard.stone[i].id].x.x, world.body[yard.stone[i].id].x.y, world.body[yard.stone[i].id].x.z}; break; }
  return axis == 0 ? m.x : axis == 1 ? m.y : m.z;
}
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  int c = 0;
  for (int k = 0; k < yard.things; k++) if (Yard::Thing& t = yard.thing[k]; t.alive) {
    if (t.fresh) drawing[k].open(t.body, false), t.fresh = false;
    const Place p = yard.where(t);
    for (int i = 0; i < t.body.blocks; i++) now.block[i] = {p.out(t.body.block[i].x()), p.turn * t.body.block[i].f()};
    c += drawing[k].draw(t.body, now, 0, 0, float(t.stuff), 293, corner + c, room - c);
  }
  // Обломок – один многогранник, мир знает его целиком.
  for (int k = 0; k < yard.stones; k++) if (const Yard::Stone& s = yard.stone[k]; s.alive) {
    const stiff::Body& b = world.body[s.id]; const Polyhedron& p = world.piece[b.piece].shape; const stiff::Mat3 r = b.q.matrix();
    for (int f = 0; f < p.faces; f++) {
      const stiff::Face& a = p.face[f]; const Vec3 n = r * a.normal;
      for (int t = 1; t + 1 < a.count; t++) for (int u = 0; u < 3 && c < room; u++) {
        const Vec3 own = p.vertex[p.loop[a.first + (u ? t + u - 1 : 0)]], x = b.x + r * own; const V rest = wide(own) + s.middle;
        corner[c++] = {{x.x, x.y, x.z}, {n.x, n.y, n.z}, {rest.x, rest.y, rest.z}, float(s.stuff) + (a.fresh ? 0.5f : 0.f), 293};
      }
    }
  }
  return c - c % 3;
}
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls() {
  int n = 0;
  for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && b.ball) round_[n++] = {b.x, b.radius, b.q, float(b.stuff), 293};
  return n;
}
