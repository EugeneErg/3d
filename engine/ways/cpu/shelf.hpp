// Полки картинки: тела той же записью, какой их рисует ядро (body/body.wgsl), их грани и швы. Что за тела и кто их ведёт, полка не знает.
#pragma once
#include "../../solid/place.hpp"
#include "../../../core/include/stiff/body.hpp"
#include "../../../core/include/stiff/heap.hpp"
#include "../../../core/include/stiff/flight.hpp"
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

  // Куча: в каждом столбике песок от low до top, столбиков n[0] × n[1] стороной h; from – угол карты, way и turn – как она лежит, room – комната: наружу песок не торчит, хоть карта и режет стены лесенкой.
  // of(i, low, top) – что в столбике; нет столбика – false: тогда продолжаем соседей, чтобы у стены не было ступенек.
  template <class Of> void heap(V from, const stiff::Quat& way, const M3& turn, V room, const int* n, float h, Of&& of, int kind, int edition) {
    static float end[stiff::Heap::maxColumns][2]; static bool is[stiff::Heap::maxColumns]; const int all = n[0] * n[1], rows = (all + 1) / 2; if (sides + rows > faces) return;
    float low = 1e9f, top = -1e9f; for (int i = 0; i < all; i++) { is[i] = of(i, end[i][0], end[i][1]); if (is[i] && end[i][1] > end[i][0]) low = end[i][0] < low ? end[i][0] : low, top = end[i][1] > top ? end[i][1] : top; } if (top < low) return;
    for (int i = 0; i < all; i++) if (!is[i]) {
      int many = 0; float sum[2] = {0, 0}; const int x = i % n[0], z = i / n[0];
      for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) { const int p = x + a, q = z + b; if (p < 0 || q < 0 || p >= n[0] || q >= n[1] || !is[p + n[0] * q]) continue; const int far = p + a + n[0] * (q + b); const bool more = p + a >= 0 && p + a < n[0] && q + b >= 0 && q + b < n[1] && is[far]; for (int k = 0; k < 2; k++) sum[k] += more ? 2 * end[p + n[0] * q][k] - end[far][k] : end[p + n[0] * q][k]; many++; }
      for (int k = 0; k < 2; k++) end[i][k] = many ? sum[k] / many : k ? -1e3f : 1e3f;
    }
    low -= h; top += h; const V half = {D(n[0] * h / 2), (top - low) / 2, D(n[1] * h / 2)}, middle = {half.x, low + half.y, half.z}, at = from + turn * middle; Record* r = next(at, way, len(half) + h, kind, middle); if (!r) return;
    put(r->speed, V{} - middle); r->spin[0] = h; r->spin[1] = half.y; r->spin[2] = float(edition); r->edges[0] = unsigned(n[0]); r->edges[1] = unsigned(n[1]); put(r->ease, V{} - at); put(r->skew, room - at);
    for (int i = 0; i < all; i++) plane[sides][i * 2] = end[i][0], plane[sides][i * 2 + 1] = end[i][1]; for (int i = 0; i < rows; i++) seam[sides + i] = 0; sides += rows;
  }
  // Куча вокруг точки: на каждом углу клеток – откуда и докуда песок вдоль луча.
  void orb(const stiff::Orb& o, V room, int kind) {
    constexpr int all = stiff::Orb::tips, rows = (all + 1) / 2; if (sides + rows > faces) return; float top = 0;
    for (int t = 0; t < all; t++) { float a, b; o.corner(t, a, b); plane[sides][t * 2] = a; plane[sides][t * 2 + 1] = b; top = b > top ? b : top; } if (top <= 0) return;
    const V at = wide(o.middle); Record* r = next(at, {}, D(top), kind, {}); if (!r) return; r->spin[2] = float(o.number % 65536); r->edges[0] = stiff::Orb::N; put(r->ease, V{} - at); put(r->skew, room - at);
    for (int i = 0; i < rows; i++) seam[sides + i] = 0; sides += rows;
  }
  // Летящее к точке: тело из клеток, каким оно было, а следом кривая – с какого расстояния начало то, что теперь на этом: rows значений до spin[1].
  void flight(const stiff::Flight& f, V room, int kind) {
    const int all = f.n[0] * f.n[1] * f.n[2], rows = (all + 3) / 4, more = (stiff::Flight::rows + 3) / 4; if (sides + rows + more > faces) return; stiff::Vec3 low, high; f.box(low, high); if (low.x > high.x) return;
    const V at = wide(f.middle); float far = 0; for (int a = 0; a < 3; a++) { const float q = -low[a] > high[a] ? -low[a] : high[a]; far += q * q; } far = stiff::sqrt(stiff::real(far)); Record* r = next(at, {}, D(far), kind, {}); if (!r) return;
    put(r->speed, wide(f.corner)); r->spin[0] = f.h; r->spin[1] = far; r->spin[2] = stiff::Flight::rows; r->edges[0] = unsigned(f.n[0]); r->edges[1] = unsigned(f.n[1]); r->rings = unsigned(f.n[2]);
    put(r->ease, V{most(D(low.x), -at.x), most(D(low.y), -at.y), most(D(low.z), -at.z)}); put(r->skew, V{least(D(high.x), room.x - at.x), least(D(high.y), room.y - at.y), least(D(high.z), room.z - at.z)});
    float* to = plane[sides]; for (int i = 0; i < all; i++) to[i] = f.full[i]; to = plane[sides + rows]; for (int k = 0; k < stiff::Flight::rows; k++) to[k] = f.began(far * k / (stiff::Flight::rows - 1)); for (int i = 0; i < rows + more; i++) seam[sides + i] = 0; sides += rows + more;
  }
  // Струя вниз от top: через каждый шаг h её середина (в плоскости пола) и радиус; clock – сколько времени, speed и pull – с чем вышла и как ускоряется: рисунок зёрен падает вместе с ней.
  template <class Row> void strand(V from, const stiff::Quat& way, const M3& turn, float top, float h, int rows, Row&& row, int kind, float clock, float speed, float pull) {
    if (sides + rows > faces) return; V low = {1e9f, 0, 1e9f}, high = {-1e9f, 0, -1e9f}; for (int i = 0; i < rows; i++) if (const auto& r = row[i]; r[2] > 0) { low = {least(low.x, D(r[0] - r[2])), 0, least(low.z, D(r[1] - r[2]))}; high = {most(high.x, D(r[0] + r[2])), 0, most(high.z, D(r[1] + r[2]))}; }
    const float deep = h * (rows - 1); const V half = {(high.x - low.x) * D(.5f), D(deep / 2), (high.z - low.z) * D(.5f)}, middle = {low.x + half.x, top - D(deep / 2), low.z + half.z}; Record* r = next(from + turn * middle, way, len(half), kind, {}); if (!r) return;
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
