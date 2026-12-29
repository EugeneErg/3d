// Касание одной точки одного с точкой другого: упругая опора и трение. Что касается, знает Hold.
#pragma once
#include "link.h"
#include "hold.h"
struct Touch : Link {
  Hold one, two; V out; D firm, rubs, bears = 1e30; V slid;       // out – от второго к первому; firm – Н на метр; bears – сильнее не нажать, вещество мнётся; slid – на сколько трение уже оттянуто вбок
  bool taken = false; D owed = 0, deep = 0;                                    // захват, которого никто не выжимал: форма нашла его сама, сменив грань. Силы он не даёт. Сюда же – вмятина в металле; taken – продолжено следующим шагом
  V start, r1, r2, side, slips; D press = 0, most = 0, holds = 0, lost = 0; // где были друг относительно друга в начале шага; опора и боковая сила, куда скользит (вдоль скольжения трение не растёт); предел трения; жёсткость вбок
  Touch() { last = true; }
  void begin(const std::vector<Unknown>& u) { start = one.at(u) - two.at(u); press = 0; }
  void loosen() override { most = rubs * press; }
  void look(const std::vector<Unknown>& u) override {
    r1 = one.now(u); r2 = two.now(u); V d = one.at(u) - two.at(u); deep = -dot(d, out) - owed; press = std::clamp(deep * firm, 0., bears); // мнётся: дальше сила не растёт
    V s = slid + d - start; s = s - out * dot(s, out); D l = len(s); holds = l * firm > most ? most / l : firm; side = s * -holds; slips = l * firm > most ? s * (1 / l) : V{};
  }
  void force(std::vector<Six>& f) const override { if (press <= 0 && most <= 0) return; V p = out * press + side; one.push(f, r1, p); two.push(f, r2, p * -1); }
  V answer(V d) const { D n = dot(d, out); return out * (n * ((press > 0 && press < bears ? firm : 0) - holds)) + (d - slips * dot(d, slips)) * holds; }
  void resist(const std::vector<Six>& go, std::vector<Six>& f) const override { if (press <= 0 && most <= 0) return; V p = answer(one.go(go, r1) - two.go(go, r2)); one.push(f, r1, p); two.push(f, r2, p * -1); }
  void block(std::vector<Block>& b) const override { if (press <= 0 && most <= 0) return; M k = one_(); one.block(b, r1, k); two.block(b, r2, k); }
  void keep(const std::vector<Unknown>& u, D) override { V s = slid + one.at(u) - two.at(u) - start; s = s - out * dot(s, out); V left = side * (-1 / firm); if (press <= 0) left = {}; lost += len(side) * len(s - left); slid = left; if (D dent = deep - bears / firm; dent > 0) lost += bears * dent, owed += dent, deep -= dent; most = rubs * press; }
  D energy() const override { return press > 0 ? press * press / firm / 2 + dot(side, side) / firm / 2 : 0; }
 private:
  M one_() const { M k = outer(out, out * ((press > 0 && press < bears ? firm : 0) - holds)); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) k.a[i][j] += holds * ((i == j) - ::at(slips, i) * ::at(slips, j)); return k; }
};
