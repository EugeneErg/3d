// Тело под нагрузкой: части, границы между ними и что с ними становится. Границы рвутся по закону crack.h, часть, которую ничто не держит, – жёсткое зерно.
#pragma once
#include <numeric>
#include "mesh.h"
#include "part.h"
#include "seam.h"
#include "world.h"
#include "../trials/crack.h"
class Body {
 public:
  struct Cell { Part* part = nullptr; int shape; D volume; int closed = 0, ties = 0; bool grain = false; }; // closed – целых границ, ties – ещё хоть как-то держащих
  struct Border { int one, two; std::array<int, 3> a, b; D area, wide, holds, worn = 0; V out; Seam* seam = nullptr; bool gone = false; };
  std::vector<Cell> cells; std::vector<Border> borders; D paid = 0, lost = 0; // на трещины; упругое, пропавшее с окаменевшими зёрнами, Дж
  Body(World& w, const Matter& m, const Mesh& mesh, V at, V speed, int seed) : w(w), m(m), rest(mesh.corners) {
    int base = (int)w.u.size(); for (V v : rest) { Unknown u; u.at = v + at; u.speed = speed; w.u.push_back(u); owner.push_back((int)(&v - &rest[0])); } first = base; corner.resize(rest.size()); ring.resize(rest.size());
    for (auto& c : mesh.cells) {
      std::array<int, 4> q; std::array<V, 4> r; for (int k = 0; k < 4; k++) q[k] = base + c[k], r[k] = rest[c[k]], corner[c[k]].push_back({(int)cells.size(), k});
      auto p = std::make_unique<Part>(q, r, m.shear(), m.bulk()); Cell cell; cell.part = p.get(); cell.volume = p->volume; for (int k : q) w.u[k].mass += m.density * p->volume / 4;
      Shape s; s.m = &m; s.size = std::cbrt(p->volume); s.who.many = 4; std::copy(q.begin(), q.end(), s.who.who); s.alive = false; cell.shape = (int)w.shapes.size(); w.shapes.push_back(s); w.springs.push_back(std::move(p)); cells.push_back(cell); at_.push_back(q);
    }
    bind(seed); w.renew(); w.contacts.joined = [this, was = w.contacts.joined](int i, int j) { return was(i, j) || share(i, j); };
  }
  // После шага мира: что порвалось за dt.
  void tear(D dt) {
    std::vector<int> torn, freed; for (int i = 0; i < (int)borders.size(); i++) {
      auto& b = borders[i]; if (b.gone) continue;
      if (b.seam) { b.seam->age += dt; if (b.seam->left() <= 0) { b.gone = true; paid += b.area * m.cracks * std::min(1., b.seam->paid() / (b.area * m.cracks)); b.seam->over = true; b.seam = nullptr; for (int e : {b.one, b.two}) if (--cells[e].ties == 0) freed.push_back(e); } continue; }
      auto &p = cells[b.one], &q = cells[b.two]; if (p.grain || q.grain) continue; V n = facing(b), t = (mul(p.part->stress(), n) + mul(q.part->stress(), n)) * 0.5; D now = pulls(t, n), limit = NEVER, holds = b.holds; if (now <= 0) continue;
      D sharp = std::sqrt(m.young * m.cracks / b.wide); if (dot(t, n) > 0 && now >= std::min(m.tears, sharp)) { int near = beside(b); if (near) holds = std::min(holds, m.tears); if (near == 2) limit = sharp; } // у кончика решает, хватит ли запаса заплатить за трещину (Griffith, 1920)
      b.worn += wears(m, now / holds, dt); if (now < limit && b.worn < 1) continue;
      auto s = std::make_unique<Seam>(); s->area = b.area; s->holds = now; s->work = m.cracks; s->neat = b.wide / m.runs(); s->first = t; s->stiff = m.young / b.wide; b.seam = s.get(); w.springs.push_back(std::move(s)); torn.push_back(i); for (int e : {b.one, b.two}) cells[e].closed--, w.shapes[cells[e].shape].alive = true;
    }
    if (torn.empty() && freed.empty()) return;
    for (int i : torn) for (int k = 0; k < 3; k++) split(origin(at_[borders[i].one][borders[i].a[k]])); for (auto& b : borders) if (b.seam) for (int k = 0; k < 3; k++) b.seam->one[k] = at_[b.one][b.a[k]], b.seam->two[k] = at_[b.two][b.b[k]];
    weigh(); for (int e : freed) harden(e); w.renew();
  }
  std::vector<int> pieces() const { std::vector<int> r(cells.size()); std::iota(r.begin(), r.end(), 0); auto root = [&](int i) { while (r[i] != i) i = r[i] = r[r[i]]; return i; }; for (auto& b : borders) if (!b.gone) r[root(b.one)] = root(b.two); for (int i = 0; i < (int)r.size(); i++) r[i] = root(i); return r; }
  D spent() const { D j = paid; for (auto& b : borders) if (b.seam) j += b.seam->paid(); return j; }
  Hull drawn(int e) const { return w.shapes[cells[e].shape].placed(w.u); }
  V speed(int e) const { V s; auto& h = w.shapes[cells[e].shape].who; if (h.stiff) return w.u[h.who[0]].speed; for (int k = 0; k < 4; k++) s += w.u[h.who[k]].speed * 0.25; return s; }
 private:
  World& w; const Matter& m; std::vector<V> rest; int first; std::vector<std::array<int, 4>> at_; std::vector<int> owner, extra; // углы частей; из какого угла сетки точка
  std::vector<std::vector<std::array<int, 2>>> corner; std::vector<std::vector<int>> ring;                                        // вокруг угла сетки: части и границы
  std::unordered_map<int, int> born;                                                                                                 // точка, рождённая разрывом, – из какого угла
  int origin(int point) const { auto i = born.find(point); return i == born.end() ? point - first : i->second; }
  bool share(int i, int j) const { auto &a = w.shapes[i].who, &b = w.shapes[j].who; if (a.stiff || b.stiff) return false; for (int k = 0; k < 4; k++) for (int q = 0; q < 4; q++) if (a.who[k] == b.who[q]) return true; return false; }
  void bind(int seed) {
    std::mt19937 dice(seed); std::weibull_distribution<D> flaw(m.spread, 1); struct Side { std::array<int, 3> key; int cell, k; }; std::vector<Side> sides; const int F[4][3] = {{1, 2, 3}, {0, 3, 2}, {0, 1, 3}, {0, 2, 1}};
    for (int e = 0; e < (int)cells.size(); e++) for (int k = 0; k < 4; k++) { std::array<int, 3> s{at_[e][F[k][0]], at_[e][F[k][1]], at_[e][F[k][2]]}; std::sort(s.begin(), s.end()); sides.push_back({s, e, k}); }
    std::sort(sides.begin(), sides.end(), [](auto& a, auto& b) { return a.key < b.key; });
    for (size_t i = 0; i < sides.size(); i++) {
      if (i + 1 == sides.size() || sides[i].key != sides[i + 1].key) { w.shapes[cells[sides[i].cell].shape].alive = true; continue; } // наружная грань: этой частью тело касается других
      Border b; auto &s = sides[i], &t = sides[++i]; b.one = s.cell; b.two = t.cell; for (int k = 0; k < 3; k++) { b.a[k] = F[s.k][k]; int c = at_[b.one][b.a[k]]; b.b[k] = int(std::find(at_[b.two].begin(), at_[b.two].end(), c) - at_[b.two].begin()); ring[c - first].push_back((int)borders.size()); }
      b.out = facing(b); V x = w.u[at_[b.one][b.a[0]]].at; b.area = len(cross(w.u[at_[b.one][b.a[1]]].at - x, w.u[at_[b.one][b.a[2]]].at - x)) / 2; b.wide = std::sqrt(b.area);
      b.holds = m.tears * std::pow(1e-4 / ((cells[b.one].volume + cells[b.two].volume) / 4), 1 / m.spread) * flaw(dice); cells[b.one].closed++; cells[b.two].closed++; cells[b.one].ties++; cells[b.two].ties++; borders.push_back(b); // чем меньше вещества, тем реже в нём опасный изъян (Weibull, 1939)
    }
  }
  V facing(const Border& b) const { auto& p = at_[b.one]; V x = w.u[p[b.a[0]]].at, n = cross(w.u[p[b.a[1]]].at - x, w.u[p[b.a[2]]].at - x); return n * (1 / len(n)); }
  int beside(const Border& b) const { int most = 0; for (int k = 0; k < 3; k++) for (int i : ring[origin(at_[b.one][b.a[k]])]) { auto& c = borders[i]; if ((c.gone || c.seam) && std::fabs(dot(c.out, b.out)) > 0.7) most = std::max(most, c.gone ? 2 : 1); } return most; }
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
  // Зерно мельче не делим: оно жёсткое, выворачиваться ему нечем. Массу, ход и вращение сохраняет.
  void harden(int e) {
    auto& c = cells[e]; auto& s = w.shapes[c.shape]; Hull h = s.placed(w.u); V mid, go, spin; for (int k = 0; k < 4; k++) mid += h.corners[k] * 0.25, go += w.u[at_[e][k]].speed * 0.25; for (V& p : h.corners) p = p - mid; lost += c.part->energy();
    Unknown u; u.stiff = true; u.at = mid; u.speed = go; u.mass = m.density * c.volume; M i; V sum; for (V p : h.corners) i = i + outer(p, p), sum += p; i = scaled(i, u.mass / 20); u.inertia = scaled(one(i.a[0][0] + i.a[1][1] + i.a[2][2]) + scaled(i, -1), 1);
    for (int k = 0; k < 4; k++) spin += cross(h.corners[k], (w.u[at_[e][k]].speed - go) * (u.mass / 4)); D was = 0; for (int k = 0; k < 4; k++) was += u.mass / 8 * dot(w.u[at_[e][k]].speed, w.u[at_[e][k]].speed); u.spin = mul(inverse(u.inertia), spin); D now = dot(u.spin, spin) / 2, may = was - u.mass / 2 * dot(go, go); if (now > may) u.spin = u.spin * (now > 0 ? std::sqrt(may / now) : 0), now = may; lost += may - now;
    for (int k : at_[e]) w.u[k].held = true, w.u[k].mass = 0, w.u[k].speed = {}; c.part->over = true; c.part = nullptr; c.grain = true; s.hull = h; s.who = Hold{}; s.who.stiff = true; s.who.many = 1; s.who.share[0] = 1; s.who.who[0] = (int)w.u.size(); w.u.push_back(u);
  }
};
