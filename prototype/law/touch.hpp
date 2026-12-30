// Чем давят на тело снаружи. Новое – пресс, нож, пуля – ещё один Obstacle; тело о нём ничего не узнаёт.
#pragma once
#include "block.hpp"
namespace law {
struct Near { D deep = 0; V normal; };  // насколько точка вошла внутрь и куда её выталкивает
struct Obstacle {
  virtual Near feel(V x) const = 0;
  virtual V speed() const = 0;
  virtual void take(V impulse) = 0;     // отдача
  virtual double energy() const = 0;
  virtual void move(D dt) = 0;
};
struct Floor : Obstacle {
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
// Точка на блоке, которой он чувствует опоры. firm – Н/м; bent – упругий сдвиг вдоль каждой из них, пока не заскользила.
struct Skin {
  static constexpr int most_ = 2;
  int block; V at; D area, firm; V bent[most_];
};
// Грань, на которой лежат точки подряд: опора дальше wide от середины – точки не спрашиваем.
struct Patch { int block; V at; D wide; int first, count; };
// Сила на точку: упор и трение не больше rubs · упор (Coulomb).
inline V press(const Matter& m, const Near& near, V& bent, V slip, D firm, D dt, Ledger& book) {
  const V n = near.normal;
  bent += slip * dt;
  bent -= n * dot(bent, n);
  const D far = len(bent), limit = m.rubs * near.deep;
  if (far > limit) { book.rubbed += firm * limit * (far - limit); bent = bent * (limit / far); }
  book.springs += firm * (near.deep * near.deep + dot(bent, bent)) / 2;
  return n * (firm * near.deep) - bent * firm;
}
}
