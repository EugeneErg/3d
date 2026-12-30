// Два бруска 8×8×24 см навстречу друг другу: крупный шаг против прямого. Движение, энергия, отскок, укорочение.
// Запуск: crash какие скорость_каждого шаг_мкс прямой(0/1) боком_см
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../slow.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "ilr"; const D speed = argc > 2 ? atof(argv[2]) : 10, step = (argc > 3 ? atof(argv[3]) : 50) * 1e-6; const bool straight = argc > 4 && atoi(argv[4]); const D aside = argc > 5 ? atof(argv[5]) / 100 : .02;
  struct { char key; const char* name; Matter m; } set[] = {{'i', "железо", iron}, {'l', "свинец", lead}, {'r', "резина", brisk(rubber)}};
  setbuf(stdout, nullptr);
  for (auto& s : set) {
    if (!strchr(only, s.key)) continue;
    auto a = std::make_unique<Large>(), b = std::make_unique<Large>(); auto slow = std::make_unique<Slow>(); auto meet = std::make_unique<Meeting>();
    const Vec3 half{.12f, .04f, .04f};
    a->open(s.m, half, {{.12f, .04f, 0}, .022f, .035f}, 77123); b->open(s.m, half, {{-.12f, .04f, 0}, .022f, .035f}, 991);
    Place pa, pb; pa.at = {-.1201f, 0, 0}; pb.at = {.1201f, aside, aside};
    meet->open(*a, pa, *b, pb);
    for (int k = 0; k < a->blocks; k++) a->block[k].v = {speed, 0, 0};
    for (int k = 0; k < b->blocks; k++) b->block[k].v = {-speed, 0, 0};
    const double was = a->energy() + b->energy(); double worst = -1e9, lowest = 1e9, calm = 0, longest = 0; int n = 0, tried = 0, parts = 0; D left = 0; bool broke = false;
    const double quiet = 4 * .24 / std::sqrt(s.m.shear / s.m.density) / 2;
    const auto t = std::chrono::steady_clock::now(); double last = 0;
    while (a->time < .05 && calm < quiet) {
      const auto f = std::chrono::steady_clock::now();
      if (straight) { a->forces(0); b->forces(0); a->dt = b->dt = least(a->dt, b->dt); meet->press(a->dt); a->go(); b->go(); }
      else { Body* both[2] = {a.get(), b.get()}; if (!(slow->step(both, 2, *meet, step) > 0)) { printf("  застрял на %.3f мс\n", a->time * 1e3); break; } tried += slow->tried; parts += slow->parts; left = most(left, slow->left); broke |= slow->broke; }
      longest = std::max(longest, std::chrono::duration<double>(std::chrono::steady_clock::now() - f).count() * 1e3);
      n++;
      if (meet->grips) calm = 0, last = a->time; else calm += a->time - last, last = a->time;
      const double e = a->energy() + b->energy(); if (n % 8 == 0 || !straight) worst = std::max(worst, e - was), lowest = std::min(lowest, e - was);
    }
    const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3;
    V p; D mass = 0, va = 0; for (int e = 0; e < 2; e++) { Body& q = e ? *b : *a; for (int k = 0; k < q.blocks; k++) { p += q.block[k].v * q.block[k].mass; if (!e) va += q.block[k].v.x * q.block[k].mass, mass += q.block[k].mass; } }
    // Укорочение: насколько сблизились концы бруска вдоль длины.
    D near = 9, far = -9; for (int k = 0; k < a->outer; k++) { const D x = a->block[a->skin[k].block].place(a->skin[k].at).x; near = least(near, x); far = most(far, x); }
    double heat = a->book.heat + b->book.heat, rub = a->book.rubbed + b->book.rubbed;
    printf("%-7s блоков %d+%d, %s: шагов %d (частей %d), касались до %.2f мс | скорость после %.2f м/с, движение %.4f из %.1f кг·м/с, длина %.1f мм | тепло %.0f, трение %.0f из %.0f Дж; энергия %+.1f..%+.1f %% | счёт %.0f мс, шаг до %.1f мс, проб %d, остаток %.4f%s\n", s.name, a->blocks, b->blocks, straight ? "прямой" : "крупный", n, parts, (a->time - calm) * 1e3, va / mass, len(p), mass * speed, (far - near) * 1e3, heat, rub, was, 100 * lowest / was, 100 * worst / was, ms, longest, tried, left, broke ? " рвался" : "");
  }
}
