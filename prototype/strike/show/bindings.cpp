// Мир старой страницы и счёт кусков для сравнения. Собирается дважды: из прежнего кода и из нынешнего.
#include "stiff_bindings.cpp"
// На сколько кусков разошлось вещество и какую долю занимает самый большой.
EXPORT int piecesOf(int stuff) { int n = 0; for (int i = 0; i < world.bodies; i++) n += world.body[i].alive && world.body[i].stuff == stuff; return n; }
EXPORT float largestOf(int stuff) {
  real all = 0, top = 0;
  for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && world.body[i].stuff == stuff) { const real v = world.volumeOf(i); all += v; top = max(top, v); }
  return all > 0 ? top / all : 0;
}
