// Из чего складывается самый долгий кадр: удар, распрямление, передача кусков, мир жёстких тел.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../yard.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int argc, char** argv) {
  const D speed = argc > 1 ? atof(argv[1]) : 10; const int rounds = argc > 2 ? atoi(argv[2]) : 3;
  static stiff::World world; auto yard = std::make_unique<Yard>(world);
  const Matter row[2] = {brisk(rubber), granite}; const char* names[2] = {"резина", "гранит"};
  for (int m = 0; m < 2; m++) {
    world.open({.96f, .6f, .7f}); world.gravity.add({.48f, -6.371e6f, .35f}, 3.982e14f);
    stiff::Stuff s; s.density = row[m].density; s.friction = row[m].rubs; s.bounce = .3f; world.addStuff(s); s.bounce = .1f; s.rolling = .3f; world.addStuff(s);
    yard->clear();
    for (int k = 0; k < 2; k++) yard->add(row[m], 0, 1, {.12f, .04f, .04f}, {{k ? -.12f : .12f, .04f, 0}, .022f, .035f}, 77123 + 911 * k, k);
    for (int r = 0; r < rounds; r++) {
      for (int k = 0; k < 2; k++) { Place p; p.at = V{k ? .75f : .21f, k ? .33f : .31f, .35f} - V{k ? -.12f : .12f, .04f, 0}; yard->put(k, p, {k ? -speed : speed, 0, 0}); }
      printf("%s, бросок %d, кадры дольше 9 мс:", names[m], r + 1);
      for (int f = 0; f < 120; f++) {
        const bool was = yard->busy; const double t = now(), until = yard->clock + 1 / 60.;
        do { int steps = 10; yard->go(until, steps); } while (yard->clock < until && now() - t < 8);
        const double ms = now() - t;
        if (ms > 9) printf(" %d:%.0f%s", f, ms, was && !yard->busy ? "(отпустил)" : yard->busy ? "(удар)" : "");
      }
      { double mass = 0; int balls = 0; for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && !world.body[i].fixed) mass += 1 / world.body[i].inverseMass, balls += world.body[i].ball; printf("; ударов %d, лишней %.1f %%, частей %d и %d, рассыпалось %d, песчинок %d, масса %.3f кг\n", yard->blows, yard->extra * 100, yard->parts(0), yard->parts(1), yard->crumbled, balls, mass); }
    }
  }
}
