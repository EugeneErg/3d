// Растяжение: брусок 24×24×160 мм тянут за торцы. Кривая, наибольшее напряжение, удлинение на 5,65√S, сужение, энергия.
// Запуск: pull какие зерно_м скорость_мм/с шаг_мс подробно куда(0 вверх, 1 вбок)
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
  const char* only = argc > 1 ? argv[1] : "ilgr"; const float grain = argc > 2 ? atof(argv[2]) : .008f; const D pace = (argc > 3 ? atof(argv[3]) : 20) / 1000, dt = (argc > 4 ? atof(argv[4]) : 16.667) / 1000; const bool loud = argc > 5 && atoi(argv[5]);
  struct { char key; const char* name; Mix m; } set[] = {{'i', "железо", iron}, {'l', "свинец", lead}, {'g', "гранит", granite}, {'r', "резина", rubber}, {'w', "дерево вдоль", wood}, {'x', "дерево поперёк", wood}, {'m', "раствор", mortar}, {'b', "бетон", concrete}};
  setbuf(stdout, nullptr);
  for (auto& s : set) for (unsigned dice : {77123u, 1234577u, 998877u}) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Clutch low, high;
    constexpr float wide_ = .012f, tall = .08f;
    if (s.key == 'x') std::swap(b->along[0], b->along[1]);
    b->open(s.m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice, taper);
    // Хрупкое рвётся на долях миллиметра: тянем медленнее, чтобы увидеть подъём.
    const D slow = strchr("gmb", s.key) ? pace / 1000 : s.key == 'w' || s.key == 'x' ? pace / 50 : s.key == 'r' ? pace * 5 : pace;
    high.pace = {0, slow, 0}; b->clasp(low, {0, -1, 0}); b->clasp(high, {0, 1, 0});
    double work = 0, all = 0, worst = 0, top = 0, topAt = 0, next = 0; int frames = 0, direct = 0, stuck = 0; const double area = 4 * wide_ * wide_; bool gone = false;
    D share = 1; double was = 0;
    for (; frames < 6000 && !gone; frames++) {
      const auto t = std::chrono::steady_clock::now();
      const double before = b->time; const D y = high.moved.y;
      run->go(*b, dt); direct += run->steps; stuck += run->slow.stuck;
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; worst = std::max(worst, ms); all += ms;
      const double f = b->pulled(1).y; work += (f + was) / 2 * (high.moved.y - y); was = f; (void)before;
      const double e = high.moved.y / (2 * tall);
      if (f / area > top) top = f / area, topAt = e;
      if (loud && e >= next) { printf("  %6.3f %%  %8.2f МПа%s\n", e * 100, f / area / 1e6, run->steps ? "  рвётся" : ""); next = e < .02 && s.key != 'r' ? e * 1.4 + 1e-5 : e + (s.key == 'r' ? .5 : .02); }
      gone = run->parted || f / area < top * 0.02;  // образец считают разорванным, когда сила упала ниже 2 % от наибольшей (ISO 6892-1, по памяти)
    }
    // Сужение – по самому тонкому сечению: площадь блока поперёк тяги; удлинение – что осталось после разрыва.
    const double thin = narrow(*b, {0, 1, 0}); double flowed = 0; for (int k = 0; k < b->blocks; k++) { flowed = std::max<double>(flowed, b->block[k].in.flowed); }
    const double left = b->energy();
    printf("%s блоков %d: наибольшее %.1f МПа при %.2f %%, разрыв при %.1f %%%s, сужение %.0f %%, утекло до %.2f, кусков %d; работа %.2f Дж, набралось %.2f (%+.1f %%); мс на кадр %.1f, худший %.0f, прямых шагов %d, застревал %d\n", s.name, b->blocks, top / 1e6, topAt * 100, high.moved.y / (2 * tall) * 100, gone ? "" : " НЕТ", (1 - thin) * 100, flowed, b->pieces(share), work, left, (left / work - 1) * 100, all / frames, worst, direct, stuck);
  }
}
