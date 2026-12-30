// Точка на грани двух блоков. Пока цела, держит напряжением самих соседей; надорвалась – законом трещины; порвана – упор и трение.
// Так делают Radovitzky, Seagraves, Tupek и Noels (2010): жёсткий клей между блоками запер бы тело – оно мялось бы только всё целиком.
// Надрыв – когда хватило напряжения, разрыв – когда истрачена работа трещины (Camacho и Ortiz, 1996): нужны оба.
#pragma once
#include "block.hpp"
namespace law {
struct Joint {
  int a, b;                // блоки
  V at_a, at_b, normal;    // от a к b, в покое
  D area, firm, strength;  // м²; Па/м; Па, именно этого места
  D worn = 0, peak = 0;    // наибольшее раскрытие после надрыва, м; 0 – цела. Напряжение, при котором надорвалась
  V gap;                   // расхождение сейчас
  V crept, shift;          // сколько расхождения уже утекло; начало отсчёта раскрытия – чтобы сила при надрыве не прыгнула. Повёрнуты с блоком a
  V slid;                  // сдвиг, от которого трение отсчитывает упругую часть

  bool whole() const { return worn == 0; }
  D last(const Matter& m) const { return 2 * m.price / peak + peak / firm; }  // раскрытие, при котором истрачена вся работа трещины
  bool dead(const Matter& m) const { return worn > 0 && worn >= last(m); }

  // Цела. pulls – напряжение соседей на грани a, limit – сколько держит вещество на сдвиг. broke – только что надорвалась.
  V hold(V pulls, V n, D limit, const M3& turn, bool& broke, Ledger& book) {
    V calms = (gap - turn * crept) * firm;  // гасит дрожь между блоками. Само – то же вещество, поэтому больше его предела не держит
    const D much = len(calms);
    if (much > limit) { book.heat += area * limit * (much - limit) / firm; calms = calms * (limit / much); crept = back(turn, gap - calms * (1 / firm)); }
    const V f = pulls + calms;
    const D t = dot(f, n), q = len(f - n * t);
    broke = t > 0 && t / 2 + root(t * t / 4 + q * q) > strength;  // наибольшее растяжение; сжатую грань разрыв не открывает
    if (!broke) { book.springs += area / firm / 2 * dot(calms, calms); return f; }
    peak = root(t * t + q * q); worn = peak / firm; shift = back(turn, f * (1 / firm) - gap); slid = f * (1 / firm) - n * (t / firm);
    book.cracks -= area / firm / 2 * (peak * peak - dot(calms, calms));  // запас упора в новом отсчёте – не новая энергия
    book.springs += area / firm / 2 * peak * peak;
    return f;
  }
  // Надорвана: слабеет по мере раскрытия, потом упирается и трётся.
  V open(const Matter& m, V n, const M3& turn, Ledger& book) {
    const V apart = gap + turn * shift;
    const D up = dot(apart, n);
    const V side = apart - n * up;
    if (dead(m)) return rub(m, side, up, n, book);
    const D end = last(m), first = peak / firm, far = root(most(up, 0) * most(up, 0) + dot(side, side));
    if (far > worn) book.cracks += area * peak / 2 * end / (end - first) * (least(far, end) - worn), worn = far;
    const D left = least(1, most(0, first / worn * (end - worn) / (end - first))), across = up > 0 ? left : 1;
    book.springs += area * firm / 2 * (dot(side, side) * left + up * up * across);
    slid = side;
    return side * (firm * left) + n * (firm * up * across);
  }

 private:
  static V back(const M3& turn, V v) { return inverse(turn, det(turn)) * v; }
  V rub(const Matter& m, V side, D open, V n, Ledger& book) {
    if (open >= 0) { slid = side; return {}; }
    V bent = side - slid;
    const D far = len(bent), limit = m.rubs * -open;
    if (far > limit) { book.rubbed += area * firm * limit * (far - limit); bent = bent * (limit / far); slid = side - bent; }
    book.springs += area * firm / 2 * (dot(bent, bent) + open * open);
    return bent * firm + n * (open * firm);
  }
};
}
