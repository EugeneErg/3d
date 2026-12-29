// Порядок излома: сила растёт с нуля, рвётся связь, которой хватает и напряжения, и энергии, равновесие ищется снова. Трещина до конца удара остаётся на месте: сомкнутая давит всей гранью.
// Leguillon, 2002: трещина начинается, когда выполнены оба условия. У конца готовой трещины напряжение острее, чем видит блок, там решает одна энергия (Griffith).
#pragma once
#include "lattice.hpp"
namespace strike {
struct Outcome { D first = 0, spent = 0; int torn = 0; };  // при какой доле силы порвалась первая связь, сколько Дж ушло на трещины

template <class L, int Blocks>
class Cracking {
 public:
  // Нагрузка в l – наибольшая за удар. Возвращается, когда рваться больше нечему. Порванные связи остаются в l; развести куски – дело того, кто позвал.
  Outcome run(L& l, const Matter& m) {
    Outcome o;
    l.settle(m);
    for (int k = 0; k < l.links; k++) refused[k] = false;
    mark(l);
    while (true) {
      int best = -1;
      D lowest = 1e30;
      for (int k = 0; k < l.links; k++) {
        if (!l.link[k].whole || refused[k]) continue;
        const Pair e = l.link[k].apart(l.shift, l.at);
        const D strained = strains(l, k, e, m);
        if (strained > 1) continue;
        const D need = most(strained, root(m.price * l.link[k].area / l.link[k].stored(e, m)));
        if (need < lowest) lowest = need, best = k;
      }
      if (best < 0) break;
      Link& s = l.link[best];
      const D strained = strains(l, best, s.apart(l.shift, l.at), m), before = l.work();
      for (int i = 0; i < l.blocks; i++) kept[i] = l.shift[i];
      s.whole = false;
      // Сколько энергии освободит разрыв, узнаём, порвав: по запасу самой связи видна только часть.
      l.settle(m);
      const D need = most(strained, root(m.price * s.area / most((l.work() - before) / 2, 1e-30)));
      tries++;
      if (need > 1) {
        s.whole = true; s.shut = s.stuck = false; refused[best] = true;
        for (int i = 0; i < l.blocks; i++) l.shift[i] = kept[i];
        continue;
      }
      o.torn++;
      o.spent += m.price * s.area;
      if (!o.first) o.first = need;
      for (int k = 0; k < l.links; k++) refused[k] = false;
      mark(l);
    }
    return o;
  }

  int tries = 0;

 private:
  // При какой доле силы связи хватит напряжения; больше единицы – не хватит вовсе.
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
