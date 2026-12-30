// Грань двух блоков. Пока цела, держит напряжением самих соседей; надорвалась – законом трещины; порвана – упор и трение.
// Так делают Radovitzky, Seagraves, Tupek и Noels (2010): жёсткий клей между блоками запер бы тело – оно мялось бы только всё целиком.
// Надрыв – когда хватило напряжения, разрыв – когда истрачена работа трещины (Camacho и Ortiz, 1996): нужны оба.
#pragma once
#include "block.hpp"
namespace law {
inline D straining(D t, D q) { return t > 0 ? t / 2 + root(t * t / 4 + q * q) : 0; }  // наибольшее растяжение на площадке; сжатую грань разрыв не открывает

// Точка грани, на которой надрыв близок или уже был.
struct Joint {
  V at_a, at_b;
  D area;
  V crept;                 // сколько расхождения уже утекло, пока цела. Повёрнуто с блоком a, как и shift
  D worn = 0, peak = 0;    // наибольшее раскрытие после надрыва, м; 0 – цела. Напряжение, при котором надорвалась
  V tied;                  // то, чем держит утёкшее или сдвинутое начало отсчёта; тянет форму блока a (как Seam::Pull::drag), Па
  V gap, shift;            // расхождение сейчас; начало отсчёта раскрытия – чтобы сила при надрыве не прыгнула
  V slid;                  // сдвиг, от которого трение отсчитывает упругую часть

  bool whole() const { return worn == 0; }
  D last(const Matter& m, D firm) const { return 2 * m.price / peak + peak / firm; }  // раскрытие, при котором истрачена вся работа трещины
  bool dead(const Matter& m, D firm) const { return worn > 0 && worn >= last(m, firm); }

  // Цела: сила на грань a на единицу площади. pulls – напряжение соседей, limit – сколько держит вещество на сдвиг.
  V hold(V pulls, V n, D firm, D limit, D strength, const M3& turn, Ledger& book) {
    V calms = (gap - turn * crept) * firm;
    const D much = len(calms);
    if (much > limit) { book.heat += area * limit * (much - limit) / firm; calms = calms * (limit / much); crept = inverse(turn) * (gap - calms * (1 / firm)); }
    tied = calms;
    const V f = pulls + calms;
    const D t = dot(f, n), calmed = dot(calms, calms) / firm / 2;
    book.springs += area * calmed;
    if (straining(t, len(f - n * t)) <= strength) return f;
    peak = len(f); worn = peak / firm; shift = inverse(turn) * (f * (1 / firm) - gap); slid = (f - n * t) * (1 / firm);
    const D fresh = area * (peak * worn / 2 - calmed);  // запас упора в новом отсчёте – не новая энергия
    book.cracks -= fresh; book.springs += fresh;
    return f;
  }
  // Слабеет по мере раскрытия, потом упирается и трётся.
  V open(const Matter& m, V n, D firm, const M3& turn, Ledger& book) {
    const V apart = gap + turn * shift;
    const D up = dot(apart, n);
    const V side = apart - n * up;
    if (dead(m, firm)) return rub(m, firm, side, up, n, book);
    const D end = last(m, firm), first = peak / firm, far = root(most(up, 0) * most(up, 0) + dot(side, side));
    if (far > worn) book.cracks += area * peak / 2 * end / (end - first) * (least(far, end) - worn), worn = far;
    const D left = least(1, most(0, first / worn * (end - worn) / (end - first))), across = up > 0 ? left : 1;
    book.springs += area * firm / 2 * (dot(side, side) * left + up * up * across);
    slid = side;
    return side * (firm * left) + n * (firm * up * across);
  }

 private:
  V rub(const Matter& m, D firm, V side, D open, V n, Ledger& book) {
    if (open >= 0) { slid = side; return {}; }
    V bent = side - slid;
    const D far = len(bent), limit = m.rubs * -open;
    if (far > limit) { book.rubbed += area * firm * limit * (far - limit); bent = bent * (limit / far); slid = side - bent; }
    book.springs += area * firm / 2 * (dot(bent, bent) + open * open);
    return bent * firm + n * (open * firm);
  }
};
// Целая грань. Расхождение вдоль неё линейно: среднее и наклон заменяют все её точки.
struct Seam {
  int a, b;                      // блоки
  V at_a, at_b, normal;          // середина грани в обоих блоках; нормаль от a к b, в покое
  D area, firm, strength;        // м²; Па/м; Па, именно этого места
  int first = 0, count = 0;      // её точки
  D wide = 0; M3 spread;         // м до дальней точки; второй момент точек, м²
  bool whole = true;             // false – какая-то точка надорвалась, дальше считаем по точкам
  D keeps = 1;                   // какая доля упора осталась упругой
  V gap, crept; M3 tilt, bent;   // среднее расхождение и его наклон; сколько из них уже утекло (повёрнуто с блоком a)

  struct Pull { V force; M3 turn, drag; V even; M3 along; bool near; };  // Н на середину грани a; Н·м на её наклон; Н·м на форму блока a от того, что утёкшее повёрнуто с ним: без неё тело закручивало бы само себя; то же на площадь: в середине и вдоль грани; близок ли надрыв
  Pull hold(V pulls, V n, D limit, const M3& turn, Ledger& book) {
    V calms = gap - turn * crept;  // упор гасит дрожь между блоками. Сам он – то же вещество, поэтому больше его предела не держит
    M3 leans = tilt - turn * bent, part = leans * spread;
    D much = root(dot(calms, calms) + dot(part, leans)) * firm;
    keeps = 1;
    if (much > limit) {
      const D keep = keeps = limit / much;
      book.heat += area * limit * (much - limit) / firm;
      calms = calms * keep; leans = leans * keep; part = part * keep; much = limit;
      const M3 back = inverse(turn);
      crept = back * (gap - calms); bent = back * (tilt - leans);
    }
    book.springs += area * much * much / firm / 2;
    // Оценка сверху, без перебора точек. Близко к прочности – точки проверит тот, кто спрашивал.
    const D more = firm * (len(calms) + root(dot(leans, leans)) * wide), t = dot(pulls, n);
    const V even = pulls + calms * firm;
    M3 drag = part * flip(bent) * (firm * area); add(drag, calms, crept, firm * area);
    return {even * area, part * (firm * area), drag, even, leans * firm, straining(t + more, len(pulls - n * t) + more) > strength};
  }
};
}
