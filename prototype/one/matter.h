// Вещество – только числа. Откуда каждое, – docs/matters.md; «по памяти» там так и помечено.
#pragma once
#include <cstring>
#include "math.h"
constexpr D NEVER = 1e15;
struct Matter {
  const char* name;
  D shear, bulk, density;     // жёсткость на сдвиг и на объём, Па; кг/м³
  D reach;                    // у резины: на сколько вправе вытянуться её цепи (Gent, 1996); у остальных – сколько угодно
  D yields, hardens, power;   // предел текучести и упрочнение: напряжение = hardens·деформация^power, Па
  D draws;                    // насколько тянется в шейке до разрыва: ln(площадь до / площадь после)
  D tears, cracks, spread;    // прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²; показатель Weibull
  D crushes;                  // сколько держит сжатый образец, Па; дальше крошится внутри себя
  D rubs, dents, tires;       // трение скола о скол; твёрдость, Па; показатель усталости: время до излома падает как напряжение в этой степени
  D young() const { return 9 * bulk * shear / (3 * bulk + shear); }
  D poisson() const { return (3 * bulk - 2 * shear) / (6 * bulk + 2 * shear); }
  D runs() const { return std::sqrt(shear / density) * (0.862 + 1.14 * poisson()) / (1 + poisson()); } // волна по поверхности (Viktorov, 1967): быстрее неё трещина не бежит (Freund, 1990)
  D sound() const { return std::sqrt((bulk + 4 * shear / 3) / density); }
  bool flows() const { return yields < NEVER; }
};
constexpr D shearOf(D young, D poisson) { return young / 2 / (1 + poisson); }
constexpr D bulkOf(D young, D poisson) { return young / 3 / (1 - 2 * poisson); }
constexpr D priceOf(D tough, D young, D poisson) { return tough * tough * (1 - poisson * poisson) / young; } // работа трещины из вязкости разрушения, Па·√м (Irwin, 1957)
inline const Matter MATTERS[] = {
  {"steel", shearOf(2.05e11, .29), bulkOf(2.05e11, .29), 7870, NEVER, 2.6e8, 7.37e8, .19, .96, 1.4e9, 1e5, 40, NEVER, .6, 1.15e9, 100},
  {"rubber", 2.7e5, 1.695e9, 970, 85.91, NEVER, 0, 0, NEVER, 2.3e8, 1e4, 20, NEVER, .8, 1e7, 20},
  {"granite", shearOf(4.071e10, .23), bulkOf(4.071e10, .23), 2790, NEVER, NEVER, 0, 0, NEVER, 1.25e7, priceOf(1.603e6, 4.071e10, .23), 11, 1.833e8, .7, 3e9, 38},
  {"glass", shearOf(7.2e10, .22), bulkOf(7.2e10, .22), 2500, NEVER, NEVER, 0, 0, NEVER, 4.1e7, priceOf(.75e6, 7.2e10, .22), 7, 1e9, .5, 5.6e9, 16},
  {"ice", shearOf(9.3e9, .33), bulkOf(9.3e9, .33), 917, NEVER, NEVER, 0, 0, NEVER, 1.43e6, priceOf(.1e6, 9.3e9, .33), 5, 1.2e7, .1, 1e7, 21},
  {"mortar", shearOf(2.05e9, .2), bulkOf(2.05e9, .2), 2000, NEVER, NEVER, 0, 0, NEVER, 2e6, priceOf(.4393e6, 2.05e9, .2), 6, 1.662e7, .7, 5e7, 30},
};
inline const Matter& matter(const char* name) { for (auto& m : MATTERS) if (!std::strcmp(m.name, name)) return m; throw "нет такого вещества"; }
