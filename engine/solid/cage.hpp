// Каркас: прутья, которые поставили руками. Чем залиты и что вокруг, не знает.
#pragma once
#include "../../core/include/stiff/math.hpp"
#include "mix.hpp"
namespace law {
struct Rod { stiff::Vec3 at, way; stiff::real radius; };  // точка на оси; куда она, единица; м. Прут проходит тело насквозь
struct Cage {
  Matter steel; Weld bond;  // вещество прутьев; как держатся за то, во что залиты
  static constexpr int most = 8;  // места под прутья. Точность
  Rod rod[most] = {}; int rods = 0;
  stiff::real step = 0;           // длина блока вдоль прута, м; 0 – с его толщину
};
}
