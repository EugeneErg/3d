// Закон части: растянули – какое в ней напряжение. О соседях, трещинах и опытах не знает.
#pragma once
#include "matter.h"
struct Memory { M plastic = one(); D flowed = 0; }; // что часть помнит: на сколько и куда утекла
// F – как растянута часть, round – во сколько раз вырос объём вокруг неё. Возвращает напряжение Коши, Па.
// Почти несжимаемое (резина, текущий металл) часть-тетраэдр сама честно не посчитает: упрётся. Своим объёмом она отвечает лишь настолько, насколько жёстка на сдвиг, остальное – общим с соседями.
inline M stress(const Matter& m, Memory& own, const M& F, D round) {
  D J = det(F), size = std::pow(J, -2. / 3), mu = m.shear(), soft = mu; M b = scaled(mul(mul(F, own.plastic), turned(F)), size); D mean = (b.a[0][0] + b.a[1][1] + b.a[2][2]) / 3, norm = 0; M s;
  for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { s.a[i][j] = mu * (b.a[i][j] - (i == j ? mean : 0)); norm += s.a[i][j] * s.a[i][j]; } norm = std::sqrt(norm);
  if (m.yields < NEVER) { // течение возвращает напряжение на предел (Simo, 1988)
    D from = std::pow(m.yields / m.hardens, 1 / m.power), limit = std::sqrt(2. / 3) * m.hardens * std::pow(from + own.flowed, m.power);
    if (norm > limit) {
      own.flowed += (norm - limit) / (2 * mu * mean) * std::sqrt(2. / 3); s = scaled(s, limit / norm); M e = one(mean); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) e.a[i][j] += s.a[i][j] / mu;
      M back = inverse(F); own.plastic = mul(mul(back, e), turned(back)); own.plastic = scaled(own.plastic, std::pow(det(own.plastic), -1. / 3)); // течение объёма не меняет
    }
  }
  if (own.flowed > 0) soft = mu / (1 + 3 * mu * own.flowed / m.hardens / std::pow(std::pow(m.yields / m.hardens, 1 / m.power) + own.flowed, m.power)); // текущее на сдвиг мягче
  D alone = std::min(m.bulk(), 2 * soft), p = alone * std::log(J) + (m.bulk() - alone) * std::log(round); for (int i = 0; i < 3; i++) s.a[i][i] += p; return scaled(s, 1 / J);
}
