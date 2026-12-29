// Тело из частей-тетраэдров: сетка, силы, движение, разрыв границ. Каким опытом его мучают, не знает.
#pragma once
#include <array>
#include <random>
#include <numeric>
#include <functional>
#include "law.h"
#include "crack.h"
#include "touch.h"
struct Part { int at[4]; M rest; D volume, size, squeeze = 1; Memory own; M now; int ties = 0; bool bare = false; };      // углы, обратная форма покоя, размер – объёма, как у кубика; ties – сколько границ его ещё держит; bare – хоть одна порвалась, дальше он касается других как придётся
struct Border { int one, two; int a[3], b[3]; D area, wide, holds, worn = 0; V out; Crack crack; }; // чьи и какие углы той и другой стороны совпадают
struct Point { V at, speed; D mass = 0; };
class Body {
 public:
  const Matter& m; std::vector<Part> parts; std::vector<Border> borders; std::vector<Point> points; std::vector<V> rest;
  Body(const Matter& m, std::vector<V> corners, const std::vector<std::vector<int>>& cells, int seed) : m(m), rest(corners) {
    for (auto& c : cells) { Part p; std::copy(c.begin(), c.end(), p.at); M e = edges(p, corners); if (det(e) < 0) { std::swap(p.at[2], p.at[3]); e = edges(p, corners); } p.volume = det(e) / 6; p.rest = inverse(e); p.size = std::cbrt(p.volume); parts.push_back(p); }
    corner.resize(corners.size()); for (int e = 0; e < (int)parts.size(); e++) for (int k = 0; k < 4; k++) corner[parts[e].at[k]].push_back({e, k});
    for (V v : corners) points.push_back({v, {}}); of.resize(corners.size()); std::iota(of.begin(), of.end(), 0); weigh(); bind(seed);
  }
  // Самый долгий шаг, за который звук не проскочит часть. Считается по нынешней форме: растянутая резина тоньше.
  D stride() const { D t = 1e9; for (auto& p : parts) { M i = inverse(edges(p)); D g = 0, bend = 0; for (int k = 0; k < 3; k++) { V r{i.a[k][0], i.a[k][1], i.a[k][2]}; g = std::max(g, len(r)); } M F = mul(edges(p), p.rest); for (int k = 0; k < 3; k++) bend = std::max(bend, len(column(F, k))); t = std::min(t, 0.4 / (g * m.sound() * std::max(1., bend))); } return t; }
  void step(D dt, const std::function<void(int, Point&, V&)>& act) { // act меняет скорость точки: стенки, бойки, шар
    strain(); pull.assign(points.size(), {}); for (auto& p : parts) share(p); for (auto& b : borders) if (b.crack.open && !b.crack.gone) seam(b, dt); meet(dt);
    for (int k = 0; k < (int)points.size(); k++) { auto& p = points[k]; if (p.mass <= 0) continue; V f = pull[k]; p.speed += f * (dt / p.mass); act(k, p, f); p.at += p.speed * dt; }
    tear(dt);
  }
  int origin(int point) const { return of[point]; }
  // Номер куска у каждой части: одно целое – те, чью границу ещё ничто не порвало насквозь.
  std::vector<int> pieces() const { std::vector<int> r(parts.size()); std::iota(r.begin(), r.end(), 0); auto root = [&](int i) { while (r[i] != i) i = r[i] = r[r[i]]; return i; }; for (auto& b : borders) if (!b.crack.gone) r[root(b.one)] = root(b.two); for (int i = 0; i < (int)r.size(); i++) r[i] = root(i); return r; }
  D paid() const { D j = 0; for (auto& b : borders) if (b.crack.open) { D s = std::min(1., b.crack.most * b.crack.holds / 2 / m.cracks); j += b.area * m.cracks * (b.crack.gone ? 1 : s * (2 - s)); } return j; }
 private:
  std::vector<std::vector<std::array<int, 2>>> corner; std::vector<int> of; std::vector<V> pull; // у каждого исходного угла – части вокруг него; откуда взялась точка
  std::vector<std::vector<int>> ring; // границы вокруг исходного угла
  std::vector<std::array<int, 4>> bounds; std::vector<Grain> grains; std::vector<int> bare; Touch touch; D seek = 0; // границы части; порвавшиеся; на сколько ещё хватит найденных соседей
  static M edges(const Part& p, const std::vector<V>& x) { return columns(x[p.at[1]] - x[p.at[0]], x[p.at[2]] - x[p.at[0]], x[p.at[3]] - x[p.at[0]]); }
  M edges(const Part& p) const { return columns(points[p.at[1]].at - points[p.at[0]].at, points[p.at[2]].at - points[p.at[0]].at, points[p.at[3]].at - points[p.at[0]].at); }
  void weigh() { for (auto& p : points) p.mass = 0; for (auto& p : parts) for (int k : p.at) points[k].mass += m.density * p.volume / 4; }
  void bind(int seed) {
    std::mt19937 dice(seed); std::weibull_distribution<D> flaw(m.spread, 1); struct Side { std::array<int, 3> key; int part, k; }; std::vector<Side> sides; const int F[4][3] = {{1, 2, 3}, {0, 3, 2}, {0, 1, 3}, {0, 2, 1}};
    for (int e = 0; e < (int)parts.size(); e++) for (int k = 0; k < 4; k++) { std::array<int, 3> s{parts[e].at[F[k][0]], parts[e].at[F[k][1]], parts[e].at[F[k][2]]}; std::sort(s.begin(), s.end()); sides.push_back({s, e, k}); }
    std::sort(sides.begin(), sides.end(), [](auto& a, auto& b) { return a.key < b.key; }); ring.resize(corner.size()); bounds.assign(parts.size(), {0, 0, 0, 0});
    for (size_t i = 0; i + 1 < sides.size(); i++) if (sides[i].key == sides[i + 1].key) {
      Border b; auto &s = sides[i], &t = sides[i + 1]; b.one = s.part; b.two = t.part;
      for (int k = 0; k < 3; k++) { b.a[k] = F[s.k][k]; int c = parts[b.one].at[b.a[k]]; b.b[k] = int(std::find(parts[b.two].at, parts[b.two].at + 4, c) - parts[b.two].at); ring[c].push_back((int)borders.size()); }
      V x = rest[parts[b.one].at[b.a[0]]], n = cross(rest[parts[b.one].at[b.a[1]]] - x, rest[parts[b.one].at[b.a[2]]] - x); b.area = len(n) / 2; b.out = n * (0.5 / b.area); b.wide = std::sqrt(b.area);
      // Чем меньше вещества, тем реже в нём опасный изъян (Weibull, 1939): прочность образца в 100 см³ – прочность самого слабого из его мест.
      b.holds = m.tears * std::pow(1e-4 / ((parts[b.one].volume + parts[b.two].volume) / 4), 1 / m.spread) * flaw(dice); for (int e : {b.one, b.two}) bounds[e][parts[e].ties++] = (int)borders.size(); borders.push_back(b);
    }
  }
  void strain() { // объём вокруг части – средний по её точкам (Bonet и Burton, 1998)
    std::vector<D> now(points.size()), was(points.size()); std::vector<D> v(parts.size());
    for (int e = 0; e < (int)parts.size(); e++) { auto& p = parts[e]; v[e] = det(edges(p)) / 6; for (int k : p.at) now[k] += v[e], was[k] += p.volume; }
    for (int e = 0; e < (int)parts.size(); e++) { auto& p = parts[e]; D j = 0; for (int k : p.at) j += now[k] / was[k] / 4; p.squeeze = j; M F = mul(edges(p), p.rest); p.now = stress(m, p.own, F, p.squeeze); }
  }
  void share(const Part& p) { M e = edges(p); D v = det(e) / 6; if (v <= 0) return; M g = mul(p.now, turned(inverse(e))); V all; for (int k = 0; k < 3; k++) { V f = column(g, k) * -v; pull[p.at[k + 1]] += f; all += f; } pull[p.at[0]] += all * -1; }
  V facing(const Border& b) const { auto& p = parts[b.one].at; V x = points[p[b.a[0]]].at; V n = cross(points[p[b.a[1]]].at - x, points[p[b.a[2]]].at - x); D l = len(n); return l > 0 ? n * (1 / l) : b.out; }
  void seam(Border& b, D dt) {
    b.crack.age += dt;
    V n = facing(b), gap, slip; for (int k = 0; k < 3; k++) { auto &p = points[parts[b.one].at[b.a[k]]], &q = points[parts[b.two].at[b.b[k]]]; gap += (q.at - p.at) * (1. / 3); slip += (q.speed - p.speed) * (1. / 3); }
    V f = grips(m, b.crack, gap, n, m.young / b.wide, slip, m.density * std::min(parts[b.one].volume, parts[b.two].volume) / 8 / b.area / dt, b.wide / m.runs()) * (b.area / 3);
    if (b.crack.gone) for (int e : {b.one, b.two}) { parts[e].ties--; if (!parts[e].bare) { parts[e].bare = true; bare.push_back(e); } seek = 0; }
    for (int k = 0; k < 3; k++) { pull[parts[b.one].at[b.a[k]]] += f; pull[parts[b.two].at[b.b[k]]] += f * -1; }
  }
  // Порвавшиеся толкаются. Соседей ищем заново, когда кто-то мог сблизиться на запас.
  void meet(D dt) {
    if (bare.empty()) return; if (grains.size() < parts.size()) { grains.resize(parts.size()); for (size_t e = 0; e < parts.size(); e++) { V r; for (int k : parts[e].at) r += rest[of[k]] * 0.25; grains[e].rest = r; grains[e].round = std::cbrt(3 * parts[e].volume / 4 / M_PI); grains[e].mass = m.density * parts[e].volume; } }
    D fast = 0, small = 1e9; for (int e : bare) { auto& g = grains[e]; g.at = g.speed = {}; for (int k : parts[e].at) g.at += points[k].at * 0.25, g.speed += points[k].speed * 0.25; fast = std::max(fast, len(g.speed)); small = std::min(small, g.round); }
    seek -= 2 * fast * dt; if (seek <= 0) { seek = small / 2; touch.seek(grains, bare, seek, [&](int i, int j) { for (int b : bounds[i]) if (!borders[b].crack.gone && (borders[b].one == j || borders[b].two == j)) return true; return false; }); for (int e : bare) grains[e].many = 0; for (auto [i, j] : touch.pairs) grains[i].many++, grains[j].many++; }
    for (auto [i, j] : touch.pairs) { V f = shoves(m, grains[i], grains[j], dt) * 0.25; for (int k : parts[i].at) pull[k] += f; for (int k : parts[j].at) pull[k] += f * -1; }
  }
  void tear(D dt) {
    std::vector<int> torn; for (int i = 0; i < (int)borders.size(); i++) {
      auto& b = borders[i]; if (b.crack.open) continue; auto &p = parts[b.one], &q = parts[b.two]; V n = facing(b), t = (mul(p.now, n) + mul(q.now, n)) * 0.5; D now = pulls(t, n), limit = NEVER, holds = b.holds;
      if (now <= 0) continue; if (std::max(p.own.flowed, q.own.flowed) > m.draws && dot(t, n) > 0) limit = std::min(limit, now); // металл истончился до предела
      // Изъян решает, где трещина начнётся. Дальше ей сопротивляется само вещество, а у кончика, острее которого сетка не видит, решает запас: хватит ли его заплатить за трещину (Griffith, 1920).
      else if (dot(t, n) > 0 && now >= std::min(m.tears, std::sqrt(m.young * m.cracks / b.wide))) { int near = beside(b); if (near) holds = std::min(holds, m.tears); if (near == 2) limit = std::sqrt(m.young * m.cracks / b.wide); }
      b.worn += wears(m, now / holds, dt); if (now >= limit || b.worn >= 1) { b.crack = {true, now, 0, t}; torn.push_back(i); }
    }
    for (int i : torn) for (int k = 0; k < 3; k++) split(of[parts[borders[i].one].at[borders[i].a[k]]]);
    if (torn.size()) weigh();
  }
  // Что рядом в той же плоскости: 0 – целое, 1 – трещина раскрывается, 2 – уже раскрылась.
  int beside(const Border& b) const { int most = 0; for (int k = 0; k < 3; k++) for (int i : ring[of[parts[b.one].at[b.a[k]]]]) { auto& c = borders[i]; if (c.crack.open && std::fabs(dot(c.out, b.out)) > 0.7) most = std::max(most, c.crack.gone ? 2 : 1); } return most; }
  // Вокруг угла остались группы частей, которые ничто не держит вместе: каждой группе – своя точка.
  void split(int c) {
    auto& all = corner[c]; int n = (int)all.size(); std::vector<int> r(n); std::iota(r.begin(), r.end(), 0); auto root = [&](int i) { while (r[i] != i) i = r[i]; return i; };
    auto index = [&](int part) { for (int i = 0; i < n; i++) if (all[i][0] == part) return i; return -1; }; for (int i : ring[c]) if (!borders[i].crack.open) r[root(index(borders[i].one))] = root(index(borders[i].two));
    std::vector<std::array<int, 2>> seen; for (int i = 0; i < n; i++) { int& now = parts[all[i][0]].at[all[i][1]], g = root(i), own = -1; for (auto& s : seen) { if (s[0] == g) own = s[1]; } if (own < 0) { bool used = false; for (auto& s : seen) used |= s[1] == now; own = now; if (used) { own = (int)points.size(); points.push_back(points[now]); of.push_back(c); } seen.push_back({g, own}); } now = own; }
  }
};
