// Закон границы между двумя частями: когда рвётся и что держит, пока рвётся. О форме тела не знает.
#pragma once
#include "matter.h"
// Насколько сила на границе, Па, похожа на простой отрыв. Griffith (1924): τ² = 4T(T – σ), отсюда T. Чистый отрыв даёт саму силу, сдвиг – половину, сжатый в тисках образец держит в восемь раз больше.
inline D pulls(V traction, V out) { D along = dot(traction, out); V aside = traction - out * along; return (along + std::sqrt(along * along + dot(aside, aside))) / 2; }
// Прочность – сколько выдержал образец в медленной пробе, где нагрузка растёт пару секунд. Изъяны подрастают и под меньшей: излом – когда набралось Σ (сила/прочность)^tires·dt (Evans, 1974, по памяти).
// Оттого короткий удар тело держит лучше, а от многих слабых устаёт.
constexpr D TESTED = 2;
inline D wears(const Matter& m, D share, D dt) { return share > 0.3 ? std::pow(share, m.tires) * dt * (m.tires + 1) / TESTED : 0; }
struct Crack { bool open = false; D holds = 0, most = 0; V first; bool gone = false; D age = 0; };
// Раскрыта на gap (вторая часть относительно первой), out – от первой ко второй. Сила на первую часть, Па (Camacho и Ortiz, 1996): падает с раскрытием, работа на площадь равна cracks.
// Раньше, чем через neat секунд, она насквозь не порвётся: столько трещина бежит вдоль неё. age – сколько уже бежит.
// Сжатая не держит, но и не пускает внутрь: stiff – Па на метр; скользя, трётся. slip – скорость скольжения, stops – какое трение на метр в секунду остановит её за шаг, Па·с/м.
inline V grips(const Matter& m, Crack& c, V gap, V out, D stiff, V slip, D stops, D neat) {
  D along = dot(gap, out); V side = gap - out * along, all = side + out * std::max(along, 0.), t; D wide = len(all), end = 2 * m.cracks / c.holds;
  if (!c.gone) { c.most = std::max(c.most, wide); D left = std::max(1 - c.most / end, 1 - c.age / neat); if (left <= 0) c.gone = true; else { D k = c.holds * left; t = c.most > 1e-3 * end ? all * (k / c.most) : c.first * (k / len(c.first)); } }
  if (along < 0) { D press = -along * stiff; V rub = slip - out * dot(slip, out); D v = len(rub); t += out * -press; if (v > 0) t += rub * std::min(m.rubs * press / v, stops); }
  return t;
}
