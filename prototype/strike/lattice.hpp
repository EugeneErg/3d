// Блоки, соединённые связями, и их равновесие под нагрузкой. Не знает, как называется вещество и почему связь порвалась.
#pragma once
#include "link.hpp"
#include "reverse.hpp"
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
  int stalls = 0, builds = 0, fixes = 0; D all = 0;  // сколько раз не выяснилось, какие трещины сомкнуты; обращений матрицы, поправок к ней и шагов поиска

  int count[6] = {};
  void clear() { blocks = links = pushes = 0; }
  int add(V where) { at[blocks] = where; shift[blocks] = {}; mass[blocks] = swings[blocks] = 0; return blocks++; }

  // Равновесие – дно выпуклой энергии: одностороннее касание вместе с трением. Newton, и шаг, от которого энергия выросла, не принимаем. Ложь – не дошли: ответу верить нельзя.
  bool settle(const Matter& m) {
    look(m);
    D now = energy(m);
    for (int k = 0; k < 60; k++) {
      for (int i = 0; i < blocks; i++) from[i] = shift[i];
      search(m);
      // Жёсткость взята на месте; если на пути что-то открылось или заскользило, полный шаг может проскочить дно.
      look(m);
      D step = 1, next = energy(m);
      while (next > now + 1e-9 * __builtin_fabs(now) && step > 1e-6) {
        step /= 2;
        for (int i = 0; i < blocks; i++) shift[i] = {(shift[i].move + from[i].move) * 0.5, (shift[i].turn + from[i].turn) * 0.5};
        look(m);
        next = energy(m);
      }
      const bool still = __builtin_fabs(now - next) <= 1e-6 * __builtin_fabs(next);
      now = next;
      if (still) return true;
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

  // Обратить жёсткость нынешнего тела заново.
  void build(const Matter& m) {
    builds++;
    ready.n = 6 * blocks;
    for (int i = 0; i < ready.n * ready.n; i++) ready.a[i] = 0;
    for (int i = 0; i < blocks; i++) for (int j = 0; j < 3; j++) ready.row(6 * i + j)[6 * i + j] = mass[i] / lag, ready.row(6 * i + j + 3)[6 * i + j + 3] = swings[i] / lag;
    for (int k = 0; k < pushes; k++) if ((held[k] = push[k].on)) {
      const V arm = cross(push[k].where - at[push[k].block], push[k].way), w = push[k].way;
      const D v[6] = {w.x, w.y, w.z, arm.x, arm.y, arm.z};
      for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) ready.row(6 * push[k].block + i)[6 * push[k].block + j] += push[k].hold * v[i] * v[j];
    }
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      firm[k] = stiffness(l, m);
      intact[k] = l.whole;
      const Six a = lever(l.centre - at[l.a], -1), b = lever(l.centre - at[l.b], 1);
      const int who[2] = {l.a, l.b};
      const Six* by[2] = {&a, &b};
      for (int x = 0; x < 2; x++) for (int y = 0; y < 2; y++) {
        const Six part = flip(*by[x]) * (firm[k] * *by[y]);
        for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) ready.row(6 * who[x] + i)[6 * who[y] + j] += part.at(i, j);
      }
    }
    ready.turn();
  }
  // Поправить обратную там, где связи с тех пор изменились.
  void fix(const Matter& m) {
    for (int k = 0; k < links; k++) if (!link[k].whole || !intact[k]) {
      const Six now = stiffness(link[k], m), change = now - firm[k];
      D most_ = 0;
      for (D v : change.a) most_ = most(most_, __builtin_fabs(v));
      if (most_ <= 1e-3 * link[k].hold(m)) continue;
      columns(link[k]);
      Six mid = change, way = give(link[k]) * change;
      for (int i = 0; i < 6; i++) way.at(i, i) += 1;
      if (!divide(mid, way)) { build(m); return; }
      ready.lower(wide, mid);
      firm[k] = now;
      intact[k] = link[k].whole;
      fixes++;
    }
    for (int k = 0; k < pushes; k++) if (held[k] != push[k].on) { build(m); return; }
  }
  // Насколько тело поддаётся, если развести эту связь единичной силой или моментом: 6 × 6.
  Six give(const Link& l) const {
    const Six a = lever(l.centre - at[l.a], -1), b = lever(l.centre - at[l.b], 1);
    return part(a, l.a, l.a, a) + part(a, l.a, l.b, b) + part(b, l.b, l.a, a) + part(b, l.b, l.b, b);
  }
  // Сколько энергии на квадратный метр пути освободит разрыв этой связи, если остальные трещины останутся как есть. Точно по Woodbury, без нового решения.
  D frees(int k, const Matter& m) const {
    Link l = link[k];
    const Pair e = l.apart(shift, at), f = l.answer(e, m);
    const Six c = give(l), s = stiffness(l, m);
    l.whole = false;
    Pair now = e, r;
    for (int turn = 0; turn < 8; turn++) {
      // now = e + c (s now – r now)
      Six way = c * (stiffness(l, m) - s), one;
      for (int i = 0; i < 6; i++) way.at(i, i) += 1, one.at(i, i) = 1;
      if (!divide(one, way)) return 1e30;
      const Pair was = now;
      now = times(one, e);
      r = l.answer(now, m);
      l.look(now, m);
      if (len(now.move - was.move) <= 1e-3 * len(now.move)) break;
    }
    return (dot(f, now) - dot(r, e)) / 2;
  }

 private:
  static Six stiffness(const Link& l, const Matter& m) {
    Six s;
    if (!l.whole && !l.feet()) return s;
    for (int j = 0; j < 6; j++) {
      const Pair f = l.answer(unit(j), m);
      const D c[6] = {f.move.x, f.move.y, f.move.z, f.turn.x, f.turn.y, f.turn.z};
      for (int i = 0; i < 6; i++) s.at(i, j) = c[i];
    }
    return s;
  }
  static Pair unit(int j) { Pair e; (j < 3 ? j == 0 ? e.move.x : j == 1 ? e.move.y : e.move.z : j == 3 ? e.turn.x : j == 4 ? e.turn.y : e.turn.z) = 1; return e; }
  static Pair times(const Six& s, const Pair& e) {
    const D x[6] = {e.move.x, e.move.y, e.move.z, e.turn.x, e.turn.y, e.turn.z};
    D y[6] = {};
    for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) y[i] += s.at(i, j) * x[j];
    return {{y[0], y[1], y[2]}, {y[3], y[4], y[5]}};
  }
  static Six flip(const Six& s) { Six t; for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) t.at(i, j) = s.at(j, i); return t; }
  // Как движение блока двигает середину грани на плече arm.
  static Six lever(V arm, D sign) {
    Six s;
    for (int i = 0; i < 6; i++) s.at(i, i) = sign;
    s.at(0, 4) = sign * arm.z; s.at(0, 5) = -sign * arm.y;
    s.at(1, 3) = -sign * arm.z; s.at(1, 5) = sign * arm.x;
    s.at(2, 3) = sign * arm.y; s.at(2, 4) = -sign * arm.x;
    return s;
  }
  Six part(const Six& x, int i, int j, const Six& y) const {
    Six c;
    for (int p = 0; p < 6; p++) for (int q = 0; q < 6; q++) c.at(p, q) = ready.row(6 * i + p)[6 * j + q];
    return x * c * flip(y);
  }
  // Шесть столбцов отклика тела на разведение связи.
  void columns(const Link& l) {
    const Six a = lever(l.centre - at[l.a], -1), b = lever(l.centre - at[l.b], 1);
    for (int p = 0; p < 6; p++) {
      for (int j = 0; j < ready.n; j++) wide[p][j] = 0;
      for (int q = 0; q < 6; q++) {
        const D x = a.at(p, q), y = b.at(p, q);
        const D *u = ready.row(6 * l.a + q), *v = ready.row(6 * l.b + q);
        if (x != 0 || y != 0) for (int j = 0; j < ready.n; j++) wide[p][j] += x * u[j] + y * v[j];
      }
    }
  }
  void look(const Matter& m) {
    for (int k = 0; k < links; k++) if (!link[k].whole) link[k].look(link[k].apart(shift, at), m);
    for (int k = 0; k < pushes; k++) push[k].on = push[k].force(shift, at) > 0;
  }
  D energy(const Matter& m) const {
    D sum = 0;
    for (int i = 0; i < blocks; i++) sum += (dot(shift[i].move, shift[i].move) * mass[i] + dot(shift[i].turn, shift[i].turn) * swings[i]) / (2 * lag);
    for (int k = 0; k < links; k++) { const Pair e = link[k].apart(shift, at); sum += link[k].stored(e, m); }
    for (int k = 0; k < pushes; k++) { const D f = push[k].force(shift, at); if (f > 0) sum += f * f / (2 * push[k].hold); }
    return sum;
  }
  // Сопряжённые направления (Hestenes и Stiefel, 1952) от прежнего ответа. Подсказка – обратная матрица, верная до последних переключений, поэтому шагов единицы.
  void search(const Matter& m) {
    for (int i = 0; i < blocks; i++) load[i] = {};
    for (int k = 0; k < pushes; k++) if (push[k].on) { const Push& f = push[k]; const V by = f.way * (f.hold * f.comes); load[f.block].move += by; load[f.block].turn += cross(f.where - at[f.block], by); }
    multiply(shift, m);
    D size = 0, rr = 0;
    ease(load, z);
    for (int i = 0; i < blocks; i++) size += dot(load[i], z[i]), r[i] = {load[i].move - q[i].move, load[i].turn - q[i].turn};
    ease(r, z);
    for (int i = 0; i < blocks; i++) p[i] = z[i], rr += dot(r[i], z[i]);
    int k = 0;
    for (; k < 400 && rr > size * 1e-8; k++, all++) {
      multiply(p, m);
      D pq = 0;
      for (int i = 0; i < blocks; i++) pq += dot(p[i], q[i]);
      if (pq <= 0) break;
      const D s = rr / pq;
      for (int i = 0; i < blocks; i++) {
        shift[i].move += p[i].move * s; shift[i].turn += p[i].turn * s;
        r[i].move -= q[i].move * s; r[i].turn -= q[i].turn * s;
      }
      ease(r, z);
      D next = 0;
      for (int i = 0; i < blocks; i++) next += dot(r[i], z[i]);
      const D b = next / rr;
      rr = next;
      for (int i = 0; i < blocks; i++) p[i] = {z[i].move + p[i].move * b, z[i].turn + p[i].turn * b};
    }
    count[k < 5 ? 0 : k < 10 ? 1 : k < 20 ? 2 : k < 50 ? 3 : k < 400 ? 4 : 5]++;
  }
  void ease(const Pair* f, Pair* u) const { ready.times(&f[0].move.x, &u[0].move.x); }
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
  static_assert(sizeof(Pair) == 6 * sizeof(D));
  Reverse<6 * Blocks> ready;
  Six firm[Links];      // какой жёсткости связей отвечает ready
  bool intact[Links];   // и какие из них в ней целы
  bool held[512];       // и какие давящие в ней учтены
  D wide[6][6 * Blocks];
  Pair from[Blocks], load[Blocks], r[Blocks], z[Blocks], p[Blocks], q[Blocks];
};
}
