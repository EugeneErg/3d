// Выпуклая форма и чем две формы касаются: общая ось, где они разделены лучше всего, и площадка на ней. О веществе и движении не знает.
#include <array>
#pragma once
#include <vector>
#include <array>
#include "turn.h"
struct Hull { std::vector<V> corners; std::vector<std::vector<int>> faces; std::vector<std::array<int, 2>> edges; }; // грани обходом наружу
inline Hull brickHull(V h) { Hull b; for (int i = 0; i < 8; i++) b.corners.push_back({i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z}); b.faces = {{0, 4, 6, 2}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 2, 3, 1}, {4, 5, 7, 6}}; for (int i = 0; i < 8; i++) for (int k = 1; k < 8; k *= 2) if (!(i & k)) b.edges.push_back({i, i | k}); return b; }
inline const Hull& tetHull() { static const Hull t{{{}, {}, {}, {}}, {{1, 2, 3}, {0, 3, 2}, {0, 1, 3}, {0, 2, 1}}, {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}}; return t; }
struct Spot { V one, two; };                      // точка на поверхности первого и напротив неё на втором
struct Meeting { V out; std::vector<Spot> spots; }; // out – от второго к первому
inline V facing(const Hull& h, int f) { V n, a = h.corners[h.faces[f][0]]; for (size_t k = 2; k < h.faces[f].size(); k++) n += cross(h.corners[h.faces[f][k - 1]] - a, h.corners[h.faces[f][k]] - a); return n * (1 / len(n)); }
inline void spread(const Hull& h, V n, D& lo, D& hi) { lo = 1e30; hi = -1e30; for (V c : h.corners) { D d = dot(c, n); lo = std::min(lo, d); hi = std::max(hi, d); } }
// reach – с какого расстояния считать соседями.
inline bool meet(const Hull& a, const Hull& b, D reach, Meeting& m) {
  D best = -1e30; int kind = -1, fa = 0, ea = 0, eb = 0; V axis, mid; for (V c : a.corners) mid += c * (1. / a.corners.size()); for (V c : b.corners) mid = mid - c * (1. / b.corners.size());
  for (int side = 0; side < 2; side++) { const Hull &h = side ? b : a, &o = side ? a : b; for (int f = 0; f < (int)h.faces.size(); f++) { V n = facing(h, f); D lo, hi; spread(o, n, lo, hi); D gap = lo - dot(n, h.corners[h.faces[f][0]]); if (gap > reach) return false; if (gap > best + (side ? 1e-6 : 0)) best = gap, kind = side, fa = f, axis = side ? n : n * -1; } }
  auto longest = [](const Hull& h) { D l = 0; for (auto& e : h.edges) l = std::max(l, len(h.corners[e[1]] - h.corners[e[0]])); return l; }; const D size = std::min(longest(a), longest(b));
  for (int i = 0; i < (int)a.edges.size(); i++) for (int j = 0; j < (int)b.edges.size(); j++) {
    V u = a.corners[a.edges[i][1]] - a.corners[a.edges[i][0]], v = b.corners[b.edges[j][1]] - b.corners[b.edges[j][0]], n = cross(u, v); D l = len(n); if (l < 1e-2 * len(u) * len(v)) continue; n = n * (1 / l); if (dot(n, mid) < 0) n = n * -1;
    D la, ha, lb, hb; spread(a, n, la, ha); spread(b, n, lb, hb); D gap = la - hb; if (gap > reach) return false; if (std::fabs(dot(n, a.corners[a.edges[i][0]]) - la) > 1e-9 + 1e-6 * size || std::fabs(dot(n, b.corners[b.edges[j][0]]) - hb) > 1e-9 + 1e-6 * size) continue; if (gap > best + 1e-3 * size) best = gap, kind = 2, ea = i, eb = j, axis = n;
  }
  m.out = axis; m.spots.clear();
  if (kind == 2) { V p = a.corners[a.edges[ea][0]], u = a.corners[a.edges[ea][1]] - p, q = b.corners[b.edges[eb][0]], v = b.corners[b.edges[eb][1]] - q, w = p - q; D A = dot(u, u), B = dot(u, v), C = dot(v, v), d = dot(u, w), e = dot(v, w), k = A * C - B * B, s = std::clamp((B * e - C * d) / k, 0., 1.), t = std::clamp((A * e - B * d) / k, 0., 1.); m.spots.push_back({p + u * s, q + v * t}); return true; }
  const Hull &h = kind ? b : a, &o = kind ? a : b; V n = facing(h, fa); int other = 0; D least = 1e30; for (int f = 0; f < (int)o.faces.size(); f++) { D d = dot(facing(o, f), n); if (d < least) least = d, other = f; }
  std::vector<V> poly, next; for (int k : o.faces[other]) poly.push_back(o.corners[k]); auto& f = h.faces[fa];
  for (size_t k = 0; k < f.size() && !poly.empty(); k++) { V p = h.corners[f[k]], in = cross(n, h.corners[f[(k + 1) % f.size()]] - p); next.clear(); for (size_t i = 0; i < poly.size(); i++) { V x = poly[i], y = poly[(i + 1) % poly.size()]; D dx = dot(x - p, in), dy = dot(y - p, in); if (dx >= 0) next.push_back(x); if ((dx > 0 && dy < 0) || (dx < 0 && dy > 0)) next.push_back(x + (y - x) * (dx / (dx - dy))); } poly = next; }
  V base = h.corners[f[0]]; for (V p : poly) { D d = dot(p - base, n); if (d < reach) { V on = p - n * d; bool twice = false; for (auto& q : m.spots) twice |= len(q.two - (kind ? on : p)) < 0.01 * size; if (!twice) m.spots.push_back(kind ? Spot{p, on} : Spot{on, p}); } } // углы, сошедшиеся в один, – одна опора
  return !m.spots.empty();
}
inline V nearest(V p, V a, V b, V c) { // ближайшая точка треугольника (Ericson, 2004)
  V ab = b - a, ac = c - a, ap = p - a; D d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return a; V bp = p - b; D d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return b;
  D vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return a + ab * (d1 / (d1 - d3)); V cp = p - c; D d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return c;
  D vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return a + ac * (d2 / (d2 - d6)); D va = d3 * d6 - d5 * d4; if (va <= 0 && d4 >= d3 && d5 >= d6) return b + (c - b) * ((d4 - d3) / (d4 - d3 + d5 - d6)); D k = 1 / (va + vb + vc); return a + ab * (vb * k) + ac * (vc * k);
}
// Шар с выпуклым: out – от выпуклого к шару.
inline bool meetBall(V centre, D round, const Hull& b, D reach, Meeting& m) {
  D best = 1e30; V on, n; bool in = true; for (int f = 0; f < (int)b.faces.size(); f++) { V o = facing(b, f); if (dot(centre - b.corners[b.faces[f][0]], o) > 0) in = false; for (size_t k = 2; k < b.faces[f].size(); k++) { V q = nearest(centre, b.corners[b.faces[f][0]], b.corners[b.faces[f][k - 1]], b.corners[b.faces[f][k]]); D d = len(centre - q); if (d < best) best = d, on = q, n = o; } }
  if (in) best = -best; if (best > round + reach) return false; m.out = std::fabs(best) > 1e-9 * round ? (centre - on) * (1 / best) : n; m.spots = {{centre - m.out * round, on}}; return true;
}
