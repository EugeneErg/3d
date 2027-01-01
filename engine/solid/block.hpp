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
  D spare = PLENTY;  // запас
  D hurry = 1;                // во сколько раз дрожит быстрее, чем в покое: сжатый блок тоньше, у вытянутых цепей жёсткость больше
  int leant = 0;              // какие опоры его держали, по биту на опору: отскочил на миг – ещё не отпустило
  bool gone = false;          // вышел из счёта и замер: раскрошен или улетел (body.hpp, shed и release). Дальше его везёт мир жёстких тел
  double borne = 0;           // сколько Дж унёс
  V flew; M3 reeled;          // с какой скоростью уходил, вместе с вращением
  int stone = 0;              // какому камню принадлежит, с единицы (mix.hpp); 0 – основе; −1, −2 … – какому пруту (cage.hpp)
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
  D resist(const Matter& m, const V* along, D passed) {
    if (gone) { slope = {}; load = pull = {}; force = {}; back = one(); spare = PLENTY; hurry = 1; return 0; }
    Reply r = ask(m, whole, in, firm, passed); weave(m, along, whole, in, r);
    slope = r.slope; spare = r.spare;
    if (r.flows) firm = worked(m, in.flowed);
    back = upturned(whole);
    load = r.stress * back;
    // Насколько тоньше всего стал блок: наибольшее собственное число back·backᵀ, оценка сверху по следам (Wolkowicz и Styan, 1980, по памяти). Длиннейшей строки мало: у перекошенного блока шаг выходил велик, и рождалась энергия.
    const M3 size = back * flip(back); const D even = (size.a[0][0] + size.a[1][1] + size.a[2][2]) / 3;
    D thin = even + 2 * root(most(0, dot(size, size) - 3 * even * even) / 6);
    // От верхней оценки к самому числу – Newton по характеристическому многочлену: спускается, не проскакивая.
    const D pairs = (9 * even * even - dot(size, size)) / 2, last = det(size);
    for (int i = 0; i < 3; i++) { const D slope = thin * (3 * thin - 6 * even) + pairs; if (slope > D(1e-3) * thin * thin) thin -= most(0, (((thin - 3 * even) * thin + pairs) * thin - last) / slope); }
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
  void leave(double joules) { borne = joules; flew = v; reeled = df; v = {}; df = {}; gone = true; leant = 0; }
  void reclaim() { if (gone) v = flew, df = reeled, borne = 0, gone = false; }
  double energy(const Matter& m, const V* along) const { if (gone) return borne; return moving() + (stored(m, whole, in) + woven(m, along, whole, in)) * volume; }
};

struct Ledger { double heat = 0, cracks = 0, rubbed = 0, springs = 0; double all() const { return heat + cracks + rubbed + springs; } };  // Дж; springs – запас в связях и касаниях сейчас
}
