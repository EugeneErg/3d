// Как тело выглядит: углы треугольников для страницы. Тело только читает.
#pragma once
#include "../pose.hpp"
struct Corner { float at[3], normal[3], rest[3], look, heat; };
// Валик вдоль z: двадцать четыре грани, для мира и для рисунка один и тот же.
inline stiff::Polyhedron barrel(float radius, float half, bool upright = false) {
  stiff::Polyhedron p = upright ? stiff::Polyhedron::box({radius, half, radius}) : stiff::Polyhedron::box({radius, radius, half});
  stiff::Vec3 n{1, 0, 0};
  for (int k = 0; k < 24; k++) { if (k % 6) p.cut(upright ? stiff::Vec3{n.x, 0, n.y} : n, radius, -1, false); n = {n.x * 0.9659258f - n.y * 0.2588190f, n.x * 0.2588190f + n.y * 0.9659258f, 0}; }  // каждый раз на 15°
  return p;
}
inline int solid(Corner* into, const stiff::Polyhedron& p, law::V at, float stuff) {
  int c = 0;
  for (int f = 0; f < p.faces; f++) for (int t = 1; t + 1 < p.face[f].count; t++) for (int u = 0; u < 3; u++) {
    const law::V v = law::wide(p.vertex[p.loop[p.face[f].first + (u ? t + u - 1 : 0)]]), n = law::wide(p.face[f].normal);
    into[c++] = {{float(v.x + at.x), float(v.y + at.y), float(v.z + at.z)}, {float(n.x), float(n.y), float(n.z)}, {float(v.x), float(v.y), float(v.z)}, stuff, 293};
  }
  return c;
}
inline int slab(Corner* into, law::V low, law::V high, float stuff) {  // плита: двенадцать треугольников
  int c = 0;
  for (int a = 0; a < 3; a++) for (int e = 0; e < 2; e++) for (int t = 0; t < 6; t++) {
    static constexpr int order[6] = {0, 1, 2, 2, 1, 3};
    const int q = order[t], u = (a + 1) % 3, w = (a + 2) % 3;
    const float l[3] = {low.x, low.y, low.z}, h[3] = {high.x, high.y, high.z};
    Corner& o = into[c++];
    o.at[a] = e ? h[a] : l[a]; o.at[u] = q & 1 ? h[u] : l[u]; o.at[w] = q & 2 ? h[w] : l[w];
    for (int i = 0; i < 3; i++) o.normal[i] = i == a ? (e ? 1.f : -1.f) : 0, o.rest[i] = o.at[i];
    o.look = stuff; o.heat = 293;
  }
  return c;
}
// blocks_ – самое большее блоков в теле.
template <int blocks_ = law::Body::maxBlocks> class Drawing {
 public:
  // half – только задняя половина: так видно профиль вмятины и нутро.
  void open(const law::Body& b, bool half) {
    using namespace law;
    static V seen[most_];
    knots = 0; tied = false; for (bool& o : split) o = false;
    for (int i = 0; i < b.blocks; i++) {
      shape[i] = b.shape[i]; empty[i] = false;
      if (half) {
        const D z = b.block[i].rest.z; D low = 9;
        for (int v = 0; v < shape[i].vertices; v++) low = least(low, shape[i].vertex[v].z + z);
        if (low > -1e-5) { empty[i] = true; continue; }
        shape[i].cut({0, 0, 1}, stiff::real(-z), sliced, true);
      }
      for (int v = 0; v < shape[i].vertices; v++) {
        const V r = wide(shape[i].vertex[v]) + b.block[i].rest;
        int o = 0;
        while (o < knots && len(seen[o] - r) > 2e-5) o++;
        if (o == knots) seen[knots++] = r;
        shared[i][v] = short(o);
      }
    }
  }
  int draw(law::Body& b, const law::Scene& now, float x, float z, float stuff, float heat, Corner* into, int room, float chips = 0, float rods = 0) {
    using namespace law;
    bool same = tied;
    for (int s = 0; s < b.seams; s++) if (const bool now_ = crossed(b, b.seam[s]); now_ != split[s]) split[s] = now_, same = false;
    if (!same) tie(b);
    settle(b, now);
    int c = 0;
    for (int i = 0; i < b.blocks; i++) if (!empty[i]) {
      const Block& q = b.block[i];
      const M3 back = upturned(now.block[i].f);
      for (int f = 0; f < shape[i].faces; f++) {
        const stiff::Face& a = shape[i].face[f];
        if (a.neighbour >= 0 && !opened[i][f]) continue;
        V flat = back * wide(a.normal); flat = flat * (1 / len(flat));
        for (int t = 1; t + 1 < a.count; t++) for (int u = 0; u < 3; u++) {
          if (c >= room) return c;
          const int at = shape[i].loop[a.first + (u ? t + u - 1 : 0)], o = up[i][at];
          const V own = wide(shape[i].vertex[at]), p = sum[o] * (1. / many[o]), r = grained(b, own + q.rest);
          V n = flat;
          if (a.neighbour < 0) n = lean[o][side(a.normal)], n = n * (1 / len(n));
          into[c++] = {{float(p.x) + x, float(p.y), float(p.z) + z}, {float(n.x), float(n.y), float(n.z)}, {float(r.x), float(r.y), float(r.z)}, (q.stone > 0 ? chips : q.stone < 0 ? rods : stuff) + (a.neighbour >= 0 || a.fresh ? 0.5f : 0.f), heat};
        }
      }
    }
    return c;
  }

 private:
  // Рисунок волокон на странице идёт вдоль x: подаём место так, чтобы x смотрел вдоль них.
  static law::V grained(const law::Body& b, law::V r) {
    if (b.m.strands[0].stiff <= 0) return r;
    const law::V a = b.along[0], u = a.x * a.x < .5f ? law::V{1, 0, 0} : law::V{0, 1, 0}, w = cross(a, u); const float l = len(w);
    return {dot(r, a), dot(r, cross(w, a)) / l, dot(r, w) / l};
  }
  static constexpr int most_ = blocks_ * 40, sliced = -2;
  stiff::Polyhedron shape[blocks_]; bool empty[blocks_];
  short shared[blocks_][stiff::Polyhedron::maxVertices]; int knots = 0;  // какие углы блоков в покое – одна точка
  static constexpr int corners_ = blocks_ * stiff::Polyhedron::maxVertices;
  bool opened[blocks_][stiff::Polyhedron::maxFaces], split[law::Body::maxSeams] = {}, tied = false;  // какие грани видны изнутри; через какие прошла трещина; связаны ли углы
  int up[blocks_][stiff::Polyhedron::maxVertices];  // общее место угла: одно у блоков, которые в нём сходятся целыми гранями
  static inline law::V sum[corners_], lean[corners_][6]; static inline int many[corners_];  // нужны только внутри draw

  // Трещина прошла грань, когда надорвана каждая её точка: дальше берега расходятся, и это уже видно.
  static bool crossed(const law::Body& b, const law::Seam& s) {
    if (s.whole) return false;
    for (int k = s.first; k < s.first + s.count; k++) if (b.joint[k].whole() && !b.joint[k].dead()) return false;
    return true;
  }
  void tie(const law::Body& b) {
    static int of[corners_]; constexpr int row = stiff::Polyhedron::maxVertices; tied = true;
    auto find = [&](int k) { while (of[k] != k) k = of[k] = of[of[k]]; return k; };
    for (int k = 0; k < b.blocks * row; k++) of[k] = k;
    for (auto& f : opened) for (bool& o : f) o = false;
    for (int s = 0; s < b.seams; s++) {
      const law::Seam& j = b.seam[s]; if (empty[j.a] || empty[j.b]) continue;
      if (split[s]) { part(j.a, j.b); part(j.b, j.a); continue; }
      for (int v = 0; v < shape[j.a].vertices; v++) for (int w = 0; w < shape[j.b].vertices; w++) if (shared[j.a][v] == shared[j.b][w]) of[find(j.a * row + v)] = find(j.b * row + w);
    }
    for (int i = 0; i < b.blocks; i++) for (int v = 0; v < row; v++) up[i][v] = find(i * row + v);
  }

  void part(int own, int other) { for (int f = 0; f < shape[own].faces; f++) if (!empty[own] && shape[own].face[f].neighbour == other) opened[own][f] = true; }
  static int side(stiff::Vec3 n) { const int a = stiff::abs(n.x) > 0.9f ? 0 : stiff::abs(n.y) > 0.9f ? 1 : 2; return 2 * a + (n[a] > 0); }
  // Угол, общий у блоков с целой гранью между ними, рисуется в среднем месте и со средним наклоном: блоки в целом теле – точность счёта, а не трещины и грани.
  void settle(const law::Body& b, const law::Scene& now) {
    using namespace law;
    for (int o = 0; o < b.blocks * stiff::Polyhedron::maxVertices; o++) { sum[o] = {}; many[o] = 0; for (V& l : lean[o]) l = {}; }
    for (int i = 0; i < b.blocks; i++) if (!empty[i]) {
      const M3 back = upturned(now.block[i].f);
      for (int v = 0; v < shape[i].vertices; v++) { const int o = up[i][v]; sum[o] += now.block[i].place(wide(shape[i].vertex[v])); many[o]++; }
      for (int f = 0; f < shape[i].faces; f++) {
        const stiff::Face& a = shape[i].face[f];
        if (a.neighbour >= 0) continue;
        const V n = back * wide(a.normal) * sizeOf(shape[i], a);
        for (int e = 0; e < a.count; e++) lean[up[i][shape[i].loop[a.first + e]]][side(a.normal)] += n;
      }
    }
  }
};
