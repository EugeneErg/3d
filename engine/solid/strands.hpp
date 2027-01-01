// Семейство волокон: тянет и держит только вдоль себя. Что вокруг волокон и чьё это вещество, не знает.
#pragma once
#include "vector.hpp"
namespace law {
constexpr int families = 3;  // сколько направлений может быть у вещества сразу
struct Strands {
  D stiff = 0, tears = 0, folds = 0, price = 0;  // сверх того, что между волокнами: Па на растяжение; прочность, Па; сила, при которой сжатые складываются, Па; работа разрыва, Дж/м²
  D keeps = 1, sinks = 0;  // сложившиеся держат не всё: какая доля folds остаётся и на каком укорочении она падает, м. Складка узкая, поэтому м, а не доля длины: иначе ответ зависел бы от размера блока
  D slips = 0;             // работа, за которую вещество расходится, скользя вдоль них, Дж/м²; 0 – не измерена, не расходится
};
struct Tug { D pull = 0, follows = 0, lost = 0; };  // Kirchhoff, Па; насколько вырастет на единицу растяжения, Па; Дж/м³ ушло в тепло
// long_ – логарифм вытяжки вдоль волокон; folded – насколько они уже сложились, помнит тот, кто спрашивает.
// run – длина блока вдоль волокон, м. Предел – каким он был к началу шага: внутри шага поиск видит простую полку, а слабеет она от шага к шагу.
inline Tug tug(const Strands& s, D long_, D& folded, D run) {
  const D gone = s.sinks > 0 ? least(1, -folded * run / s.sinks) : 1, folds = s.folds * (1 - (1 - s.keeps) * gone);
  Tug r{s.stiff * (long_ - folded), s.stiff, 0};
  if (r.pull < -folds) { const D more = (-folds - r.pull) / s.stiff; folded -= more; r = {-folds, 0, folds * more}; }
  return r;
}
inline double stored(const Strands& s, D long_, D folded) { return double(s.stiff) / 2 * (long_ - folded) * (long_ - folded); }
}
