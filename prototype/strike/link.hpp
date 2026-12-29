// Связь двух соседних блоков: чем держит, насколько нагружена, чего стоит её порвать. О форме тела и об ударе не знает.
#pragma once
#include "vector.hpp"
namespace strike {
struct Matter {
  D young, tears, price;  // жёсткость, Па; прочность на разрыв образца 100 см³, Па; работа трещины, Дж/м²
  D rubs;                 // трение скола о скол
  D spread;               // показатель Weibull: насколько прочность одного места отличается от другого
};
inline D priceOf(D tough, D young) { return tough * tough / young; }  // Irwin, 1957

struct Foot { bool shut = false; D grip = 0; };  // точка, где грани трещины упираются друг в друга; какая доля жёсткости вбок у неё осталась: 1 – не скользит

struct Link {
  int a, b;
  V centre, normal;  // от a к b
  D area, reach;     // площадь грани и расстояние между блоками поперёк неё
  D strength;        // именно этого места, Па
  bool whole = true;
  // Порванная связь не тянет. Её грани упираются друг в друга в четырёх точках: каждая давит, если сомкнута, и держит вбок трением (Coulomb).
  Foot foot[4];
  // Одинаковая жёсткость на отрыв и на сдвиг: только так сетка из неровных блоков растягивается как сплошное тело (Bolander и Saito, 1998, по памяти). Поперечного сжатия у неё нет.
  D hold(const Matter& m) const { return m.young * area / reach; }
  D bent() const { return area / 12.566370614; }  // момент инерции грани на её площадь, грань принята круглой
  D edge() const { return root(area / 3.14159265359); }

  Pair apart(const Pair* u, const V* at) const {
    return {u[b].move + cross(u[b].turn, centre - at[b]) - u[a].move - cross(u[a].turn, centre - at[a]), u[b].turn - u[a].turn};
  }
  // Сила и момент, которыми связь отвечает на расхождение блоков.
  Pair answer(const Pair& e, const Matter& m) const {
    const D k = hold(m);
    if (whole) return {e.move * k, e.turn * (k * bent()) + normal * (dot(e.turn, normal) * k * bent())};
    Pair f;
    for (int j = 0; j < 4; j++) if (foot[j].shut) {
      const V arm = spot(j), d = e.move + cross(e.turn, arm), in = normal * dot(d, normal), by = (in + (d - in) * foot[j].grip) * (k / 4);
      f.move += by; f.turn += cross(arm, by);
    }
    return f;
  }
  int feet() const { int n = 0; for (const Foot& f : foot) n += f.shut; return n; }
  // Точки стоят там, где четыре пружины сопротивляются изгибу так же, как целая грань.
  V spot(int j) const {
    const V side = cross(normal, __builtin_fabs(normal.x) < 0.6 ? V{1, 0, 0} : V{0, 1, 0}), one = side * (1 / len(side));
    const V way = j < 2 ? one : cross(normal, one);
    return way * ((j & 1 ? -1 : 1) * root(2 * bent()));
  }
  // Наибольшее растяжение на грани, Па: отрыв, изгиб и сдвиг вместе.
  D tension(const Pair& e, const Matter& m) const {
    const Pair f = answer(e, m);
    const D pull = dot(f.move, normal), twist = dot(f.turn, normal);
    const D open = pull / area + len(f.turn - normal * twist) * edge() / (area * bent());
    const D slide = len(f.move - normal * pull) / area + __builtin_fabs(twist) * edge() / (2 * area * bent());
    return open > 0 ? open / 2 + root(open * open / 4 + slide * slide) : 0;  // сжатую грань разрыв не открывает
  }
  // Какие точки сомкнуты и насколько держит трение: ровно столько, чтобы сила вбок не превысила rubs · давление. Возвращает, на сколько ньютонов ошибался прежний ответ.
  D meet(const Pair& e, const Matter& m) {
    const D k = hold(m) / 4;
    D wrong = 0;
    for (int j = 0; j < 4; j++) {
      const V d = e.move + cross(e.turn, spot(j));
      const D gap = dot(d, normal), slide = len(d - normal * gap);
      const bool shut = gap < 0;
      const D grip = !shut ? 0 : slide <= m.rubs * -gap ? 1 : m.rubs * -gap / slide;
      if (shut != foot[j].shut) wrong += k * __builtin_fabs(gap);
      wrong += k * slide * __builtin_fabs(grip - foot[j].grip);
      foot[j] = {shut, grip};
    }
    return wrong;
  }
  void mend() { whole = true; for (Foot& f : foot) f = {}; }
  D stored(const Pair& e, const Matter& m) const { return dot(e, answer(e, m)) / 2; }
};
}
