// Три куба под прессом для страницы. Считается вживую: плиту двигает человек.
#include "host.hpp"
#include "../measure.hpp"
#include "../slow.hpp"
#include "drawing.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
constexpr int most_ = 3;
Large body[most_]; Slow slow[most_]; Floor ground; Plate plate[most_];
stiff::Gravity<> gravity;
constexpr int room = 60000;
Corner corner[room];
Drawing<> drawing[most_];
Scene now;
V side(int k) { return {0.12f + 0.18f * k, 0, 0.3f}; }
}
EXPORT void open(float grain, int dice) {
  const Matter row[most_] = {iron, lead, rubber};
  gravity.clear(); gravity.add({0.3f, -6.371e6f, 0.3f}, 3.982e14f);  // Земля
  for (int k = 0; k < most_; k++) {
    body[k].open(row[k], {0.05f, 0.05f, 0.05f}, {{0, 0.05f, 0}, grain, grain}, unsigned(dice));
    plate[k] = Plate{}; plate[k].at = {0, 0.11f, 0}; body[k].weight = {&gravity, {one(), side(k)}};
    body[k].meet(ground); body[k].meet(plate[k]);
    drawing[k].open(body[k], false);
  }
}
// Шаг в dt секунд; плита едет вниз со скоростью pace, м/с.
EXPORT void step(int k, float dt, float pace) { plate[k].pace = pace; slow[k].step(body[k], dt); }
EXPORT float plateAt(int k) { return plate[k].at.y; }
EXPORT float force(int k) { float f = 0; for (int i = 0; i < body[k].touches; i++) if (body[k].touch[i].obstacle == 1) f -= body[k].touch[i].force.y; return f; }  // Н
EXPORT float high(int k) { return height(body[k]); }
EXPORT int parts(int k) { return slow[k].parts; }
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  int c = 0;
  for (int k = 0; k < most_; k++) {
    for (int i = 0; i < body[k].blocks; i++) now.block[i] = {body[k].block[i].x(), body[k].block[i].f()};
    const V s = side(k);
    c += drawing[k].draw(body[k], now, s.x, s.z, float(k), 293, corner + c, room - c);
    c += slab(corner + c, s + V{-0.075f, plate[k].at.y, -0.075f}, s + V{0.075f, plate[k].at.y + 0.012f, 0.075f}, 3);
  }
  return c;
}
