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

// Точка, где грани трещины упираются друг в друга. Сила в ней – ближайшая к упругой из тех, что позволяет трение (Coulomb): это выпуклая энергия, и равновесие у неё одно (Anitescu, 2006, по памяти).
// Цена: скользя, грани расходятся на rubs от пути. У шероховатого скола гранита так и есть, но меньше.
struct Foot { enum { open, stuck, slides } state = open; V along; D side = 0; };  // along – куда скользит; side – насколько сопротивляется повороту этого направления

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
    for (int j = 0; j < 4; j++) if (foot[j].state != Foot::open) {
      const V arm = spot(j), by = press(j, e.move + cross(e.turn, arm), m.rubs) * (k / 4);
      f.move += by; f.turn += cross(arm, by);
    }
    return f;
  }
  // Сила в точке при единичной жёсткости и нынешнем состоянии: линейна по расхождению d.
  V press(int j, V d, D rubs) const {
    if (foot[j].state == Foot::stuck) return d;
    if (foot[j].state == Foot::open) return {};
    const V t = foot[j].along, edge = t * rubs - normal, across = cross(normal, t);
    return edge * (dot(edge, d) / (1 + rubs * rubs)) + across * (dot(across, d) * foot[j].side);
  }
  int feet() const { int n = 0; for (const Foot& f : foot) n += f.state != Foot::open; return n; }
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
  // Состояние точек при таком расхождении.
  void look(const Pair& e, const Matter& m) {
    for (int j = 0; j < 4; j++) {
      const V d = e.move + cross(e.turn, spot(j));
      const D deep = -dot(d, normal);
      const V t = d + normal * deep;
      const D slide = len(t), rubs = m.rubs;
      Foot& f = foot[j];
      if (slide <= rubs * deep) f = {deep > 0 ? Foot::stuck : Foot::open, {}, 0};
      else if (rubs * slide <= -deep) f = {Foot::open, {}, 0};
      else f = {Foot::slides, t * (1 / slide), rubs * (deep + rubs * slide) / ((1 + rubs * rubs) * slide)};
    }
  }
  void mend() { whole = true; for (Foot& f : foot) f = {}; }
  D stored(const Pair& e, const Matter& m) const { return dot(e, answer(e, m)) / 2; }
};
}
