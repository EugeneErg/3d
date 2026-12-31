// Гильотина для дерева: не вытягиваются ли щепки в иглы. Во сколько раз самый длинный блок длиннее самого длинного до опыта.
// Запуск: slice какие(w вдоль, x поперёк) нарезка...
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../show/rigs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  static Large b; static Steady run; static Cutter rig;
  auto longest = [] { D r = 0; for (int i = 0; i < b.blocks; i++) for (int a = 0; a < b.shape[i].vertices; a++) r = most(r, 2 * len(b.block[i].f() * wide(b.shape[i].vertex[a]))); return r; };
  for (const char* key = argv[1]; *key; key++) for (int k = 2; k < argc; k++) {
    b.along[0] = *key == 'x' ? V{1, 0, 0} : V{0, 1, 0};
    rig.open(b, run, wood, .02f, .004f, unsigned(atoi(argv[k])));
    const D was = longest(); D top = was;
    for (int f = 0; f < 900 && !rig.ended; f++) { for (int i = 0; i < 400 && rig.step(i ? 0 : D(1) / 60, 1); i++) {} top = most(top, longest()); }
    printf("%c %s: ход %.0f %%, вытянулся в %.2f раза\n", *key, argv[k], rig.travels() * 100, top / was);
  }
}
