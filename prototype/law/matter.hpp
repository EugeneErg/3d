// Вещество – строка чисел, у каждого все. Имя нужно людям: закон его не видит. Источники – docs/matters.md; «по памяти» помечено здесь.
#pragma once
#include "../strike/vector.hpp"
namespace law {
using strike::D; using strike::V; using strike::root; using strike::most; using strike::least;
constexpr D PLENTY = 1e12;  // предел, до которого ни одна нагрузка не доводит
struct Matter {
  D shear, bulk, density;    // Па, Па, кг/м³
  D reach;                   // насколько вправе вытянуться цепи (Gent, 1996)
  D firm, hardens, power;    // предел течения без давления: firm · (1 + утекло · hardens)^power, Па
  D leans;                   // на сколько он растёт на каждый паскаль давления: трение внутри (Drucker и Prager, 1952)
  D tears, price, spread;    // прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²; показатель Weibull
  D rubs;                    // трение скола о скол
  D melts, eases;            // К; какую долю жёсткости теряет к плавлению
};
// То же вещество при другой температуре: предел течения и прочность падают к нулю у плавления (Johnson и Cook, 1983, показатель 1, по памяти).
inline Matter at(Matter m, D kelvin) {
  const D way = most(0, least(1, (kelvin - 293) / (m.melts - 293))), left = most(1 - way, 1e-3);
  m.firm *= left; m.tears *= left;
  m.shear *= 1 - m.eases * way; m.bulk *= 1 - m.eases * way;
  return m;
}
constexpr D shearOf(D young, D poisson) { return young / 2 / (1 + poisson); }
constexpr D bulkOf(D young, D poisson) { return young / 3 / (1 - 2 * poisson); }
// Гранит держит сжатие 183 МПа, трение внутри 0,7: tan² = 3,69 раза прибавки вдоль на прибавку с боков; отсюда firm и leans.
constexpr Matter granite = {shearOf(4.071e10, .23), bulkOf(4.071e10, .23), 2790, PLENTY, 1.833e8 * 3 / 5.69, 0, 0, 2.69 * 3 / 5.69, 1.25e7, 59.8, 11, .7, 1500, .5};
constexpr Matter iron = {shearOf(2.05e11, .29), bulkOf(2.05e11, .29), 7870, PLENTY, 2.6e8, 230, .19, 0, 1.4e9, 1e5, 40, .6, 1811, .5};
// Свинец, удар около 1000 1/с: предел 11 МПа медленно (Callister) и в 1,5 раза больше быстро; твёрдость 4 HV и 14 МПа на разрыв дают упрочнение. tears – 3 предела утёкшего, долг.
constexpr Matter lead = {shearOf(1.4e10, .44), bulkOf(1.4e10, .44), 11340, PLENTY, 1.65e7, 8.1, .4, 0, 8e7, 7.1e3, 40, .9, 600.6, .5};
// Сжимаемость резины завышена (на деле 1,7 ГПа): с настоящей блоки, у которых растяжение одно на весь блок, запираются. Долг.
constexpr Matter rubber = {2.7e5, 4.5e6, 970, 85.9, PLENTY, 0, 0, 0, 2.3e8, 1e4, 20, .8, 600, .5};
}
