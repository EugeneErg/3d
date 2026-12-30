// Комната из стекла, как на странице: каждый удар закона не должен добавлять энергии. Печатает те, где прибавка больше процента от энергии броска.
// Запуск: room пара(цифры веществ) скорость как(0 торцом, 1 в бок, 2 в стены) бросков подробно(0/1)
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../yard.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const int pair = argc > 1 ? atoi(argv[1]) : 0, how = argc > 3 ? atoi(argv[3]) : 2, rounds = argc > 4 ? atoi(argv[4]) : 4; const D speed = argc > 2 ? atof(argv[2]) : 20; const bool all = argc > 5 && atoi(argv[5]);
  static stiff::World world; static Yard yard(world); const Matter row[4] = {iron, lead, brisk(rubber), granite}; const Vec3 hall{.96f, .6f, .7f};
  world.open(hall); world.gravity.add({.48f, -6.371e6f, .35f}, 3.982e14f);
  for (int sand = 0; sand < 2; sand++) for (auto& m : row) { stiff::Stuff s; s.density = m.density; s.friction = m.rubs; s.bounce = sand ? .1f : .3f; s.rolling = sand ? .3f : 0; world.addStuff(s); }
  { stiff::Stuff s; s.density = 2500; s.friction = .4f; s.bounce = .3f; world.pane = world.addStuff(s); }
  world.addBox(world.pane, {hall.x / 2, hall.y + 1, hall.z / 2}, {hall.x, 1, hall.z}, {}, true);
  for (int a = 0; a < 3; a++) for (int far = 0; far < 2; far++) { float n[3] = {}, x[3] = {}; n[a] = far ? -1 : 1; x[a] = far ? hall[a] : 0; yard.wall[yard.walls++] = {{x[0], x[1], x[2]}, {n[0], n[1], n[2]}, 7e10f / (1 - .22f * .22f), .4f}; }
  const int kind[2] = {pair / 10, pair % 10}; double mass = 0;
  for (int k = 0; k < 2; k++) yard.add(row[kind[k]], kind[k], 4 + kind[k], {.12f, .04f, .04f}, {{k ? -.12f : .12f, .04f, 0}, .022f, .035f}, 77123 + 911 * k, k), mass += row[kind[k]].density * .24 * .08 * .08;
  const double unit = mass * speed * speed / 2; double worst = 0; int hits = 0;
  for (int r = 0; r < rounds; r++) {
    for (int k = 0; k < 2; k++) {
      Place p; const V mid{k ? -.12f : .12f, .04f, 0};
      if (k && how == 1) p.turn = {}, p.turn.a[0][2] = p.turn.a[1][1] = 1, p.turn.a[2][0] = -1;
      if (how == 2) { const float c = .9848f, to = k ? .1736f : -.1736f; p.turn.a[0][0] = p.turn.a[1][1] = c; p.turn.a[0][1] = -to; p.turn.a[1][0] = to; }
      const bool away = how == 2; p.at = V{away ? (k ? .62f : .34f) : k ? .75f : .21f, k ? .33f : .31f, away ? (k ? .5f : .2f) : .35f} - p.turn * mid;
      yard.put(k, p, {(k ? -speed : speed) * (away ? -1 : 1), 0, 0});
    }
    const double end = yard.clock + 2.5; bool was = false;
    while (yard.clock < end || yard.busy) {
      int steps = 10; yard.go(yard.clock + 1 / 60., steps);
      if (was && !yard.busy) { hits++; const double more = yard.extra * yard.taken; worst = std::max(worst, more / unit); if (all || std::abs(more) > unit * .01) printf("бросок %d удар %d (%s) в %.4f: длился %.3f мс, было %.1f Дж, стало больше на %.2f\n", r + 1, yard.blows, yard.alone() ? "о стену" : "друг о друга", yard.clock, yard.told * 1e3, yard.taken, more); }
      was = yard.busy;
    }
  }
  printf("пара %02d, %.0f м/с, способ %d: ударов %d, наибольшая прибавка %.2f %% от броска\n", pair, speed, how, hits, worst * 100);
}
