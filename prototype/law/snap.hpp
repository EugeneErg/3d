// Долгое ведёт крупный шаг, разрыв – прямой: трещина бежит со скоростью звука, и крупный шаг её не увидит.
// Одно правило на все вещества: гранит рвётся за один такой миг, железо сперва утончается крупными шагами.
#pragma once
#include "slow.hpp"
namespace law {
class Steady {
 public:
  static constexpr double grows = 0.01;  // разрыв идёт, пока за обход волны трещины берут больше этой доли работы одной грани. Точность
  // Так опоры едут, пока рвётся то, что рвётся не само: не быстрее этой доли звука, и лишнее напряжение, плотность × звук × скорость, – не больше этой доли прочности. Вещество от скорости не зависит. Точность.
  static constexpr D pushes = 0.1;
  Slow slow;
  bool snapping = false;  // рвётся прямо сейчас
  bool parted = false;    // захваты держат разные куски: дальше они живут порознь, здесь их вести нельзя – грани знают только бывшего соседа
  int steps = 0;          // прямых шагов за вызов
  void open() { snapping = parted = false; steps = 0; left = 0; slow.open(); }  // новое тело: прежнего не помним
  // Продвинуть тело на dt секунд. Прямых шагов – не больше limit за вызов: не хватило – разрыв продолжится в следующем.
  void go(Body& b, D dt, int limit = 1 << 30) {
    steps = 0;
    if (parted) return;
    if (!snapping) {
      const double from = b.time;
      slow.step(b, dt);
      // Надорвалось или равновесие не нашлось совсем – дальше ведёт прямой шаг: он медленный, но не застревает. Нашлось на часть времени – опоры прошли меньше, в следующий раз начнём мельче.
      if (!slow.broke && (!slow.stuck || b.time > from)) { look(b); return; }
      snapping = true; since = b.time; cracks = b.book.cracks; left = slow.stuck ? dt - (b.time - from) : 0;
    }
    D fast = 0;
    for (int k = 0; k < b.obstacles; k++) fast = most(fast, len(b.around[k]->speed()));
    const D sound = root(b.m.shear / b.m.density), brisk = pushes * least(sound, least(b.m.firm, b.m.tears) / (b.m.density * sound));
    while (snapping && steps < limit) {
      b.haste = left > 0 ? most(1, brisk / most(fast, D(1e-6))) : 1;
      b.step(); steps++; left -= b.dt * b.haste;
      if (left <= 0 && !b.cracked()) { snapping = false; break; }  // опоры доехали, рваться нечему
      // Волна обежала тело туда и обратно, а трещины за это время почти ничего не взяли – разрыв встал.
      if (b.time - since > b.quietness()) {
        snapping = left > 0 || b.book.cracks - cracks > grows * b.m.price * b.seam[0].area; cracks = b.book.cracks; since = b.time;
        look(b); if (parted) snapping = false;
      }
    }
    b.haste = 1;
  }

 private:
  void look(Body& b) { parted = b.cracked() && b.severed(); }
  double since = 0, cracks = 0; D left = 0;  // left – сколько времени опорам ещё ехать
};
}
