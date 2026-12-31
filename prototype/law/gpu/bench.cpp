// Одна пара брусков для замера: раздаёт видеокарте начальное состояние и сама считает тот же удар на процессоре. Трещин нет: металл.
#include "../show/host.hpp"
#include "../meet.hpp"
#include "../stuffs.hpp"
using namespace law;
namespace {
Small body[2]; Meeting meet; D pace_;
float out[400000]; int size;
void put(V v, float w) { out[size++] = v.x; out[size++] = v.y; out[size++] = v.z; out[size++] = w; }
void put(const M3& m) { for (int c = 0; c < 3; c++) put({m.a[0][c], m.a[1][c], m.a[2][c]}, 0); }  // столбцами, как в WGSL
float bits(int n) { union { int i; float f; } u; u.i = n; return u.f; }
void put(int a, int b, int c, int d) { out[size++] = bits(a); out[size++] = bits(b); out[size++] = bits(c); out[size++] = bits(d); }
Matter kind;
}
EXPORT void open(int which, float speed) {
  kind = which ? lead : iron; kind.tears = 1e12f;
  for (int e = 0; e < 2; e++) { body[e].facing = 2; body[e].open(kind, {.12f, .04f, .04f}, {{e ? -.12f : .12f, .04f, 0}, .022f, .035f}, 77123 + 911 * e); body[e].alone = true; }
  Place a, b; a.at = {-.1201f, 0, 0}; b.at = {.1201f, .02f, .02f};
  meet.open(body[0], a, body[1], b);
  for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) body[e].block[k].v = {e ? -speed : speed, 0, 0};
  body[0].forces(0); body[1].forces(0); pace_ = least(body[0].dt, body[1].dt);
}
EXPORT int run(int steps) {
  Body &a = body[0], &b = body[1];
  for (int k = 0; k < steps; k++) { a.forces(0, false); b.forces(0, false); a.dt = b.dt = least(a.dt, b.dt); meet.press(a.dt); a.go(); b.go(); }
  return meet.grips;
}
EXPORT float speed(int e) { D m = 0; V p; for (int k = 0; k < body[e].blocks; k++) m += body[e].block[k].mass, p += body[e].block[k].v * body[e].block[k].mass; return p.x / m; }
EXPORT double time_() { return body[0].time; }
EXPORT double flowed() { double s = 0; for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) s += body[e].block[k].in.flowed * body[e].block[k].mass; return s; }
EXPORT int count(int what) {
  int n[5] = {}; for (Body& b : body) n[0] += b.blocks, n[1] += b.seams, n[2] += b.outer, n[3] += b.patches;
  for (Body& b : body) for (int k = 0; k < b.blocks; k++) n[4] += b.shape[k].faces;
  return n[what];
}
EXPORT float pace() { return pace_; }
EXPORT const float* data() { return out; }
// Что раздать: 0 – блоки, 1 – их состояние, 2 – грани, 3 – плоскости, связи и лоскуты, 4 – кожа, 5 – стык тел и вещество. Возвращает число чисел.
EXPORT int hand(int what) {
  size = 0;
  int first[2] = {0, body[0].blocks}, seam0[2] = {0, body[0].seams}, skin0[2] = {0, body[0].outer};
  const int planes = count(4), links = count(1) * 2;
  if (what == 0) {
    int plane = 0, link = 0;
    for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) {
      const Body& b = body[e]; const Block& q = b.block[k]; int bare = 0, own = 0; D face = 0;
      for (int f = 0; f < b.shape[k].faces; f++) bare += b.shape[k].face[f].neighbour < 0, face = most(face, sizeOf(b.shape[k], b.shape[k].face[f]));
      for (int s = 0; s < b.seams; s++) own += (b.seam[s].a == k) + (b.seam[s].b == k);
      put(q.rest, q.mass); put(q.lazy); put({q.volume, q.reach, b.firmOf(k, face, {})}, bits(e)); put(plane, b.shape[k].faces, link, own); put(bare, 0, 0, 0);
      plane += b.shape[k].faces; link += own;
    }
  }
  if (what == 1) for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) { const Block& q = body[e].block[k]; put(q.moved, q.in.flowed); put(q.v, q.firm); put(q.bent); put(q.df); put(q.in.slack); put(M3{}); put(one()); put(one()); }
  if (what == 2) for (int e = 0; e < 2; e++) for (int s = 0; s < body[e].seams; s++) { const Seam& q = body[e].seam[s]; put(q.at_a, q.area); put(q.at_b, q.firm); put(q.normal, bits(q.a + first[e])); put(q.spread); put(q.b + first[e], 0, 0, 0); }
  if (what == 3) {
    for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) for (int bare = 1; bare >= 0; bare--) for (int f = 0; f < body[e].shape[k].faces; f++) if (const stiff::Face& a = body[e].shape[k].face[f]; (a.neighbour < 0) == bare) put(wide(a.normal), a.distance);
    for (int e = 0; e < 2; e++) for (int k = 0; k < body[e].blocks; k++) for (int s = 0; s < body[e].seams; s++) { const Seam& q = body[e].seam[s]; if (q.a == k) put(s + seam0[e], 0, 0, 0); if (q.b == k) put(s + seam0[e], 1, 0, 0); }
    for (int e = 0; e < 2; e++) for (int p = 0; p < body[e].patches; p++) { const Patch& q = body[e].patch[p]; put(q.at, q.wide); put(q.block + first[e], q.first + skin0[e], q.count, 0); }
    (void)planes; (void)links;
  }
  if (what == 4) { int at = 0; for (int e = 0; e < 2; e++) { for (int p = 0; p < body[e].patches; p++, at++) for (int s = body[e].patch[p].first; s < body[e].patch[p].first + body[e].patch[p].count; s++) { const Skin& q = body[e].skin[s]; put(q.at, q.area); out[size++] = q.firm; out[size++] = bits(q.block + first[e]); out[size++] = bits(at); out[size++] = 0; } } }
  if (what == 5) { for (int e = 0; e < 2; e++) put(meet.turn[e]); for (int e = 0; e < 2; e++) put(meet.shift[e], 0); put({kind.shear, kind.bulk, kind.reach}, kind.firm); put({kind.hardens, kind.power, kind.leans}, kind.rubs); put({pace_, 0, 0}, 0); }
  return size;
}
