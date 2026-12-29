// Блоки, соединённые связями, и их равновесие под нагрузкой. Не знает, как называется вещество и почему связь порвалась.
#pragma once
#include "link.hpp"
namespace strike {
// То, что давит на тело: оно само идёт вперёд и упирается, поэтому сила падает, если тело поддалось. Тянуть не может.
struct Push {
  int block;
  V where, way;    // куда давит
  D hold, comes;   // Н/м; насколько продвинулось само, м; стоячая опора – 0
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
  // Сопротивление блока разгону: кг / lag и кг м² / lag, где lag – с²: во сколько раз сдвиг за удар меньше ускорения. Отделившийся кусок поэтому летит, а не проваливается.
  D mass[Blocks], swings[Blocks], lag = 1;
  Link link[Links];
  int rounds = 0, stalls = 0; D all = 0;  // сколько шагов поиска ушло всего; сколько раз не выяснилось, какие трещины сомкнуты

  void clear() { blocks = links = rounds = pushes = 0; }
  int add(V where) { at[blocks] = where; shift[blocks] = {}; mass[blocks] = swings[blocks] = 0; return blocks++; }

  // Равновесие. Сомкнутые трещины давят, разомкнутые нет: какие сомкнуты, выясняется по дороге.
  // Ложь – не выяснилось: ответу верить нельзя.
  bool settle(const Matter& m) {
    for (int pass = 0; pass < 40; pass++) {
      search(m);
      D wrong = 0;
      for (int k = 0; k < links; k++) if (!link[k].whole) wrong += link[k].meet(link[k].apart(shift, at), m);
      for (int k = 0; k < pushes; k++) { const D f = push[k].force(shift, at); if ((f > 0) != push[k].on) wrong += __builtin_fabs(f); push[k].on = f > 0; }
      if (wrong <= 0.01 * force()) return true;
    }
    stalls++;
    return false;
  }
  // Сила, помноженная на путь того, что давит: при постоянной жёсткости – удвоенная работа.
  D work() const { D w = 0; for (int k = 0; k < pushes; k++) if (push[k].on) w += push[k].force(shift, at) * push[k].comes; return w; }
  D force() const { D f = 0; for (int k = 0; k < pushes; k++) if (push[k].on && push[k].comes > 0) f += push[k].force(shift, at); return f; }
  // Та её часть, что ушла на движение тела целиком: она никого не ломает.
  D carried() const {
    D all = 0;
    V c, moves, turns_;
    for (int i = 0; i < blocks; i++) all += mass[i], c += at[i] * mass[i], moves += shift[i].move * mass[i];
    if (all <= 0) return 0;
    c = c * (1 / all);
    D xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
    for (int i = 0; i < blocks; i++) {
      const V d = at[i] - c;
      turns_ += cross(d, shift[i].move) * mass[i] + shift[i].turn * swings[i];
      xx += mass[i] * (d.y * d.y + d.z * d.z) + swings[i]; yy += mass[i] * (d.x * d.x + d.z * d.z) + swings[i]; zz += mass[i] * (d.x * d.x + d.y * d.y) + swings[i];
      xy -= mass[i] * d.x * d.y; xz -= mass[i] * d.x * d.z; yz -= mass[i] * d.y * d.z;
    }
    const D a = yy * zz - yz * yz, b = xz * yz - xy * zz, e = xy * yz - xz * yy, det = xx * a + xy * b + xz * e;
    const V l = turns_, w = {(a * l.x + b * l.y + e * l.z) / det, (b * l.x + (xx * zz - xz * xz) * l.y + (xy * xz - xx * yz) * l.z) / det, (e * l.x + (xy * xz - xx * yz) * l.y + (xx * yy - xy * xy) * l.z) / det};
    return (dot(moves, moves) / all + dot(l, w)) / lag;
  }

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
    for (int k = 0; k < 4000 && rr > size * 1e-8; k++, rounds++, all++) {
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
    for (int i = 0; i < blocks; i++) q[i] = {x[i].move * (mass[i] / lag), x[i].turn * (swings[i] / lag)};
    for (int k = 0; k < pushes; k++) if (push[k].on) {
      const Push& f = push[k];
      const V arm = f.where - at[f.block], by = f.way * (f.hold * dot(x[f.block].move + cross(x[f.block].turn, arm), f.way));
      q[f.block].move += by; q[f.block].turn += cross(arm, by);
    }
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      if (!l.whole && !l.feet()) continue;
      const Pair f = l.answer(l.apart(x, at), m);
      q[l.b].move += f.move; q[l.b].turn += f.turn + cross(l.centre - at[l.b], f.move);
      q[l.a].move -= f.move; q[l.a].turn -= f.turn + cross(l.centre - at[l.a], f.move);
    }
  }
  void prepare(const Matter& m) {
    for (int i = 0; i < blocks; i++) stiff[i] = mass[i] / lag, turns[i] = swings[i] / lag;
    for (int k = 0; k < pushes; k++) if (push[k].on) { const V arm = push[k].where - at[push[k].block]; stiff[push[k].block] += push[k].hold / 3; turns[push[k].block] += push[k].hold * dot(arm, arm) / 3; }
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      if (!l.whole && !l.feet()) continue;
      const D h = l.hold(m) * (l.whole ? 1 : D(l.feet()) / 4);
      const int ends[2] = {l.a, l.b};
      for (int e : ends) { const V d = l.centre - at[e]; stiff[e] += h; turns[e] += h * (l.bent() * 4 / 3 + dot(d, d) * 2 / 3); }
    }
  }
  Pair ease(int i, const Pair& f) const { return {f.move * (stiff[i] > 0 ? 1 / stiff[i] : 0), f.turn * (turns[i] > 0 ? 1 / turns[i] : 0)}; }
  Pair load[Blocks], r[Blocks], z[Blocks], p[Blocks], q[Blocks];
  D stiff[Blocks], turns[Blocks];
};
}
