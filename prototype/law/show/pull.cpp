// Растяжение для страницы: брусок 24×24×160 мм в двух захватах, верхний едет.
#include "host.hpp"
#include "../measure.hpp"
#include "../snap.hpp"
#include "drawing.hpp"
using namespace law;
namespace {
constexpr D wide_ = 0.012f, tall = 0.08f, base = 0.04f, jaw = 0.02f;  // м: половины бруска; где низ; толщина захвата
Large body; Steady run; Clutch low, high;
constexpr int room = 40000;
Corner corner[room];
Drawing<> drawing;
Scene now;
D gone = 0;  // на сколько половины разведены после разрыва, м
bool upper[Body::maxBlocks];
}
EXPORT void open(int kind, float grain, int dice) {
  const Matter row[4] = {iron, lead, rubber, granite};
  body.open(row[kind], {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, unsigned(dice));
  low = high = Clutch{}; run.open(); gone = 0;
  body.clasp(low, {0, -1, 0}); body.clasp(high, {0, 1, 0});
  drawing.open(body, false);
  for (bool& u : upper) u = false;
}
// Один шаг: верхний захват едет со скоростью pace, м/с. limit – прямых шагов за вызов. Возвращает 1, пока разрыв не досчитан.
EXPORT int pull(float dt, float pace, int limit) {
  high.pace = {0, pace, 0};
  if (run.parted) {
    if (gone == 0) { D share; body.pieces(share); for (int k = 0; k < body.bonds; k++) if (const Bond& b = body.bond[k]; b.obstacle == 1) { const int g = body.block[body.skin[b.skin].block].group; for (int i = 0; i < body.blocks; i++) upper[i] |= body.block[i].group == g; } }
    gone = least(D(0.02), gone + dt * D(0.04));
    return 0;
  }
  run.go(body, dt, limit);
  return run.snapping;
}
EXPORT int parted() { return run.parted; }
EXPORT int torn() { return body.cracked(); }
EXPORT float stretched() { return high.moved.y / (2 * tall); }
EXPORT float stress() { return body.pulled(1).y / (4 * wide_ * wide_); }  // Па, на исходную площадь
EXPORT float neck() { return 1 - narrow(body, {0, 1, 0}); }
EXPORT float top() { return base + 2 * tall + high.moved.y + gone; }
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners(float x, float z) {
  for (int i = 0; i < body.blocks; i++) now.block[i] = {body.block[i].x() + V{0, base + (upper[i] ? gone : 0), 0}, body.block[i].f()};
  int c = drawing.draw(body, now, x, z, 0, 293, corner, room - 72);
  c += slab(corner + c, {x - 0.028f, base - jaw, z - 0.028f}, {x + 0.028f, base, z + 0.028f}, 1);
  return c + slab(corner + c, {x - 0.028f, top(), z - 0.028f}, {x + 0.028f, top() + jaw, z + 0.028f}, 1);
}
