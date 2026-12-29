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

struct Link {
  int a, b;
  V centre, normal;  // от a к b
  D area, reach;     // площадь грани и расстояние между блоками поперёк неё
  D strength;        // именно этого места, Па
  bool whole = true, shut = false, stuck = false;  // порванная связь не тянет, но сомкнутая – давит, а пока не скользит – держит и вбок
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
    if (shut) return {(stuck ? e.move : normal * dot(e.move, normal)) * k, {}};
    return {};
  }
  // Наибольшее растяжение на грани, Па: отрыв, изгиб и сдвиг вместе.
  D tension(const Pair& e, const Matter& m) const {
    const Pair f = answer(e, m);
    const D pull = dot(f.move, normal), twist = dot(f.turn, normal);
    const D open = pull / area + len(f.turn - normal * twist) * edge() / (area * bent());
    const D slide = len(f.move - normal * pull) / area + __builtin_fabs(twist) * edge() / (2 * area * bent());
    return open > 0 ? open / 2 + root(open * open / 4 + slide * slide) : 0;  // сжатую грань разрыв не открывает
  }
  // Сомкнута ли порванная связь и скользит ли она (Coulomb). Возвращает, изменилось ли что-то.
  bool meet(const Pair& e, const Matter& m) {
    const D gap = dot(e.move, normal);
    const bool now = gap < 0, holds = now && len(e.move - normal * gap) <= m.rubs * -gap;
    const bool changed = now != shut || holds != stuck;
    shut = now; stuck = holds;
    return changed;
  }
  D stored(const Pair& e, const Matter& m) const { return dot(e, answer(e, m)) / 2; }
};
}
