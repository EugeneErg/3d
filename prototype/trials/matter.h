// Вещество – только числа. Все по памяти, перед ядром сверить со справочником.
#pragma once
#include <cstring>
#include "math.h"
struct Matter {
  const char* name;
  D young, poisson, density;
  D yields, hardens, power;   // предел текучести и упрочнение: напряжение = hardens·деформация^power, Па
  D draws;                    // насколько тянется в шейке до разрыва: ln(площадь до / площадь после)
  D tears, cracks, spread;    // прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²; показатель Weibull
  D rubs, dents, tires;       // трение скола о скол; твёрдость, Па; показатель усталости: время до излома падает как напряжение в этой степени
  D shear() const { return young / 2 / (1 + poisson); }
  D bulk() const { return young / 3 / (1 - 2 * poisson); }
  D runs() const { return std::sqrt(shear() / density) * (0.862 + 1.14 * poisson) / (1 + poisson); } // волна по поверхности (Viktorov, 1967): быстрее неё трещина не бежит (Freund, 1990)
  D sound() const { return std::sqrt((bulk() + 4 * shear() / 3) / density); }
};
constexpr D NEVER = 1e15;
inline const Matter MATTERS[] = {
  {"steel", 2.05e11, 0.29, 7850, 2.5e8, 7e8, 0.2, 1.0, 1.4e9, 1e5, 40, 0.6, 1.5e9, 100},
  {"rubber", 2e6, 0.49, 1100, NEVER, 0, 0, NEVER, 2.4e7, 1e4, 20, 0.8, 1e7, 20},
  {"granite", 4.76e10, 0.25, 2650, NEVER, 0, 0, NEVER, 1e7, 60, 20, 0.7, 3e9, 40},
  {"glass", 7.2e10, 0.23, 2500, NEVER, 0, 0, NEVER, 4.1e7, 8, 7, 0.5, 5.6e9, 18},
  {"ice", 9.1e9, 0.33, 917, NEVER, 0, 0, NEVER, 1e6, 1.6, 5, 0.1, 1e7, 21},
  {"mortar", 1.5e10, 0.2, 2000, NEVER, 0, 0, NEVER, 3e6, 70, 12, 0.7, 5e8, 30},
};
inline const Matter& matter(const char* name) { for (auto& m : MATTERS) if (!std::strcmp(m.name, name)) return m; throw "нет такого вещества"; }
