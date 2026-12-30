// Блок, который сам меняет форму: место и три оси, 12 чисел. Знает, как двигаться под силами; откуда силы, не знает.
#pragma once
#include "../../core/include/stiff/polyhedron.hpp"
#include "law.hpp"
namespace law {
using stiff::Polyhedron; using stiff::Vec3;
inline V wide(Vec3 v) { return {v.x, v.y, v.z}; }

struct Block {
  Polyhedron shape;           // в покое, от своей середины
  V x, v, rest;               // место, скорость, место в покое
  M3 f = one(), df, back;     // форма, её скорость и обратная к форме, перевёрнутая: ею поворачиваются нормали
  D mass = 0, volume = 0, reach = 0;  // кг, м³, м до дальнего угла
  M3 lazy;                    // обратный момент второго порядка, 1/(кг м²)
  M3 settled = one();         // доля формы, доставшаяся от граней, которые уже разошлись
  M3 whole, load;           // форма вместе с расхождением на гранях; напряжение на единицу грани в покое (первое Piola)
  V force; M3 pull;           // сила и то, что тянет форму
  D firm = -1;                // предел сейчас, Па: степень считается, только когда вещество потекло
  D hurry = 1;                // во сколько раз дрожит быстрее, чем в покое: сжатый блок тоньше, у вытянутых цепей жёсткость больше
  Inside in; D stored = 0;    // память вещества; Дж/м³ упругости
  int group = 0;              // кусок, которому принадлежит

  V place(V at) const { return x + f * at; }
  V speed(V at) const { return v + df * at; }
  void push(V at, V by) {
    force += by;
    const D b[3] = {by.x, by.y, by.z}, r[3] = {at.x, at.y, at.z};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) pull.a[i][j] += b[i] * r[j];
  }
  // Расхождение с соседом на грани – тоже растяжение этого блока: половина его, другая половина у соседа.
  void stretch(M3& into, V gap, V normal, D area) const {
    const D g[3] = {gap.x, gap.y, gap.z}, n[3] = {normal.x, normal.y, normal.z}, part = area / (2 * volume);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) into.a[i][j] += g[i] * n[j] * part;
  }
  // Вещество внутри отвечает на форму. Возвращает, сколько Дж ушло в тепло.
  D resist(const Matter& m) {
    const Reply r = ask(m, whole, in);
    stored = r.energy;
    if (r.flows || firm < 0) firm = worked(m, in.flowed);
    back = flip(inverse(whole, det(whole)));
    load = r.stress * back;
    D thin = 0;
    for (auto& row : back.a) thin = most(thin, row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
    hurry = root(thin * r.stiffer);
    force = {};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) pull.a[i][j] = 0;
    const M3 p = load * flip(settled);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) pull.a[i][j] = -p.a[i][j] * volume;
    return r.lost * volume;
  }
  void move(D dt) {
    v += force * (dt / mass); x += v * dt;
    const M3 a = pull * lazy;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) df.a[i][j] += a.a[i][j] * dt, f.a[i][j] += df.a[i][j] * dt;
  }
  D moving() const {  // Дж движения вместе с изменением формы
    const M3 t = df * inverse(lazy, det(lazy));
    D e = mass * dot(v, v);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) e += t.a[i][j] * df.a[i][j];
    return e / 2;
  }
  D energy() const { return moving() + stored * volume; }
};
// Насколько легко точка блока поддаётся силе, 1/кг.
inline D gives(const Block& b, V at) { return 1 / b.mass + dot(b.lazy * at, at); }

struct Ledger { D heat = 0, cracks = 0, rubbed = 0, springs = 0; D all() const { return heat + cracks + rubbed + springs; } };  // Дж; springs – запас в связях и касаниях сейчас
}
