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

  // Равновесие – дно выпуклой энергии: одностороннее касание плюс трение с известным пределом (Tresca). Спускаемся к нему и не принимаем шаг, от которого энергия выросла.
  // Предел трения зависит от самого давления (Coulomb), поэтому его уточняют снаружи (так же у Kunisch и Stadler, 2005). Ложь – не уточнилось: ответу верить нельзя.
  bool settle(const Matter& m) {
    for (int turn = 0; turn < 20; turn++) {
      if (!descend(m)) break;
      D wrong = 0;
      for (int k = 0; k < links; k++) if (!link[k].whole) wrong += link[k].bind(link[k].apart(shift, at), m);
      if (wrong <= 0.02 * force()) return true;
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
  bool descend(const Matter& m) {
    look(m);
    D now = energy(m);
    for (int k = 0; k < 40; k++) {
      for (int i = 0; i < blocks; i++) from[i] = shift[i];
      search(m);
      // Жёсткость взята на месте; если на пути что-то открылось или заскользило, полный шаг может проскочить дно.
      D step = 1, next = energy(m);
      for (; next > now + 1e-9 * __builtin_fabs(now) && step > 1e-6; next = energy(m)) {
        step /= 2;
        for (int i = 0; i < blocks; i++) shift[i] = {(shift[i].move + from[i].move) * 0.5, (shift[i].turn + from[i].turn) * 0.5};
      }
      look(m);
      const bool still = now - next <= 1e-6 * __builtin_fabs(next);
      now = next;
      if (still) return true;
    }
    return false;
  }
  void look(const Matter& m) {
    for (int k = 0; k < links; k++) if (!link[k].whole) link[k].look(link[k].apart(shift, at), m);
    for (int k = 0; k < pushes; k++) push[k].on = push[k].force(shift, at) > 0;
  }
  D energy(const Matter& m) const {
    D sum = 0;
    for (int i = 0; i < blocks; i++) sum += (dot(shift[i].move, shift[i].move) * mass[i] + dot(shift[i].turn, shift[i].turn) * swings[i]) / (2 * lag);
    for (int k = 0; k < links; k++) { const Pair e = link[k].apart(shift, at); sum += link[k].whole ? link[k].stored(e, m) : link[k].energy(e, m); }
    for (int k = 0; k < pushes; k++) { const D f = push[k].force(shift, at); if (f > 0) sum += f * f / (2 * push[k].hold); }
    return sum;
  }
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
  // Предобусловливание: каждый блок решается сам по себе вместе со всеми своими шестью движениями.
  void prepare(const Matter& m) {
    for (int i = 0; i < blocks; i++) {
      for (D& v : own[i].a) v = 0;
      for (int j = 0; j < 3; j++) own[i].at(j, j) = mass[i] / lag, own[i].at(j + 3, j + 3) = swings[i] / lag;
    }
    for (int k = 0; k < pushes; k++) if (push[k].on) own[push[k].block].add(push[k].way, cross(push[k].where - at[push[k].block], push[k].way), push[k].hold);
    for (int k = 0; k < links; k++) {
      const Link& l = link[k];
      if (!l.whole && !l.feet()) continue;
      const int ends[2] = {l.a, l.b};
      for (int e : ends) for (int j = 0; j < 6; j++) {
        // отклик связи на единичное движение блока
        Pair one;
        (j < 3 ? j == 0 ? one.move.x : j == 1 ? one.move.y : one.move.z : j == 3 ? one.turn.x : j == 4 ? one.turn.y : one.turn.z) = 1;
        const V arm = l.centre - at[e];
        const Pair f = l.answer({one.move + cross(one.turn, arm), one.turn}, m);
        const V t = f.turn + cross(arm, f.move);
        const D row[6] = {f.move.x, f.move.y, f.move.z, t.x, t.y, t.z};
        for (int i = j; i < 6; i++) own[e].at(i, j) += row[i];
      }
    }
    for (int i = 0; i < blocks; i++) own[i].factor();
  }
  Pair ease(int i, const Pair& f) const { return own[i].solve(f); }
  struct Six {  // нижняя половина симметричной 6 × 6
    D a[36];
    D& at(int i, int j) { return a[i * 6 + j]; }
    D at(int i, int j) const { return a[i * 6 + j]; }
    void add(V u, V w, D s) { const D v[6] = {u.x, u.y, u.z, w.x, w.y, w.z}; for (int i = 0; i < 6; i++) for (int j = 0; j <= i; j++) at(i, j) += s * v[i] * v[j]; }
    void factor() {  // Cholesky
      for (int j = 0; j < 6; j++) {
        const D was = at(j, j);
        D d = was;
        for (int k = 0; k < j; k++) d -= at(j, k) * at(j, k);
        at(j, j) = d = root(most(d, was * 1e-12 + 1e-300));
        for (int i = j + 1; i < 6; i++) { D s = at(i, j); for (int k = 0; k < j; k++) s -= at(i, k) * at(j, k); at(i, j) = s / d; }
      }
    }
    Pair solve(const Pair& f) const {
      D v[6] = {f.move.x, f.move.y, f.move.z, f.turn.x, f.turn.y, f.turn.z};
      for (int i = 0; i < 6; i++) { for (int k = 0; k < i; k++) v[i] -= at(i, k) * v[k]; v[i] /= at(i, i); }
      for (int i = 5; i >= 0; i--) { for (int k = i + 1; k < 6; k++) v[i] -= at(k, i) * v[k]; v[i] /= at(i, i); }
      return {{v[0], v[1], v[2]}, {v[3], v[4], v[5]}};
    }
  } own[Blocks];
  Pair from[Blocks], load[Blocks], r[Blocks], z[Blocks], p[Blocks], q[Blocks];
};
}
