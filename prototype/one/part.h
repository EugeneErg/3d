// Часть-тетраэдр пружинит. Закон – устойчивая неогуковская упругость (Smith, 2018), жёсткость без отрицательных направлений – в главных осях, по формуле (Smith, 2019).
#pragma once
#include <array>
#include "link.h"
struct Part : Link {
  std::array<int, 4> at; std::array<V, 4> slope; D volume, mu, lambda, alpha;  // slope – как доля угла меняется по месту в покое
  M F, P, U, W; D s[3]; M main; D plus[3], minus[3];
  Part(std::array<int, 4> at, const std::array<V, 4>& rest, D mu, D bulk) : at(at), mu(mu), lambda(bulk + mu / 3) { // при малых деформациях – закон Гука
    M e = columns(rest[1] - rest[0], rest[2] - rest[0], rest[3] - rest[0]), i = inverse(e); volume = det(e) / 6; slope[0] = {}; for (int k = 0; k < 3; k++) slope[k + 1] = {i.a[k][0], i.a[k][1], i.a[k][2]}, slope[0] = slope[0] - slope[k + 1]; alpha = 1 + mu / lambda;
  }
  void look(const std::vector<Unknown>& u) override {
    F = {}; for (int k = 1; k < 4; k++) F = F + outer(u[at[k]].at - u[at[0]].at, slope[k]); split(F, U, s, W); D J = s[0] * s[1] * s[2], b = lambda * (J - alpha); V g{s[1] * s[2], s[0] * s[2], s[0] * s[1]};
    M p; for (int k = 0; k < 3; k++) p.a[k][k] = mu * s[k] + b * ::at(g, k); P = mul(mul(U, p), turned(W));
    M h = outer(g, g * lambda); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) h.a[i][j] += i == j ? mu : b * s[3 - i - j]; D e[3]; M v; axes(h, e, v); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { main.a[i][j] = 0; for (int k = 0; k < 3; k++) main.a[i][j] += std::max(e[k], 0.) * v.a[i][k] * v.a[j][k]; }
    for (int k = 0; k < 3; k++) plus[k] = std::max(mu - b * s[k], 0.), minus[k] = std::max(mu + b * s[k], 0.);
  }
  M stress() const { return scaled(mul(P, turned(F)), 1 / (s[0] * s[1] * s[2])); }                  // Па, в нынешней форме
  M change(const M& dF) const {
    M a = mul(mul(turned(U), dF), W), r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i == j) for (int k = 0; k < 3; k++) r.a[i][i] += main.a[i][k] * a.a[k][k]; else { int k = 3 - i - j; r.a[i][j] = (plus[k] * (a.a[i][j] + a.a[j][i]) + minus[k] * (a.a[i][j] - a.a[j][i])) / 2; } return mul(mul(U, r), turned(W));
  }
  void force(std::vector<Six>& f) const override { for (int k = 0; k < 4; k++) f[at[k]].go += mul(P, slope[k]) * -volume; }
  void resist(const std::vector<Six>& go, std::vector<Six>& f) const override { M d; for (int k = 0; k < 4; k++) d = d + outer(go[at[k]].go, slope[k]); d = change(d); for (int k = 0; k < 4; k++) f[at[k]].go += mul(d, slope[k]) * volume; }
  void block(std::vector<Block>& b) const override { for (int k = 0; k < 4; k++) for (int c = 0; c < 3; c++) { V e; ::at(e, c) = 1; V r = mul(change(outer(e, slope[k])), slope[k]) * volume; for (int i = 0; i < 3; i++) b[at[k]].gg.a[i][c] += ::at(r, i); } }
  D energy() const override { D J = s[0] * s[1] * s[2]; return volume * (mu / 2 * (s[0] * s[0] + s[1] * s[1] + s[2] * s[2] - 3) + lambda / 2 * ((J - alpha) * (J - alpha) - (1 - alpha) * (1 - alpha))); }
};
