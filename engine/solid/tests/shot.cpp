// Выстрел: стальной шар 9 мм в брусок 60×60×60 мм, который просто лежит на полу. Глубина, куски, энергия.
// Запуск: shot какие скорость_м/с зерно_м
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../body.hpp"
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "gilr"; const D speed = argc > 2 ? atof(argv[2]) : 300; const float grain = argc > 3 ? atof(argv[3]) : .005f;
  struct { char key; const char* name; Matter m; } set[] = {{'g', "гранит", granite}, {'i', "сталь", iron}, {'l', "свинец", lead}, {'r', "резина", rubber}};
  setbuf(stdout, nullptr);
  constexpr float half = .03f;
  for (auto& s : set) for (unsigned dice : {77123u, 1234577u}) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); Ball ball; ball.radius = .0045f; ball.mass = iron.density * 4.18879f * ball.radius * ball.radius * ball.radius; ball.start = {half + ball.radius + 1e-5f, half, 0}; ball.v = {-speed, 0, 0};
    b->open(s.m, {half, half, half}, {{half, 0, 0}, grain, .02f}, dice); b->meet(ball);
    const double e0 = b->energy(); double worst = 0; long n = 0; D deep = 0;
    const auto t = std::chrono::steady_clock::now(); double ms = 0;
    static Steady run; run.open(); while (!b->done() && b->time < .01 && ms < 40000 && !run.slow.stuck) { run.go(*b, 5e-6f, 1 << 30, &ball); n += run.steps; deep = most(deep, half - (ball.x().x - ball.radius)); { worst = std::max(worst, b->energy() / e0 - 1); ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; } }
    D share; const int parts = b->pieces(share); double flowed = 0; for (int k = 0; k < b->blocks; k++) flowed = std::max<double>(flowed, b->block[k].in.flowed);
    printf("%s блоков %d, %.0f м/с, %.0f Дж: вошёл на %.1f мм, остался со скоростью %.0f; кусков %d, большой %.1f %%, утекло до %.2f; прямых %ld за %.0f мс (%.2f мс жизни); лишней %+.1f %%, в конце %+.1f %%\n", s.name, b->blocks, speed, e0, deep * 1e3, ball.v.x, parts, share * 100, flowed, n, ms, b->time * 1e3, worst * 100, (b->energy() / e0 - 1) * 100);
  }
}
