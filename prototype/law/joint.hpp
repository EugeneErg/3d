// Грань двух блоков. Пока цела, держит напряжением самих соседей; надорвалась – законом трещины; порвана – упор и трение.
// Так делают Radovitzky, Seagraves, Tupek и Noels (2010): жёсткий клей между блоками запер бы тело – оно мялось бы только всё целиком.
// Надрыв – когда хватило напряжения, разрыв – когда истрачена работа трещины (Camacho и Ortiz, 1996): нужны оба.
#pragma once
#include "block.hpp"
namespace law {
inline D straining(D t, D q) { return t / 2 + root(t * t / 4 + q * q); }  // наибольшее растяжение на площадке
// Рвётся ли площадка: растянутая – от растяжения, сжатая – скользит, если сдвиг одолел и сцепление, и трение (Camacho и Ortiz, 1996; Coulomb).
struct Grasp { D tears, clings, rubs; bool torn(D t, D q) const { return t > 0 ? straining(t, q) > tears : q + rubs * t > clings; } };

// Упор: гасит дрожь между целыми блоками. Он – то же вещество, поэтому за limit слабеет до жёсткости порядка самого предела, но не отпускает: иначе грань раскрывалась бы сама, без сил.
struct Stay {
  D firm, limit, slope;  // Па/м; Па; Па/м за пределом
  D sag() const { return limit / firm; }
  D at(D far) const { const D s = sag(); return far > s ? (limit + slope * (far - s)) / far : firm; }  // сила на расхождение
  D stored(D far) const { const D s = sag(); return far > s ? limit * s / 2 + (far - s) * (limit + slope * (far - s) / 2) : firm * far * far / 2; }  // Дж/м²
};
// Точка грани, на которой надрыв близок или уже был.
struct Joint {
  V at_a, at_b;
  D area;
  D worn = 0, peak = 0;    // наибольшее раскрытие после надрыва, м; 0 – цела. Напряжение, при котором надорвалась
  V gap, shift;            // расхождение сейчас; начало отсчёта раскрытия – чтобы сила при надрыве не прыгнула
  V slid;                  // сдвиг, от которого трение отсчитывает упругую часть
  V presses, off;          // чем берега давят друг на друга, Па, и насколько точка b съехала вдоль грани a, м: давят они там, где касаются

  bool whole() const { return worn == 0; }
  D last(const Matter& m, D firm) const { return 2 * m.price / most(peak, m.tears) + peak / firm; }  // раскрытие, при котором истрачена вся работа трещины. Надорвалась под малой нагрузкой – раскроется не дальше обычного, а работы возьмёт меньше
  bool spent = false;      // работа трещины истрачена, берега свободны. Помним, а не сравниваем worn с last: в разных местах они округляются по-разному, и порванная грань местами числилась целой
  bool dead() const { return spent; }
  bool strangers() const { return worn >= PLENTY; }  // берега съехали дальше самой грани: соседями больше не будут

  // Цела: сила на грань a на единицу площади. pulls – напряжение соседей.
  V hold(const Matter& m, V pulls, V n, const Stay& stay, const Grasp& grasp, const M3& turn, Ledger& book) {
    const D far = len(gap), firm = stay.firm, calmed = stay.stored(far);
    const V f = pulls + gap * stay.at(far);
    const D t = dot(f, n);
    book.springs += area * calmed;
    if (!grasp.torn(t, len(f - n * t))) return f;
    peak = len(f - n * least(t, 0)); worn = peak / firm;
    // Мягкое: сам упор прогнут сильнее, чем раскрывается трещина. Следить не за чем, рвётся сразу. Сжатое – нет: берега ещё держат друг друга. Берега сходятся там, где разошлись: отсчёт – от нынешнего расхождения.
    if (t > 0 && 2 * worn > last(m, firm)) { worn = last(m, firm); spent = true; shift = inverse(turn) * gap * -1; slid = {}; book.springs -= area * calmed; book.cracks += area * calmed; return {}; }
    shift = inverse(turn) * (f * (1 / firm) - gap); slid = (f - n * t) * (1 / firm);
    const D fresh = area * (peak * worn / 2 - calmed);  // запас упора в новом отсчёте – не новая энергия
    book.cracks -= fresh; book.springs += fresh;
    return f;
  }
  // Блок рядом рассечён трещиной целиком: держаться не за что. Работу она уже взяла в нём самом, здесь остаётся отдать запас.
  void sever(const Matter& m, V n, D firm, const M3& turn, Ledger& book) {
    if (whole() || dead()) return;
    const V apart = gap + turn * shift; const D up = most(dot(apart, n), 0), end = last(m, firm), first = peak / firm;
    const V side = apart - n * dot(apart, n);
    book.cracks += area * firm / 2 * least(1, most(0, first / worn * (end - worn) / (end - first))) * (dot(side, side) + up * up);
    worn = end; spent = true; slid = side;
  }
  // Слабеет по мере раскрытия, потом упирается и трётся.
  V open(const Matter& m, V n, D firm, D wide, const M3& turn, Ledger& book) {
    presses = {};
    if (strangers()) return {};
    const V apart = gap + turn * shift;
    const D up = dot(apart, n);
    const V side = apart - n * up;
    off = side;
    if (dead() && dot(apart, apart) > 4 * wide * wide) { worn = PLENTY; slid = {}; return {}; }  // 2 · wide – поперечник грани
    if (dead()) return rub(m, firm, side, up, n, book);
    const D end = last(m, firm), first = peak / firm, far = root(most(up, 0) * most(up, 0) + dot(side, side));
    if (far > worn) book.cracks += area * peak / 2 * end / (end - first) * (least(far, end) - worn), worn = far, spent = far >= end;
    const D left = least(1, most(0, first / worn * (end - worn) / (end - first))), across = up > 0 ? left : 1;
    book.springs += area * firm / 2 * (dot(side, side) * left + up * up * across);
    slid = side; presses = n * (firm * up * (across - left));
    return side * (firm * left) + n * (firm * up * across);
  }
  // Как раскрытая точка отвечает на малую добавку: firm – во все стороны, Па/м; вдоль way – на less мягче: открываясь дальше, она слабеет, и ответ там отрицательный.
  struct Slack { D firm = 0, less = 0; V way; V operator()(V d) const { return d * firm - way * (less * dot(way, d)); } };
  Slack slack(const Matter& m, D firm, const M3& turn, V n) const {
    if (strangers()) return {};
    const V apart = gap + turn * shift; const D up = dot(apart, n);
    if (up < 0) return {firm, 0, {}};
    if (dead()) return {};
    const D end = last(m, firm), first = peak / firm, far = len(apart), left = firm * least(1, most(0, first / worn * (end - worn) / (end - first)));
    if (far < worn * D(0.99999)) return {left, 0, {}};
    return {left, left + peak / (end - first), apart * (1 / far)};
  }

 private:
  V rub(const Matter& m, D firm, V side, D open, V n, Ledger& book) {
    if (open >= 0) { slid = side; return {}; }
    V bent = side - slid;
    const D far = len(bent), limit = m.rubs * -open;
    if (far > limit) { book.rubbed += area * firm * limit * (far - limit); bent = bent * (limit / far); slid = side - bent; }
    book.springs += area * firm / 2 * (dot(bent, bent) + open * open);
    presses = n * (open * firm);
    return bent * firm + presses;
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
  V gap; M3 tilt;                // среднее расхождение и его наклон
  D bears = 0, less = 0;         // чем упор держит сейчас, Па/м; насколько мягче туда, куда он растянут
  V way; M3 leans;               // куда растянут: среднее и наклон, вместе единица

  struct Pull { V force; M3 turn; V even; M3 along; bool near; };  // Н на середину грани a; Н·м на её наклон; то же на площадь: в середине и вдоль грани; близок ли надрыв
  Pull hold(V pulls, V n, const Stay& stay, const Grasp& grasp, Ledger& book) {
    const M3 part = tilt * spread;
    const D far = root(dot(gap, gap) + dot(part, tilt));
    bears = stay.at(far); less = 0;
    if (far > stay.sag()) less = bears - stay.slope, way = gap * (1 / far), leans = tilt * (1 / far);
    book.springs += area * stay.stored(far);
    // Оценка сверху, без перебора точек. Близко к прочности – точки проверит тот, кто спрашивал.
    const D more = bears * (len(gap) + root(dot(tilt, tilt)) * wide), t = dot(pulls, n);
    const V even = pulls + gap * bears;
    return {even * area, part * (bears * area), even, tilt * bears, grasp.torn(t + more, len(pulls - n * t) + more)};
  }
  // Как упор ответит на малую добавку к расхождению и наклону, Па/м.
  void answer(V& more, M3& bend) const {
    const D along = less > 0 ? less * (dot(way, more) + dot(leans * spread, bend)) : 0;
    more = more * bears - way * along; bend = bend * bears - leans * along;
  }
};
}
