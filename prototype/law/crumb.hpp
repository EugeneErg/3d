// Обломок в один блок: внутри него закон уже ничего не различает. Он цел и слабеет от ударов либо рассыпается в песок.
// Сколько энергии он держит и как слабеет – измерено на дроблении руды и камня (Tavares и King, 2002; таблица EDEM).
#pragma once
#include "law.hpp"
namespace law {
struct Crumb {
  static constexpr D sand = 0.012f;   // м: мельче этого обломки не считаем по одному и не дробим. Точность
  static constexpr D tires = 5;       // насколько копится повреждение, γ: у пород 3–5,4, взята середина таблицы. Прочие вещества – долг
  const Matter* m; D volume, holds;   // м³; сколько Дж ещё выдержит
  void open(const Matter& matter, D v) { m = &matter; volume = v; holds = cracking(matter, v); }
  // Удар отдал ему joules. true – рассыпался. Не хватило – ослаб.
  bool hit(D joules) {
    const D share = joules / holds;
    if (share >= 1) return joules >= grinding();  // и на поверхность песчинок должно хватить
    D worn = 0;
    for (int k = 0; k < 6; k++) worn = least(D(0.99), power(2 * tires / (2 * tires - 5 * worn + 5) * share + D(1e-12), 2 * tires / 5));
    holds *= 1 - worn;
    return false;
  }
  D grinding() const { return m->price * 3 * volume / sand; }  // работа трещин: у песчинок поверхности 6/d на объём, каждая трещина даёт две
};
}
