// Шар 33 кг, 11 м/с, гранитный столб 18 × 24 × 64 см: на сколько кусков, какие, сколько энергии ушло, и что меняет размер блока.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include "../strike.hpp"
using namespace strike;
int main(int argc, char** argv) {
  setbuf(stdout, nullptr);
  const double speed = argc > 1 ? atof(argv[1]) : 11, high = argc > 2 ? atof(argv[2]) : .32;
  for (double size : argc > 4 ? std::vector<double>{atof(argv[4])} : std::vector<double>{.06, .045}) for (int run = argc > 5 ? atoi(argv[5]) : 0; run < (size ? (argc > 3 ? atoi(argv[3]) : 3) : 1); run++) {
    auto w = std::make_unique<stiff::World>(); auto s = std::make_unique<Strike>();
    w->open({2, 1.2f, 1});
    w->gravity.add({1, -6.371e6f, .5f}, 3.986e14f);
    stiff::Stuff g; g.density = 2662; g.young = 5e10f; g.tensile = 1e7f; g.toughness = 1.7e6f; g.hardness = 3e9f; g.friction = .7f; g.bounce = .25f;
    stiff::Stuff steel; steel.density = 7800; steel.young = 2e11f; steel.friction = .4f; steel.rolling = .012f; steel.bounce = .35f;
    const int stone = w->addStuff(g), iron = w->addStuff(steel);
    s->stuff = stone; s->size = size; s->matter = {5e10, 1e7, priceOf(1.7e6, 5e10), .7, 11}; s->seed(77123 + run * 7919);
    if (size) w->breaker = s.get();
    const int b = w->addBox(stone, {.6f, .32f, .5f}, {.09f, .32f, .12f}, {});
    const double whole = w->volumeOf(b);
    for (int k = 0; k < 30; k++) w->step(1 / 60.f);
    const int ball = w->addBall(iron, {.6f, float(high), .85f}, .1f, {0, 0, -float(speed)});
    double worst = 0;
    for (int k = 0; k < 150; k++) {
      const auto t = std::chrono::steady_clock::now();
      w->step(1 / 60.f);
      worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
    }
    std::vector<double> v;
    for (int i = 0; i < w->bodies; i++) if (w->body[i].alive && w->body[i].stuff == stone) v.push_back(100 * w->volumeOf(i) / whole);
    std::sort(v.rbegin(), v.rend());
    double all = 0; for (double x : v) all += x;
    printf("%s %4.1f мм: кусков %3zu, крупные %%:", size ? "новый" : "старый", size * 1000, v.size());
    for (size_t k = 0; k < v.size() && k < 8; k++) printf(" %.1f", v[k]);
    printf("; всего %.1f; трещины %.0f Дж, истрачено до %.2f удара; блоков %d; вызовов %d, решений %d, шагов %.0f тыс., поправок %d, обращений %d; не сошлось %d; худший кадр %.0f мс; шар %.1f м/с\n", all, s->spent, s->given, w->pieces, s->calls, s->way.tries, s->lattice.all / 1e3, s->lattice.fixes, s->lattice.builds, s->lattice.stalls, worst, double(length(w->body[ball].v)));
  }
}
