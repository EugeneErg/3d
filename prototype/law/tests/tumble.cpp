// Дощечка, закрученная вокруг средней оси, в полёте кувыркается (эффект Джанибекова), а момент и энергия вращения остаются. И вращается, не засыпая на лету.
#include "../../../core/include/stiff/world.hpp"
#include <cstdio>
static stiff::World w;
int main() {
  using namespace stiff; w.open({99, 99, 99}); Stuff s; s.density = 2500; Body& b = w.body[w.addBox(w.addStuff(s), {50, 50, 50}, {real(.1), real(.02), real(.05)}, {})]; b.w = {real(.05), real(.05), 10};
  const Sym3 I = inverse(b.localInverse); float most = 0, worst = 0, first = 0;
  for (int f = 0; f <= 600; f++) {
    const Vec3 l = back(b.q.matrix(), b.w); const float e = (I.xx * l.x * l.x + I.yy * l.y * l.y + I.zz * l.z * l.z) / 2; if (!f) first = e;
    most = l.z < -9 ? 1 : most; worst = max(worst, abs(e / first - 1)); w.step(1 / real(60));
  }
  printf("перевернулась %g, энергия ушла на %g %%\n", most, worst * 100);
}
