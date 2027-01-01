// Крупный шаг: не следит за волной, а ищет, где всё уравновесится к концу шага. Закон, грани и касания – те же, что у прямого шага.
// Так считают железо и песок крупными шагами Li и др. (Energetically Consistent Inelasticity, 2022): течение входит в сам поиск, а не после него.
// Newton по силам; поправка – сопряжёнными направлениями, без матрицы: нужен только ответ сил на пробный сдвиг.
// Тел может быть несколько: толкая друг друга, они ищут равновесие вместе. Новых трещин этот путь не ведёт: грань, которая надорвалась бы, помечается в broke, дальше – прямой шаг (snap.hpp). Готовые трещины держит.
#pragma once
#include "meet.hpp"
namespace law {
class Slow {
 public:
  static constexpr D close = 2e-3;                     // какая доля сил может остаться неуравновешенной. Точность
  static constexpr D dim = 1.5e-4f;                    // деформация, мельче доли close от которой числа обычной точности не различают: шум напряжений
  static constexpr D grain = 1.2e-7f;                  // зерно чисел обычной точности: 2⁻²³
  static constexpr int rounds = 20, tries = 150;       // поправок на шаг; проб на поправку. Больше не считаем: остаток скажем
  static constexpr int patience = 1000;                // проб на весь шаг: не уложились – опора проходит за кадр меньше, но кадр не ждёт
  static constexpr int tremor = 300;                   // то же на дрожь одного летящего тела: она уступает кадру первой
  static constexpr int halves = 6;                     // сколько раз шаг может поделиться пополам
  static constexpr int most_ = 2, maxAll = Body::maxBlocks * most_;  // тел в одном поиске
  int took = 0, tried = 0, parts = 0; D left = 0; bool broke = false;  // поправок, проб, на сколько частей поделился шаг; худший остаток
  bool idle = false, stuck = false;  // никто не давит, вещество распрямилось: дальше это жёсткий кусок; шаг дался не весь, опора прошла меньше

  void open() { split = 0; chases = idle = stuck = broke = false; }  // новое тело: прежнего не помним
  // Одно тело между опорами, которые едут сами: отдачи они здесь не чувствуют.
  void step(Body& b, D dt) {
    Body* one_[1] = {&b};
    take(one_, 1, nullptr);
    drive(dt); const bool pressed = b.met(); drive(-dt);
    if (!pressed && idle) { drive(dt); b.time += dt; return; }
    if (pressed || chases) {
      idle = false; go_(dt, 0);
      chases = false;
      for (int k = 0; k < b.touches; k++) chases |= !pressed && b.around[b.touch[k].obstacle]->drives();
      split = stuck ? (split < halves ? split + 1 : halves) : parts <= 1 << split && split > 0 ? split - 1 : split;
      return;
    }
    // Давить перестали. Стоять на трёх точках – дело мира жёстких тел, а не закона: здесь вещество только распрямляется, само по себе.
    b.alone = true;
    for (int k = 0; k < n; k++) at[k]->v = {}, at[k]->df = {};
    // Не далось целиком – распрямляется мельче и продолжит в следующем кадре: за короткое время инерция держит, и найти ответ легче.
    // Сохранять можно только сошедшееся: в промежуточной пробе вещество «утекло» бы туда, куда не текло.
    D part = dt;
    for (idle = true; !attempt(part); idle = false) {
      back(part); part /= 4;
      // Сразу не распрямиться: сжато так, что идёт следом за уходящей опорой, а не отскакивает от неё.
      if (part < dt / 300) { b.alone = stuck = false; tried = 0; chases = true; go_(dt, 0); return; }
    }
    parts++;
    b.alone = false;
    drive(dt - part); b.time += dt - part;
    b.rest();
    if (b.met()) {  // распрямилось бы сквозь плиту: значит, плита ещё держит
      drive(part - dt); b.time -= dt - part; back(part);
      idle = false; chases = true; go_(dt, 0);
      return;
    }
    for (int k = 0; k < n; k++) at[k]->v = {}, at[k]->df = {};
    for (int k = 0; k < b.outer; k++) for (V& t : b.skin[k].bent) t = {};
    b.touches = 0;
  }
  // Летящее тело само по себе, в осях, которые летят с ним: пружинит обратно и дрожит. Скорости блоков – только дрожь, без движения целиком.
  // Дрожь короче шага гаснет. false – за tremor проб ответ не нашёлся, форма осталась, какой была: звать снова с шагом мельче.
  bool quiver(Body& b, D dt) {
    Body* one_[1] = {&b};
    take(one_, 1, nullptr);
    b.alone = true; limit = tremor;
    const bool found = attempt(dt);
    if (!found) back(dt);
    b.alone = false; limit = patience;
    return found;
  }
  // Несколько свободных тел, которые толкают друг друга. Возвращает, сколько времени прошло на самом деле.
  D step(Body* const* list, int count, Meeting& meet, D dt) {
    take(list, count, &meet);
    const double was_ = list[0]->time;
    go_(dt, 0);
    return D(list[0]->time - was_);
  }


 protected:
  struct Way { V u; M3 h; };  // сдвиг блока и изменение формы – или сила и то, что тянет форму
  struct Was { V moved, v; M3 bent, df, settled; Inside in; D firm; };
  struct Bent { V by[Skin::most_]; D sunk[Skin::most_]; Skin::Met met; };
  bool chases = false;  // вещество распрямляется вслед за уходящей опорой и не отстаёт от неё
  int limit = patience;
  int split = 0;        // с какого деления начинать: в прошлый раз крупнее не далось
  Body* body[most_]; int bodies = 0, from[most_ + 1], n = 0; Meeting* meet = nullptr;
  Block* at[maxAll]; D h; bool torn;
  Way go[maxAll], fix[maxAll], rest[maxAll], look_[maxAll], pull[maxAll], eased[maxAll], first[maxAll];
  M3 mass[maxAll], ease[maxAll]; D light[maxAll];
  Joint joint[most_][Body::maxJoints];  // точки готовых трещин в начале шага. Своя память у каждого счёта: шаг растянут на много вызовов, и между ними считают другие тела
  // Что было в начале шага: каждая проба начинает отсюда.
  Was was[maxAll]; Seam seam[most_][Body::maxSeams]; Bent bent[most_][Body::maxSkins]; Ledger book[most_]; int opened[most_];

  void take(Body* const* list, int count, Meeting* m) {
    bodies = count; meet = m; n = 0; took = tried = parts = 0; left = 0; broke = stuck = false;
    for (int e = 0; e < count; e++) {
      Body& b = *(body[e] = list[e]);
      from[e] = n;
      for (int k = 0; k < b.blocks; k++) at[n] = &b.block[k], mass[n++] = inverse(b.block[k].lazy);
    }
    from[count] = n;
  }
  void drive(D dt) { for (int e = 0; e < bodies; e++) for (int k = 0; k < body[e]->obstacles; k++) body[e]->around[k]->move(dt); }
  void keep() {
    for (int k = 0; k < n; k++) { const Block& q = *at[k]; was[k] = {q.moved, q.v, q.bent, q.df, q.settled, q.in, q.firm}; }
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e];
      for (int k = 0; k < b.seams; k++) if (const Seam& s = seam[e][k] = b.seam[k]; !s.whole) for (int j = s.first; j < s.first + s.count; j++) joint[e][j] = b.joint[j];
      for (int k = 0; k < b.feeling(); k++) { Bent& t = bent[e][k]; for (int o = 0; o < Skin::most_; o++) t.by[o] = b.skin[k].bent[o], t.sunk[o] = b.skin[k].sunk[o]; t.met = b.skin[k].met; }
      book[e] = b.book; opened[e] = b.opened;
    }
  }
  void recall(Body& b, int e, bool all = false) {
    b.opened = opened[e];  // сначала это: от него зависит, чьи точки мы запоминали
    auto one_ = [&](int k) { const Bent& t = bent[e][k]; for (int o = 0; o < Skin::most_; o++) b.skin[k].bent[o] = t.by[o], b.skin[k].sunk[o] = t.sunk[o]; b.skin[k].met = t.met; };
    for (int k = 0; k < b.feeling(); k++) if (all || b.skin[k].soiled) one_(k), b.skin[k].soiled = false;
    for (int k = 0; k < b.seams; k++) { const Seam& s = seam[e][k]; b.seam[k].eases = s.eases; b.seam[k].drawn = s.drawn; if (!s.whole) for (int j = s.first; j < s.first + s.count; j++) { if (all) b.joint[j] = joint[e][j]; else { Joint& q = b.joint[j]; const Joint& o = joint[e][j]; q.slid = o.slid; q.worn = o.worn; q.spent = o.spent; } } }
    b.book = book[e];
  }
  // Что порвалось и чему научились грани, начало шага тоже знает: заживать нечему. Место и память скольжения – прежние. cracks – сколько Дж взяли трещины.
  void adopt(int e, double cracks) {
    Body& b = *body[e];
    for (int k = 0; k < b.seams; k++) if (const Seam& s = b.seam[k]; !s.whole) {
      const bool fresh = seam[e][k].whole; seam[e][k].whole = false;
      for (int j = s.first; j < s.first + s.count; j++) { Joint& o = joint[e][j]; const Joint& q = b.joint[j]; if (fresh) o = q; else o.worn = q.worn, o.spent = q.spent, o.grips = q.grips; }
    }
    for (int k = from[e]; k < from[e + 1]; k++) was[k].settled = at[k]->settled, was[k].in.tip = at[k]->in.tip;
    if (b.opened && !opened[e]) for (int k = b.outer; k < b.skins; k++) { Bent& t = bent[e][k]; for (int o = 0; o < Skin::most_; o++) t.by[o] = {}, t.sunk[o] = -1; t.met = b.skin[k].met; }
    opened[e] = b.opened; book[e].cracks += cracks;
  }
  // Ударник: шар, который ищет своё место вместе с телом. Тел тогда одно.
  Ball* hits = nullptr; D heavy = 0; M3 gives; V from_, began, goes; bool again = false;  // heavy – масса/h²; gives – обратная к сумме её и жёсткостей касаний; again – тот же шаг, но что-то надорвалось
  void aim(Body& b, int e) {
    for (int r = 0; r < 6; r++) {
      hits->moved = from_ + goes; hits->v = began; b.dt = h; b.lean();
      M3 all = one() * heavy;
      for (int k = 0; k < b.touches; k++) if (b.around[b.touch[k].obstacle] == hits) { const Touch& t = b.touch[k]; const D side = t.holds * b.skin[t.skin].firm; all = all + one() * side; add(all, t.normal, t.normal, t.firm - side); add(all, t.along, t.along, -side); }
      gives = inverse(all);
      const V wrong = (hits->v * h - goes) * heavy;
      for (int k = 0; k < b.feeling(); k++) if (Skin& s = b.skin[k]; s.soiled) { const Bent& t = bent[e][k]; for (int o = 0; o < Skin::most_; o++) s.bent[o] = t.by[o], s.sunk[o] = t.sunk[o]; s.soiled = false; }
      b.book = book[e];
      if (len(wrong) < D(1e-4) * heavy * (len(began) + D(0.01)) * h) break;
      goes += gives * wrong;
    }
    hits->moved = from_ + goes; hits->v = began;
  }
  // Вернуть всё, как было до попытки.
  void back(D dt) {
    for (int k = 0; k < n; k++) { Block& q = *at[k]; const Was& w = was[k]; q.moved = w.moved; q.bent = w.bent; q.v = w.v; q.df = w.df; q.in = w.in; q.firm = w.firm; q.settled = w.settled; }
    for (int e = 0; e < bodies; e++) { Body& b = *body[e]; for (int k = 0; k < b.seams; k++) b.seam[k] = seam[e][k]; recall(b, e, true); b.time -= dt; }
    drive(-dt);
  }
  // Не уравновесилось – значит, за шаг слишком многое изменилось: начинаем его заново двумя половинами.
  // То же, если что-то надорвалось: миг надрыва ищем делением пополам и на нём останавливаемся.
  void go_(D dt, int depth) {
    if (stuck || broke) return;
    if (depth >= split) {
      if (attempt(dt) && (!torn || depth == halves)) { parts++; broke = torn; return; }
      back(dt);
    }
    if (depth == halves || tried > limit) { stuck = true; return; }
    go_(dt / 2, depth + 1); go_(dt / 2, depth + 1);
  }
  bool attempt(D dt) {
    h = dt;
    if (!again) { keep(); drive(dt); for (int k = 0; k < n; k++) go[k] = {at[k]->v * dt, at[k]->df * dt}; }
    D now = look();
    // Догадка – всё движется, как раньше. Если силы тянут против неё, вещество уже не течёт, а пружинит обратно: тогда вернее «стоит». Летящим телам эта догадка не годится.
    if (!again && !meet && !(now < 0.2f) && !(both(rest, go) > 0)) { for (int k = 0; k < n; k++) go[k] = {}; now = look(); }
    double far = 1e30;  // работа поправки четыре круга назад (чётное: форма и объём правятся по очереди): не убыла вдвое – этот шаг слишком крупный, дальше только трата
    for (int r = 0; r < rounds && now > close && tried <= limit; r++, took++) {
      solve();
      if (r % 4 == 1) { if (push_ > far / 2) break; far = push_; }
      // Поправку берём целиком, если вдоль неё равновесие не проскочили слишком далеко. Сама неуравновешенность мерой не годится:
      // когда плита отрывается, она сначала растёт.
      D part = 0, next = 0;
      for (D add = 1, i = 0; i < 5; i++) {
        for (int k = 0; k < n; k++) go[k] = {go[k].u + fix[k].u * add, go[k].h + fix[k].h * add};
        part += add;
        next = look();
        const double past = both(rest, fix);
        if (past > -0.5 * push_) break;
        const D want = past < 0 ? part * D(push_ / (push_ - past)) : part / 8;  // past – не число: форма вывернулась
        add = most(want, part / 8) - part;
      }
      now = next;
    }
    if (!again) for (int e = 0; e < bodies; e++) body[e]->time += dt;
    const bool fine = now <= close;  // не число – тоже нет
    if (fine) left = most(left, now);
    return fine;
  }
  // Силы при нынешней пробе. Возвращает долю неуравновешенного.
  D look() {
    for (int k = 0; k < n; k++) { Block& q = *at[k]; const Was& w = was[k]; q.moved = w.moved + go[k].u; q.bent = w.bent + go[k].h; q.v = go[k].u * (1 / h); q.df = go[k].h * (1 / h); q.in = w.in; q.firm = w.firm; q.settled = w.settled; }
    torn = false;
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e];
      recall(b, e);
      if (hits) aim(b, e);
      b.forces(h);
      for (int k = 0; k < b.seams; k++) if (!b.seam[k].whole && seam[e][k].whole) torn = true, b.seam[k].whole = true;  // надорвалась бы сейчас. Старые трещины не заживают
    }
    if (meet) meet->press(h);
    D wrong = 0, all = 0, worst = 0;
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e];
      auto stiffly = [](const Matter& m) { D s = m.bulk + 4 * m.shear / 3; for (const Strands& t : m.strands) s += t.stiff; return s; }; const D kinds[3] = {stiffly(b.m), stiffly(b.inlay), stiffly(b.steel)};
      D held = 0; V whole;
      for (int k = from[e]; k < from[e + 1]; k++) {
        Block& q = *at[k];
        rest[k] = {q.force - (q.v - was[k].v) * (q.mass / h), q.pull - (q.df - was[k].df) * mass[k] * (1 / h)};
        wrong += dot(rest[k].u, rest[k].u) + dot(rest[k].h, rest[k].h) / (q.reach * q.reach);
        const D side = q.volume / q.reach, hazy = grain * (len(q.v) + len(was[k].v)) * q.mass / h / close, f = (root(dot(q.load, q.load)) + dim * kinds[q.stone > 0 ? 1 : q.stone < 0 ? 2 : 0]) * side + hazy;  // hazy – чего не различают скорости: чем короче шаг, тем больше сила из одного и того же зерна
        all += f * f; whole += rest[k].u; held += q.mass * (1 + len(b.weight.at(q.x()))) + hazy / 5;
      }
      for (int k = 0; k < b.touches; k++) { const D f = len(b.touch[k].force); all += f * f * 4; held += f + b.touch[k].firm * grain / (5 * close) * len(b.block[b.skin[b.touch[k].skin].block].x()); }  // места точек округлены, и упор это чувствует: точнее силу не узнать
      if (meet) for (int k = 0; k < meet->grips; k++) held += len(meet->grip[k].force);
      if (!b.alone) worst = most(worst, len(whole) / held / 5);
    }
    // Каждый блок уравновешен с точностью чисел, а тело целиком – точнее: внутренний шум в сумме исчезает.
    const D share = root(wrong / all);
    return share >= worst ? share : share < worst ? worst : D(1e9);  // не число – форма вывернулась: хуже некуда
  }
  // Как ответят силы на пробный сдвиг p. Знак – чтобы ответ был положительным.
  void answer(const Way* p_, Way* out_) {
    static M3 whole[Body::maxBlocks], load[Body::maxBlocks];
    static V gap[Body::maxSeams];
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e]; const Way* p = p_ + from[e]; Way* out = out_ + from[e]; const M3* own = mass + from[e];
      for (int k = 0; k < b.blocks; k++) whole[k] = b.eased ? p[k].h * b.block[k].settled : p[k].h;
      for (int k = 0; k < b.seams; k++) {
        const Seam& s = b.seam[k];
        if (!s.whole) {
          for (int i = s.first; i < s.first + s.count; i++) if (const Joint& j = b.joint[i]; j.whole()) {
            const V g = p[s.b].u + p[s.b].h * j.at_b - p[s.a].u - p[s.a].h * j.at_a;
            b.block[s.a].stretch(whole[s.a], g, s.normal, j.area); b.block[s.b].stretch(whole[s.b], g, s.normal, j.area);
          }
          continue;
        }
        const V g = gap[k] = p[s.b].u + p[s.b].h * s.at_b - p[s.a].u - p[s.a].h * s.at_a;
        b.block[s.a].stretch(whole[s.a], g, s.normal, s.area); b.block[s.b].stretch(whole[s.b], g, s.normal, s.area);
      }
      for (int k = 0; k < b.blocks; k++) {
        const Block& q = b.block[k];
        load[k] = q.tangent(whole[k]);
        out[k] = {p[k].u * (q.mass / (h * h)), (b.eased ? load[k] * flip(q.settled) : load[k]) * q.volume + p[k].h * own[k] * (1 / (h * h))};
      }
      for (int k = 0; k < b.seams; k++) {
        const Seam& s = b.seam[k];
        if (!s.whole) { rift(e, k, s, p, load, out); continue; }
        V calm = gap[k]; M3 turn = p[s.b].h - p[s.a].h;
        s.answer(calm, turn);
        const V f = ((load[s.a] * s.normal + load[s.b] * s.normal) * D(0.5) + calm) * s.area;
        turn = turn * s.spread * s.area;
        push(out[s.a], s.at_a, f * -1); push(out[s.b], s.at_b, f);
        out[s.a].h = out[s.a].h - turn; out[s.b].h = out[s.b].h + turn;
      }
      V back_; if (hits) { V sum; for (int k = 0; k < b.touches; k++) if (b.around[b.touch[k].obstacle] == hits) { const Touch& t = b.touch[k]; const Skin& s = b.skin[t.skin]; sum += stiffly(p[s.block].u + p[s.block].h * s.at, t.normal, t.along, t.firm, t.holds * s.firm); } back_ = gives * sum; }
      for (int k = 0; k < b.touches; k++) {
        const Touch& t = b.touch[k]; const Skin& s = b.skin[t.skin];
        push(out[s.block], s.at, stiffly(p[s.block].u + p[s.block].h * s.at - (hits && b.around[t.obstacle] == hits ? back_ : V{}), t.normal, t.along, t.firm, t.holds * s.firm));
      }
    }
    if (meet) for (int k = 0; k < meet->grips; k++) {
      const Grip& g = meet->grip[k]; const int i = from[g.body] + g.a, j = from[1 - g.body] + g.b;
      const V d = p_[i].u + p_[i].h * g.at_a - meet->turn[1 - g.body] * (p_[j].u + p_[j].h * g.at_b), f = stiffly(d, g.normal, g.along, g.firm, g.side);
      push(out_[i], g.at_a, f); push(out_[j], g.at_b, meet->turn[g.body] * f * -1);
    }
  }
  // Надорванная грань отвечает по точкам: целая держит вместе с соседями, раскрытая слабее, разошедшаяся не держит совсем.
  struct Rib { V at_a, at_b, n, way; D firm, side, less, area; bool whole; };
  static inline Rib rib[most_][Body::maxJoints]; static inline int since[most_][Body::maxSeams + 1];
  void ribs() {
    for (int e = 0; e < bodies; e++) { const Body& b = *body[e]; int c = 0;
      for (int k = 0; k < b.seams; k++) { since[e][k] = c; const Seam& s = b.seam[k]; if (s.whole) continue;
        for (int i = s.first; i < s.first + s.count; i++) { const Joint& j = b.joint[i]; const Joint::Slack w = b.slack(s, j); if (w.firm == 0 && w.side == 0) continue; rib[e][c++] = {j.at_a, j.at_b, w.n, w.way, (w.firm - w.side) * j.area, w.side * j.area, w.less * j.area, j.area, j.whole()}; } }
      since[e][b.seams] = c; }
  }
  static void rift(int e, int k, const Seam& s, const Way* p, const M3* load, Way* out) {
    for (int i = since[e][k]; i < since[e][k + 1]; i++) {
      const Rib& r = rib[e][i]; const V d = p[s.b].u + p[s.b].h * r.at_b - p[s.a].u - p[s.a].h * r.at_a;
      V f = r.n * (r.firm * dot(r.n, d)) + d * r.side - r.way * (r.less * dot(r.way, d));
      if (r.whole) f += (load[s.a] * s.normal + load[s.b] * s.normal) * (r.area / 2);
      push(out[s.a], r.at_a, f * -1); push(out[s.b], r.at_b, f);
    }
  }
  // Упор пружинит вдоль нормали, трение – поперёк; туда, куда скользит, не пружинит.
  static V stiffly(V d, V normal, V along, D firm, D side) { const V up = normal * dot(d, normal), r = d - up; return up * firm + (r - along * dot(r, along)) * side; }
  static void push(Way& w, V at, V f) { w.u += f; add(w.h, f, at, 1); }
  // Грубая обратная: каждый блок сам по себе.
  void easing() {
    static M3 q[maxAll];
    for (int k = 0; k < n; k++) { const Block& o = *at[k]; light[k] = o.mass / (h * h); q[k] = mass[k] * (1 / (h * h)) + one() * (o.volume * (o.slope.swells / 3 + o.slope.shears)); for (int f = 0; f < families; f++) if (o.slope.thread[f].stiff > 0) for (int e = 0; e < bodies; e++) if (k >= from[e] && k < from[e + 1]) add(q[k], body[e]->along[f], body[e]->along[f], o.volume * o.slope.thread[f].stiff); }
    auto lean = [&](int k, V x, D firm) { light[k] += firm; add(q[k], x, x, firm); };
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e];
      for (int k = 0; k < b.seams; k++) {
        const Seam& s = b.seam[k]; const D firm = s.bears * s.area;
        if (!s.whole) { for (int j = s.first; j < s.first + s.count; j++) { const Joint& t = b.joint[j]; const auto q_ = b.slack(s, t); const D f = most(q_.firm, q_.side) * t.area; lean(from[e] + s.a, t.at_a, f); lean(from[e] + s.b, t.at_b, f); } continue; }
        for (int side = 0; side < 2; side++) {
          const int i = side ? s.b : s.a, g = from[e] + i; const Slope& o = b.block[i].slope;
          lean(g, side ? s.at_b : s.at_a, firm);
          D strung = 0; for (int f = 0; f < families; f++) { const D c = dot(s.normal, b.along[f]); strung += most(0, o.thread[f].stiff) * c * c; }
          light[g] += (o.swells / 3 + o.shears + strung) * s.area * s.area / (4 * b.block[i].volume); q[g] = q[g] + s.spread * firm;
        }
      }
      for (int k = 0; k < b.touches; k++) { const Skin& s = b.skin[b.touch[k].skin]; lean(from[e] + s.block, s.at, most(b.touch[k].firm, s.firm * b.touch[k].holds)); }
    }
    if (meet) for (int k = 0; k < meet->grips; k++) { const Grip& g = meet->grip[k]; const D firm = most(g.firm, g.side); lean(from[g.body] + g.a, g.at_a, firm); lean(from[1 - g.body] + g.b, g.at_b, firm); }
    for (int k = 0; k < n; k++) ease[k] = inverse(q[k]), light[k] = 1 / light[k];
  }
  // Движение каждого тела целиком – сдвиг и поворот. Внутренние силы его не чувствуют, поэтому поиск по блокам находит его дольше всего. Шесть чисел решаем сразу.
  struct Whole { V hub; double a[6][6]; } whole_[most_];
  static void six(V f, V t, double* o) { o[0] = f.x; o[1] = f.y; o[2] = f.z; o[3] = t.x; o[4] = t.y; o[5] = t.z; }
  void gather() {
    const V axis[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int e = 0; e < bodies; e++) {
      Body& b = *body[e]; Whole& w = whole_[e];
      D all = 0; w.hub = {};
      for (int k = 0; k < b.blocks; k++) if (!b.block[k].gone) w.hub += b.block[k].x() * b.block[k].mass, all += b.block[k].mass;
      if (all > 0) w.hub = w.hub * (1 / all);
      for (auto& row : w.a) for (double& x : row) x = 0;
      if (all <= 0) { for (int i = 0; i < 6; i++) w.a[i][i] = 1; continue; }  // считать больше некого
      for (int k = 0; k < b.blocks; k++) if (!b.block[k].gone) for (int a = 0; a < 3; a++) {
        const D m = b.block[k].mass / (h * h), wide = root(mass[from[e] + k].a[a][a] / b.block[k].mass);
        for (int s = -1; s < 2; s += 2) for (int o = 0; o < 3; o++) put(w, b.block[k].x() + axis[a] * (wide * s), axis[o], m / 6);
      }
      for (int k = 0; k < b.touches; k++) { const Touch& t = b.touch[k]; const Skin& s = b.skin[t.skin]; lay(w, b.block[s.block].place(s.at), t.normal, t.firm, s.firm * t.holds); }
    }
    if (meet) for (int k = 0; k < meet->grips; k++) {
      const Grip& g = meet->grip[k]; const int i = g.body, j = 1 - i;
      lay(whole_[i], body[i]->block[g.a].place(g.at_a), g.normal, g.firm, g.side); lay(whole_[j], body[j]->block[g.b].place(g.at_b), meet->turn[i] * g.normal, g.firm, g.side);
    }
    for (int e = 0; e < bodies; e++) for (int i = 0; i < 6; i++) for (int j = 0; j <= i; j++) {  // Cholesky
      auto& a = whole_[e].a; double x = a[i][j];
      for (int k = 0; k < j; k++) x -= a[i][k] * a[j][k];
      a[i][j] = i == j ? __builtin_sqrt(x) : x / a[j][j];
    }
  }
  static void put(Whole& w, V x, V way, D firm) { double j[6]; six(way, cross(x - w.hub, way), j); for (int u = 0; u < 6; u++) for (int o = 0; o < 6; o++) w.a[u][o] += firm * j[u] * j[o]; }
  static void lay(Whole& w, V x, V normal, D firm, D side) { put(w, x, normal, most(0, firm - side)); put(w, x, {1, 0, 0}, side); put(w, x, {0, 1, 0}, side); put(w, x, {0, 0, 1}, side); }
  // Грубый ответ на неуравновешенные силы: блоки поодиночке и тело целиком. inner – мера одной внутренней части: у свободного тела движение целиком её заслоняет.
  double inner = 0;
  void relax() {
    inner = 0;
    for (int e = 0; e < bodies; e++) {
      const Whole& w = whole_[e]; V f, t;
      for (int k = from[e]; k < from[e + 1]; k++) {
        if (at[k]->gone) { eased[k] = {}; continue; }  // вышедшее из счёта стоит: ни общий сдвиг, ни чужие силы его не двигают
        eased[k] = {rest[k].u * light[k], rest[k].h * ease[k]};
        inner += dot(rest[k].u, eased[k].u) + dot(rest[k].h, eased[k].h);
        const M3 m = rest[k].h * flip(at[k]->whole);
        f += rest[k].u; t += cross(at[k]->x() - w.hub, rest[k].u) + V{m.a[2][1] - m.a[1][2], m.a[0][2] - m.a[2][0], m.a[1][0] - m.a[0][1]};
      }
      double x[6]; six(f, t, x);
      for (int i = 0; i < 6; i++) { for (int k = 0; k < i; k++) x[i] -= w.a[i][k] * x[k]; x[i] /= w.a[i][i]; }
      for (int i = 5; i >= 0; i--) { for (int k = i + 1; k < 6; k++) x[i] -= w.a[k][i] * x[k]; x[i] /= w.a[i][i]; }
      const V all{D(x[0]), D(x[1]), D(x[2])}, turn{D(x[3]), D(x[4]), D(x[5])};
      const M3 spin = spinning(turn);
      for (int k = from[e]; k < from[e + 1]; k++) if (!at[k]->gone) { eased[k].u += all + cross(turn, at[k]->x() - w.hub); eased[k].h = eased[k].h + spin * at[k]->whole; }
    }
  }
  double both(const Way* a, const Way* c) const { double s = 0; for (int k = 0; k < n; k++) s += dot(a[k].u, c[k].u) + dot(a[k].h, c[k].h); return s; }
  double push_ = 0;  // работа неуравновешенных сил вдоль поправки
  void solve() {
    for (int k = 0; k < n; k++) first[k] = rest[k];
    ribs(); easing(); gather(); relax();
    for (int k = 0; k < n; k++) fix[k] = {}, look_[k] = eased[k];
    double size = both(rest, eased); const double goal = size * 1e-2, within = inner * 1e-2;
    for (int i = 0; i < tries && (size > goal || inner > within); i++, tried++) {
      answer(look_, pull);
      const double bend = both(look_, pull);
      if (bend <= 0) break;
      const D a = D(size / bend);
      for (int k = 0; k < n; k++) {
        fix[k] = {fix[k].u + look_[k].u * a, fix[k].h + look_[k].h * a}; rest[k] = {rest[k].u - pull[k].u * a, rest[k].h - pull[k].h * a};
      }
      relax();
      const double next = both(rest, eased); const D more = D(next / size);
      for (int k = 0; k < n; k++) look_[k] = {eased[k].u + look_[k].u * more, eased[k].h + look_[k].h * more};
      size = next;
    }
    push_ = both(first, fix);
  }
};
}
