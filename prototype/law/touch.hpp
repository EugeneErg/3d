// Чем давят на тело снаружи. Новое – пресс, нож, пуля – ещё один Obstacle; тело о нём ничего не узнаёт.
#pragma once
#include "block.hpp"
namespace law {
struct Near { D deep = 0; V normal; };  // насколько точка вошла внутрь и куда её выталкивает
struct Obstacle {
  virtual Near feel(V x) const = 0;
  virtual V speed() const = 0;
  virtual bool drives() const { return true; }  // может ли сдавить тело сама; пол – нет
  virtual void take(V impulse) = 0;     // отдача
  virtual double energy() const = 0;
  virtual void move(D dt) = 0;
};
struct Floor : Obstacle {
  bool drives() const override { return false; }
  Near feel(V x) const override { return {-x.y, {0, 1, 0}}; }
  V speed() const override { return {}; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D) override {}
};
struct Ball : Obstacle {
  V start, moved, v; D radius = 0.05, mass = 1;  // откуда, сдвиг, скорость
  V x() const { return start + moved; }
  Near feel(V at) const override { const V d = at - start - moved; const D l = len(d); return {radius - l, d * (1 / most(l, D(1e-9)))}; }
  V speed() const override { return v; }
  void take(V by) override { v += by * (1 / mass); }
  double energy() const override { return mass * dot(v, v) / 2; }
  void move(D dt) override { v.y -= D(9.81) * dt; moved += v * dt; }
};
// Плита, которая едет сама по себе и не замечает сопротивления: пресс.
struct Plate : Obstacle {
  D height = 0, pace = 0;  // м; м/с вниз
  Near feel(V x) const override { return {x.y - height, {0, -1, 0}}; }
  V speed() const override { return {0, -pace, 0}; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D dt) override { height -= pace * dt; }
};
// Точка на блоке, которой он чувствует опоры. firm – Н/м; bent – упругий сдвиг вдоль каждой из них, пока не заскользила.
// Поверхности шероховатые: сперва касаются вершины неровностей, и упор нарастает плавно. Без этого тяжёлое тело стояло бы на долях микрона.
constexpr D rough = 1e-5f;  // м, обточенная сталь, по памяти: долг
struct Touch { int skin, obstacle; V force, normal, along; D holds, firm; };  // кто сейчас прижат; куда скользит и какая доля упругого сдвига осталась (1 – не скользит); жёсткость упора сейчас, Н/м
struct Skin {
  static constexpr int most_ = 2;
  int block; V at; D area, firm; V bent[most_];
};
// Грань, на которой лежат точки подряд: опора дальше wide от середины – точки не спрашиваем.
struct Patch { int block; V at; D wide; int first, count; };
// Сила на точку: упор и трение не больше rubs · упор (Coulomb).
inline V press(const Matter& m, const Near& near, V& bent, V slip, D firm, D dt, Ledger& book, V& along, D& holds) {
  const V n = near.normal;
  bent += slip * dt;
  bent -= n * dot(bent, n);
  const bool full = near.deep > rough;
  const D sunk = full ? near.deep - rough / 2 : near.deep * near.deep / (2 * rough);  // насколько смят упор на самом деле
  const D far = len(bent), limit = m.rubs * sunk;
  holds = 1; along = {};
  if (far > limit) { holds = limit / far; along = bent * (1 / far); book.rubbed += firm * limit * (far - limit); bent = bent * (limit / far); }
  book.springs += firm * ((full ? sunk * sunk + rough * rough / 12 : near.deep * near.deep * near.deep / (3 * rough)) + dot(bent, bent)) / 2;
  return n * (firm * sunk) - bent * firm;
}
}
