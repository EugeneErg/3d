// Вещество – строка чисел, у каждого все. Имя нужно людям: закон его не видит. Источники – docs/matters.md; «по памяти» помечено здесь.
#pragma once
#include "vector.hpp"
namespace law {
constexpr D unhurried = 1e-3;  // 1/с: с такой скоростью тянут и сжимают образцы в лаборатории
constexpr D PLENTY = 1e12;  // предел, до которого ни одна нагрузка не доводит
struct Matter {
  D shear, bulk, density;    // Па, Па, кг/м³
  D reach;                   // насколько вправе вытянуться цепи (Gent, 1996)
  D firm, hardens, power;    // предел течения без давления: firm · (1 + утекло · hardens)^power, Па
  D rushes;                  // насколько крепче от спешки: предел · (1 + скорость течения / лабораторная)^rushes; меряли firm на лабораторной
  D shares;                  // какая доля упрочнения крепнет от спешки вместе с пределом: у решётки железа 0, у решётки свинца и меди 1 (Zerilli и Armstrong, 1987, по памяти)
  D leans;                   // на сколько он растёт на каждый паскаль давления: трение внутри (Drucker и Prager, 1952)
  D tears, price, spread;    // прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²; показатель Weibull
  D pores;                   // сколько течения при растяжении выдержит, пока поры не сольются: доля, умноженная на exp(1,5 T) (Rice и Tracey, 1969)
  D grinds;                  // сколько течения выдержит сцепление зёрен, доля: дальше держит одно трение (Hajiabdolmajid, Kaiser и Martin, 2002)
  D stays;                   // какая доля сцепления остаётся у раскрошенного: зёрна зацеплены (они же)
  D rubs;                    // трение скола о скол
  D melts;                   // К
  D breaks = 0, weak = 0, steep = 1;  // измеренная работа раскола куска, Дж/кг; размер, м, и показатель, с которыми мелкое прочнее (Tavares и King, 1998). Не измеряли – 0: закон возьмёт её из своей кривой
};
// То же вещество при другой температуре: предел течения и прочность падают к нулю у плавления (Johnson и Cook, 1983, показатель 1, по памяти).
// Жёсткости к плавлению теряется половина у всех: догадка, долг.
inline Matter at(Matter m, D kelvin) {
  const D way = most(0, least(1, (kelvin - 293) / (m.melts - 293))), left = most(1 - way, 1e-3);
  m.firm *= left; m.tears *= left;
  m.shear *= 1 - way / 2; m.bulk *= 1 - way / 2;
  return m;
}
constexpr D shearOf(D young, D poisson) { return young / 2 / (1 + poisson); }
constexpr D bulkOf(D young, D poisson) { return young / 3 / (1 - 2 * poisson); }
// Трение внутри, как у скола: во сколько раз прибавка вдоль больше прибавки с боков, tan²(45° + φ/2) (Coulomb); отсюда предел и его рост от давления.
constexpr D rootOf(D x) { D r = x; for (int k = 0; k < 20; k++) r = (r + x / r) / 2; return r; }
constexpr D propped(D rubs) { return (rootOf(1 + rubs * rubs) + rubs) * (rootOf(1 + rubs * rubs) + rubs); }
constexpr D leansOf(D rubs) { return 3 * (propped(rubs) - 1) / (propped(rubs) + 2); }
constexpr D firmOf(D crushed, D rubs) { return 3 * crushed / (propped(rubs) + 2); }  // crushed – сколько держит сжатый столбик, Па
// grinds, stays – гранит Lac du Bonnet: за 0,2 % течения сцепление падает с 50 до 15 МПа.
constexpr Matter granite = {shearOf(4.071e10, .23), bulkOf(4.071e10, .23), 2790, PLENTY, firmOf(1.833e8, .7), 0, 0, 0, 0, leansOf(.7), 1.25e7, 59.8, 11, PLENTY, .002, .3, .7, 1500, 48.7, 2.78e-3, 1.82};
// Раскол: измеренный гнейс, ближайший к граниту в таблице EDEM; гранулит втрое крепче.
// pores: сталь 1020 рвётся, утёкши на 1,0–1,1 (сужение 63–66 %), T в шейке около 0,45. У свинца сужения не нашёл: предел взят таким, чтобы он рвался при растяжении (с 5 – тянется втрое и не рвётся), долг.
constexpr Matter iron = {shearOf(2.05e11, .29), bulkOf(2.05e11, .29), 7870, PLENTY, 2.6e8, 230, .19, .022, 0, 0, 1.4e9, 1e5, 40, 1.53, PLENTY, 1, .6, 1811};
// Свинец: начало 11 МПа (Callister), дальше измеренная кривая чистого свинца 26,4 МПа · утекло^0,28 (Wong и др., 1999). rushes – 0,035 быстрее 3·10⁻⁴ 1/с (Robinson, опоры зданий);
// медленнее свинец ползёт заметнее, 0,15, – этого закон не знает. tears – откольная прочность, 0,32 ± 0,08 ГПа (Kanel и др., твёрдый технический свинец). У стали 1,4 ГПа: измеряли от 0,8 до 1,75. rushes стали – A36, C = 0,022 у Johnson и Cook, по памяти.
constexpr Matter lead = {shearOf(1.4e10, .44), bulkOf(1.4e10, .44), 11340, PLENTY, 1.1e7, 22.8, .28, .035, 1, 0, 3.2e8, 7.1e3, 40, 1.9, PLENTY, 1, .9, 600.6};
// Сжимаемость резины – 1,7 ГПа, по памяти; цепи – по точкам Treloar (docs/matters.md).
constexpr Matter rubber = {2.7e5, 1.7e9, 970, 85.9, PLENTY, 0, 0, 0, 0, 0, 2.3e8, 1e4, 20, PLENTY, PLENTY, 1, .8, 600};
// Для короткого удара: объём не жёстче 17 сдвигов, иначе прямой шаг мельчает впустую – зажатой со всех сторон резины в ударе нет. Железо, свинец и гранит сюда не попадают. Точность.
constexpr Matter brisk(Matter m) { m.bulk = m.bulk < 17 * m.shear ? m.bulk : 17 * m.shear; return m; }
}
