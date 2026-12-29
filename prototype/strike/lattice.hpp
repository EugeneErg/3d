// Блоки, соединённые связями, и их равновесие под нагрузкой. Не знает, как называется вещество и почему связь порвалась.
#pragma once
#include "link.hpp"
namespace strike {
// То, что давит на тело: оно само идёт вперёд и упирается, поэтому сила падает, если тело поддалось. Тянуть не может.
struct Push {
  int block;
  V where, way;    // куда давит
  D hold, comes;   // Н/м; насколько продвинулось бы, не будь тела, м
  bool on = true;
  D force(const Pair* u, const V* at) const { return hold * (comes - dot(u[block].move + cross(u[block].turn, where - at[block]), way)); }
};
template <int Blocks, int Links>
class Lattice {
 public:
  int blocks = 0, links = 0;
  V at[Blocks];
  Pair shift[Blocks];
  Push push[512];
  int pushes = 0;
  // Сопротивление блока разгону за время удара: сила на метр и момент на радиан. Отделившийся кусок поэтому летит, а не проваливается.
  D heavy[Blocks], swings[Blocks];
  Link link[Links];
  int rounds = 0;  // сколько шагов поиска ушло всего

  void clear() { blocks = links = rounds = pushes = 0; }
  int add(V where) { at[blocks] = where; shift[blocks] = {}; heavy[blocks] = swings[blocks] = 0; return blocks++; }

  // Равновесие. Сомкнутые трещины давят, разомкнутые нет: какие сомкнуты, выясняется по дороге.
  void settle(const Matter& m) {
    for (int pass = 0; pass < 12; pass++) {
      search(m);
      bool changed = false;
      for (int k = 0; k < links; k++) if (!link[k].whole) changed |= link[k].meet(link[k].apart(shift, at), m);
      for (int k = 0; k < pushes; k++) { const bool on = push[k].force(shift, at) > 0; changed |= on != push[k].on; push[k].on = on; }
      if (!changed) break;
    }
  }
  // Насколько упала бы вся запасённая энергия, поддайся тело: разность двух таких чисел – то, что освободил разрыв.
  D work() const { D w = 0; for (int k = 0; k < pushes; k++) if (push[k].on) w += push[k].hold * push[k].comes * (push[k].comes - push[k].force(shift, at) / push[k].hold); return w; }

 private:
  // Сопряжённые направления (Hestenes и Stiefel, 1952), от прежнего ответа.
  void search(const Matter& m) {
    prepare(m);
    for (int i = 0; i < blocks; i++) load[i] = {};
    for (int k = 0; k < pushes; k++) if (push[k].on) { const Push& f = push[k]; const V by = f.way * (f.hold * f.comes); load[f.block].move += by; load[f.block].turn += cross(f.where - at[f.block], by); }
    multiply(shift, m);
    D size = 0, rr = 0;
    for (int i = 0; i < blocks; i++) {
      r[i] = {load[i].move - q[i].move, load[i].turn - q[i].turn};
      z[i] = ease(i, r[i]); p[i] = z[i];
      rr += dot(r[i], z[i]);
      size += dot(load[i], ease(i, load[i]));
    }
    for (int k = 0; k < 4000 && rr > size * 1e-10; k++, rounds++) {
      multiply(p, m);
      D pq = 0;
      for (int i = 0; i < blocks; i++) pq += dot(p[i], q[i]);
      if (pq <= 0) break;
      const D s = rr / pq;
      D next = 0;
      for (int i = 0; i < blocks; i++) {
        shift[i].move += p[i].move * s; shift[i].turn += p[i].turn * s;
        r[i].move -= q[i].move * s; r[i].turn -= q[i].turn * s;
        z[i] = ease(i, r[i]);
        next += dot(r[i], z[i]);
      }
      const D b = next / rr;
      rr = next;
      for (int i = 0; i < blocks; i++) p[i] = {z[i].move + p[i].move * b, z[i].turn + p[i].turn * b};
    }
  }
  void multiply(const Pair* x, const Matter& m) {
    for (int i = 0; i < blocks; i++) q[i] = {x[i].move * heavy[i], x[i].turn * swings[i]};
    for (int k = 0; k < pushes; k++) if (push[k].on) {
      const Push& f = push[k];
      const V arm = f.where - at[f.block], by = f.way * (f.hold * dot(x[f.block].move + cross(x[f.block].turn, arm), f.way));
      q[f.block].move += by; q[f.block].turn += cross(arm, by);
    }
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      if (!l.whole && !l.shut) continue;
      const Pair f = l.answer(l.apart(x, at), m);
      q[l.b].move += f.move; q[l.b].turn += f.turn + cross(l.centre - at[l.b], f.move);
      q[l.a].move -= f.move; q[l.a].turn -= f.turn + cross(l.centre - at[l.a], f.move);
    }
  }
  void prepare(const Matter& m) {
    for (int i = 0; i < blocks; i++) stiff[i] = heavy[i], turns[i] = swings[i];
    for (int k = 0; k < pushes; k++) if (push[k].on) { const V arm = push[k].where - at[push[k].block]; stiff[push[k].block] += push[k].hold / 3; turns[push[k].block] += push[k].hold * dot(arm, arm) / 3; }
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      if (!l.whole && !l.shut) continue;
      const D h = l.hold(m) * (l.whole ? 1 : D(1) / 3);
      const int ends[2] = {l.a, l.b};
      for (int e : ends) { const V d = l.centre - at[e]; stiff[e] += h; turns[e] += h * (l.bent() * 4 / 3 + dot(d, d) * 2 / 3); }
    }
  }
  Pair ease(int i, const Pair& f) const { return {f.move * (stiff[i] > 0 ? 1 / stiff[i] : 0), f.turn * (turns[i] > 0 ? 1 / turns[i] : 0)}; }
  Pair load[Blocks], r[Blocks], z[Blocks], p[Blocks], q[Blocks];
  D stiff[Blocks], turns[Blocks];
};
}
