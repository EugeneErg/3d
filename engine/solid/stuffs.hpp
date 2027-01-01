// Вещества. У каждого числа – откуда оно; сторож (scripts/check-numbers.mjs) это проверяет.
// Вид: «опыт» – измерено, источник назван; «память» – помню, источника нет: долг; «подобрано» – меняет ответ, а измеренного нет: долг.
// Номер [n] – источник в docs/matters.md. Что из чего следует, считает matter.hpp.
#pragma once
#include "cage.hpp"
namespace law {
namespace gneiss {  // гранит из Чантая
constexpr double young = 4.071e10;   // опыт: Па [4]
constexpr double poisson = 0.23;     // опыт: [4]
constexpr double crushed = 1.833e8;  // опыт: сжатый столбик, Па [4]
constexpr double tough = 1.60e6;     // опыт: вязкость разрушения, Па·√м [4]
constexpr double rubs = 0.7;         // память: трение скола
}
constexpr Matter granite = {
  .shear = shearOf(gneiss::young, gneiss::poisson), .bulk = bulkOf(gneiss::young, gneiss::poisson),
  .density = 2790,                   // опыт: кг/м³ [4]
  .firm = firmOf(gneiss::crushed, gneiss::rubs), .leans = leansOf(gneiss::rubs),
  .tears = 1.25e7,                   // опыт: Па [4]
  .price = priceOf(gneiss::tough, gneiss::young, gneiss::poisson),
  .spread = 11,                      // опыт: у другого гранита 9,6–13 [13]
  .grinds = 0.002,                   // опыт: гранит Lac du Bonnet, сцепление стирается за 0,2 % течения (Hajiabdolmajid и др., 2002)
  .stays = 15. / 50,                 // опыт: он же, с 50 до 15 МПа
  .rubs = gneiss::rubs,
  .breaks = 48.7,                    // опыт: гнейс из таблицы EDEM, ближайший к граниту; из прочности вышло бы 12
  .weak = 2.78e-3,                   // опыт: он же, м
  .steep = 1.82,                     // опыт: он же
};
namespace frozen {  // лёд, −10 °C
constexpr double young = 9.3e9;      // опыт: Па [8]
constexpr double poisson = 0.33;     // память
constexpr double crushed = 1.2e7;    // опыт: сжатый столбик, Па, середина из 5–25 МПа [9]
constexpr double tough = 1e5;        // опыт: Па·√м [9]
constexpr double rubs = 0.1;         // память: трение льда о лёд
}
constexpr Matter ice = {
  .shear = shearOf(frozen::young, frozen::poisson), .bulk = bulkOf(frozen::young, frozen::poisson),
  .density = 917,                    // опыт: кг/м³
  .firm = firmOf(frozen::crushed, frozen::rubs), .leans = leansOf(frozen::rubs),
  .tears = 1.43e6,                   // опыт: Па [9]
  .price = priceOf(frozen::tough, frozen::young, frozen::poisson),
  .spread = 5,                       // опыт: [9]
  .grinds = 0.002,                   // подобрано: взято у гранита, для льда не измерено
  .stays = 0.3,                      // подобрано: то же
  .rubs = frozen::rubs,
};
namespace pane {  // оконное стекло
constexpr double young = 7.2e10;     // опыт: Па [6]
constexpr double poisson = 0.22;     // опыт: [6]
constexpr double crushed = 1e9;      // память: сжатый столбик, Па
constexpr double tough = 7.5e5;      // опыт: Па·√м [7]
constexpr double rubs = 0.5;         // память
}
constexpr Matter glass = {
  .shear = shearOf(pane::young, pane::poisson), .bulk = bulkOf(pane::young, pane::poisson),
  .density = 2500,                   // опыт: кг/м³ [6]
  .firm = firmOf(pane::crushed, pane::rubs), .leans = leansOf(pane::rubs),
  .tears = 4.1e7,                    // опыт: Па, изгиб [6]
  .price = priceOf(pane::tough, pane::young, pane::poisson),
  .spread = 7,                       // память
  .grinds = 0.002,                   // подобрано: взято у гранита, для стекла не измерено
  .stays = 0.3,                      // подобрано: то же
  .rubs = pane::rubs,
};
namespace mild {  // сталь 1020, горячий прокат
constexpr double young = 2.05e11;    // память: Па
constexpr double poisson = 0.29;     // опыт: [12]
constexpr double firm = 2.6e8;       // память: Па; справочники дают 240–275 [12]
constexpr double strong = 7.37e8;    // опыт: кривая 737 МПа · ε^0,19 [1]
constexpr double power = 0.19;       // опыт: она же [1]
constexpr double narrows = 0.645;    // опыт: сужение при разрыве, 63–66 % [12]
}
constexpr Matter iron = {
  .shear = shearOf(mild::young, mild::poisson), .bulk = bulkOf(mild::young, mild::poisson),
  .density = 7870,                   // опыт: кг/м³ [12]
  .firm = mild::firm, .hardens = hardensOf(mild::strong, mild::firm, mild::power), .power = mild::power,
  .rushes = 0.022,                   // память: сталь A36, C у Johnson и Cook
  .shares = 0,                       // память: решётка железа (Zerilli и Armstrong, 1987)
  .tears = 1.4e9,                    // опыт: откольная прочность, Па; измеряли от 0,8 до 1,75 ГПа
  .price = 1e5,                      // память: Дж/м²
  .spread = 40,                      // память: у металлов разброс мал
  .pores = poresOf(mild::narrows, hardensOf(mild::strong, mild::firm, mild::power), mild::power),
  .rubs = 0.6,                       // память
};
namespace soft {  // чистый свинец
constexpr double young = 1.4e10;     // память: Па; в опыте NRC 15–21 ГПа
constexpr double poisson = 0.44;     // память
constexpr double firm = 1.1e7;       // опыт: начало течения, Па (Callister)
constexpr double strong = 2.64e7;    // опыт: кривая 26,4 МПа · ε^0,28 (Wong и др., 1999)
constexpr double power = 0.28;       // опыт: она же
}
constexpr Matter lead = {
  .shear = shearOf(soft::young, soft::poisson), .bulk = bulkOf(soft::young, soft::poisson),
  .density = 11340,                  // память: кг/м³
  .firm = soft::firm, .hardens = hardensOf(soft::strong, soft::firm, soft::power), .power = soft::power,
  .rushes = 0.035,                   // опыт: быстрее 3·10⁻⁴ 1/с (Robinson); медленнее свинец ползёт заметнее, 0,15, – этого закон не знает
  .shares = 1,                       // память: решётка меди и свинца (Zerilli и Armstrong, 1987)
  .tears = 3.2e8,                    // опыт: откольная прочность, 0,32 ± 0,08 ГПа (Kanel и др., твёрдый технический свинец)
  .price = 7.1e3,                    // память: Дж/м²
  .spread = 40,                      // память: у металлов разброс мал
  .pores = 1.9,                      // подобрано: чтобы рвался при растяжении. Сужения не нашёл; с 5 тянется втрое и не рвётся
  .rubs = 0.9,                       // память
};
constexpr Matter rubber = {  // резина Treloar
  .shear = 2.7e5,                    // опыт: Па, закон Gent по точкам Treloar [2]
  .bulk = 1.7e9,                     // опыт: Па, 1 695 МПа (Copeland, 1948) [3]
  .density = 970,                    // память: кг/м³
  .reach = 85.9,                     // опыт: предел цепей [2]
  .tears = 24e6 * 8.5,               // опыт: 24 МПа на исходную площадь при вытяжке в 8,5 раза, другая резина [5]; здесь – на нынешнюю
  .price = 1e4,                      // память: Дж/м²
  .spread = 20,                      // память
  .rubs = 0.8,                       // память
};
namespace pine {  // южная сосна, влажность 12 %, чистая, без сучков: подгонки FHWA-HRT-04-097, таблица 15 [16]
constexpr double along = 1.501e10, across = 8.54e8;      // опыт: модуль Юнга вдоль и поперёк волокон, Па [16]
constexpr double poisson = 0.35;                         // память: поперёк
constexpr double slid = 7.2e8;                           // память: модуль сдвига вдоль волокон, Па
constexpr double pulled = 1.422e8, split = 4.48e6;       // опыт: растяжение вдоль и поперёк, Па [16]
constexpr double folded = 5.28e7, crushed = 1.03e7;      // опыт: сжатие вдоль и поперёк, Па [16]
constexpr double stays = 0.8;                            // опыт: сложившись, держит на 20 % меньше наибольшего и дальше не падает: ель [21]
}
constexpr Matter wood = {
  .shear = shearOf(pine::across, pine::poisson), .bulk = bulkOf(pine::across, pine::poisson),
  .density = 570,                    // память: кг/м³
  .firm = pine::crushed,
  .tears = pine::split,
  .price = 221,                      // опыт: Дж/м², ель вдоль волокон [17]; для сосны не нашли
  .spread = 5,                       // память
  .rubs = 0.4,                       // память
  .clings = 1.73e7,                  // опыт: сдвиг вдоль волокон, Па [16]
  .strands = {{pine::along - pine::across, pine::pulled - pine::split, foldsOf(pine::folded, pine::along, pine::across),
    1e4,                             // опыт: работа разрыва поперёк волокон, Дж/м²; у разных авторов и пород 1–20 тысяч, для сосны не нашли [18]
    keepsOf(pine::stays * pine::folded, pine::crushed, pine::folded, pine::along, pine::across),
    3e-4,                            // подобрано: м, на каком укорочении сила падает до полки; измеренного не нашли. Втрое меньше – ответ тот же на 1–2 %, втрое больше – сжатый столбик крепче измеренного
    slipsOf(2.06e6, pine::along, pine::across, pine::slid, pine::poisson)}},  // опыт: вязкость сдвига вдоль волокон, Па·√м, при 12 % влаги [16]; выходит 760 Дж/м²
};
namespace mortar_ {  // раствор 1:3 с кварцевым песком, вода к цементу 0,4 [22]
constexpr double young = 2.554e10;   // опыт: Па [22]
constexpr double poisson = 0.2;      // память
constexpr double crushed = 4.6e7;    // опыт: сжатый кубик, Па [22]
constexpr double rubs = 0.7;         // память
}
constexpr Matter mortar = {
  .shear = shearOf(mortar_::young, mortar_::poisson), .bulk = bulkOf(mortar_::young, mortar_::poisson),
  .density = 2200,                   // память: кг/м³
  .firm = firmOf(mortar_::crushed, mortar_::rubs), .leans = leansOf(mortar_::rubs),
  .tears = 2.38e6,                   // опыт: Па [22]
  .price = 72.3,                     // опыт: Дж/м² [22]
  .spread = 12,                      // память
  .grinds = 0.002,                   // подобрано: взято у гранита, для раствора не измерено
  .stays = 0.3,                      // подобрано: то же
  .rubs = mortar_::rubs,
};
// Бетон: 40 % щебня по 18 мм. Прочности его здесь нет: она должна получиться.
constexpr Mix concrete = {mortar, granite,
  {8.2e5, 13.4,                      // опыт: граница этого раствора с шершавым изломом, 0,54–1,01 МПа; 2,5–25 Дж/м², середина пяти проб [22]
   1.8e6},                           // опыт: сдвиг границы, 0,79–2,79 МПа [22]
  0.4f, 0.018f};
// Гладкий горячекатаный прут в бетоне нашего раствора, 34 МПа на цилиндре; заделка пять диаметров.
constexpr Weld gripped = {
  1e6,                               // память: отрыв стали от раствора, Па; порядок величины
  72.3,                              // подобрано: работа отрыва, как у самого раствора; для стали не нашли
  7.1e6,                             // опыт: сцепление прута 10 мм, 5,0·(f/25)^0,55·(25/d)^0,2 МПа [23]
  2.4e4,                             // опыт: через 2,5 мм хода остаётся 63 % наибольшего [23]; прямая до нуля даёт 6,7 мм
  0.4};                              // опыт: сталь о бетон, по нормам BAEL 91 [24]
}
