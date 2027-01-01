// Прожить столько-то секунд опыта: шаги подбираются сами, кругов поиска за вызов – не больше, чем разрешили. Одно на всё: растяжение, пресс, нож, шар и пуля.
#pragma once
#include "strike.hpp"
namespace law {
class Steady {
 public:
  Strike slow;
  bool snapping = false;  // отпущенное время ещё не прожито: круги кончились
  bool parted = false;    // захваты держат разные куски: дальше они живут порознь
  int steps = 0;          // кругов за вызов
  int lived = 0;          // найденных равновесий за вызов: только после них силам касаний можно верить
  void open() { snapping = parted = going = false; steps = 0; owes = now = 0; stride = PLENTY; slow.open(); }  // новое тело: прежнего не помним
  void go(Body& b, D dt, int limit = 1 << 30, Ball* ball = nullptr) {
    steps = lived = 0; slow.stuck = false;
    if (parted) return;
    owes += dt;
    // Удар нельзя перешагнуть: за шаг волна проходит не больше половины тела, а шар – не больше восьмой доли радиуса. Точность.
    const D longest = ball ? least(b.quietness() / 8, ball->radius / (8 * most(len(ball->v), D(1e-3)))) : PLENTY;
    while (steps < limit) {
      if (!going) {
        if (owes <= now / 2) break;  // остаток мельче полшага доживём в следующий раз
        now = least(owes, least(stride, longest)); Body* one_[1] = {&b}; slow.begin(one_, 1, nullptr, ball, now); going = true;
      }
      const Strike::Now got = slow.round(); steps++;
      if (got == Strike::seeking) continue;
      going = false;
      if (got == Strike::failed) { stride = now / 4; if (stride < dt / 1000000) { slow.stuck = true; owes = 0; stride = PLENTY; } continue; }
      owes -= slow.lasted; lived++;
      stride = now * 2; b.calm = b.touched ? 0 : b.calm + slow.lasted;
      if (b.cracked() && b.bonds && b.severed()) { parted = true; owes = 0; break; }
      if (b.cracked()) b.release();
      if (ball && b.done()) { owes = 0; break; }
    }
    snapping = going || owes > now / 2;
  }

 private:
  bool going = false; D owes = 0, stride = PLENTY, now = 0;  // идёт ли поиск; сколько ещё прожить; какой шаг даётся; нынешний, с
};
}
