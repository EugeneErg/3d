// Испытания для страницы: столбик тянут за торцы или сжимают плитами. Закон не знает, какой это опыт.
#include "host.hpp"
#include "../after.hpp"
#include "../measure.hpp"
#include "../snap.hpp"
#include "drawing.hpp"
using namespace law;
namespace {
enum How { pulled, squeezed };
constexpr D jaw = 0.02f, base = jaw;  // м: толщина захвата или плиты; на ней стоит столбик
constexpr D slides = 0.2f;            // трение гладкой стальной плиты, по памяти
Large body; Steady run; Clutch low, high; Plate bed, ram;
How how; D wide_, tall; V side;       // половины ширины и высоты; где стоит
constexpr int room = 60000;
Corner corner[room];
Drawing<> drawing;
Scene now;
stiff::World world; After after;      // куда падают осколки
D peak = 0; bool ended = false;         // наибольшее напряжение, Па; опыт кончен
D fast = 1;                          // во сколько раз показ быстрее опыта
D gone = 0;                           // на сколько разведены захваты или поднята плита после разрушения, м
bool upper[Body::maxBlocks];
D travel() { return how == pulled ? high.moved.y : ram.at.y - 2 * tall; }

void scatter() {  // осколки – в мир жёстких тел: там плита, пол и столкновения
  world.open({side.x * 2, 1, side.z * 2}); world.gravity.add({side.x, -6.371e6f, side.z}, 3.982e14f);
  stiff::Stuff s; s.density = body.m.density; s.friction = body.m.rubs; s.bounce = 0.1f; const int stuff = world.addStuff(s);
  s.density = iron.density; s.friction = slides; const int steel = world.addStuff(s);
  world.addBox(steel, {side.x, base / 2, side.z}, {2 * wide_, base / 2, 2 * wide_}, {}, true);
  after.take(world, body, side + V{0, base, 0}, stuff);
}
}
EXPORT void open(int kind, int way, float grain, float x, float z, int dice, float hastened) {
  const Matter row[4] = {iron, lead, rubber, granite};
  fast = hastened; how = How(way); wide_ = how == pulled ? 0.012f : 0.015f; tall = how == pulled ? 0.065f : 0.03f; side = {x, 0, z};
  body.open(row[kind], {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, unsigned(dice));
  run.open(); gone = peak = 0; ended = false; after.here = false; low = high = Clutch{}; bed = ram = Plate{};
  if (how == pulled) body.clasp(low, {0, -1, 0}), body.clasp(high, {0, 1, 0});
  else {
    bed.normal = {0, 1, 0}; ram.at = {0, 2 * tall, 0}; bed.slides = ram.slides = slides;
    body.meet(bed); body.meet(ram);
  }
  drawing.open(body, false);
  for (bool& u : upper) u = false;
}
EXPORT float stress() {  // Па, на исходную площадь
  D f = 0;
  if (how == pulled) f = body.pulled(1).y; else for (int k = 0; k < body.touches; k++) if (body.touch[k].obstacle == 1) f -= body.touch[k].force.y;
  return f / (4 * wide_ * wide_);
}
// Один шаг: верх едет со скоростью pace, м/с, по часам опыта; dt – по часам показа. limit – прямых шагов за вызов. Возвращает 1, пока разрыв не досчитан.
EXPORT int press(float dt, float pace, int limit) {
  high.pace = {0, pace, 0}; ram.pace = pace;
  if (!ended) {
    run.go(body, dt * fast, limit);
    if (!run.snapping) peak = most(peak, stress());
    // Сломан: разошёлся – или, под плитами, держит в 20 раз меньше, чем держал: дальше плита давила бы щебень.
    ended = run.parted || (how == squeezed && body.cracked() && !run.snapping && stress() < peak / 20);
    return run.snapping;
  }
  if (how == squeezed) {
    if (!after.here) scatter();
    world.step(dt); after.see(world, side + V{0, base, 0}, 0, now);
    gone = least(D(0.03), gone + dt * D(0.06));
    return 0;
  }
  if (gone == 0) { D share; body.pieces(share); for (int k = 0; k < body.bonds; k++) if (const Bond& b = body.bond[k]; b.obstacle == 1) { const int g = body.block[body.skin[b.skin].block].group; for (int i = 0; i < body.blocks; i++) upper[i] |= body.block[i].group == g; } }
  gone = least(D(0.02), gone + dt * D(0.04));
  return 0;
}
EXPORT int parted() { return ended; }
EXPORT int torn() { return body.cracked(); }
EXPORT float changed() { return (travel() < 0 ? -travel() : travel()) / (2 * tall); }  // насколько вытянут или сжат, доля
EXPORT float neck() { return 1 - narrow(body, {0, 1, 0}); }
EXPORT float top() { return base + 2 * tall + travel() + gone; }
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  if (!after.here) for (int i = 0; i < body.blocks; i++) now.block[i] = {body.block[i].x() + V{0, upper[i] ? gone : 0, 0}, body.block[i].f()};
  for (int i = 0; i < body.blocks; i++) now.block[i].x.y += base;
  int c = drawing.draw(body, now, side.x, side.z, 0, 293, corner, room - 72);
  const V out{2 * wide_, 0, 2 * wide_}, up{0, jaw, 0}, at = side + V{0, top(), 0};
  c += slab(corner + c, side - out, side + out + up, 1);
  return c + slab(corner + c, at - out, at + out + up, 1);
}
