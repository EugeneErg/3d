// Пресс: куб 10 см сминается плитой. Крупный шаг против прямого; сила – против формулы для сжатия без трения и с ним.
// Запуск: press какие зерно скорость_см/с сжать_доля шаг_мс прямой(0/1)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../measure.hpp"
#include "../slow.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "ilr"; const float grain = argc > 2 ? atof(argv[2]) : .02f; const D pace = (argc > 3 ? atof(argv[3]) : 2) / 100, far = argc > 4 ? atof(argv[4]) : .3; const D dt = (argc > 5 ? atof(argv[5]) : 16.667) / 1000; const bool straight = argc > 6 && atoi(argv[6]);
  struct { char key; const char* name; Matter m; } set[] = {{'i', "железо", iron}, {'c', "железо 1000", at(iron, 1273)}, {'l', "свинец", lead}, {'r', "резина", rubber}};
  setbuf(stdout, nullptr);
  for (auto& s : set) {
    if (!strchr(only, s.key)) continue;
    auto b = std::make_unique<Body>(); auto slow = std::make_unique<Slow>(); Floor floor; Plate plate;
    b->open(s.m, {.05f, .05f, .05f}, {{0, .05f, 0}, grain, grain}, 77123);
    plate.height = .1f; plate.pace = pace; b->meet(floor); b->meet(plate);
    printf("%s, блоков %d\n", s.name, b->blocks);
    double worst = 0, all = 0; int parts = 0, steps = 0, took = 0, tried = 0; double next = 0; D left = 0; bool broke = false;
    while (plate.height > .1 * (1 - far)) {
      const auto t = std::chrono::steady_clock::now();
      if (straight) b->step(); else { slow->step(*b, dt); took += slow->took; parts += slow->parts; tried += slow->tried; left = most(left, slow->left); broke |= slow->broke; }
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3;
      worst = std::max(worst, ms); all += ms; steps++;
      const double e = 1 - plate.height / .1;
      if (e >= next) {
        next += far / 6;
        D force = 0; for (int k = 0; k < b->touches; k++) if (b->touch[k].obstacle == 1) force -= b->touch[k].force.y;
        // Без трения: площадь растёт, как объём велит; напряжение – предел (металл) или G(1/λ – λ²) (резина).
        const double l = 1 - e, area = .01 / l, plain = s.key == 'r' ? s.m.shear * (1 / (l * l) - l) * .01 : std::min<double>(worked(s.m, -std::log(l)), 3 * s.m.shear * e) * area;
        printf("  сжато %4.1f %%  сила %8.1f кН  без трения %8.1f  отношение %.2f%s\n", e * 100, force / 1e3, plain / 1e3, force / plain, slow->broke ? "  рвётся" : "");
      }
    }
    if (!straight) {  // подержать и отпустить: плита вверх, куб стоит на полу
      plate.pace = 0; for (int i = 0; i < 100; i++) slow->step(*b, dt);
      plate.pace = -.1f; double w = 0, sum = 0; int p = 0; const int n = 120;
      for (int i = 0; i < n; i++) { const auto t = std::chrono::steady_clock::now(); slow->step(*b, dt); const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; w = std::max(w, ms); sum += ms; p += slow->parts; }
      printf("  отпустили: высота %.1f мм%s; мс на шаг %.2f, худший %.1f, частей %d на %d\n", height(*b) * 1e3, slow->idle ? ", стоит" : "", sum / n, w, p, n);
      // И прижать снова: прежнее смятие должно остаться, сила – продолжиться с него.
      plate.pace = pace; const D goal = .1f * (1 - far) * .95f; double worse = 0; int stalls = 0;
      while (plate.height > goal) { const auto t = std::chrono::steady_clock::now(); slow->step(*b, dt); worse = std::max(worse, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3); if (slow->stuck && ++stalls > 20) break; }
      D force = 0; for (int k = 0; k < b->touches; k++) if (b->touch[k].obstacle == 1) force -= b->touch[k].force.y;
      printf("  прижали снова до %.1f мм: сила %.1f кН, худший шаг %.1f мс%s\n", plate.height * 1e3, force / 1e3, worse, stalls ? ", ЗАСТРЕВАЛ" : "");
    }
    printf("  шагов %d (частей %d), поправок на шаг %.1f, проб на шаг %.0f; мс на шаг: средний %.1f, худший %.1f; остаток до %.4f%s\n", steps, parts, double(took) / steps, double(tried) / steps, all / steps, worst, left, broke ? "; рвался" : "");
  }
}
