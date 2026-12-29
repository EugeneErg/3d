// Тело под нагрузкой: части, границы между ними и что с ними становится. Границы рвутся по закону crack.h, часть, которую ничто не держит, – жёсткое зерно.
#pragma once
#include <map>
#include <numeric>
#include "mesh.h"
#include "part.h"
#include "swell.h"
#include "seam.h"
#include "world.h"
#include "crack.h"
constexpr D QUIET = 0.02; // число схемы: граница, раскрывшаяся за шаг меньше чем на эту долю, движется спокойно
constexpr D ALONG = 0.7; // косинус 45°: круче трещина не поворачивает, она ветвится
class Body {
 public:
  struct Cell { Part* part = nullptr; int shape; D volume; int closed = 0, ties = 0; bool grain = false, skin = false; }; // closed – целых границ, ties – ещё хоть как-то держащих; grain – стала (частью) жёсткой формы; skin – смотрит наружу
  struct Border { int one, two; std::array<int, 3> a, b; D area, wide, holds, worn = 0; V out, mid; Seam* seam = nullptr; bool gone = false; };
  std::vector<Cell> cells; std::vector<Border> borders; D paid = 0, lost = 0, cooled = 0; // на трещины; упругое, пропавшее с окаменевшими зёрнами; течение в них до того, Дж
  Body(World& w, const Matter& m, const Mesh& mesh, V at, V speed, int seed) : w(w), m(m), law(lawOf(m)), together(m.flows() || m.bulk > 2 * m.shear), rest(mesh.corners) {
    int base = (int)w.u.size(); for (V v : rest) { Unknown u; u.at = v + at; u.speed = speed; w.u.push_back(u); owner.push_back((int)(&v - &rest[0])); } first = base; corner.resize(rest.size()); ring.resize(rest.size());
    for (auto& c : mesh.cells) {
      std::array<int, 4> q; std::array<V, 4> r; for (int k = 0; k < 4; k++) q[k] = base + c[k], r[k] = rest[c[k]], corner[c[k]].push_back({(int)cells.size(), k});
      auto p = std::make_unique<Part>(q, r, *law, together ? 2 * m.shear : m.bulk); Cell cell; cell.part = p.get(); cell.volume = p->volume; for (int k : q) w.u[k].mass += m.density * p->volume / 4;
      Shape s; s.m = &m; s.size = std::cbrt(p->volume); s.who.many = 4; std::copy(q.begin(), q.end(), s.who.who); s.alive = false; cell.shape = (int)w.shapes.size(); w.shapes.push_back(s); w.springs.push_back(std::move(p)); cells.push_back(cell); at_.push_back(q);
    }
    for (auto& k : w.u) flocks = std::max(flocks, k.flock + 1); bind(seed); herd(); if (together) { sea.resize(rest.size()); for (int c = 0; c < (int)rest.size(); c++) fill(c); } w.renew(); w.contacts.joined = [this, was = w.contacts.joined](int i, int j) { return was(i, j) || share(i, j); };
  }
  // После шага мира: что порвалось за dt.
  // Раз в шаг части узнают, как их сжимает и каков общий объём вокруг. Держатся за него не крепче, чем нынче держат форму: текущий металл мягок.
  void agree() {
    for (int e = 0; e < (int)cells.size(); e++) if (auto* p = cells[e].part) { M s = stress(e); p->past.press = -(s.a[0][0] + s.a[1][1] + s.a[2][2]) / 3; }
    if (together) for (int e = 0; e < (int)cells.size(); e++) if (auto* p = cells[e].part) { p->norm = 0; for (int point : at_[e]) for (auto& q : sea[origin(point)]) if (q.first == point) p->norm += q.second->size() / 4; p->bulk = 2 * p->stiffness(); }
  }
  bool tear(D dt) { // да – трещины двинулись, и крупный шаг их не разглядит
    agree(); bool runs = false; std::vector<int> torn, freed; for (int i = 0; i < (int)borders.size(); i++) {
      auto& b = borders[i]; if (b.gone) continue;
      if (b.seam) { runs |= b.seam->ran > QUIET; b.seam->age += dt; if (b.seam->left() <= 0) { b.gone = true; paid += b.area * m.cracks * std::min(1., b.seam->paid() / (b.area * m.cracks)); b.seam->over = true; b.seam = nullptr; for (int e : {b.one, b.two}) if (--cells[e].ties == 0) freed.push_back(e); } continue; }
      auto &p = cells[b.one], &q = cells[b.two]; if (p.grain || q.grain) continue; V n = facing(b), t = (mul(stress(b.one), n) + mul(stress(b.two), n)) * 0.5; D now = pulls(t, n), limit = NEVER, holds = b.holds; if (now <= 0) continue; if (dot(t, n) > 0 && std::max(p.part->past.flowed, q.part->past.flowed) > m.draws) limit = now; // металл истончился до предела
      const D sharp = std::sqrt(m.young() * m.cracks / b.wide); // у кончика решает, хватит ли запаса заплатить за трещину (Griffith, 1920)
      if (limit == NEVER && now >= std::min(m.tears, sharp)) if (int near = beside(b)) { holds = std::min(holds, m.tears); if (near == 2 && dot(t, n) > 0) limit = sharp; } // рядом с трещиной свой изъян не нужен: она и есть изъян
      b.worn += wears(m, now / holds, dt); if (now < limit && b.worn < 1) continue;
      auto s = std::make_unique<Seam>(); s->area = b.area; s->holds = now; s->work = m.cracks; s->neat = b.wide / m.runs(); s->first = t; s->stiff = m.young() / b.wide; b.seam = s.get(); w.springs.push_back(std::move(s)); torn.push_back(i); for (int e : {b.one, b.two}) cells[e].closed--, w.shapes[cells[e].shape].alive = true;
    }
    if (torn.empty() && freed.empty()) return runs;
    for (int i : torn) for (int k = 0; k < 3; k++) split(origin(at_[borders[i].one][borders[i].a[k]])); for (auto& b : borders) if (b.seam) for (int k = 0; k < 3; k++) b.seam->one[k] = at_[b.one][b.a[k]], b.seam->two[k] = at_[b.two][b.b[k]];
    weigh(); herd(); for (int e : freed) harden({e});
    if (together) { std::vector<int> stale; for (int i : torn) for (int e : {borders[i].one, borders[i].two}) for (int p : at_[e]) for (auto& q : corner[origin(p)]) for (int k : at_[q[0]]) if (!cells[q[0]].grain) stale.push_back(origin(k)); for (int e : freed) for (auto& c : gone(e)) stale.push_back(c); std::sort(stale.begin(), stale.end()); stale.erase(std::unique(stale.begin(), stale.end()), stale.end()); for (int c : stale) fill(c); }
    w.renew(); return runs || !torn.empty();
  }
  // Каждый кусок решатель вправе двигать и целиком.
  void herd() { auto piece = pieces(); std::map<int, int> name; for (int e = 0; e < (int)cells.size(); e++) if (!cells[e].grain) { int f = name.insert({piece[e], flocks + (int)name.size()}).first->second; for (int k : at_[e]) w.u[k].flock = f; } }
  bool broken() const { for (auto& b : borders) if (b.gone) return true; return false; }
  // Удар кончился: каждый кусок снова целое тело, шесть чисел вместо сотен. Касается он теми же частями, но только наружными.
  void whole() {
    auto piece = pieces(); std::map<int, std::vector<int>> group; for (int e = 0; e < (int)cells.size(); e++) if (!cells[e].grain) group[piece[e]].push_back(e);
    for (auto& b : borders) { if (b.seam) paid += b.seam->paid(), b.seam->over = true, b.seam = nullptr; if (b.gone) cells[b.one].skin = cells[b.two].skin = true; } for (auto& q : sea) for (auto& p : q) p.second->over = true;
    for (auto& g : group) harden(g.second); for (auto& c : cells) w.shapes[c.shape].alive = c.skin; together = false; w.renew();
  }
  std::vector<int> pieces() const { std::vector<int> r(cells.size()); std::iota(r.begin(), r.end(), 0); auto root = [&](int i) { while (r[i] != i) i = r[i] = r[r[i]]; return i; }; for (auto& b : borders) if (!b.gone) r[root(b.one)] = root(b.two); for (int i = 0; i < (int)r.size(); i++) r[i] = root(i); return r; }
  D heat() const { D j = cooled; for (auto& c : cells) if (c.part) j += c.part->heat; return j; }                                       // на течение, Дж
  D spent() const { D j = paid; for (auto& b : borders) if (b.seam) j += b.seam->paid(); return j; }
  Hull drawn(int e) const { return w.shapes[cells[e].shape].placed(w.u); }
  V speed(int e) const { V s; auto& h = w.shapes[cells[e].shape].who; if (h.stiff) return w.u[h.who[0]].speed; for (int k = 0; k < 4; k++) s += w.u[h.who[k]].speed * 0.25; return s; }
 private:
  World& w; const Matter& m; std::unique_ptr<Law> law; bool together; std::vector<V> rest; int first, flocks = 0; std::vector<std::array<int, 4>> at_; std::vector<int> owner, extra; // углы частей; из какого угла сетки точка
  std::vector<std::vector<std::array<int, 2>>> corner; std::vector<std::vector<int>> ring;                                        // вокруг угла сетки: части и границы
  std::unordered_map<int, int> born;                                                                                                 // точка, рождённая разрывом, – из какого угла
  std::vector<std::vector<std::pair<int, Swell*>>> sea;                                                                               // вокруг угла сетки: чья точка и общий объём при ней
  // Собрать общие объёмы вокруг угла заново: у каждой точки – свой.
  void fill(int c) {
    D held = 0; for (auto& s : sea[c]) held += s.second->held / sea[c].size(), s.second->over = true; sea[c].clear(); std::vector<std::pair<int, std::vector<const Part*>>> groups;
    for (auto& e : corner[c]) { if (cells[e[0]].grain) continue; int point = at_[e[0]][e[1]]; auto g = std::find_if(groups.begin(), groups.end(), [&](auto& q) { return q.first == point; }); if (g == groups.end()) groups.push_back({point, {}}), g = groups.end() - 1; g->second.push_back(cells[e[0]].part); }
    for (auto& g : groups) { auto s = std::make_unique<Swell>(g.second, m.bulk, m.shear); s->held = held; sea[c].push_back({g.first, s.get()}); w.springs.push_back(std::move(s)); }
  }
  M stress(int e) const { M s = cells[e].part->stress(); if (!together) return s; D p = -(s.a[0][0] + s.a[1][1] + s.a[2][2]) / 3; /* своё давление части – приём сетки, рвёт только общее */ for (int point : at_[e]) for (auto& q : sea[origin(point)]) if (q.first == point) p += q.second->press() / 4; return s + one(p); }
  int origin(int point) const { auto i = born.find(point); return i == born.end() ? point - first : i->second; }
  bool share(int i, int j) const { auto &a = w.shapes[i].who, &b = w.shapes[j].who; if (a.stiff || b.stiff) return a.stiff && b.stiff && a.who[0] == b.who[0]; for (int k = 0; k < 4; k++) for (int q = 0; q < 4; q++) if (a.who[k] == b.who[q]) return true; return false; }
  void bind(int seed) {
    std::mt19937 dice(seed); std::weibull_distribution<D> flaw(m.spread, 1); const D seen = faces(m.spread); struct Side { std::array<int, 3> key; int cell, k; }; std::vector<Side> sides; const int F[4][3] = {{1, 2, 3}, {0, 3, 2}, {0, 1, 3}, {0, 2, 1}};
    for (int e = 0; e < (int)cells.size(); e++) for (int k = 0; k < 4; k++) { std::array<int, 3> s{at_[e][F[k][0]], at_[e][F[k][1]], at_[e][F[k][2]]}; std::sort(s.begin(), s.end()); sides.push_back({s, e, k}); }
    std::sort(sides.begin(), sides.end(), [](auto& a, auto& b) { return a.key < b.key; });
    for (size_t i = 0; i < sides.size(); i++) {
      if (i + 1 == sides.size() || sides[i].key != sides[i + 1].key) { w.shapes[cells[sides[i].cell].shape].alive = cells[sides[i].cell].skin = true; continue; } // наружная грань: этой частью тело касается других
      Border b; auto &s = sides[i], &t = sides[++i]; b.one = s.cell; b.two = t.cell; for (int k = 0; k < 3; k++) { b.a[k] = F[s.k][k]; int c = at_[b.one][b.a[k]]; b.b[k] = int(std::find(at_[b.two].begin(), at_[b.two].end(), c) - at_[b.two].begin()); ring[c - first].push_back((int)borders.size()); }
      b.out = facing(b); for (int k = 0; k < 3; k++) b.mid += w.u[at_[b.one][b.a[k]]].at * (1. / 3); V x = w.u[at_[b.one][b.a[0]]].at; b.area = len(cross(w.u[at_[b.one][b.a[1]]].at - x, w.u[at_[b.one][b.a[2]]].at - x)) / 2; b.wide = std::sqrt(b.area);
      b.holds = m.tears * std::pow(1e-4 * seen / ((cells[b.one].volume + cells[b.two].volume) / 4), 1 / m.spread) * flaw(dice); cells[b.one].closed++; cells[b.two].closed++; cells[b.one].ties++; cells[b.two].ties++; borders.push_back(b); // чем меньше вещества, тем реже в нём опасный изъян (Weibull, 1939)
    }
  }
  V facing(const Border& b) const { auto& p = at_[b.one]; V x = w.u[p[b.a[0]]].at, n = cross(w.u[p[b.a[1]]].at - x, w.u[p[b.a[2]]].at - x); return n * (1 / len(n)); }
  // Продолжает ли грань чужую трещину: 0 – нет, 1 – ту, что раскрывается, 2 – раскрывшуюся. Продолжает та, что касается её края и лежит в её плоскости. Параллельная над ней – нет: её трещина разгружает.
  int beside(const Border& b) const {
    int most = 0; for (int k = 0; k < 3; k++) for (int i : ring[origin(at_[b.one][b.a[k]])]) { auto& c = borders[i]; if (!c.gone && !c.seam) continue; V way = b.mid - c.mid; D far = len(way); if (far > 0 && std::fabs(dot(c.out, b.out)) > ALONG && std::fabs(dot(way, c.out)) < far * std::sqrt(1 - ALONG * ALONG)) most = std::max(most, c.gone ? 2 : 1); } return most;
  }
  std::array<int, 4> gone(int e) const { std::array<int, 4> r; for (int k = 0; k < 4; k++) r[k] = origin(at_[e][k]); return r; }
  void weigh() { for (auto& q : at_) for (int k : q) if (!w.u[k].stiff) w.u[k].mass = 0; for (int e = 0; e < (int)cells.size(); e++) if (!cells[e].grain) for (int k : at_[e]) w.u[k].mass += m.density * cells[e].volume / 4; }
  // Вокруг угла остались группы частей, которые ничто не держит вместе: каждой – своя точка.
  void split(int c) {
    auto& all = corner[c]; int n = (int)all.size(); std::vector<int> r(n); std::iota(r.begin(), r.end(), 0); auto root = [&](int i) { while (r[i] != i) i = r[i]; return i; }; auto index = [&](int cell) { for (int i = 0; i < n; i++) if (all[i][0] == cell) return i; return -1; };
    for (int i : ring[c]) if (!borders[i].seam && !borders[i].gone) r[root(index(borders[i].one))] = root(index(borders[i].two));
    std::vector<std::array<int, 2>> seen; for (int i = 0; i < n; i++) {
      if (cells[all[i][0]].grain) continue; int& now = at_[all[i][0]][all[i][1]]; int g = root(i), own = -1; for (auto& s : seen) if (s[0] == g) own = s[1];
      if (own < 0) { bool used = false; for (auto& s : seen) used |= s[1] == now; own = now; if (used) { own = (int)w.u.size(); w.u.push_back(w.u[now]); born[own] = c; } seen.push_back({g, own}); }
      now = own; cells[all[i][0]].part->at[all[i][1]] = own; w.shapes[cells[all[i][0]].shape].who.who[all[i][1]] = own;
    }
  }
  // Группа частей становится одной жёсткой формой: зерно, которое мельче не делим, или кусок, который больше ничто не гнёт. Массу, ход и вращение сохраняет.
  void harden(const std::vector<int>& group) {
    Unknown u; u.stiff = true; V spin; D was = 0; std::vector<Hull> now; M spread;
    for (int e : group) { now.push_back(w.shapes[cells[e].shape].placed(w.u)); D q = m.density * cells[e].volume / 4; for (int k = 0; k < 4; k++) { V v = w.u[at_[e][k]].speed; u.mass += q; u.at += now.back().corners[k] * q; u.speed += v * q; was += q / 2 * dot(v, v); } }
    u.at = u.at * (1 / u.mass); u.speed = u.speed * (1 / u.mass);
    for (size_t i = 0; i < group.size(); i++) { D q = m.density * cells[group[i]].volume; V sum; for (int k = 0; k < 4; k++) { V& p = now[i].corners[k]; p = p - u.at; spread = spread + scaled(outer(p, p), q / 20); sum += p; spin += cross(p, (w.u[at_[group[i]][k]].speed - u.speed) * (q / 4)); } spread = spread + scaled(outer(sum, sum), q / 20); }
    u.inertia = scaled(one(spread.a[0][0] + spread.a[1][1] + spread.a[2][2]) + scaled(spread, -1), 1); u.spin = mul(inverse(u.inertia), spin); D turns = dot(u.spin, spin) / 2, may = was - u.mass / 2 * dot(u.speed, u.speed); if (turns > may) u.spin = u.spin * std::sqrt(std::max(may, 0.) / turns), turns = may; lost += may - turns; // вращение не вправе взять больше, чем было
    const int who = (int)w.u.size(); w.u.push_back(u);
    for (size_t i = 0; i < group.size(); i++) {
      const int e = group[i]; auto& c = cells[e]; auto& s = w.shapes[c.shape]; lost += c.part->energy(); cooled += c.part->heat; for (int k : at_[e]) w.u[k].held = true, w.u[k].mass = 0, w.u[k].speed = {}, w.u[k].flock = -1;
      c.part->over = true; c.part = nullptr; c.grain = true; s.hull = now[i]; s.who = Hold{}; s.who.stiff = true; s.who.many = 1; s.who.share[0] = 1; s.who.who[0] = who;
    }
  }
};
