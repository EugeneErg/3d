// Вытащить прут 10 мм из плиты 100×100×50 мм: сила на площадь прута в бетоне, раскололся ли бетон.
// Запуск: grip зерно_м скорость_мм/с нарезка... ; плита опирается верхом на плиту с дырой, прут тянут вверх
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
  const float grain = argc > 1 ? atof(argv[1]) : .012f; const D pace = (argc > 2 ? atof(argv[2]) : .2) / 1000; constexpr float half = .025f, wide_ = .05f, radius = .005f;  // заделка – пять диаметров, как в опыте
  for (int n = 3; n < argc; n++) {
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Clutch hand; Collar plate;
    Cage cage{iron, gripped}; cage.rod[cage.rods++] = {{0, 0, 0}, {0, 1, 0}, radius};
    b->open(concrete, {wide_, half, wide_}, {{0, 0, 0}, grain, 2 * grain}, unsigned(atoi(argv[n])), 0, cage);
    int rods = 0; double steel = 0, side = 0; for (int k = 0; k < b->blocks; k++) if (b->block[k].stone < 0) rods++, steel += b->block[k].volume;
    for (int k = 0; k < b->seams; k++) if ((b->block[b->seam[k].a].stone < 0) != (b->block[b->seam[k].b].stone < 0)) side += b->seam[k].area;
    hand.pace = {0, pace, 0}; b->clasp(hand, {0, 1, 0}, {}, PLENTY, -1);
    plate.at = {0, 2 * half, 0}; plate.normal = {0, -1, 0}; plate.hole = 2 * radius; plate.slides = .2f; b->meet(plate);
    printf("блоков %d, прут из %d, сечение %.1f мм² (круг 78.5), бок %.0f мм² (круг %.0f), склеено точек %d\n", b->blocks, rods, steel / (2 * half) * 1e6, side * 1e6, 4e6 * 3.14159265 * radius * half, b->bonds);
    double top = 0, at = 0, late = 0, ms = 0, worst = 0, next = 0, work = 0, was = 0; const double skin = 2 * 3.14159265 * radius * 2 * half;
    for (int f = 0; f < 3000 && hand.moved.y < .003 && ms < 90000; f++) {
      const auto t = std::chrono::steady_clock::now(); const double y = hand.moved.y; run->go(*b, 1. / 60);
      const double c = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; ms += c; worst = std::max(worst, c);
      const double p = b->pulled(0).y; work += (p + was) / 2 * (hand.moved.y - y); was = p;
      if (p / skin > top) top = p / skin, at = hand.moved.y; if (hand.moved.y <= .0025) late = p / skin;
      if (hand.moved.y >= next) printf("   ход %.3f мм: %.2f МПа, надорвано %d\n", hand.moved.y * 1e3, p / skin / 1e6, b->opened), next = next * 1.6 + 1e-5;
    }
    D share; printf("%s: наибольшее %.2f МПа при %.2f мм, на 2,5 мм %.2f (%.0f %%), кусков %d; работа %.2f Дж, набралось %.2f; %.0f мс, худший %.0f\n", argv[n], top / 1e6, at * 1e3, late / 1e6, late / top * 100, b->pieces(share), work, b->energy(), ms, worst);
  }
}
