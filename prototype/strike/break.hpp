// Порядок излома: от трещины к трещине. Между ними тело – пружина, и всё пропорционально тому, насколько продвинулся ударивший, поэтому следующая трещина находится сразу, без мелких шагов.
// Порвалось – тело мягче, сила упала, ударивший идёт дальше, пока не истратит энергию. Трещина до конца удара остаётся на месте: сомкнутая давит всей гранью.
// Leguillon, 2002: трещина начинается, когда хватает и напряжения, и энергии. У конца готовой трещины напряжение острее, чем видит блок, там решает одна энергия (Griffith).
#pragma once
#include "lattice.hpp"
namespace strike {
struct Outcome { D peak = 0, reached = 0, spent = 0, work = 0, stored = 0; int torn = 0; };  // наибольшая сила, Н; насколько продвинулся ударивший, м; Дж на трещины; Дж, что ударивший отдал сверх общего движения; сколько из них осталось в упругости и разлёте кусков

template <class L, int Blocks>
class Cracking {
 public:
  // energy – сколько Дж сближения есть у удара, heft – приведённая масса, кг. Ответ в l – на метр пути ударившего. Порванные связи остаются в l; развести куски – дело того, кто позвал.
  Outcome run(L& l, const Matter& m, D energy, D heft) {
    Outcome o;
    if (heft > 0) for (int k = 0; k < 4; k++) l.settle(m), last(l, heft);
    l.settle(m);
    const D whole = l.work() - l.carried();  // как упиралось целое тело
    D gone = 0;  // отдано к последней трещине сверх общего движения, Дж: складывается по пути, поэтому смена длительности удара прошлого не переписывает
    for (int k = 0; k < l.links; k++) refused[k] = false;
    mark(l);
    while (true) {
      // Где энергия кончится, если больше ничего не порвётся.
      const D rate = l.work(), felt = rate - l.carried(), left = energy - gone + felt * o.reached * o.reached / 2;
      if (felt < 1e-3 * whole) break;  // упираться больше не во что: дальше летят куски
      const D far = root(2 * most(left, 0) / felt);
      if (l.force() * most(o.reached, 0) > o.peak) o.peak = l.force() * o.reached;
      int best = -1;
      D lowest = 1e30;
      for (int k = 0; k < l.links; k++) {
        if (!l.link[k].whole || refused[k]) continue;
        const Pair e = l.link[k].apart(l.shift, l.at);
        const D strained = strains(l, k, e, m);
        if (strained > far) continue;
        const D need = most(strained, root(m.price * l.link[k].area / l.link[k].stored(e, m)));
        if (need < lowest) lowest = need, best = k;
      }
      if (best < 0) {
        if (far > o.reached) gone += felt * (far * far - o.reached * o.reached) / 2, o.reached = far;
        o.peak = most(o.peak, l.force() * o.reached);
        break;
      }
      Link& s = l.link[best];
      const D strained = strains(l, best, s.apart(l.shift, l.at), m);
      for (int i = 0; i < l.blocks; i++) kept[i] = l.shift[i];
      s.whole = false;
      // Сколько энергии освободит разрыв, узнаём, порвав: по запасу самой связи видна только часть.
      const bool found = l.settle(m);
      const D need = most(strained, root(m.price * s.area / most((rate - l.work()) / 2, 1e-30)));
      tries++;
      if (!found || need > far) {
        s.mend(); refused[best] = true;
        for (int i = 0; i < l.blocks; i++) l.shift[i] = kept[i];
        continue;
      }
      if (need > o.reached) {
        gone += felt * (need * need - o.reached * o.reached) / 2, o.reached = need;
      }
      o.torn++;
      o.spent += m.price * s.area;
      if (heft > 0) {
        const D lag = l.lag;
        for (int i = 0; i < l.blocks; i++) kept[i] = l.shift[i];
        last(l, heft);
        if (!l.settle(m)) { l.lag = lag; for (int i = 0; i < l.blocks; i++) l.shift[i] = kept[i]; l.settle(m); }
      }
      for (int k = 0; k < l.links; k++) refused[k] = false;
      mark(l);
    }
    o.work = gone;
    o.stored = (l.work() - l.carried()) * o.reached * o.reached / 2;
    return o;
  }

  int tries = 0;

 private:
  // Удар длится полпериода качания на той жёсткости, что осталась; к его вершине свободное тело сдвигается на F t² (1/2π – 1/π²) / m.
  static void last(L& l, D heft) {
    const D firm = l.work() - l.carried();
    if (firm > 0) l.lag = heft / firm * (3.14159265359 / 2 - 1);
  }
  // На каком пути ударившего связи хватит напряжения.
  D strains(const L& l, int k, const Pair& e, const Matter& m) const {
    const D pull = l.link[k].tension(e, m);
    return pull <= 0 ? D(1e30) : tip[k] ? D(0) : l.link[k].strength / pull;
  }
  // Конец трещины – связь, у которой общее ребро с порванной: a и b порваны, c сосед обоих, значит a–c и b–c.
  void mark(const L& l) {
    for (int k = 0; k < l.links; k++) tip[k] = false;
    for (int t = 0; t < l.links; t++) {
      if (l.link[t].whole) continue;
      const int a = l.link[t].a, b = l.link[t].b;
      for (int i = 0; i < l.blocks; i++) seen[i] = 0;
      for (int k = 0; k < l.links; k++) {
        const Link& s = l.link[k];
        if (s.a == a || s.b == a) seen[s.a + s.b - a] |= 1;
        if (s.a == b || s.b == b) seen[s.a + s.b - b] |= 2;
      }
      for (int k = 0; k < l.links; k++) {
        const Link& s = l.link[k];
        const int c = s.a == a || s.a == b ? s.b : s.b == a || s.b == b ? s.a : -1;
        if (c >= 0 && seen[c] == 3) tip[k] = true;
      }
    }
  }
  bool tip[Blocks * 10], refused[Blocks * 10];
  char seen[Blocks];
  Pair kept[Blocks];
};
}
