// Два бруска для страницы: их бросают друг в друга, сколько хочет человек, с той формой, какая осталась. Считается вживую.
#include "host.hpp"
#include "../yard.hpp"
#include "drawing.hpp"
using namespace law;
namespace {
stiff::World world; Yard yard{world};
constexpr int room = 60000;
Corner corner[room];
Drawing drawing[2];
Scene now;
int kind[2];
constexpr Vec3 hall{0.96f, 0.6f, 0.7f}, half{0.12f, 0.04f, 0.04f};  // м, комната и полуразмеры бруска
V middle(int k) { return {k ? -half.x : half.x, half.y, 0}; }      // середина бруска в его осях
}
// Новые бруски из веществ a и b; притяжение – масса Земли в стороне (x, y, z), ноль – её нет.
EXPORT void open(int a, int b, float x, float y, float z, int dice) {
  const Matter row[4] = {iron, lead, rubber, granite};
  world.open(hall);
  if (const D far = len(V{x, y, z}); far > 0) world.gravity.add(hall * 0.5f + Vec3{x, y, z} * (6.371e6f / far), 3.982e14f);
  for (const Matter& m : row) { stiff::Stuff s; s.density = m.density; s.friction = m.rubs; s.bounce = 0.3f; world.addStuff(s); }
  world.addBox(0, {hall.x / 2, hall.y + 1, hall.z / 2}, {hall.x, 1, hall.z}, {}, true);  // потолок: притяжение бывает и к нему. Толстый, чтобы быстрый осколок не проскочил за шаг
  yard.clear(); kind[0] = a; kind[1] = b;
  for (int k = 0; k < 2; k++) {
    yard.add(row[kind[k]], kind[k], half, {{middle(k).x, middle(k).y, 0}, 0.022f, 0.035f}, unsigned(dice + 911 * k));
    drawing[k].open(yard.body[k], false);
  }
}
// Бросить навстречу, каждый со скоростью speed, м/с. across – второй стоит боком.
EXPORT void hurl(float speed, int across) {
  for (int k = 0; k < 2; k++) {
    Place p;
    if (k && across) p.turn = {}, p.turn.a[0][2] = p.turn.a[1][1] = 1, p.turn.a[2][0] = -1;
    p.at = V{k ? 0.75f : 0.21f, k ? 0.33f : 0.31f, 0.35f} - p.turn * middle(k);
    yard.put(k, p, {k ? -speed : speed, 0, 0}, {});
  }
}
// Прожить seconds, потратив не больше steps шагов закона. Вернуть, сколько прожили: не хватило шагов – меньше.
EXPORT double live(double seconds, int steps) { const double was = yard.clock; yard.go(was + seconds, steps); return yard.clock - was; }
EXPORT int busy() { return yard.busy; }
EXPORT int blows() { return yard.blows; }
EXPORT double told() { return yard.told; }
EXPORT double extra() { return yard.extra; }
EXPORT int torn(int k) { return yard.torn(k); }
// Насколько брусок смят: дальше всего ушедшая точка кожи, м.
EXPORT float crushed(int k) {
  const Body& b = yard.body[k]; D far = 0;
  for (int i = 0; i < b.outer; i++) { const Block& q = b.block[b.skin[i].block]; far = most(far, len(q.place(b.skin[i].at) - q.rest - b.skin[i].at)); }
  return far;
}
EXPORT float at(int k, int axis) { const V m = yard.where(k).out(middle(k)); return axis == 0 ? m.x : axis == 1 ? m.y : m.z; }
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  int c = 0;
  for (int k = 0; k < yard.bodies; k++) {
    Body& b = yard.body[k];
    for (int i = 0; i < b.blocks; i++) { const Place p = yard.where(k, i); now.block[i] = {p.out(b.block[i].x()), p.turn * b.block[i].f()}; }
    c += drawing[k].draw(b, now, 0, 0, float(kind[k]), 293, corner + c, room - c);
  }
  return c;
}
