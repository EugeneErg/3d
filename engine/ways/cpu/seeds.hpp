// Расставить по телу точки: не реже шага, каждая отвечает за свою часть объёма. Чьё это тело и что точки возят, здесь не знают.
#pragma once
#include "folk.hpp"
namespace law {
inline V lowest(V a, V b) { return {least(a.x, b.x), least(a.y, b.y), least(a.z, b.z)}; }
inline V highest(V a, V b) { return {most(a.x, b.x), most(a.y, b.y), most(a.z, b.z)}; }
class Seeds {
 public:
  D step = 0;  // как часто, м
  void clear() { part = 0; }
  // Выпуклая часть тела: f и at – как она в нём стоит.
  void block(const Polyhedron& s, const M3& f, V at) {
    Convex& c = convex[part]; c.first = part ? convex[part - 1].first + convex[part - 1].sides : 0; c.sides = 0; c.low = {9, 9, 9}; c.high = {-9, -9, -9};
    for (int v = 0; v < s.vertices; v++) { const V x = at + f * wide(s.vertex[v]); c.low = lowest(c.low, x); c.high = highest(c.high, x); }
    const M3 up = upturned(f); for (int e = 0; e < s.faces && c.first + c.sides < Yard::blocks * 24; e++) { const V u = up * wide(s.face[e].normal); const D l = 1 / len(u); face[c.first + c.sides] = u * l; far[c.first + c.sides++] = s.face[e].distance * l + dot(u, at) * l; }
    part++;
  }
  // Разложенное раздать точкам: всего bulk, м³. middle – где встать одной, если частей не видно.
  template <class Add> void fill(D bulk, V middle, Add&& add) {
    V from = convex[0].low, to = convex[0].high; for (int i = 1; i < part; i++) from = lowest(from, convex[i].low), to = highest(to, convex[i].high);
    split(from, to);
    for (int i = 0; i < part; i++) { const Convex& c = convex[i]; probe(c.low, c.high, [&](V x) { for (int f = c.first; f < c.first + c.sides; f++) if (dot(face[f], x) > far[f]) return false; return true; }); }
    share(bulk, middle, add);
  }
  template <class Add> void ball(D bulk, Add&& add) {
    const D r = power(bulk / D(4.18879), D(1) / 3); if (2 * r < step) { add(V{}, bulk); return; }
    split({-r, -r, -r}, {r, r, r}); probe({-r, -r, -r}, {r, r, r}, [r](V x) { return dot(x, x) < r * r; }); share(bulk, {}, add);
  }

 private:
  static constexpr int tries = 4;     // проб вдоль стороны доли. Точность
  // Тело разложено на выпуклые части, каждая – грани и ящик вокруг неё.
  struct Convex { V low, high; int first, sides; }; Convex convex[Yard::blocks]; int part = 0; V face[Yard::blocks * 24]; D far[Yard::blocks * 24];
  static constexpr int cells = 32768; V sum[cells]; int in[cells]; int n[3]; V low_, edge;
  // Ящик вокруг тела разделён поровну, не крупнее шага частиц. Точка отвечает за ту часть своей доли, что внутри тела, и стоит в её середине. Доли приведены к точному объёму.
  static D pick(V v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
  static void set(V& v, int a, D x) { v = {a == 0 ? x : v.x, a == 1 ? x : v.y, a == 2 ? x : v.z}; }
  void split(V from, V to) { low_ = from; for (int a = 0, left = cells; a < 3; a++) { const D w = pick(to, a) - pick(from, a); n[a] = int(w / step + D(.999)); n[a] = n[a] < 1 ? 1 : n[a] > left ? left : n[a]; left /= n[a]; set(edge, a, w / n[a]); } for (int i = 0; i < n[0] * n[1] * n[2]; i++) sum[i] = {}, in[i] = 0; }
  template <class Inside> void probe(V from, V to, Inside&& inside) {
    int a_[3], b_[3]; for (int a = 0; a < 3; a++) { const D e = pick(edge, a) / tries, lo = (pick(from, a) - pick(low_, a)) / e, hi = (pick(to, a) - pick(low_, a)) / e; a_[a] = int(most(0, lo - D(.5))); b_[a] = int(hi) + 1; if (b_[a] > n[a] * tries) b_[a] = n[a] * tries; }
    for (int z = a_[2]; z < b_[2]; z++) for (int y = a_[1]; y < b_[1]; y++) for (int x = a_[0]; x < b_[0]; x++) {
      const V at = low_ + V{(x + D(.5)) * edge.x / tries, (y + D(.5)) * edge.y / tries, (z + D(.5)) * edge.z / tries}; if (!inside(at)) continue;
      const int i = x / tries + n[0] * (y / tries + n[1] * (z / tries)); sum[i] += at; in[i]++;
    }
  }
  template <class Add> void share(D bulk, V middle, Add&& add) {
    int got = 0; const int all_ = n[0] * n[1] * n[2]; for (int i = 0; i < all_; i++) got += in[i];
    if (!got) { add(middle, bulk); return; }
    for (int i = 0; i < all_; i++) if (in[i]) add(sum[i] * (D(1) / in[i]), bulk * in[i] / got);
  }
};
}
