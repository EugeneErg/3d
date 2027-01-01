// Сжатие: столбик между двумя плитами с трением. Кривая, наибольшее напряжение, во что превратился, энергия.
// Запуск: squeeze какие зерно_м скорость_мм/с подробно выше(высота на ширину) трение
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../snap.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "gilr"; const float grain = argc > 2 ? atof(argv[2]) : .008f; const D pace = (argc > 3 ? atof(argv[3]) : 10) / 1000; const bool loud = argc > 4 && atoi(argv[4]); const D slim = argc > 5 ? atof(argv[5]) : 2, rubs = argc > 6 ? atof(argv[6]) : .2;
  struct { char key; const char* name; Mix m; D slower, until; } set[] = {{'g', "гранит", granite, 1000, .02}, {'i', "железо", iron, 1, .4}, {'l', "свинец", lead, 1, .4}, {'r', "резина", rubber, 1, .4}, {'w', "дерево вдоль", wood, 10, .1}, {'x', "дерево поперёк", wood, 10, .3}, {'m', "раствор", mortar, 1000, .02}, {'b', "бетон", concrete, 1000, .02}};
  setbuf(stdout, nullptr);
  constexpr float wide_ = .015f; const float tall = wide_ * slim; const double area = 4 * wide_ * wide_;
  for (auto& s : set) for (unsigned dice : {77123u, 1234577u, 998877u}) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Plate low, high;
    if (s.key == 'x') std::swap(b->along[0], b->along[1]);
    b->open(s.m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice);
    low.normal = {0, 1, 0}; low.at = {0, 0, 0}; high.normal = {0, -1, 0}; high.at = {0, 2 * tall, 0}; high.pace = pace / s.slower; low.slides = high.slides = rubs;
    b->meet(low); b->meet(high);
    double work = 0, all = 0, worst = 0, top = 0, topAt = 0, next = 0, was = 0; int frames = 0, direct = 0, stuck = 0; D share = 1;
    for (; frames < 6000; frames++) {
      const auto t = std::chrono::steady_clock::now(); const D y = high.at.y;
      run->go(*b, 1 / 60.f); direct += run->steps; stuck += run->slow.stuck;
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; worst = std::max(worst, ms); all += ms;
      double f = 0; for (int k = 0; k < b->touches; k++) if (b->touch[k].obstacle == 1) f -= b->touch[k].force.y;
      work += (f + was) / 2 * (y - high.at.y); was = f;
      const double e = 1 - high.at.y / (2 * tall);
      if (f / area > top) top = f / area, topAt = e;
      if (loud && e >= next) { printf("  %7.4f %%  %8.2f МПа%s надорвано %d\n", e * 100, f / area / 1e6, run->steps ? " рвётся" : "", b->opened); next = e < .02 && s.key == 'g' ? e + .0003 : e + .02; }
      if (run->parted || (b->cracked() && !run->snapping && f / area < top * (strchr("gmb", s.key) ? .7 : .1)) || e > s.until || !(f == f)) break;  // сломан: хрупкое – как у лабораторного пресса, прочее – упало в 10 раз
    }
    double flowed = 0; for (int k = 0; k < b->blocks; k++) flowed = std::max<double>(flowed, b->block[k].in.flowed);
    printf("%s блоков %d: наибольшее %.1f МПа при %.2f %%, кончил на %.2f %%%s, утекло до %.2f, кусков %d; работа %.2f Дж, набралось %.2f (%+.1f %%); мс на кадр %.1f, худший %.0f, прямых %d, застревал %d из %d\n", s.name, b->blocks, top / 1e6, topAt * 100, (1 - high.at.y / (2 * tall)) * 100, b->cracked() ? " сломан" : "", flowed, b->pieces(share), work, b->energy(), (b->energy() / work - 1) * 100, all / std::max(1, frames), worst, direct, stuck, frames);
  }
}
