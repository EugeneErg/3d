// Каким шагом вести мир. Пока тихо – шагом того, кто смотрит. Что-то порвалось – шагом звука, пока волна от разрыва не обежит тело: излом быстр, и крупный шаг его не увидит.
// Дальше шаг растёт вдвое, но никто за него не пролетает больше половины части: осколки ещё летят.
#pragma once
#include "body.h"
class Pace {
  D slow, quick, calm, part, since = 1e30, now; // since – сколько прошло от последнего разрыва; calm – сколько ждать тишины; now – какой шаг дальше
 public:
  Pace(D slow, const Matter& m, D part, D size) : slow(slow), quick(part / m.sound()), calm(2 * size / m.sound()), part(part), now(slow) {}
  void wake() { since = 0; now = quick; } // сейчас ударят
  bool fine() const { return now <= quick; }
  D step() const { return now; }
  void went(const World& w, bool torn) { since = torn ? 0 : since + now; D fast = 1e-9; for (auto& u : w.u) if (!u.held) fast = std::max(fast, len(u.speed)); now = since < calm ? quick : std::max(quick, std::min({slow, now * 2, part / 2 / fast})); }
};
