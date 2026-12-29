// Объём вокруг узла: части при нём сжимаются вместе (Bonet и Burton, 1998). Нужен тому, что почти не сжимается или течёт: тетраэдр, который обязан сам хранить свой объём, упирается и не гнётся.
#pragma once
#include "link.h"
#include "part.h"
// Резина держит объём в тысячи раз крепче, чем форму, и прямой поиск вязнет. Поэтому давление помнится (held), а жёсткость поиска – не больше HARD сдвиговых: давление доходит до настоящего за время HOLDS.
constexpr D HARD = 500, HOLDS = 0.02; // числа схемы: раз; с
struct Swell : Link {
  std::vector<const Part*> parts; std::vector<int> who; D rest = 0, bulk, stiff, held = 0;        // части вокруг, их углы без повторов, четверть их объёма; настоящая жёсткость и та, с которой ищем; запомненное давление, Па
  Swell(std::vector<const Part*> around, D bulk, D shear) : parts(std::move(around)), bulk(bulk), stiff(std::min(bulk, HARD * shear)) { for (auto* p : parts) { rest += p->volume / 4; for (int k : p->at) if (std::find(who.begin(), who.end(), k) == who.end()) who.push_back(k); } pull.resize(who.size()); }
  void look(const std::vector<Unknown>& u) override {
    std::fill(pull.begin(), pull.end(), V{}); D now = 0; // pull – как объём растёт от сдвига каждого угла
    for (auto* p : parts) { V x[4]; for (int k = 0; k < 4; k++) x[k] = u[p->at[k]].at; V a = x[1] - x[0], b = x[2] - x[0], c = x[3] - x[0], g[4]; g[1] = cross(b, c) * (1. / 24); g[2] = cross(c, a) * (1. / 24); g[3] = cross(a, b) * (1. / 24); g[0] = (g[1] + g[2] + g[3]) * -1; now += dot(a, cross(b, c)) / 24; for (int k = 0; k < 4; k++) pull[std::find(who.begin(), who.end(), p->at[k]) - who.begin()] += g[k]; }
    share = std::max(now / rest, 0.02); grown = std::log(share); push = held + stiff * (grown - held / bulk); firm = std::max(stiff - push, 0.) / (share * share * rest);
  }
  D size() const { return grown; }                                                // во сколько раз вырос объём, логарифм
  D press() const { return push / share; }                                // Па, растяжение – плюс
  void force(std::vector<Six>& f) const override { for (size_t k = 0; k < who.size(); k++) f[who[k]].go += pull[k] * -press(); }
  void resist(const std::vector<Six>& go, std::vector<Six>& f) const override { D d = 0; for (size_t k = 0; k < who.size(); k++) d += dot(go[who[k]].go, pull[k]); for (size_t k = 0; k < who.size(); k++) f[who[k]].go += pull[k] * (d * firm); }
  void block(std::vector<Block>& b) const override { for (size_t k = 0; k < who.size(); k++) b[who[k]].gg = b[who[k]].gg + outer(pull[k], pull[k] * firm); }
  void keep(const std::vector<Unknown>&, D dt) override { if (stiff < bulk) held += (push - held) * (1 - std::exp(-dt / HOLDS)); }
  D energy() const override { return rest * (push * push / bulk + (push - held) * (push - held) / stiff * (stiff < bulk)) / 2; }
 private:
  std::vector<V> pull; D share = 1, grown = 0, push = 0, firm = 0;
};
