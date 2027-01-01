// Грань двух блоков. Пока цела, держит напряжением самих соседей; надорвалась – законом трещины; порвана – упор и трение.
// Так делают Radovitzky, Seagraves, Tupek и Noels (2010): жёсткий клей между блоками запер бы тело – оно мялось бы только всё целиком.
// Надрыв – когда хватило напряжения, разрыв – когда истрачена работа трещины (Camacho и Ortiz, 1996): нужны оба.
#pragma once
#include "block.hpp"
namespace law {
// Насколько площадка перегружена: 1 – на пределе. Растяжение и сдвиг рвут её вместе, сжатие добавляет трение – одной гладкой кривой, без скачка на границе между растянутым и сжатым:
// сдвиг² = (сцепление – трение · растяжение)² – (сцепление – трение · прочность)² (Carol, Prat и López, 1997, по памяти). Чистое растяжение даёт прочность, сильное сжатие – закон Кулона.
struct Grasp { D tears, clings, rubs;
  D load(D t, D q) const { const D pulls = rubs * tears / clings, left = 1 - pulls, k = pulls * (1 + left), x = rubs * t / clings, y = q / clings; return (x + root(x * x * left * left + k * y * y)) / k; }  // в долях сцепления: у резины оно огромное, и квадраты не влезали бы в число
  bool torn(D t, D q) const { return load(t, q) > 1; } };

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
  D price = 0, tears = 0;  // работа трещины здесь, Дж/м²; обычная прочность, Па
  D worn = 0, peak = 0;    // наибольшее раскрытие после надрыва, м; 0 – цела. Напряжение, при котором надорвалась
  V gap, shift;            // расхождение сейчас; начало отсчёта раскрытия – чтобы сила при надрыве не прыгнула
  V slid;                  // сдвиг, от которого трение отсчитывает упругую часть
  V presses, off;          // чем берега давят друг на друга, Па, и насколько точка b съехала вдоль грани a, м: давят они там, где касаются

  // Склейка, которая после надрыва не отпускает, а скользит (прут в бетоне): сколько держит на сдвиг, Па, и через сколько метров хода уже ничего. Слабеет прямой; 0 – не из таких.
  D hugs = 0, lets = 0;
  bool drags() const { return hugs > 0 && !spent; }
  bool whole() const { return worn == 0; }
  D last(D firm) const { return 2 * price / most(peak, tears) + peak / firm; }  // раскрытие, при котором истрачена вся работа трещины. Надорвалась под малой нагрузкой – раскроется не дальше обычного, а работы возьмёт меньше
  bool spent = false;      // работа трещины истрачена, берега свободны. Помним, а не сравниваем worn с last: в разных местах они округляются по-разному, и порванная грань местами числилась целой
  bool dead() const { return spent; }
  bool strangers() const { return worn >= PLENTY; }  // берега съехали дальше самой грани: соседями больше не будут

  // Цела: сила на грань a на единицу площади. pulls – напряжение соседей.
  V hold(const Matter& m, V pulls, V n, const Stay& stay, const Grasp& grasp, const M3& turn, Ledger& book, bool now = false) {
    const D far = len(gap), firm = stay.firm, calmed = stay.stored(far);
    const V f = pulls + gap * stay.at(far);
    const D t = dot(f, n);
    book.springs += area * calmed;
    if (!now && !grasp.torn(t, len(f - n * t))) return f;
    if (m.slips > 0) {  // отрыв она больше не держит, сдвиг – держит
      const V side = f - n * t; const D press = least(t, 0);
      hugs = m.clings; lets = 2 * m.slips / m.clings; peak = len(f - n * press); worn = most(peak, m.tears) / firm; grips = (hugs - m.rubs * press) / firm;
      shift = inverse(turn) * (f * (1 / firm) - gap); slid = {};
      const D fresh = area * ((dot(side, side) + press * press) / (2 * firm) - calmed); book.cracks -= fresh; book.springs += fresh;
      return side + n * press;
    }
    peak = len(f - n * least(t, 0)); worn = peak / firm;
    // Мягкое: сам упор прогнут сильнее, чем раскрывается трещина. Следить не за чем, рвётся сразу. Сжатое – нет: берега ещё держат друг друга. Берега сходятся там, где разошлись: отсчёт – от нынешнего расхождения.
    if (t > 0 && 2 * worn > last(firm)) { worn = last(firm); spent = true; grips = 0; shift = inverse(turn) * gap * -1; slid = {}; book.springs -= area * calmed; book.cracks += area * calmed; return {}; }
    shift = inverse(turn) * (f * (1 / firm) - gap); slid = (f - n * t) * (1 / firm);
    const D fresh = area * (peak * worn / 2 - calmed);  // запас упора в новом отсчёте – не новая энергия
    book.cracks -= fresh; book.springs += fresh;
    return f;
  }
  // Блок рядом рассечён трещиной целиком: держаться не за что. Работу она уже взяла в нём самом, здесь остаётся отдать запас.
  void sever(const Matter& m, V n, D firm, const M3& turn, Ledger& book) {
    if (whole() || dead()) return;
    if (hugs > 0) { const V apart = gap + turn * shift, side = apart - n * dot(apart, n), bent = side - slid; book.cracks += area * firm / 2 * dot(bent, bent); spent = true; slid = side; return; }
    const V apart = gap + turn * shift; const D up = most(dot(apart, n), 0), end = last(firm), first = peak / firm;
    const V side = apart - n * dot(apart, n);
    book.cracks += area * firm / 2 * least(1, most(0, first / worn * (end - worn) / (end - first))) * (dot(side, side) + up * up);
    worn = end; spent = true; slid = side;
  }
  // Надорванная. Пока ищут равновесие, она – простая пружина: сколько осталось сцепления и каков предел трения, известно заранее, и меняет их только learn. Иначе предел зависит от ответа, и поиск ходит по кругу.
  V open(const Matter& m, V n, D firm, D, const M3& turn, Ledger& book) {
    presses = {};
    if (strangers()) return {};
    const V apart = gap + turn * shift; const D up = dot(apart, n); const V side = apart - n * up;
    off = side;
    if (spent || hugs > 0) return rub(firm, side, up, n, book);
    const D left = holds(firm), across = up > 0 ? left : 1;
    book.springs += area * firm / 2 * (dot(side, side) * left + up * up * across);
    slid = side; presses = n * (firm * up * (across - left));
    return side * (firm * left) + n * (firm * up * across);
  }
  // Равновесие найдено: запомнить, насколько раскрылась и с какой силой теперь трётся. true – изменилось заметно, равновесие надо искать снова.
  // Слабеет ступеньками, не мельче teeth-й доли пути (saw-tooth, Rots): у каждой ступеньки ответ положительный. strong – с чем сравнивать, Па.
  bool learn(const Matter& m, V n, D firm, D wide, const M3& turn, D& cracks) {
    if (whole() || strangers()) return false;
    const V apart = gap + turn * shift; const D up = dot(apart, n); const V side = apart - n * up;
    if (drags()) {  // отошла дальше, чем рвётся отрыв, или проехала всё – свободна
      const D left = 1 - len(slid) / lets; spent = left <= 0 || up > 2 * price / tears;
      const D now = m.rubs * most(0, -up) + (spent ? 0 : hugs * left / firm), was = grips; grips = now;
      return (now > was ? now - was : was - now) * firm > D(0.05) * hugs;
    }
    if (spent) {
      if (dot(apart, apart) > 4 * wide * wide) { worn = PLENTY; slid = {}; return false; }
      const D now = m.rubs * most(0, -up), was = grips; grips = now;
      return (now > was ? now - was : was - now) * firm > D(0.05) * tears;
    }
    const D end = last(firm), first = peak / firm, far = root(most(up, 0) * most(up, 0) + dot(side, side));
    if (far <= worn * D(1.01)) return false;
    const D next = least(end, most(far, worn + (end - first) / teeth));
    const D was = holds(firm);
    worn = next; spent = far >= end || next >= end; grips = m.rubs * most(0, -up);
    cracks += area * firm / 2 * (was - (spent ? 0 : holds(firm))) * far * far;  // ровно столько, сколько отдала пружина: по кривой вышло бы больше, ступенька заходит дальше нынешнего раскрытия
    return true;
  }
  static constexpr D teeth = 8;
  D grips = 0;             // предел трения, м упругого сдвига: какой был в последнем равновесии
  D holds(D firm) const { const D end = last(firm), first = peak / firm; return least(1, most(0, first / worn * (end - worn) / (end - first))); }
  // Как точка отвечает на малую добавку, Па/м: along – вдоль грани, up – поперёк; туда, куда скользит (way), не пружинит.
  struct Slack { D firm = 0, side = 0, less = 0; V way, n; V operator()(V d) const { const V u = n * dot(n, d); return u * firm + (d - u) * side - way * (less * dot(way, d)); } };
  Slack slack(const Matter& m, D firm, const M3& turn, V n) const {
    if (strangers()) return {};
    const V apart = gap + turn * shift; const D up = dot(apart, n);
    if (!spent && hugs <= 0) { const D left = firm * holds(firm); return {up < 0 ? firm : left, left, 0, {}, n}; }
    if (up >= 0 && spent) return {};
    const V bent = apart - n * up - slid0; const D far = len(bent), near = up < 0 ? firm : 0;
    if (far <= grips) return {near, firm, 0, {}, n};
    const D side = firm * grips / most(far, D(1e-12)); return {near, side, side, bent * (1 / most(far, D(1e-12))), n};
  }

 private:
  V slid0;                 // откуда считали сдвиг в этой пробе
  V rub(D firm, V side, D open, V n, Ledger& book) {
    slid0 = slid;
    if (open >= 0 && spent) { slid = side; return {}; }
    const D press = least(open, 0);
    V bent = side - slid; const D far = len(bent);
    if (far > grips) { book.rubbed += area * firm * grips * (far - grips); bent = bent * (grips / far); slid = side - bent; }
    book.springs += area * firm / 2 * (dot(bent, bent) + press * press);
    presses = n * (press * firm);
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
  D eases = PLENTY, drawn = 0;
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
