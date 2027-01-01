// Что такое вещество для закона: строка чисел, у каждого все. Сами вещества – stuffs.hpp; закон их имён не видит.
#pragma once
#include "exact.hpp"
#include "strands.hpp"
#include "vector.hpp"
namespace law {
constexpr D unhurried = 1e-3;  // 1/с: с такой скоростью тянут и сжимают образцы в лаборатории
constexpr D PLENTY = 1e12;  // предел, до которого ни одна нагрузка не доводит
struct Matter {
  D shear, bulk, density;    // Па, Па, кг/м³
  D reach = PLENTY;          // насколько вправе вытянуться цепи (Gent, 1996)
  D firm = PLENTY, hardens = 0, power = 0;  // предел течения без давления: firm · (1 + утекло · hardens)^power, Па
  D rushes = 0;              // насколько крепче от спешки: предел · (1 + скорость течения / лабораторная)^rushes; меряли firm на лабораторной
  D shares = 0;              // какая доля упрочнения крепнет от спешки вместе с пределом: у решётки железа 0, у решётки свинца и меди 1 (Zerilli и Armstrong, 1987, по памяти)
  D leans = 0;               // на сколько он растёт на каждый паскаль давления: трение внутри (Drucker и Prager, 1952)
  D tears, price, spread;    // прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²; показатель Weibull
  D slips = 0;               // работа, за которую склейка отпускает, пока скользит, Дж/м²; 0 – не скользит, а рвётся трещиной
  D pores = PLENTY;          // сколько роста пор выдержит, пока они не сольются: течение, умноженное на swelling(T) (Rice и Tracey, 1969)
  D grinds = PLENTY;         // сколько течения выдержит сцепление зёрен, доля: дальше держит одно трение (Hajiabdolmajid, Kaiser и Martin, 2002)
  D stays = 1;               // какая доля сцепления остаётся у раскрошенного: зёрна зацеплены (они же)
  D rubs;                    // трение скола о скол
  D clings = 0;              // измеренный сдвиг без сжатия, Па; 0 – не измерен, выводим из сжатия столбика
  Strands strands[families] = {};  // волокна сверх этого; куда они смотрят, знает тело
  D breaks = 0, weak = 0, steep = 1;  // измеренная работа раскола куска, Дж/кг; размер, м, и показатель, с которыми мелкое прочнее (Tavares и King, 1998). Не измеряли – 0: закон возьмёт её из своей кривой
};
// Как из измеренного получить строку.
constexpr D shearOf(double young, double poisson) { return young / 2 / (1 + poisson); }
// То же для волокнистого, которое сдвигают вдоль волокон (Sih, Paris и Irwin, 1965): податливости вдоль, поперёк и на сдвиг – разные.
constexpr D slipsOf(double tough, double along, double across, double shear, double poisson) { return tough * tough / along / exact::root(2) * exact::root(exact::root(along / across) + (along / shear - 2 * poisson) / 2); }
constexpr D bulkOf(double young, double poisson) { return young / 3 / (1 - 2 * poisson); }
constexpr D priceOf(double tough, double young, double poisson) { return tough * tough * (1 - poisson * poisson) / young; }  // из вязкости разрушения, Па·√м (Irwin, 1957)
// Трение внутри, как у скола: во сколько раз прибавка вдоль больше прибавки с боков, tan²(45° + φ/2) (Coulomb); отсюда предел и его рост от давления.
constexpr double propped(double rubs) { const double r = exact::root(1 + rubs * rubs) + rubs; return r * r; }
constexpr D leansOf(double rubs) { return 3 * (propped(rubs) - 1) / (propped(rubs) + 2); }
constexpr D firmOf(double crushed, double rubs) { return 3 * crushed / (propped(rubs) + 2); }  // crushed – сколько держит сжатый столбик, Па
// Какая часть сжатия вдоль – сами волокна. В миг, когда они складываются, вещество между ними сжато так же и держит своим модулем, до его предела ещё далеко; на полке оно уже течёт.
constexpr D foldsOf(double folded, double along, double across) { return folded * (1 - across / along); }
constexpr D keepsOf(double shelf, double crushed, double folded, double along, double across) { return (shelf - crushed) / foldsOf(folded, along, across); }
constexpr D hardensOf(double strong, double firm, double power) { return exact::power(strong / firm, 1 / power); }  // измеренная кривая strong · утекло^power, начатая с предела firm
// Поры: во сколько раз они растут быстрее самого течения, когда вещество тянут со всех сторон; T – среднее растяжение к пределу.
constexpr double swelling(double T) { return exact::exp(1.5 * T) - exact::exp(-1.5 * T); }
// Предел пор из сужения шейки (доля площади). До шейки T = 1/3; дальше круглая шейка тянет середину и вбок: T = 1/3 + ln(1 + a/2R), a/R – сколько утекло после начала шейки (Bridgman, 1952, по памяти). Начало – где упрочнение перестаёт поспевать (Considère).
constexpr D poresOf(double narrows, double hardens, double power) {
  const double last = -exact::ln(1 - narrows), even = power - 1 / hardens;
  double sum = even * swelling(1. / 3); constexpr int cuts = 64;
  for (int k = 0; k < cuts; k++) { const double x = (last - even) * (k + 0.5) / cuts; sum += (last - even) / cuts * swelling(1. / 3 + exact::ln(1 + x / 2)); }
  return sum;
}
}
