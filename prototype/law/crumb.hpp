// Обломок в один блок: внутри него закон уже ничего не различает. Он цел и слабеет от ударов либо колется пополам.
// Сколько энергии он держит и как слабеет – измерено на дроблении руды и камня (Tavares и King, 2002; таблица EDEM).
#pragma once
#include "law.hpp"
namespace law {
struct Crumb {
  static constexpr D least_ = 0.05f;  // м: мельче этого обломок пополам не колем – он цел либо весь ушёл в песок. Точность
  static constexpr D sand = 0.012f;   // м: песчинка. Точность
  static constexpr D tires = 5;       // насколько копится повреждение, γ: у пород 3–5,4, взята середина таблицы. Прочие вещества – долг
  D volume, holds;                    // м³; сколько Дж ещё выдержит
  void open(const Matter& m, D v) { volume = v; holds = cracking(m, v); }
  static constexpr D round(D wide) { return D(3.14159265) / 6 * wide * wide * wide; }
  bool dust() const { return volume < round(sand); }
  // Можно ли колоть: мелкий – только если удара хватит до самого песка.
  bool parts(const Matter& m, D joules) const {
    if (volume > round(least_)) return true;
    for (D v = volume; v >= round(sand); v /= 2) { const D cost = cracking(m, v); if (joules < cost) return false; joules = (joules - cost) / 2; }
    return true;
  }
  // Удар отдал ему joules. true – раскололся. Не хватило – ослаб.
  bool hit(D joules) {
    const D share = joules / holds;
    if (share >= 1) return true;
    D worn = 0;
    for (int k = 0; k < 6; k++) worn = least(D(0.99), power(2 * tires / (2 * tires - 5 * worn + 5) * share + D(1e-12), 2 * tires / 5));
    holds *= 1 - worn;
    return false;
  }
};
}
