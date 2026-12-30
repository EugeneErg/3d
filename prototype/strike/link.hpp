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

struct Foot { bool shut = false; D grip = 0, bound = 0; };  // точка, где грани трещины упираются друг в друга; какая доля жёсткости вбок у неё осталась (1 – не скользит); больше какой силы вбок трение не держит, Н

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
    for (int j = 0; j < 4; j++) if (foot[j].shut || foot[j].grip > 0) {
      const V arm = spot(j), d = e.move + cross(e.turn, arm), in = normal * dot(d, normal), by = (in * (foot[j].shut ? 1 : 0) + (d - in) * foot[j].grip) * (k / 4);
      f.move += by; f.turn += cross(arm, by);
    }
    return f;
  }
  int feet() const { int n = 0; for (const Foot& f : foot) n += f.shut || f.grip > 0; return n; }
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
  // При данном пределе трения у порванной связи есть энергия, и она выпукла: равновесие одно, и спуск к нему не может заблудиться.
  // Ниже – энергия, сила и жёсткость точек; пределы обновляет bind.
  D energy(const Pair& e, const Matter& m) const {
    const D k = hold(m) / 4;
    D sum = 0;
    for (int j = 0; j < 4; j++) {
      const V d = e.move + cross(e.turn, spot(j));
      const D gap = dot(d, normal), slide = len(d - normal * gap), b = foot[j].bound;
      if (gap < 0) sum += k * gap * gap / 2;
      sum += k * slide <= b ? k * slide * slide / 2 : b * slide - b * b / (2 * k);
    }
    return sum;
  }
  // Какие точки сомкнуты и насколько скользят при таком расхождении.
  void look(const Pair& e, const Matter& m) {
    const D k = hold(m) / 4;
    for (int j = 0; j < 4; j++) {
      const V d = e.move + cross(e.turn, spot(j));
      const D gap = dot(d, normal), slide = len(d - normal * gap), b = foot[j].bound;
      foot[j].shut = gap < 0;
      foot[j].grip = k * slide <= b ? (b > 0 ? 1 : 0) : b / (k * slide);
    }
  }
  // Предел трения – rubs · давление (Coulomb). Возвращает, на сколько ньютонов он изменился.
  D bind(const Pair& e, const Matter& m) {
    const D k = hold(m) / 4;
    D wrong = 0;
    for (int j = 0; j < 4; j++) {
      const D gap = dot(e.move + cross(e.turn, spot(j)), normal), b = gap < 0 ? m.rubs * k * -gap : 0;
      wrong += __builtin_fabs(b - foot[j].bound);
      foot[j].bound = b;
    }
    return wrong;
  }
  void mend() { whole = true; for (Foot& f : foot) f = {}; }
  D stored(const Pair& e, const Matter& m) const { return dot(e, answer(e, m)) / 2; }
};
}
