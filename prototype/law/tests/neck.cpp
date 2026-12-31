// Шейка: рвётся ли образец при любой нарезке на блоки и на каком удлинении. Нитка, которая тянется без конца, – ошибка.
// Запуск: neck i|l нарезок
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../measure.hpp"
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const Matter& m = argc > 1 && argv[1][0] == 'l' ? lead : iron; const int count = argc > 2 ? atoi(argv[2]) : 5;
  constexpr float wide_ = .012f, tall = .13f, grain = .009f; constexpr double patience = 40;  // с на образец
  const unsigned dice[] = {77123, 911, 5, 111, 1234577, 31, 47, 998877};
  int broke = 0; double sum = 0;
  for (int k = 0; k < count && k < 8; k++) {
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Clutch low, high;
    b->open(m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice[k], taper); high.pace = {0, D(1e-3 * 2 * tall), 0}; b->clasp(low, {0, -1, 0}); b->clasp(high, {0, 1, 0});
    const auto start = std::chrono::steady_clock::now();
    D top = 0; bool gone = false;  // разорван, когда сила упала ниже 2 % от наибольшей (ISO 6892-1, по памяти)
    while (!gone && std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < patience) { run->go(*b, run->snapping ? 0 : 1, 100); const D f = b->pulled(1).y; top = most(top, f); gone = run->parted || f < top * D(0.02); }
    broke += gone; sum += high.moved.y / (2 * tall);
  }
  printf("порвалось %d из %d, удлинение %.1f %%\n", broke, count, sum / count * 100);
}
