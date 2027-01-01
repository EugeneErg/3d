// Две балки: с прутом внизу и без. 80×80×400 мм, пролёт 360, сверху посередине их опускает планка.
// Прут закону известен, прочность балки – нет. Сверка: момент, при котором течёт сталь, As·σт·(d – a/2), a = As·σт/(0,85·f·b) – так балку считают инженеры.
// Запуск: beam зерно_посередине_м скорость_мм/с до_мм подробно нарезка...
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const float grain = argc > 1 ? atof(argv[1]) : .018f; const D pace = (argc > 2 ? atof(argv[2]) : .05) / 1000, until = (argc > 3 ? atof(argv[3]) : 6) / 1000; const bool loud = argc > 4 && atoi(argv[4]);
  constexpr float half = .04f, reach = .2f, radius = .004f, cover = .015f, pad = .005f; const D span = .36f;
  setbuf(stdout, nullptr);
  for (int n = 5; n < argc; n++) for (int with = 0; with < 2; with++) {
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Clutch nose; Roller prop[2];
    Cage cage{iron, gripped}; cage.step = .025f; if (with) cage.rod[cage.rods++] = {{0, cover - half, 0}, {1, 0, 0}, radius};
    b->open(concrete, {reach, half, half}, {{0, 0, 0}, grain, 1.6f * grain, {1, 0, 0}}, unsigned(atoi(argv[n])), 0, cage);
    nose.pace = {0, -pace, 0}; b->clasp(nose, {0, 1, 0}, {1, 0, 0}, pad);
    for (int k = 0; k < 2; k++) prop[k].radius = .0125f, prop[k].at = {(k ? 1 : -1) * span / 2, -prop[k].radius, 0}, b->meet(prop[k]);
    run->open(); double top = 0, at = 0, ms = 0, worst = 0, next = 0, work = 0, was = 0, first = 0, fell = 0;
    for (int f = 0; f < 60000 && -nose.moved.y < until && ms < 200000; f++) {
      const auto t = std::chrono::steady_clock::now(); const D y = nose.moved.y; run->go(*b, 1. / 60 * 4);
      const double c = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3, p = -b->pulled(0).y, sag = -nose.moved.y; ms += c; worst = std::max(worst, c);
      work += (p + was) / 2 * (y - nose.moved.y); if (!first && was > 500 && p < was * .9) first = was, fell = sag; was = p;
      if (p > top) top = p, at = sag;
      if (loud && sag >= next) { double flowed = 0; for (int k = 0; k < b->blocks; k++) if (b->block[k].stone < 0) flowed = std::max<double>(flowed, b->block[k].in.flowed); printf("   прогиб %.3f мм: %.2f кН, сталь утекла на %.4f, надорвано %d, %.0f мс\n", sag * 1e3, p / 1e3, flowed, b->opened, ms), next = next * 1.3 + 2e-5; }
      if (!with && b->cracked() && !run->snapping && p < top / 10) break;
    }
    D share; printf("%s %s: блоков %d; первая трещина %.2f кН при %.2f мм, наибольшее %.2f кН при %.2f мм, под конец %.2f кН при %.2f мм, кусков %d; работа %.2f Дж, набралось %.2f; %.0f мс, худший %.0f\n", argv[n], with ? "с прутом" : "простая", b->blocks, first / 1e3, fell * 1e3, top / 1e3, at * 1e3, was / 1e3, -nose.moved.y * 1e3, b->pieces(share), work, b->energy(), ms, worst);
  }
}
