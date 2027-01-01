// Чем давят на тело снаружи. Новое – пресс, нож, пуля – ещё один Obstacle; тело о нём ничего не узнаёт.
#pragma once
#include "../../core/include/stiff/gravity.hpp"
#include "block.hpp"
#include "place.hpp"
namespace law {
// Притяжение – от масс, как во всём мире: «низа» нет, у каждой точки оно своё. from – где в мире тело: ответ в его осях.
struct Weight {
  const stiff::Gravity<>* field = nullptr; Place from;
  V at(V x) const { if (!field) return {}; const V p = from.out(x); return flip(from.turn) * wide(field->at({p.x, p.y, p.z})); }
};
struct Near { D deep = 0; V normal; };  // насколько точка вошла внутрь и куда её выталкивает
struct Obstacle {
  virtual Near feel(V x) const = 0;
  virtual V speed() const = 0;
  virtual D firm() const { return 1e30f; }  // насколько сама не поддаётся, Па/м; по умолчанию – совсем
  virtual D rubs() const { return 1e30f; }  // трение о неё; берём меньшее из двух
  virtual bool drives() const { return true; }  // может ли сдавить тело сама; пол – нет
  virtual void take(V impulse) = 0;     // отдача
  virtual double energy() const = 0;
  virtual void move(D dt) = 0;
};
struct Floor : Obstacle {
  V at, normal{0, 1, 0};  // точка пола и куда он выталкивает
  bool drives() const override { return false; }
  Near feel(V x) const override { return {dot(at - x, normal), normal}; }
  V speed() const override { return {}; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D) override {}
};
// Неподвижная стена из настоящего вещества: пружинит, но не ломается. Под пятном радиуса a упругая толща держит с силой 2aE* на метр (Boussinesq), то есть 2E*/(πa) на площадь.
struct Pane : Floor {
  D stiff = 0, slides = 0;  // Па/м; трение
  void lay(D elastic, D area) { stiff = 2 * elastic / root(area * D(3.1415927)); }  // πa = √(π·площадь)
  D firm() const override { return stiff; }
  D rubs() const override { return slides; }
};
struct Ball : Obstacle {
  V start, moved, v; D radius = 0.05, mass = 1;  // откуда, сдвиг, скорость
  Weight weight;
  V x() const { return start + moved; }
  Near feel(V at) const override { const V d = at - start - moved; const D l = len(d); return {radius - l, d * (1 / most(l, D(1e-9)))}; }
  V speed() const override { return v; }
  void take(V by) override { v += by * (1 / mass); }
  double energy() const override { return mass * dot(v, v) / 2; }
  void move(D dt) override { v += weight.at(x()) * dt; moved += v * dt; }
};
// Плита, которая едет сама по себе и не замечает сопротивления: пресс.
struct Plate : Obstacle {
  V at, normal{0, -1, 0}; D pace = 0, slides = 1e30f;  // точка на плите; куда она давит; м/с туда же; трение о неё
  D rubs() const override { return slides; }
  Near feel(V x) const override { return {dot(at - x, normal), normal}; }
  V speed() const override { return normal * pace; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D dt) override { at += normal * (pace * dt); }
};
// Плита с дырой: прут проходит насквозь, а то, во что он залит, упирается.
struct Collar : Plate {
  D hole = 0;  // радиус дыры вокруг оси через at, м
  Near feel(V x) const override { V d = x - at; d -= normal * dot(d, normal); return dot(d, d) < hole * hole ? Near{D(-1e9), normal} : Plate::feel(x); }
};
// Валик: стоит или едет сам. На таких лежит балка, таким же её продавливают.
struct Roller : Obstacle {
  V at, axis{0, 0, 1}, pace; D radius = 0, slides = 0;  // точка на оси; куда ось, единица; м/с; м; трение
  D rubs() const override { return slides; }
  bool drives() const override { return dot(pace, pace) > 0; }
  Near feel(V x) const override { V d = x - at; d -= axis * dot(d, axis); const D l = len(d); return {radius - l, d * (1 / most(l, D(1e-9)))}; }
  V speed() const override { return pace; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D dt) override { at += pace * dt; }
};
// Нож: угол между двумя гранями, кромка скруглена. Стоит или едет сам, как пресс. Он же – опора с краем и прижим.
struct Blade : Obstacle {
  V at, face, side, pace; D edge = 2e-4f, slides = 0.2f;  // кромка; куда толкают её грани, перпендикулярно друг другу; м/с; радиус скругления, м; трение
  D rubs() const override { return slides; }
  bool drives() const override { return dot(pace, pace) > 0; }
  Near feel(V x) const override {
    const D a = dot(at - x, face), b = dot(at - x, side), u = edge - a, w = edge - b;  // насколько точка за каждой гранью
    if (u > 0 && w > 0) { const D far = root(u * u + w * w); return {edge - far, (face * u + side * w) * (1 / far)}; }
    return a < b ? Near{a, face} : Near{b, side};
  }
  V speed() const override { return pace; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D dt) override { at += pace * dt; }
};
// Захват: ничего не толкает, но не отпускает то, что к нему приклеено (Bond). Едет сам и сопротивления не замечает, как пресс.
struct Clutch : Obstacle {
  V moved, pace;  // м; м/с
  Near feel(V) const override { return {D(-1e9), {}}; }
  V speed() const override { return pace; }
  void take(V) override {}
  double energy() const override { return 0; }
  void move(D dt) override { moved += pace * dt; }
};
// Поверхности шероховатые: сперва касаются вершины неровностей, и упор нарастает плавно. Без этого тяжёлое тело стояло бы на долях микрона.
constexpr D rough = 1e-5f;  // м, обточенная сталь, по памяти: долг
struct Touch { int skin, obstacle; V force, normal, along; D holds, firm; };  // кто сейчас прижат; куда скользит и какая доля упругого сдвига осталась (1 – не скользит); жёсткость упора сейчас, Н/м
struct Skin {
  static constexpr int most_ = 5;  // опор у тела сразу: угол комнаты – три стены; ломтик под ножом – опора, нож, прижим и две щеки
  int block; V at; D area, firm; V bent[most_];
  D sunk[most_] = {};  // точка скрытой грани: как глубоко опора уже сидела, когда грань разорвалась. Касание начинается с нуля; –1 – ещё не спрашивали
  // Касание с другим телом: упругий сдвиг; куда выталкивает; блок и грань, в которые упёрлась (–1 – не касается);
  // skew – поправка глубины: касание начинается с нуля и не прыгает, когда точка переходит на соседний блок. Иначе энергия бралась бы из ничего.
  struct Met { V bent, out; int block = -1, face = 0; D skew = 0; } met;
  bool soiled = false;     // память менялась с тех пор, как её восстановили
};
// Точка кожи, приклеенная к опоре: держит и на сжатие, и на отрыв, и на сдвиг. from – насколько точка уже была сдвинута, когда приклеили: сдвиг, а не место, иначе точности чисел не хватает.
struct Bond { int skin, obstacle; const Clutch* to; V from; };
// Грань, на которой лежат точки подряд: опора дальше wide от середины – точки не спрашиваем.
struct Patch { int block; V at; D wide; int first, count; V out; };  // out – наружу, в покое
// Сила на точку: упор и трение не больше rubs · упор (Coulomb).
inline V press(D rubs, const Near& near, V& bent, V slip, D firm, D dt, Ledger& book, V& along, D& holds) {
  const V n = near.normal;
  bent += slip * dt;
  bent -= n * dot(bent, n);
  const bool full = near.deep > rough;
  const D sunk = full ? near.deep - rough / 2 : near.deep * near.deep / (2 * rough);  // насколько смят упор на самом деле
  const D far = len(bent), limit = rubs * sunk;
  holds = 1; along = {};
  if (far > limit) { holds = limit / far; along = bent * (1 / far); book.rubbed += firm * limit * (far - limit); bent = bent * (limit / far); }
  book.springs += firm * ((full ? sunk * sunk + rough * rough / 12 : near.deep * near.deep * near.deep / (3 * rough)) + dot(bent, bent)) / 2;
  return n * (firm * sunk) - bent * firm;
}
}
