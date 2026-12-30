// Четыре куба для страницы: каждый в своём мире, закон и код одни.
#include "../../../core/include/stiff/math.hpp"
#include "../coast.hpp"
#include "../measure.hpp"
#include "drawing.hpp"
#define EXPORT extern "C" __attribute__((visibility("default")))
extern "C" double log(double x) {  // натуральный логарифм: своя библиотека не подключена
  union { double d; unsigned long long u; } v = {x};
  if (!(x > 0)) return -1e300;
  int e = int(v.u >> 52 & 2047) - 1023;
  v.u = (v.u & 0xfffffffffffffull) | 0x3ff0000000000000ull;
  double m = v.d;
  if (m > 1.4142135623730951) m /= 2, e++;
  const double t = (m - 1) / (m + 1), q = t * t;
  double s = 0;
  for (int k = 21; k > 0; k -= 2) s = s * q + 1. / k;
  return 2 * t * s + e * 0.6931471805599453;
}
static double grow(double x) {  // e^x
  const double n = __builtin_floor(x * 1.4426950408889634 + 0.5), r = x - n * 0.6931471805599453;
  double s = 1;
  for (int k = 14; k > 0; k--) s = 1 + s * r / k;
  if (n < -1000) return 0;
  union { unsigned long long u; double d; } v = {(unsigned long long)(int(n) + 1023) << 52};
  return s * v.d;
}
namespace law { D power(D x, D y) { return y == 0 ? 1 : grow(y * log(x)); } }
using namespace law;
namespace {
constexpr int most_ = 4;
Body body[most_]; Floor ground; Ball ball[most_];
constexpr int room = 120000;
Corner corner[room];
Drawing whole[most_], half[most_];
struct Round { float at[3], radius, turn[4], stuff, heat; } round_[most_];
float side[most_][2], warm[most_];
}
EXPORT void open(float speed, float fine, float rough, int dice) {
  const Matter row[most_] = {granite, iron, at(iron, 1273), rubber};
  for (int k = 0; k < most_; k++) {
    Body& b = body[k];
    b.open(row[k], {0.05f, 0.05f, 0.05f}, {{0, 0.05f, 0}, fine, rough}, unsigned(dice));
    ball[k].radius = 0.05; ball[k].mass = 4.08; ball[k].x = {0, 0.1501, 0}; ball[k].v = {0, -speed, 0};
    b.meet(ground); b.meet(ball[k]);
    side[k][0] = 0.3f + (k & 1 ? 0.13f : -0.13f); side[k][1] = 0.3f + (k & 2 ? 0.13f : -0.13f);
    warm[k] = k == 2 ? 1273 : 293;
    whole[k].open(b, false); half[k].open(b, true);
  }
}
// Довести до времени until, но не больше steps шагов. Возвращает, дошли ли.
EXPORT int run(int k, float until, int steps) {
  Body& b = body[k];
  while (b.time < until && steps-- > 0) if (b.calm > 0.0005) coast(b, until - b.time); else b.step();
  return b.time >= until;
}
EXPORT int pieces(int k) { D share; return body[k].pieces(share); }
EXPORT float largest(int k) { D share; body[k].pieces(share); return float(share); }
EXPORT float high(int k) { return float(height(body[k])); }
EXPORT float dented(int k) { return float(dent(body[k], {0.05, 0.05, 0.05})); }
EXPORT const Corner* corners() { return corner; }
// only – показать один куб, -1 – все; sliced – разрезать пополам.
EXPORT int drawCorners(int only, int sliced) {
  int c = 0;
  for (int k = 0; k < most_; k++) if (only < 0 || only == k) c += (sliced ? half : whole)[k].draw(body[k], side[k][0], side[k][1], float(k), warm[k], corner + c, room - c);
  return c;
}
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls(int only) {
  int n = 0;
  for (int k = 0; k < most_; k++) if (only < 0 || only == k) { const Ball& b = ball[k]; round_[n++] = {{float(b.x.x) + side[k][0], float(b.x.y), float(b.x.z) + side[k][1]}, float(b.radius), {1, 0, 0, 0}, 4, 293}; }
  return n;
}
