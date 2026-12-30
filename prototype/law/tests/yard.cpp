// Двор: бруски сталкивают несколько раз подряд. Движение сохраняется? Форма копится? Сколько мс на кадр?
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../yard.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  setbuf(stdout, nullptr);
  const D speed = argc > 1 ? atof(argv[1]) : 10; const int way = argc > 2 ? atoi(argv[2]) : 0;
  static stiff::World world; auto yard = std::make_unique<Yard>(world);
  const Matter row[3] = {iron, lead, brisk(rubber)}; const char* names[3] = {"железо", "свинец", "резина"};
  for (int m = 0; m < 3; m++) {
    world.open({1.2f, .7f, .9f});
    if (way < 3) { const V g = way == 0 ? V{0, -1, 0} : way == 1 ? V{1, 0, 0} : V{0, 1, 0}; world.gravity.add({g.x * 6.371e6f, g.y * 6.371e6f, 0}, 3.982e14f); }
    stiff::Stuff s; s.density = row[m].density; s.friction = row[m].rubs; s.bounce = .3f; world.addStuff(s);
    yard->clear();
    for (int k = 0; k < 2; k++) yard->add(row[m], 0, 0, {.12f, .04f, .04f}, {{k ? -.12f : .12f, .04f, 0}, .022f, .035f}, k ? 991 : 77123, k);
    for (int round = 0; round < 4; round++) {
      for (int k = 0; k < 2; k++) { Place p; p.at = {k ? .85f : .35f, k ? .32f : .3f, k ? .46f : .45f}; p.at = p.at - V{0, .04f, 0}; yard->put(k, p, {k ? -speed : speed, 0, 0}); }
      const double from = yard->clock; double worst = 0, sum = 0; const int blows = yard->blows; V before, after; double first = -1;
      for (int f = 1; f <= 60; f++) {
        const auto t = std::chrono::steady_clock::now(); while (yard->clock < from + f / 60.) { int steps = 1 << 30; yard->go(from + f / 60., steps); }
        const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 1e3; worst = std::max(worst, ms); sum += ms; if (yard->blows > blows && first < 0) { first = ms; }
      }
      D longest[2]; for (int k = 0; k < 2; k++) { D a = 9, b = -9; for (int i = 0; i < yard->thing[k].body.outer; i++) { const Skin& q = yard->thing[k].body.skin[i]; const D x = yard->thing[k].body.block[q.block].place(q.at).x; a = least(a, x); b = most(b, x); } longest[k] = (b - a) * 1e3; }
      double heat = 0; for (int k = 0; k < 2; k++) heat += yard->thing[k].body.book.heat;
      const Place a = yard->where(yard->thing[0]), b = yard->where(yard->thing[1]);
      printf("%s, столкновение %d: ударов по закону %d, последний %.2f мс; длина %.1f и %.1f мм; кадр с ударом %.0f мс, худший %.0f, средний %.1f; тепло всего %.0f Дж, лишней энергии %+.1f %%%s; через секунду (%.2f %.2f %.2f) и (%.2f %.2f %.2f)\n", names[m], round + 1, yard->blows - blows, yard->told * 1e3, longest[0], longest[1], first, worst, sum / 60, heat, yard->extra * 100, !yard->whole(0) || !yard->whole(1) ? ", ПОРВАЛСЯ" : "", a.at.x, a.at.y, a.at.z, b.at.x, b.at.y, b.at.z);
    }
  }
}
