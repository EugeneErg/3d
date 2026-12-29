// Закон границы между двумя частями: когда рвётся и что держит, пока рвётся. О форме тела не знает.
#pragma once
#include "matter.h"
// Насколько сила на границе, Па, похожа на простой отрыв. Griffith (1924): τ² = 4T(T – σ), отсюда T. Чистый отрыв даёт саму силу, сдвиг – половину, сжатый в тисках образец держит в восемь раз больше.
inline D pulls(V traction, V out) { D along = dot(traction, out); V aside = traction - out * along; return (along + std::sqrt(along * along + dot(aside, aside))) / 2; }
struct Crack { bool open = false; D holds = 0, most = 0; V first; bool gone = false, parted = false; };
// Раскрыта на gap (вторая часть относительно первой), out – от первой ко второй. Сила на первую часть, Па (Camacho и Ortiz, 1996): падает с раскрытием, работа на площадь равна cracks.
// Сжатая не держит, но и не пускает внутрь: stiff – Па на метр; скользя, трётся. slip – скорость скольжения, full – при какой трение полное.
inline V grips(const Matter& m, Crack& c, V gap, V out, D stiff, V slip, D full) {
  D along = dot(gap, out); V side = gap - out * along, all = side + out * std::max(along, 0.), t; D wide = len(all), end = 2 * m.cracks / c.holds;
  if (!c.gone) { c.most = std::max(c.most, wide); if (c.most >= end) c.gone = true; else { D k = c.holds * (1 - c.most / end); t = c.most > 1e-3 * end ? all * (k / c.most) : c.first * (k / len(c.first)); } }
  if (along < 0) { D press = -along * stiff; V rub = slip - out * dot(slip, out); D v = len(rub); t += out * -press; if (v > 0) t += rub * (m.rubs * press * std::min(1., v / full) / v); }
  return t;
}
