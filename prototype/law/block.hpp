// Блок, который сам меняет форму: место и три оси, 12 чисел. Знает, как двигаться под силами; откуда силы, не знает.
#pragma once
#include "../../core/include/stiff/polyhedron.hpp"
#include "law.hpp"
namespace law {
using stiff::Polyhedron; using stiff::Vec3;
inline V wide(Vec3 v) { return {v.x, v.y, v.z}; }

struct Block {
  V rest, moved, v;           // место в покое, сдвиг от него, скорость
  M3 bent, df;                // насколько форма отличается от покоя и скорость этого
  V force; M3 pull;           // сила и то, что тянет форму
  M3 whole, load, back;       // форма вместе с расхождением на гранях; напряжение на единицу грани в покое (первое Piola); чем поворачиваются нормали
  M3 lazy;                    // обратный момент второго порядка, 1/(кг м²)
  M3 settled = one();         // доля формы, доставшаяся от граней, которые уже разошлись
  Inside in;                  // память вещества
  Slope slope;                // как ответит на малую добавку
  D mass = 0, volume = 0, reach = 0;  // кг, м³, м до дальнего угла
  D firm = 0;                 // предел сейчас, Па
  D hurry = 1;                // во сколько раз дрожит быстрее, чем в покое: сжатый блок тоньше, у вытянутых цепей жёсткость больше
  int leant = 0;              // какие опоры его держали, по биту на опору: отскочил на миг – ещё не отпустило
  int group = 0;              // кусок, которому принадлежит

  V x() const { return rest + moved; }
  M3 f() const { return one() + bent; }
  V shift(V at) const { return moved + bent * at; }  // на сколько ушла точка блока
  V place(V at) const { return rest + at + shift(at); }
  V speed(V at) const { return v + df * at; }
  void push(V at, V by) { force += by; add(pull, by, at, 1); }
  // Расхождение с соседом на грани – тоже растяжение этого блока: половина его, другая половина у соседа.
  void stretch(M3& into, V gap, V normal, D area) const { add(into, gap, normal, area / (2 * volume)); }
  // Как изменится load, если форма вместе с гранями изменится на more: ответ вещества и поворот уже имеющегося напряжения. Без второго не найти шейку: она и есть потеря устойчивости.
  M3 tangent(const M3& more) const { const M3 l = more * flip(back); return slope(l) * back + l * load; }
  // Вещество внутри отвечает на форму. passed – сколько секунд прошло с прошлого ответа. Возвращает, сколько Дж ушло в тепло.
  D resist(const Matter& m, D passed) {
    const Reply r = ask(m, whole, in, firm, passed);
    slope = r.slope;
    if (r.flows) firm = worked(m, in.flowed);
    back = upturned(whole);
    load = r.stress * back;
    D thin = 0;
    for (Four row : back.row) thin = most(thin, dot(V(row), V(row)));
    hurry = root(thin * r.stiffer);
    force = {};
    pull = load * flip(settled) * -volume;
    return r.lost * volume;
  }
  void move(D dt) {
    v += force * (dt / mass); moved += v * dt;
    df = df + pull * lazy * dt; bent = bent + df * dt;
  }
  D moving() const { return (mass * dot(v, v) + dot(df * inverse(lazy), df)) / 2; }  // Дж движения вместе с изменением формы
  double energy(const Matter& m) const { return moving() + stored(m, whole, in) * volume; }
};

struct Ledger { double heat = 0, cracks = 0, rubbed = 0, springs = 0; double all() const { return heat + cracks + rubbed + springs; } };  // Дж; springs – запас в связях и касаниях сейчас
}
