// Столбы и стальной шар: сцена «Удар» прежней страницы на нынешнем законе. Шар летит туда, куда указали.
#include "host.hpp"
#include "court.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
stiff::World world; Yard yard{world}; Court court;
constexpr int room = 300000, kinds = 6, steel = 2 * kinds;  // вещества, их песок, потом шар
Corner corner[room]; Round round_[stiff::World::maxBodies];
constexpr Vec3 hall{2.38f, 1.4f, 1}, half{0.09f, 0.32f, 0.12f};  // м; столбы – с прежней страницы, комната шире на шестой
constexpr float radius = 0.1f, fine = 0.035f;                 // м, шар 33 кг; размер блока у места удара
const Yard::Thing* chief(int k) {
  const Yard::Thing* best = nullptr;
  for (int i = 0; i < yard.things; i++) if (const Yard::Thing& t = yard.thing[i]; t.alive && t.from == k && (!best || t.body.blocks > best->body.blocks)) best = &t;
  return best;
}
}
// Шесть столбов: гранит, лёд, стекло, сталь, свинец, резина.
EXPORT void open(int dice) {
  const Matter row[kinds] = {granite, ice, glass, iron, lead, rubber};
  world.open(hall); world.gravity.add({hall.x / 2, -6.371e6f, hall.z / 2}, 3.982e14f);  // Земля
  for (int sand = 0; sand < 2; sand++) for (const Matter& m : row) {
    stiff::Stuff s; s.density = m.density; s.friction = m.rubs; s.bounce = sand ? 0.1f : 0.3f; s.rolling = sand ? 0.3f : 0; world.addStuff(s);
  }
  stiff::Stuff ball; ball.density = iron.density; ball.friction = iron.rubs; ball.bounce = 0.3f; world.addStuff(ball);
  stiff::Stuff wall; wall.density = glass.density; wall.young = pane::young; wall.friction = glass.rubs; wall.bounce = 0.3f; world.pane = world.addStuff(wall);
  yard.clear();
  for (int a = 0; a < 3; a++) for (int far = 0; far < 2; far++) if (a != 1 || !far) {  // потолка нет
    float n[3] = {}, x[3] = {}; n[a] = far ? -1 : 1; x[a] = far ? hall[a] : 0;
    yard.wall[yard.walls++] = {{x[0], x[1], x[2]}, {n[0], n[1], n[2]}, D(pane::young / (1 - pane::poisson * pane::poisson)), glass.rubs};
  }
  for (int k = 0; k < kinds; k++) { yard.add(row[k], k, kinds + k, half, {{0, 0, 0}, 0.1f, 0.1f}, unsigned(dice + 911 * k), k); yard.put(k, {one(), {0.24f + 0.38f * k, 0, 0.5f}}, {}); }
}
// Бросить шар вдоль луча. 0 – луч ни во что не попал, –1 – шаров уже слишком много.
EXPORT int hurl(float x, float y, float z, float dx, float dy, float dz, float speed) {
  const V from{x, y, z}, way{dx, dy, dz}; const D far = Court::pick(yard, from, way);
  if (far < 0) return 0;
  V at = from + way * (far - D(0.45)); const D edge = radius + D(0.01);  // с полуметра до цели, но внутри комнаты
  at = {most(edge, least(hall.x - edge, at.x)), most(edge, least(hall.y - edge, at.y)), most(edge, least(hall.z - edge, at.z))};
  return yard.fling(steel, at, radius, way * speed, fine) ? 1 : -1;
}
EXPORT double live(double seconds, int steps) { const double was = yard.clock; yard.go(was + seconds, steps); return yard.clock - was; }
EXPORT int busy() { return yard.busy; }
EXPORT int blows() { return yard.blows; }
EXPORT int parts(int k) { return yard.parts(k); }
EXPORT int whole(int k) { return yard.whole(k); }
EXPORT int crumbled() { return yard.crumbled; }
// Насколько столб смят: дальше всего ушедшая точка кожи, м.
EXPORT float crushed(int k) {
  const Yard::Thing* t = chief(k); D far = 0;
  if (t) for (int i = 0; i < t->body.outer; i++) { const Skin& s = t->body.skin[i]; const Block& q = t->body.block[s.block]; far = most(far, len(q.place(s.at) - q.rest - s.at)); }
  return far;
}
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() { return court.corners(yard, corner, room); }
EXPORT const Round* balls() { return round_; }
EXPORT int objects() { return Court::crowd(yard).objects; }
EXPORT int particles() { return Court::crowd(yard).particles; }
EXPORT int drawBalls() { return Court::balls(yard, round_); }
