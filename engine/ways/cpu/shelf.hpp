// Полки картинки: тела той же записью, какой их рисует ядро (body/body.wgsl), их грани и швы. Что за тела и кто их ведёт, полка не знает.
#pragma once
#include "../../solid/place.hpp"
#include "../../../core/include/stiff/body.hpp"
#include "../../solid/pose.hpp"
#include "../../solid/solid.hpp"
namespace law {
inline float* put(float* to, V v) { to[0] = v.x; to[1] = v.y; to[2] = v.z; return to; }
inline float* put(float* to, const stiff::Quat& q) { to[0] = q.x; to[1] = q.y; to[2] = q.z; to[3] = q.w; return to; }
inline V seen(const float* v) { return {v[0], v[1], v[2]}; }
// Ближайший поворот к матрице.
inline stiff::Quat quatOf(const M3& m) {
  const D t = m.a[0][0] + m.a[1][1] + m.a[2][2]; stiff::Quat q; int i = 0; for (int k = 1; k < 3; k++) if (m.a[k][k] > m.a[i][i]) i = k;
  float v[4];
  if (t > m.a[i][i]) { v[3] = 1 + t; v[0] = m.a[2][1] - m.a[1][2]; v[1] = m.a[0][2] - m.a[2][0]; v[2] = m.a[1][0] - m.a[0][1]; }
  else { const int j = (i + 1) % 3, k = (i + 2) % 3; v[i] = 1 + m.a[i][i] - m.a[j][j] - m.a[k][k]; v[j] = m.a[i][j] + m.a[j][i]; v[k] = m.a[i][k] + m.a[k][i]; v[3] = m.a[k][j] - m.a[j][k]; }
  const float l = 1 / stiff::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]); q.x = v[0] * l; q.y = v[1] * l; q.z = v[2] * l; q.w = v[3] * l; return q;
}
// Трещина прошла грань, когда надорвана каждая её точка: дальше берега расходятся. До тех пор за гранью – то же тело.
inline bool crossed(const Body& b, const Seam& s) {
  if (s.whole) return false;
  for (int k = s.first; k < s.first + s.count; k++) if (b.joint[k].whole() && !b.joint[k].dead()) return false;
  return true;
}
// Оси, в которых волокна идут вдоль x: так нарисовано дерево (matter/substances). Нет волокон – прежние.
inline M3 grained(const Body& b) {
  if (b.m.strands[0].stiff <= 0) return one();
  const V a = b.along[0], u = a.x * a.x < D(.5) ? V{1, 0, 0} : V{0, 1, 0}, w = cross(a, u) * (1 / len(cross(a, u))), s = cross(w, a);
  M3 m; for (int i = 0; i < 3; i++) { const V r = i == 0 ? a : i == 1 ? s : w; m.a[i][0] = r.x; m.a[i][1] = r.y; m.a[i][2] = r.z; } return m;
}
class Shelf {
 public:
  static constexpr int slots = 6144, faces = slots * 14, row = 32;  // мест для тел и граней; чисел в записи тела
  struct alignas(16) Record { float at[3], light, turn[4], speed[3], round, spin[3], reach, ease[3], grips, skew[3], kind; unsigned corners[2], planes[2], edges[2], rings, alive; };
  static_assert(sizeof(Record) == row * 4);
  Record record[slots]; float plane[faces][4], rest[slots][4]; unsigned seam[faces]; int filled = 0, sides = 0;
  void clear() { filled = sides = 0; }

  // Сколько градусов у того, что положат следующим, К.
  float warmth = 0;
  // Тело из клеток: cell(i) – сколько в клетке твёрдого, n – сколько их по осям, corner – угол в осях тела, h – сторона. Клетки лежат там же, где грани, по четыре.
  template <class Cell> void cells(V at, const stiff::Quat& q, float reach, int kind, const int* n, V corner, float h, Cell&& cell) {
    const int all = n[0] * n[1] * n[2], rows = (all + 3) / 4; if (sides + rows > faces) return;
    Record* r = next(at, q, reach, kind, {}); if (!r) return; put(r->speed, corner); r->spin[0] = h; r->edges[0] = unsigned(n[0]); r->edges[1] = unsigned(n[1]); r->rings = unsigned(n[2]);
    float* to = plane[sides]; for (int i = 0; i < all; i++) to[i] = cell(i); for (int i = 0; i < rows; i++) seam[sides + i] = 0; sides += rows;
  }

  // Куча: высоты high(i) над полом, n[0] × n[1] столбиков стороной h; corner – её угол в осях мира, top – самая высокая, edition – которая по счёту форма.
  template <class High> void heap(V corner, const int* n, float h, float top, High&& high, int kind, int edition) {
    const int all = n[0] * n[1], rows = (all + 3) / 4; if (sides + rows > faces) return;
    const V half = {D(n[0] * h / 2), D(top / 2), D(n[1] * h / 2)}; Record* r = next(corner + half, {}, len(half) + h, kind, half); if (!r) return;
    put(r->speed, half * -1); r->spin[0] = h; r->spin[1] = top; r->spin[2] = float(edition); r->edges[0] = unsigned(n[0]); r->edges[1] = unsigned(n[1]);
    for (int i = 0; i < all; i++) plane[sides][i] = high(i); for (int i = 0; i < rows; i++) seam[sides + i] = 0; sides += rows;
  }
  // Струя вниз от top: через каждый шаг h её середина (в плоскости пола) и радиус; clock – сколько времени, speed и pull – с чем вышла и как ускоряется: рисунок зёрен падает вместе с ней.
  template <class Row> void strand(V top, float h, int rows, Row&& row, int kind, float clock, float speed, float pull) {
    if (sides + rows > faces) return; V low = {1e9f, 0, 1e9f}, high = {-1e9f, 0, -1e9f}; for (int i = 0; i < rows; i++) if (const auto& r = row[i]; r[2] > 0) { low = {least(low.x, D(r[0] - r[2])), 0, least(low.z, D(r[1] - r[2]))}; high = {most(high.x, D(r[0] + r[2])), 0, most(high.z, D(r[1] + r[2]))}; }
    const float deep = h * (rows - 1); const V half = {(high.x - low.x) * D(.5f), D(deep / 2), (high.z - low.z) * D(.5f)}, middle = {low.x + half.x, top.y - D(deep / 2), low.z + half.z}; Record* r = next(middle, {}, len(half), kind, {}); if (!r) return;
    put(r->speed, half); r->spin[0] = h; r->spin[1] = speed; r->spin[2] = pull; r->round = clock; r->edges[1] = unsigned(rows);
    for (int i = 0; i < rows; i++) { float* to = plane[sides]; to[0] = row[i][0] - middle.x; to[1] = row[i][1] - middle.z; to[2] = row[i][2]; to[3] = 0; seam[sides++] = 0; }
  }
  void ball(V at, const stiff::Quat& q, float radius, int kind) { if (Record* r = next(at, q, radius, kind, {})) r->round = radius; }
  // Выпуклое вокруг at; own – где его середина в целом бруске: от неё идёт рисунок вещества.
  void convex(const stiff::Polyhedron& p, V at, const stiff::Quat& q, int kind, V own) {
    D reach = 0; for (int v = 0; v < p.vertices; v++) reach = most(reach, len(seen(&p.vertex[v].x)));
    if (Record* r = next(at, q, reach, kind, own)) for (int f = 0; f < p.faces; f++) side(seen(&p.face[f].normal.x), p.face[f].distance, 0, *r);
  }
  // Тело блоками. where(k) – где и как изогнут блок k в осях тела; p – где сами оси; kindOf(k) – из чего он.
  template <class Where, class Kind> void body(const Body& b, const Place& p, Where&& where, Kind&& kindOf) {
    const M3 grain = grained(b), home = flip(grain); const stiff::Quat q = quatOf(p.turn * home); const int first = filled;
    static unsigned beyond[Body::maxBlocks][stiff::Polyhedron::maxFaces];
    for (int i = 0; i < b.blocks; i++) for (int f = 0; f < b.shape[i].faces; f++) { const int to = b.shape[i].face[f].neighbour; beyond[i][f] = to < 0 ? 0 : unsigned(first + to + 1); }
    for (int s = 0; s < b.seams; s++) if (const Seam& j = b.seam[s]; crossed(b, j)) for (int e = 0; e < 2; e++) { const int own = e ? j.b : j.a, other = e ? j.a : j.b; for (int f = 0; f < b.shape[own].faces; f++) if (b.shape[own].face[f].neighbour == other) beyond[own][f] = 0; }
    for (int i = 0; i < b.blocks; i++) {
      const Pose k = where(i); const M3 f = grain * k.f, back = upturned(f); const stiff::Polyhedron& s = b.shape[i]; D reach = 0;
      for (int v = 0; v < s.vertices; v++) reach = most(reach, len(f * seen(&s.vertex[v].x)));
      Record* r = next(p.out(k.x), q, reach, kindOf(i), grain * b.block[i].rest); if (!r) return;
      for (int a = 0; a < s.faces; a++) { const V n = back * seen(&s.face[a].normal.x); const D l = len(n); side(n * (1 / l), D(s.face[a].distance) / l, beyond[i][a], *r); }
    }
  }

 private:
  Record* next(V at, const stiff::Quat& q, float reach, int kind, V own) {
    if (filled == slots) return nullptr;
    put(rest[filled], own); Record& r = record[filled++]; r = Record{}; put(r.at, at); r.light = 1; put(r.turn, q); r.reach = reach; r.grips = warmth; r.kind = float(kind); r.planes[0] = unsigned(sides); r.alive = 1; return &r;
  }
  void side(V n, D far, unsigned beyond, Record& r) { if (sides == faces) return; put(plane[sides], n)[3] = far; seam[sides++] = beyond; r.planes[1]++; }
};
}
