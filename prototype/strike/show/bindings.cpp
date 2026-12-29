// Старый мир для страницы, в котором одно из веществ ломается по-новому.
#include "../../../core/src/stiff_bindings.cpp"
#include "../strike.hpp"
extern "C" void __cxa_pure_virtual() { __builtin_trap(); }
namespace { strike::Strike fresh; }
EXPORT void breakAnew(int stuff, float young, float tears, float tough, float rubs, float spread, float size, int seed) {
  fresh.stuff = stuff; fresh.size = size; fresh.seed(unsigned(seed)); fresh.spent = 0;
  fresh.matter = {young, tears, strike::priceOf(tough, young), rubs, spread};
  world.breaker = &fresh;
}
EXPORT float crackWork() { return float(fresh.spent); }
// На сколько кусков разошлось вещество и какую долю занимает самый большой.
EXPORT int piecesOf(int stuff) { int n = 0; for (int i = 0; i < world.bodies; i++) n += world.body[i].alive && world.body[i].stuff == stuff; return n; }
EXPORT float largestOf(int stuff) {
  real all = 0, top = 0;
  for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && world.body[i].stuff == stuff) { const real v = world.volumeOf(i); all += v; top = max(top, v); }
  return all > 0 ? top / all : 0;
}
