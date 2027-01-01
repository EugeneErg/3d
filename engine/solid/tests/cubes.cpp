// Четыре куба 10 см, один шар сверху: куски, вмятина, сошлась ли энергия.
// Запуск: cubes скорость мельче крупнее какие зерно
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../measure.hpp"
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const D speed = argc > 1 ? atof(argv[1]) : 20; const float fine = argc > 2 ? atof(argv[2]) : .012f, rough = argc > 3 ? atof(argv[3]) : .02f; const char* only = argc > 4 ? argv[4] : "gilr"; const int dice = argc > 5 ? atoi(argv[5]) : 77123;
  struct { char key; const char* name; Matter m; } set[] = {{'g', "гранит", granite}, {'i', "железо 20", iron}, {'l', "свинец", lead}, {'r', "резина", rubber}};
  setbuf(stdout, nullptr);
  for (auto& s : set) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); Floor floor; Ball ball;
    b->open(s.m, {.05f, .05f, .05f}, {{0, .05f, 0}, fine, rough}, dice);
    ball.mass = 4.08; ball.start = {0, .1501, 0}; ball.v = {0, -speed, 0};
    stiff::Gravity<> earth; earth.add({0, -6.371e6f, 0}, 3.982e14f); b->weight = ball.weight = {&earth, {}};
    b->meet(floor); b->meet(ball);
    const double was = b->energy();
 double worst = 0; D low = 1; long n = 0;
    const auto t = std::chrono::steady_clock::now();
    static Steady run; run.open(); while (b->time < .04 && !b->done() && !run.slow.stuck) { run.go(*b, b->quietness() / 8, 1 << 30, &ball); n += run.steps; low = std::min(low, ball.x().y); worst = std::max(worst, b->energy() - was); }
    D share; const int parts = b->pieces(share);
    static D held[Body::maxBlocks]; std::fill_n(held, Body::maxBlocks, 0); for (int k = 0; k < b->blocks; k++) held[b->block[k].group] += b->block[k].volume * 1e5; std::sort(held, held + Body::maxBlocks, std::greater<D>());
    printf("%-12s блоков %3d, граней %d, шаг %.2f мкс × %ld = %.1f с | отскок %5.1f м/с, вмятина %4.1f мм; кусков %3d: %.0f %.0f %.0f %.0f %%; тепло %.0f, трещины %.1f, трение %.0f Дж из %.0f; лишней %.1f %%\n", s.name, b->blocks, b->seams, b->dt * 1e6, n, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(), ball.v.y, dent(*b, {.05, .05, .05}) * 1e3, parts, held[0], held[1], held[2], held[3], b->book.heat, b->book.cracks, b->book.rubbed, was, 100 * worst / was);
  }
}
