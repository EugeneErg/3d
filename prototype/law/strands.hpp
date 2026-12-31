// Семейство волокон: тянет и держит только вдоль себя. Что вокруг волокон и чьё это вещество, не знает.
#pragma once
#include "vector.hpp"
namespace law {
constexpr int families = 3;  // сколько направлений может быть у вещества сразу
struct Strands {
  D stiff = 0, tears = 0, folds = 0, price = 0;  // сверх того, что между волокнами: Па на растяжение; прочность, Па; сила, при которой сжатые складываются, Па; работа разрыва, Дж/м²
};
struct Tug { D pull = 0, follows = 0, lost = 0; };  // Kirchhoff, Па; насколько вырастет на единицу растяжения, Па; Дж/м³ ушло в тепло
// long_ – логарифм вытяжки вдоль волокон; folded – насколько они уже сложились, помнит тот, кто спрашивает.
inline Tug tug(const Strands& s, D long_, D& folded) {
  Tug r{s.stiff * (long_ - folded), s.stiff, 0};
  if (r.pull < -s.folds) { const D more = (-s.folds - r.pull) / s.stiff; folded -= more; r = {-s.folds, 0, s.folds * more}; }
  return r;
}
inline double stored(const Strands& s, D long_, D folded) { return double(s.stiff) / 2 * (long_ - folded) * (long_ - folded); }
}
