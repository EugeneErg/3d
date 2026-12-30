// Четыре куба для страницы: каждый в своём мире, закон и код одни.
#include "../../../core/include/stiff/math.hpp"
#include "../body.hpp"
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
Body body[most_];
struct Corner { float at[3], normal[3], rest[3], look, heat; } corner[120000];
struct Round { float at[3], radius, turn[4], stuff, heat; } round_[most_];
float side[most_][2], warm[most_];
short shared[most_][Body::maxBlocks][Polyhedron::maxVertices]; int knots[most_];  // какие углы блоков в покое – одна точка
}
EXPORT void open(float speed, float grain, int dice) {
  const Matter row[most_] = {granite, iron, at(iron, 1273), rubber};
  for (int k = 0; k < most_; k++) {
    Body& b = body[k];
    b.open(row[k], {0.05f, 0.05f, 0.05f}, grain, unsigned(dice));
    b.ball.radius = 0.05; b.ball.mass = 4.08; b.ball.x = {0, 0.1501, 0}; b.ball.v = {0, -speed, 0};
    side[k][0] = 0.3f + (k & 1 ? 0.13f : -0.13f); side[k][1] = 0.3f + (k & 2 ? 0.13f : -0.13f);
    warm[k] = k == 2 ? 1273 : 293;
    static V seen[Body::maxBlocks * 40];
    int n = 0;
    for (int i = 0; i < b.blocks; i++) for (int v = 0; v < b.block[i].shape.vertices; v++) {
      const V r = wide(b.block[i].shape.vertex[v]) + b.block[i].rest;
      int o = 0;
      while (o < n && len(seen[o] - r) > 2e-5) o++;
      if (o == n) seen[n++] = r;
      shared[k][i][v] = short(o);
    }
    knots[k] = n;
  }
}
// Довести до времени until, но не больше steps шагов. Возвращает, дошли ли.
EXPORT int run(int k, float until, int steps) {
  Body& b = body[k];
  while (b.time < until && steps-- > 0) if (b.calm > 0.0005) b.drift(until - b.time); else b.step();
  return b.time >= until;
}
EXPORT int pieces(int k) { D share; return body[k].pieces(share); }
EXPORT float largest(int k) { D share; body[k].pieces(share); return float(share); }
EXPORT float ballSpeed(int k) { return float(body[k].ball.v.y); }
// Высота самого куба, а не его верха над полом: он подпрыгивает.
EXPORT float height(int k) {
  D top = -9, low = 9; Body& b = body[k];
  for (int i = 0; i < b.blocks; i++) for (int v = 0; v < b.block[i].shape.vertices; v++) { const D y = b.place(i, wide(b.block[i].shape.vertex[v])).y; top = most(top, y); low = least(low, y); }
  return float(top - low);
}
EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  static bool open_[Body::maxBlocks][Polyhedron::maxFaces];
  int c = 0;
  for (int k = 0; k < most_; k++) {
    Body& b = body[k];
    for (auto& row : open_) for (bool& x : row) x = false;
    for (int s = 0; s < b.spots; s++) if (b.dead(b.spot[s])) for (int e = 0; e < 2; e++) {
      const int own = e ? b.spot[s].b : b.spot[s].a, other = e ? b.spot[s].a : b.spot[s].b;
      const Polyhedron& p = b.block[own].shape;
      for (int f = 0; f < p.faces; f++) if (p.face[f].neighbour == other) open_[own][f] = true;
    }
    // Угол, общий у неразошедшихся блоков, рисуется в среднем месте: щели между ними – ошибка счёта, а не трещины.
    static V sum[Body::maxBlocks * 40]; static int many[Body::maxBlocks * 40], whose[Body::maxBlocks * 40];
    D share; b.pieces(share);
    for (int o = 0; o < knots[k]; o++) sum[o] = {}, many[o] = 0, whose[o] = -1;
    for (int i = 0; i < b.blocks; i++) for (int v = 0; v < b.block[i].shape.vertices; v++) {
      const int o = shared[k][i][v];
      if (whose[o] < 0) whose[o] = b.block[i].group;
      if (whose[o] == b.block[i].group) sum[o] += b.place(i, wide(b.block[i].shape.vertex[v])), many[o]++;
    }
    for (int i = 0; i < b.blocks; i++) {
      const Block& q = b.block[i];
      const M3 back = flip(inverse(q.f, det(q.f)));
      for (int f = 0; f < q.shape.faces; f++) {
        const stiff::Face& a = q.shape.face[f];
        if (a.neighbour >= 0 && !open_[i][f]) continue;
        V n = back * wide(a.normal); n = n * (1 / len(n));
        for (int t = 1; t + 1 < a.count; t++) for (int u = 0; u < 3; u++) { const int e = u ? t + u - 1 : 0;
          if (c >= 120000) return c;
          const int at = q.shape.loop[a.first + e], o = shared[k][i][at];
          const V own = wide(q.shape.vertex[at]), x = whose[o] == q.group ? sum[o] * (1. / many[o]) : b.place(i, own), r = own + q.rest;
          corner[c++] = {{float(x.x) + side[k][0], float(x.y), float(x.z) + side[k][1]}, {float(n.x), float(n.y), float(n.z)}, {float(r.x), float(r.y), float(r.z)}, float(k) + (a.neighbour >= 0 ? 0.5f : 0.f), warm[k]};
        }
      }
    }
  }
  return c;
}
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls() { for (int k = 0; k < most_; k++) { const Ball& b = body[k].ball; round_[k] = {{float(b.x.x) + side[k][0], float(b.x.y), float(b.x.z) + side[k][1]}, float(b.radius), {1, 0, 0, 0}, 4, 293}; } return most_; }
