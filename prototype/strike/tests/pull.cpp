// Растянуть брусок 6 × 6 × 16 см: удлинение против закона Гука, прочность против заданной, и не зависит ли она от размера блока.
// Зажим держит крайние 3 см: там связи не рвутся.
#include <cstdio>
#include <memory>
#include <cmath>
#include "../strike.hpp"
using namespace strike;
int main() {
  const double area = .0036;
  for (double size : {.024, .018, .012}) {
    double hooke = 0, pulls = 0, square = 0, spent = 0; int tries = 0, torn = 0, blocks = 0; const int runs = 8;
    for (int run = 0; run < runs; run++) {
      auto w = std::make_unique<stiff::World>(); auto s = std::make_unique<Strike>();
      w->open({1, 1, 1});
      s->stuff = w->addStuff({}); s->size = size; s->matter = {5e10, 1e7, priceOf(1.7e6, 5e10), 11};
      s->seed(77123 + run * 7919);
      const int b = w->addBox(s->stuff, {.5f, .5f, .5f}, {.03f, .08f, .03f}, {});
      s->dice(*w, b); s->raise(*w, b);
      auto& l = s->lattice;
      double up = 0, down = 0;
      for (int i = 0; i < l.blocks; i++) up += l.at[i].y > .05, down += l.at[i].y < -.05;
      const double full = 4e7;
      V t;
      for (int i = 0; i < l.blocks; i++) { l.load[i].move.y = full * area * ((l.at[i].y > .05) / up - (l.at[i].y < -.05) / down); t += cross(l.at[i], l.load[i].move); }
      for (int i = 0; i < l.blocks; i++) l.load[i].turn -= t * (1. / l.blocks);
      for (int k = 0; k < l.links; k++) if (std::abs(l.link[k].centre.y) > .05) l.link[k].strength = 1e30;
      l.settle(s->matter);
      double yy = 0, yu = 0, my = 0, mu = 0; int c = 0;
      for (int i = 0; i < l.blocks; i++) if (std::abs(l.at[i].y) < .05) { const double y = l.at[i].y, u = l.shift[i].move.y; yy += y * y; yu += y * u; my += y; mu += u; c++; }
      hooke += full * (yy - my * my / c) / (yu - my * mu / c) / runs;
      const Outcome o = s->way.run(l, s->matter);
      const double p = o.parted ? o.share * full : 0;
      pulls += p / runs; square += p * p / runs; spent += o.spent / runs; tries += s->way.tries; torn += o.torn; blocks += l.blocks;
    }
    printf("блок %2.0f мм (%4d шт): жёсткость %.1f ГПа (задано 50); порвался при %.1f ± %.1f МПа (задано 10); на трещину %.2f Дж (ровное сечение %.2f); связей %d, решений %d\n", size * 1000, blocks / runs, hooke / 1e9, pulls / 1e6, root(square - pulls * pulls) / 1e6, spent, 5.78e1 * area, torn / runs, tries / runs);
  }
}
