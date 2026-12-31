// Гильотина: брусок зажат между опорой и прижимом, нож едет вниз мимо края опоры. Сила, путь, энергия.
// Запуск: shear какие зерно_м скорость_мм/с подробно полуглубина_м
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
  const char* only = argc > 1 ? argv[1] : "gilr"; const float grain = argc > 2 ? atof(argv[2]) : .005f; const D pace = (argc > 3 ? atof(argv[3]) : 20) / 1000; const bool loud = argc > 4 && atoi(argv[4]);
  struct { char key; const char* name; Matter m; } set[] = {{'g', "гранит", granite}, {'i', "сталь", iron}, {'l', "свинец", lead}, {'r', "резина", rubber}};
  setbuf(stdout, nullptr);
  constexpr float half = .01f, reach = .04f; const float deep_ = argc > 5 ? atof(argv[5]) : .005f; constexpr D gap = .0012f;  // зазор: 6 % толщины
  for (auto& s : set) for (unsigned dice : {77123u, 1234577u}) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Large>(); auto run = std::make_unique<Steady>(); Blade die, knife, hold;
    b->open(s.m, {reach, half, deep_}, {{float(gap / 2), 0, 0}, grain, .012f, {1, 0, 0}}, dice);
    die.at = {0, 0, 0}; die.face = {0, 1, 0}; die.side = {1, 0, 0}; die.slides = .6f;
    knife.at = {gap, 2 * half, 0}; knife.face = {0, -1, 0}; knife.side = {-1, 0, 0}; knife.pace = {0, -pace, 0};
    hold.at = {-.002f, 2 * half, 0}; hold.face = {0, -1, 0}; hold.side = {1, 0, 0}; hold.slides = .6f;
    b->meet(hold); b->meet(knife); b->meet(die);
    Plate cheek[2]; for (int k = 0; k < 2; k++) cheek[k].normal = {0, 0, k ? D(-1) : D(1)}, cheek[k].at = {0, 0, k ? D(deep_) : -D(deep_)}, cheek[k].slides = 0, b->meet(cheek[k]);  // ломтик широкой плиты: вбок ему некуда
    double work = 0, was = 0, top = 0, at = 0, all = 0, worst = 0, next = 0, tear = 0; int f = 0; const double area = 4 * half * deep_; long direct = 0; int stuck = 0;
    const auto start = std::chrono::steady_clock::now();
    for (; f < 3000; f++) {
      const auto t = std::chrono::steady_clock::now(); 
      do {  // работу ножа считаем часто: пока рвётся, сила звенит
        const D from = knife.at.y; run->go(*b, run->snapping ? 0 : 1 / 60.f, 1); direct += run->steps; stuck += run->slow.stuck;
        double F = 0; if (!run->lived) F = was; else for (int k = 0; k < b->touches; k++) if (b->touch[k].obstacle == 1) F -= b->touch[k].force.y;  // не нашлось равновесия – силе верить нечему
        work += (F + was) / 2 * (from - knife.at.y); was = F;
      } while (run->snapping && !run->parted);
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; all += ms; worst = std::max(worst, ms);
      const double F = was;
      const double deep = (2 * half - knife.at.y) / (2 * half);
      if (F / area > top) top = F / area, at = deep;
      if (!tear && b->cracked()) tear = deep;
      if (loud && deep >= next) { D sh; printf("  %5.1f %% %7.2f МПа, прямых %d, надорвано %d, кусков %d, %.0f мс, лишней %.2f из %.1f Дж\n", deep * 100, F / area / 1e6, run->steps, b->opened, b->pieces(sh), ms, b->energy() - work, work); next = deep + .03; }
      if (run->parted || deep > 1.1 || !(F == F) || (b->cracked() && !run->snapping && F / area < top / 10)) break;
      if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() > 60) { printf("  дольше минуты\n"); break; }
    }
    double kin = 0; for (int k = 0; k < b->blocks; k++) kin += b->block[k].moving(); D share;
    printf("%s блоков %d: наибольшее %.1f МПа на %.0f %% толщины, надрыв на %.0f %%, кончил на %.0f %%%s, кусков %d; работа %.1f Дж, набралось %.1f (%+.1f %%); мс на кадр %.1f, худший %.0f, прямых %ld, застревал %d\n", s.name, b->blocks, top / 1e6, at * 100, tear * 100, (2 * half - knife.at.y) / (2 * half) * 100, run->parted ? " разошёлся" : "", b->pieces(share), work, b->energy(), (b->energy() / work - 1) * 100, all / (f + 1), worst, direct, stuck);
  }
}
