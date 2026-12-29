// Часть-тетраэдр: переводит сдвиги четырёх углов в удлинения по главным осям, спрашивает закон и возвращает силы. Самого закона не знает.
// Жёсткость – в главных осях, без отрицательных направлений (Smith, 2019).
#pragma once
#include <array>
#include "link.h"
#include "law.h"
struct Part : Link {
  std::array<int, 4> at; std::array<V, 4> slope; D volume, bulk; const Law& law; // slope – как доля угла меняется по месту в покое; bulk – жёсткость на объём
  D norm = 0;                                                                     // если объёмом отвечает Swell: каким он нашёл объём вокруг. Часть лишь не даёт себе от него отстать, иначе соседи меняются объёмом и выворачиваются
  M back = one(); Past past; D heat = 0;                                         // back – обратная к тому, как часть утекла; что помнит вещество; тепло, Дж
  Part(std::array<int, 4> at, const std::array<V, 4>& rest, const Law& law, D bulk) : at(at), bulk(bulk), law(law) {
    M e = columns(rest[1] - rest[0], rest[2] - rest[0], rest[3] - rest[0]), i = inverse(e); volume = det(e) / 6; slope[0] = {}; for (int k = 0; k < 3; k++) slope[k + 1] = {i.a[k][0], i.a[k][1], i.a[k][2]}, slope[0] = slope[0] - slope[k + 1];
  }
  void look(const std::vector<Unknown>& u) override {
    F = {}; for (int k = 1; k < 4; k++) F = F + outer(u[at[k]].at - u[at[0]].at, slope[k]); split(mul(F, back), U, s, W); for (D& x : s) x = std::max(x, FLAT);
    V e{std::log(s[0]), std::log(s[1]), std::log(s[2])}; swell = e.x + e.y + e.z; now = law.ask(e - V{1, 1, 1} * (swell / 3), past); V t = now.pull + V{1, 1, 1} * (bulk * (swell - norm)), g{t.x / s[0], t.y / s[1], t.z / s[2]};
    M p; for (int k = 0; k < 3; k++) p.a[k][k] = ::at(g, k); P = mul(mul(mul(U, p), turned(W)), turned(back));
    M h; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) h.a[i][j] = (now.slope.a[i][j] + bulk - (i == j ? ::at(t, i) : 0)) / (s[i] * s[j]);
    D q[3]; M v; axes(h, q, v); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { main.a[i][j] = 0; for (int k = 0; k < 3; k++) main.a[i][j] += std::max(q[k], 0.) * v.a[i][k] * v.a[j][k]; }
    for (int k = 0; k < 3; k++) { int i = (k + 1) % 3, j = (k + 2) % 3; D gap = s[i] - s[j]; plus[k] = std::max(std::fabs(gap) > 1e-6 ? (::at(g, i) - ::at(g, j)) / gap : (h.a[i][i] + h.a[j][j]) / 2 - h.a[i][j], 0.); minus[k] = std::max((::at(g, i) + ::at(g, j)) / (s[i] + s[j]), 0.); }
  }
  M stress() const { return scaled(mul(P, turned(F)), 1 / det(F)); }              // Па, в нынешней форме; без доли Swell
  D longest() const { return s[0]; }
  D stiffness() const { return now.shear; }
  void force(std::vector<Six>& f) const override { for (int k = 0; k < 4; k++) f[at[k]].go += mul(P, slope[k]) * -volume; }
  void resist(const std::vector<Six>& go, std::vector<Six>& f) const override { M d; for (int k = 0; k < 4; k++) d = d + outer(go[at[k]].go, slope[k]); d = change(d); for (int k = 0; k < 4; k++) f[at[k]].go += mul(d, slope[k]) * volume; }
  void block(std::vector<Block>& b) const override { for (int k = 0; k < 4; k++) for (int c = 0; c < 3; c++) { V e; ::at(e, c) = 1; V r = mul(change(outer(e, slope[k])), slope[k]) * volume; for (int i = 0; i < 3; i++) b[at[k]].gg.a[i][c] += ::at(r, i); } }
  void keep(const std::vector<Unknown>&, D) override { // течение остаётся: новая форма покоя
    if (now.flowed <= 0) return; M e; for (int k = 0; k < 3; k++) e.a[k][k] = std::exp(::at(now.kept, k) + swell / 3); back = mul(inverse(F), mul(mul(U, e), turned(W))); back = scaled(back, std::pow(det(back), -1. / 3)); past.flowed += now.flowed; heat += now.heat * volume; // течение объёма не меняет
  }
  D energy() const override { return volume * (now.energy + bulk * (swell - norm) * (swell - norm) / 2); }
 private:
  static constexpr D FLAT = 0.02;                                                 // тоньше части не сплющить: логарифм нуля
  M F, P, U, W, main; D s[3], swell = 0, plus[3], minus[3]; Reply now;
  M change(const M& dF) const {
    M a = mul(mul(turned(U), mul(dF, back)), W), r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i == j) for (int k = 0; k < 3; k++) r.a[i][i] += main.a[i][k] * a.a[k][k]; else { int k = 3 - i - j; r.a[i][j] = (plus[k] * (a.a[i][j] + a.a[j][i]) + minus[k] * (a.a[i][j] - a.a[j][i])) / 2; } return mul(mul(mul(U, r), turned(W)), turned(back));
  }
};
