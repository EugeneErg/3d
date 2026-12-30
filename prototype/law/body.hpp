// Тело: блоки, связи между ними и опоры снаружи. Только порядок действий; как отвечает блок, связь и касание, знают они сами.
// Прямой шаг по времени: на шаге 1 проверяем закон, а не скорость.
#pragma once
#include "cells.hpp"
#include "joint.hpp"
#include "touch.hpp"
namespace law {
class Body {
 public:
  static constexpr int maxBlocks = Cells::most, maxJoints = 24000, maxSkins = 60000;
  static constexpr D firmer = 4;  // во сколько раз упор граней жёстче блока; в целом теле только гасит дрожь между блоками. Точность
  Matter m;
  Block block[maxBlocks]; int blocks = 0;
  Joint joint[maxJoints]; int joints = 0;
  Skin skin[maxSkins]; int skins = 0;
  Obstacle* around[Skin::most_] = {}; int obstacles = 0;
  Ledger book;
  D dt = 0, time = 0, calm = 0;  // calm – сколько времени ни одна подвижная опора не касается

  void open(const Matter& matter, Vec3 half, const Grain& grain, unsigned dice) {
    m = matter; blocks = joints = skins = obstacles = 0; time = calm = 0; book = {};
    static Cells cells;
    cells.scatter(half, grain, dice);
    for (int k = 0; k < cells.count; k++) add(cells.cell(k, half), half.y);
    for (int k = 0; k < blocks; k++) for (int q = 0; q < block[k].shape.faces; q++) bind(k, block[k].shape.face[q], dice);
    pace();
  }
  void meet(Obstacle& o) { around[obstacles++] = &o; }
  D energy() const {
    D e = book.all();
    for (int k = 0; k < obstacles; k++) e += around[k]->energy();
    for (int k = 0; k < blocks; k++) e += block[k].energy();
    return e;
  }
  void step() {
    book.springs = 0;
    for (int k = 0; k < blocks; k++) block[k].whole = block[k].f * block[k].settled;
    for (int k = 0; k < joints; k++) stretch(joint[k]);
    for (int k = 0; k < blocks; k++) { Block& b = block[k]; book.heat += b.resist(m); b.force = {0, -9.81 * b.mass, 0}; }
    for (int k = 0; k < joints; k++) hold(joint[k]);
    const bool touched = lean();
    calm = touched ? 0 : calm + dt;
    for (int k = 0; k < blocks; k++) block[k].move(dt);
    for (int k = 0; k < obstacles; k++) around[k]->move(dt);
    time += dt;
  }
  // Куски – блоки, которые ещё держатся друг за друга. Возвращает их число; share – доля самого большого.
  int pieces(D& share) {
    for (int k = 0; k < blocks; k++) block[k].group = k;
    auto find = [&](int k) { while (block[k].group != k) k = block[k].group = block[block[k].group].group; return k; };
    for (int k = 0; k < joints; k++) if (!joint[k].dead(m)) block[find(joint[k].a)].group = find(joint[k].b);
    static D held[maxBlocks];
    int n = 0; D all = 0, top = 0;
    for (int k = 0; k < blocks; k++) held[k] = 0;
    for (int k = 0; k < blocks; k++) block[k].group = find(k), held[block[k].group] += block[k].volume, all += block[k].volume;
    for (int k = 0; k < blocks; k++) if (held[k] > 0) n++, top = most(top, held[k]);
    share = top / all;
    return n;
  }

 private:
  D firm() const { return (m.bulk + 4 * m.shear / 3) * firmer; }
  static D wideOf(const Block& b) { return power(b.volume, 1. / 3); }
  void stretch(Joint& s) {
    Block &a = block[s.a], &b = block[s.b];
    s.gap = b.place(s.at_b) - a.place(s.at_a);
    if (s.whole()) a.stretch(a.whole, s.gap, s.normal, s.area), b.stretch(b.whole, s.gap, s.normal, s.area);
  }
  void hold(Joint& s) {
    Block &a = block[s.a], &b = block[s.b];
    V n = a.back * s.normal; n = n * (1 / len(n));
    V f;
    if (s.whole()) {
      const V pulls = (a.load * s.normal + b.load * s.normal) * 0.5;
      const D limit = 0.5773502691896258 * ((a.firm + b.firm) / 2 + m.leans * most(0, -dot(pulls, n)));
      bool broke;
      f = s.hold(pulls, n, limit, a.f, broke, book);
      if (broke) a.stretch(a.settled, inverse(a.f, det(a.f)) * s.gap, s.normal, s.area), b.stretch(b.settled, inverse(b.f, det(b.f)) * s.gap, s.normal, s.area);
    } else f = s.open(m, n, a.f, book);
    a.push(s.at_a, f * s.area); b.push(s.at_b, f * -s.area);
  }
  bool lean() {
    bool touched = false;
    for (int k = 0; k < skins; k++) {
      Skin& s = skin[k];
      if (s.joint >= 0 && !joint[s.joint].dead(m)) continue;
      Block& b = block[s.block];
      const V x = b.place(s.at);
      for (int o = 0; o < obstacles; o++) {
        const Near near = around[o]->feel(x);
        if (near.deep <= 0) { s.bent[o] = {}; continue; }
        const V f = press(m, near, s.bent[o], b.speed(s.at) - around[o]->speed(), firm() / wideOf(b) * s.area, dt, book);
        b.push(s.at, f);
        around[o]->take(f * -dt);
        touched |= o > 0;
      }
    }
    return touched;
  }
  void add(Polyhedron cell, stiff::real lift) {
    Block& b = block[blocks++];
    b = Block{};
    stiff::Moments all; all.add(cell);
    const Vec3 c = all.centre();
    cell.move(c * -1);
    b.shape = cell; b.volume = all.volume; b.mass = b.volume * m.density;
    b.x = b.rest = wide(c) + V{0, lift, 0};
    stiff::Moments own; own.add(cell);
    // Моменты инерции → моменты второго порядка: ∫xx = (Iyy + Izz – Ixx) / 2, ∫xy = –Ixy.
    M3 i, s;
    for (int a = 0; a < 3; a++) { const Vec3 r = own.inertia() * Vec3{a == 0 ? 1.f : 0, a == 1 ? 1.f : 0, a == 2 ? 1.f : 0}; i.a[0][a] = r.x; i.a[1][a] = r.y; i.a[2][a] = r.z; }
    const D half = (i.a[0][0] + i.a[1][1] + i.a[2][2]) / 2;
    for (int a = 0; a < 3; a++) for (int c_ = 0; c_ < 3; c_++) s.a[a][c_] = ((a == c_ ? half : 0) - i.a[a][c_]) * m.density;
    b.lazy = inverse(s, det(s));
  }
  // Грань соседа становится связями, наружная – кожей. Скрытая грань – тоже кожа, но спящая.
  void bind(int k, const stiff::Face& a, unsigned& dice) {
    const int o = a.neighbour;
    const D fine = wideOf(block[k]) * 0.3;
    if (o < 0) { sow(block[k].shape, a, fine, [&](V p, D part) { if (skins < maxSkins) skin[skins++] = Skin{k, p, part}; }); return; }
    if (o < k) return;
    const D whole = sizeOf(block[k].shape, a), reach = most(len(block[o].rest - block[k].rest), 1e-4);
    if (whole < 1e-9) return;
    dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5;
    const D strength = m.tears * power(-__builtin_log((D(dice & 0xffffff) + .5) / 16777216), 1 / m.spread) * power(1e-4 / (whole * reach), 1 / m.spread);  // Weibull: мелкое прочнее
    sow(block[k].shape, a, 1, [&](V p, D part) {
      if (joints >= maxJoints || skins + 2 > maxSkins) return;
      const V q = p + block[k].rest - block[o].rest;
      skin[skins++] = Skin{k, p, part, joints}; skin[skins++] = Skin{o, q, part, joints};
      joint[joints++] = Joint{k, o, p, q, wide(a.normal), part, firm() / reach, strength};
    });
  }
  // Шаг: быстрее самого быстрого дрожания блока.
  void pace() {
    static D shake[maxBlocks];
    for (int k = 0; k < blocks; k++) { const M3& l = block[k].lazy; shake[k] = 2 * (m.bulk + 4 * m.shear / 3) * block[k].volume * (l.a[0][0] + l.a[1][1] + l.a[2][2]); }
    for (int k = 0; k < joints; k++) { const Joint& s = joint[k]; const D w = 2 * s.firm * s.area; shake[s.a] += w * gives(block[s.a], s.at_a); shake[s.b] += w * gives(block[s.b], s.at_b); }
    for (int k = 0; k < skins; k++) if (skin[k].joint < 0) shake[skin[k].block] += 2 * firm() / wideOf(block[skin[k].block]) * skin[k].area * gives(block[skin[k].block], skin[k].at);
    D worst = 0;
    for (int k = 0; k < blocks; k++) worst = most(worst, shake[k]);
    dt = 1.2 / root(worst);
  }
};
}
