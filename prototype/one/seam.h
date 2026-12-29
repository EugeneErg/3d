// Рвущаяся граница между двумя частями: ещё держит, но всё слабее (Camacho и Ortiz, 1996). Сжатие и трение берегов – обычное касание.
#pragma once
#include "link.h"
#include "matter.h"
struct Seam : Link {
  std::array<int, 3> one, two; D area, holds, work, neat, stiff; V first; // совпавшие углы; м²; Па в миг разрыва; Дж/м²; с – быстрее трещина вдоль границы не пробежит; жёсткость целой границы, Па/м; куда тянуло в миг разрыва
  D most = 0, age = 0, firm = 0, ran = 0; V gap, reach, side; // насколько раскрывалась; сколько бежит; наклон силы; какая доля пути до разрыва пройдена за шаг; side – направление, если сила на пределе
  D end() const { return 2 * work / holds; }
  D left() const { return std::max({1 - most / end(), 1 - age / neat, 0.}); }  // какая доля прочности осталась
  void look(const std::vector<Unknown>& u) override {
    // Пока раскрылась меньше, чем целая граница тянулась бы упруго, сила ещё направлена туда, куда рвало: в миг разрыва она не прыгает.
    gap = {}; for (int k = 0; k < 3; k++) gap += (u[two[k]].at - u[one[k]].at) * (1. / 3); D soft = holds / stiff, limit = holds * left() * area, grown = std::max(most, soft);
    reach = gap + first * ((grown - most) / len(first)); D wide = len(reach); firm = limit / std::max(grown, wide); side = wide > grown ? reach * (1 / wide) : V{};
  }
  void share(std::vector<Six>& f, V p) const { for (int k = 0; k < 3; k++) f[one[k]].go += p * (1. / 3), f[two[k]].go += p * (-1. / 3); }
  void force(std::vector<Six>& f) const override { share(f, reach * firm); }
  void resist(const std::vector<Six>& go, std::vector<Six>& f) const override { V d; for (int k = 0; k < 3; k++) d += (go[one[k]].go - go[two[k]].go) * (1. / 3); share(f, (d - side * dot(d, side)) * firm); }
  void block(std::vector<Block>& b) const override { M k = one_(); for (int i = 0; i < 3; i++) b[one[i]].gg = b[one[i]].gg + k, b[two[i]].gg = b[two[i]].gg + k; }
  void keep(const std::vector<Unknown>&, D) override { ran = std::max(0., len(gap) - most) / end(); most += ran * end(); }
  D energy() const override { return 0; }                              // всё, что она взяла, ушло на трещину
  D paid() const { D s = std::min(1., most / end()); return area * work * s * (2 - s); }
 private:
  M one_() const { M k = scaled(outer(side, side), -firm / 9); for (int i = 0; i < 3; i++) k.a[i][i] += firm / 9; return k; }
};
