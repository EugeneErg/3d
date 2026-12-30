// Столб на полу и стальной шар 33 кг, 11 м/с – сцена «Удар» со старой страницы, на нынешнем законе.
// Запуск: pillar какие мельче_м нарезок высота_м скорость
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../stuffs.hpp"
#include "../yard.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : "gckilr"; const float fine = argc > 2 ? atof(argv[2]) : .035f; const int dices = argc > 3 ? atoi(argv[3]) : 2; const float high = argc > 4 ? atof(argv[4]) : .32f, speed = argc > 5 ? atof(argv[5]) : 11;
  struct { char key; const char* name; Matter m; } set[] = {{'g', "гранит", granite}, {'c', "лёд", ice}, {'k', "стекло", glass}, {'i', "сталь", iron}, {'l', "свинец", lead}, {'r', "резина", brisk(rubber)}};
  setbuf(stdout, nullptr);
  static stiff::World world; static Yard yard{world};
  for (auto& s : set) for (int n = 0; n < dices; n++) if (strchr(only, s.key)) {
    world.open({2, 1.4f, 1}); world.gravity.add({1, -6.371e6f, .5f}, 3.982e14f); yard.clear();
    for (int sand = 0; sand < 2; sand++) { stiff::Stuff q; q.density = s.m.density; q.friction = s.m.rubs; q.bounce = sand ? .1f : .3f; q.rolling = sand ? .3f : 0; world.addStuff(q); }
    { stiff::Stuff q; q.density = iron.density; q.friction = iron.rubs; q.bounce = .3f; world.addStuff(q); }
    yard.wall[yard.walls++] = {{0, 0, 0}, {0, 1, 0}, 7.3e10f, .4f};
    const Vec3 half{.09f, .32f, .12f};
    yard.add(s.m, 0, 1, half, {{0, 0, 0}, .1f, .1f}, 77123u + 7919u * n, 0); yard.put(0, {one(), {1, 0, .5f}}, {});
    yard.fling(2, {1, high, .5f + .12f + .1f + .1f}, .1f, {0, 0, -speed}, fine);
    double ms = 0, worst = 0, ball = 0; int steps = 0, frames = 0, began = 0; double gained = 0; int seen = 0;
    for (double t = 0; t < 1.5; t += 1 / 60.) {
      const auto from = std::chrono::steady_clock::now();
      while (yard.clock < t) { int left = 1 << 20; yard.go(t, left); steps += (1 << 20) - left; }
      if (yard.blows && !began) began = yard.thing[0].body.blocks;
      const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count() * 1e3; ms += d; worst = std::max(worst, d); frames++;
    }
    int big = 0, blocks = 0; for (int k = 0; k < yard.things; k++) if (yard.thing[k].alive) big = std::max(big, yard.thing[k].body.blocks), blocks += yard.thing[k].body.blocks;
    D far = 0; if (yard.things) for (int k = 0; k < yard.things; k++) if (const Body& b = yard.thing[k].body; yard.thing[k].alive) for (int i = 0; i < b.outer; i++) { const Skin& q = b.skin[i]; far = most(far, len(b.block[q.block].place(q.at) - b.block[q.block].rest - q.at)); }
    if (yard.shot[0].id >= 0) ball = length(world.body[yard.shot[0].id].v);
    printf("%s (блоков %d): ударов %d, частей %d (тел %d, обломков %d, в песок %d), в самом большом блоков %d; смято до %.1f мм; удар %.2f мс; лишней %.1f %%; счёт %.0f мс, шагов %d, худший кадр %.0f; шар в конце %.1f м/с\n", s.name, began, yard.blows, yard.parts(0), yard.things, yard.parts(0) - [] { int c = 0; for (int k = 0; k < yard.things; k++) c += yard.thing[k].alive; return c; }(), yard.crumbled, big, far * 1e3, yard.told * 1e3, yard.extra * 100, ms, steps, worst, ball);
  }
}
