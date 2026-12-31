// Гильотина для дерева: не тянутся ли щепки, не прибывает ли вещества, доходит ли нож до конца.
// Вытяжка – своя у каждого блока, а не против самого длинного: иначе маленькая щепка вытягивается вчетверо незаметно.
// Запуск: slice какие(w вдоль, x поперёк) нарезка...
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include "../show/rigs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  static Large b; static Steady run; static Cutter rig;
  for (const char* key = argv[1]; *key; key++) for (int k = 2; k < argc; k++) {
    b.along[0] = *key == 'x' ? V{1, 0, 0} : V{0, 1, 0};
    rig.open(b, run, wood, .02f, .004f, unsigned(atoi(argv[k])));
    D pulled = 1, grew = 0; const auto began = clock();
    for (int f = 0; f < 900 && !rig.ended && (clock() - began) / CLOCKS_PER_SEC < 40; f++) {
      for (int i = 0; i < 400 && rig.step(i ? 0 : D(1) / 60, 1); i++) {}
      double now = 0, was = 0;
      for (int i = 0; i < b.blocks; i++) {
        const Block& q = b.block[i]; const M3 f = q.f(); was += q.volume; now += q.volume * det(f);
        for (int a = 0; a < b.shape[i].vertices; a++) { const V r = wide(b.shape[i].vertex[a]); pulled = most(pulled, len(f * r) / len(r)); }
      }
      const D off = D(now / was - 1); grew = most(grew, off < 0 ? -off : off);
    }
    int gone = 0; for (int i = 0; i < b.blocks; i++) gone += b.block[i].gone;
    printf("%c %s: ход %.0f %%, вытяжка %.2f, объём ушёл на %.1f %%, вышло из счёта %d из %d, %s\n", *key, argv[k], rig.travels() * 100, pulled, grew * 100, gone, b.blocks, rig.ended ? "до конца" : "ЗАВЯЗ");
  }
}
