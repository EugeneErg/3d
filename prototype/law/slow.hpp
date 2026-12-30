// Крупный шаг: не следит за волной, а ищет, где всё уравновесится к концу шага. Закон, грани и касания – те же, что у прямого шага.
// Так считают железо и песок крупными шагами Li и др. (Energetically Consistent Inelasticity, 2022): течение входит в сам поиск, а не после него.
// Newton по силам; поправка – сопряжёнными направлениями, без матрицы: нужен только ответ сил на пробный сдвиг.
// Трещин на этом пути ещё нет: грань, которая надорвалась бы, помечается в broke.
#pragma once
#include "body.hpp"
namespace law {
class Slow {
 public:
  static constexpr D close = 2e-3;                     // какая доля сил может остаться неуравновешенной. Точность
  static constexpr D dim = 1.5e-4f;                    // деформация, мельче доли close от которой числа обычной точности не различают: шум напряжений
  static constexpr int rounds = 20, tries = 150;        // поправок на шаг; проб на поправку. Больше не считаем: остаток скажем
  static constexpr D grip = 5e9f;                      // Па/м, упор не мягче этого: 1 МПа вдавливает не глубже 0,2 мм, иначе мягкое тело видно утоплено в опору. Точность
  static constexpr int patience = 1000;                // проб на весь шаг: не уложились – опора проходит за кадр меньше, но кадр не ждёт
  static constexpr int halves = 6;                     // сколько раз шаг может поделиться пополам
  int took = 0, tried = 0, parts = 0; D left = 0; bool broke = false;  // поправок, проб, на сколько частей поделился шаг; худший остаток

  bool idle = false, stuck = false;  // никто не давит, вещество распрямилось: дальше это жёсткий кусок; шаг дался не весь, опора прошла меньше

  // Опоры должны ехать сами: отдачи они здесь не чувствуют.
  void step(Body& b, D dt) {
    body = &b; n = b.blocks; b.tight = most(1, grip * b.skin[0].area / b.skin[0].firm); took = tried = parts = 0; left = 0; broke = stuck = false;
    drive(dt); const bool pressed = b.met(); drive(-dt);
    if (!pressed && idle) { drive(dt); b.time += dt; return; }
    for (int k = 0; k < n; k++) mass[k] = inverse(b.block[k].lazy);
    if (pressed || chases) {
      idle = false; go_(dt, 0);
      chases = false;
      for (int k = 0; k < b.touches; k++) chases |= !pressed && b.around[b.touch[k].obstacle]->drives();
      split = stuck ? (split < halves ? split + 1 : halves) : parts <= 1 << split && split > 0 ? split - 1 : split;
      return;
    }
    // Давить перестали. Стоять на трёх точках – дело мира жёстких тел, а не закона: здесь вещество только распрямляется, само по себе.
    b.alone = true;
    for (int k = 0; k < n; k++) b.block[k].v = {}, b.block[k].df = {};
    // Не далось целиком – распрямляется мельче и продолжит в следующем кадре: за короткое время инерция держит, и найти ответ легче.
    // Сохранять можно только сошедшееся: в промежуточной пробе вещество «утекло» бы туда, куда не текло.
    D part = dt;
    for (idle = true; !attempt(part); idle = false) {
      back(part); part /= 4;
      if (part < dt / 300) { idle = stuck = true; break; }  // остаётся сжатым на доли миллиметра
    }
    parts++;
    b.alone = false;
    drive(dt - (stuck ? 0 : part)); b.time += dt - part;
    b.rest();
    if (b.met()) {  // распрямилось бы сквозь плиту: значит, плита ещё держит
      if (!stuck) { drive(part - dt); b.time -= dt - part; back(part); } else drive(-dt), b.time -= dt - part;
      idle = stuck = false; chases = true; go_(dt, 0);
      return;
    }
    for (int k = 0; k < n; k++) b.block[k].v = {}, b.block[k].df = {};
    for (int k = 0; k < b.outer; k++) for (V& t : b.skin[k].bent) t = {};
    b.touches = 0;
  }

 private:
  void drive(D dt) { for (int k = 0; k < body->obstacles; k++) body->around[k]->move(dt); }
  // Вернуть всё, как было до попытки.
  void back(D dt) {
    Body& b = *body;
    for (int k = 0; k < n; k++) { Block& q = b.block[k]; const Was& w = was[k]; q.moved = w.moved; q.bent = w.bent; q.v = w.v; q.df = w.df; q.in = w.in; q.firm = w.firm; }
    for (int k = 0; k < b.seams; k++) b.seam[k] = seam[k];
    for (int k = 0; k < b.outer; k++) for (int o = 0; o < Skin::most_; o++) b.skin[k].bent[o] = bent[k].by[o];
    drive(-dt);
    b.book = book; b.time -= dt;
  }
  // Не уравновесилось – значит, за шаг слишком многое изменилось: начинаем его заново двумя половинами.
  void go_(D dt, int depth) {
    if (stuck) return;
    if (depth >= split) {
      if (attempt(dt)) { parts++; return; }
      back(dt);
    }
    if (depth == halves || tried > patience) { stuck = true; return; }
    go_(dt / 2, depth + 1); go_(dt / 2, depth + 1);
  }
  bool attempt(D dt) {
    Body& b = *body; h = dt;
    keep(); drive(dt);
    for (int k = 0; k < n; k++) { Block& q = b.block[k]; go[k] = {q.v * dt, q.df * dt}; }
    D now = look();
    // Догадка – всё движется, как раньше. Если силы тянут против неё, вещество уже не течёт, а пружинит обратно: тогда вернее «стоит».
    if (!(now < 0.2f) && !(both(rest, go) > 0)) { for (int k = 0; k < n; k++) go[k] = {}; now = look(); }
    for (int r = 0; r < rounds && now > close && (b.alone || tried <= patience); r++, took++) {
      solve();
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
    b.time += dt;
    const bool fine = now <= close;  // не число – тоже нет
    if (fine) left = most(left, now), broke |= torn;
    return fine;
  }

  bool chases = false;  // вещество распрямляется вслед за уходящей опорой и не отстаёт от неё
  int split = 0;  // с какого деления начинать: в прошлый раз крупнее не далось
  struct Way { V u; M3 h; };  // сдвиг блока и изменение формы – или сила и то, что тянет форму
  Body* body; D h; int n; bool torn;
  Way go[Body::maxBlocks], fix[Body::maxBlocks], rest[Body::maxBlocks], look_[Body::maxBlocks], pull[Body::maxBlocks], eased[Body::maxBlocks];
  M3 mass[Body::maxBlocks], ease[Body::maxBlocks]; D light[Body::maxBlocks];
  // Что было в начале шага: каждая проба начинает отсюда.
  struct Was { V moved, v; M3 bent, df; Inside in; D firm; } was[Body::maxBlocks];
  Seam seam[Body::maxSeams]; struct Bent { V by[Skin::most_]; } bent[Body::maxSkins]; Ledger book;
  void keep() {
    Body& b = *body;
    for (int k = 0; k < n; k++) { const Block& q = b.block[k]; was[k] = {q.moved, q.v, q.bent, q.df, q.in, q.firm}; }
    for (int k = 0; k < b.seams; k++) seam[k] = b.seam[k];
    for (int k = 0; k < b.outer; k++) for (int o = 0; o < Skin::most_; o++) bent[k].by[o] = b.skin[k].bent[o];
    book = b.book;
  }
  // Силы при нынешней пробе. Возвращает долю неуравновешенного.
  D look() {
    Body& b = *body;
    for (int k = 0; k < n; k++) { Block& q = b.block[k]; const Was& w = was[k]; q.moved = w.moved + go[k].u; q.bent = w.bent + go[k].h; q.v = go[k].u * (1 / h); q.df = go[k].h * (1 / h); q.in = w.in; q.firm = w.firm; }
    for (int k = 0; k < b.seams; k++) { b.seam[k].crept = seam[k].crept; b.seam[k].bent = seam[k].bent; }
    for (int k = 0; k < b.outer; k++) for (int o = 0; o < Skin::most_; o++) b.skin[k].bent[o] = bent[k].by[o];
    b.book = book;
    b.forces(h);
    torn = false;
    for (int k = 0; k < b.seams; k++) if (!b.seam[k].whole) torn = true, b.seam[k].whole = true;
    D wrong = 0, all = 0, held = 0; V whole;
    const D stiff = b.m.bulk + 4 * b.m.shear / 3;
    for (int k = 0; k < n; k++) {
      Block& q = b.block[k];
      rest[k] = {q.force - (q.v - was[k].v) * (q.mass / h), q.pull - (q.df - was[k].df) * mass[k] * (1 / h)};
      wrong += dot(rest[k].u, rest[k].u) + dot(rest[k].h, rest[k].h) / (q.reach * q.reach);
      const D side = q.volume / q.reach, f = (root(dot(q.load, q.load)) + dim * stiff) * side;
      all += f * f; whole += rest[k].u; held += q.mass * (1 + len(b.weight.at(q.x())));
    }
    for (int k = 0; k < b.touches; k++) { const D f = len(b.touch[k].force); all += f * f * 4; held += f; }
    // Каждый блок уравновешен с точностью чисел, а тело целиком – точнее: внутренний шум в сумме исчезает.
    return b.alone ? root(wrong / all) : most(root(wrong / all), len(whole) / held / 5);
  }
  // Как ответят силы на пробный сдвиг p. Знак – чтобы ответ был положительным.
  void answer(const Way* p, Way* out) {
    Body& b = *body;
    static M3 whole[Body::maxBlocks], load[Body::maxBlocks];
    static V gap[Body::maxSeams];
    for (int k = 0; k < n; k++) whole[k] = p[k].h;
    for (int k = 0; k < b.seams; k++) {
      const Seam& s = b.seam[k];
      const V g = gap[k] = p[s.b].u + p[s.b].h * s.at_b - p[s.a].u - p[s.a].h * s.at_a;
      b.block[s.a].stretch(whole[s.a], g, s.normal, s.area); b.block[s.b].stretch(whole[s.b], g, s.normal, s.area);
    }
    for (int k = 0; k < n; k++) {
      const Block& q = b.block[k];
      load[k] = q.tangent(whole[k]);
      out[k] = {p[k].u * (q.mass / (h * h)), load[k] * q.volume + p[k].h * mass[k] * (1 / (h * h))};
    }
    for (int k = 0; k < b.seams; k++) {
      const Seam& s = b.seam[k];
      const D firm = s.firm * s.keeps;
      const V calm = (gap[k] - p[s.a].h * s.crept) * (firm * s.area), f = (load[s.a] * s.normal + load[s.b] * s.normal) * (s.area / 2) + calm;
      const M3 turn = (p[s.b].h - p[s.a].h - p[s.a].h * s.bent) * s.spread * (firm * s.area);
      out[s.a].h = out[s.a].h - turn * flip(s.bent); add(out[s.a].h, calm, s.crept, -1);
      push(out[s.a], s.at_a, f * -1); push(out[s.b], s.at_b, f);
      out[s.a].h = out[s.a].h - turn; out[s.b].h = out[s.b].h + turn;
    }
    for (int k = 0; k < b.touches; k++) {
      const Touch& t = b.touch[k]; const Skin& s = b.skin[t.skin];
      const V d = p[s.block].u + p[s.block].h * s.at, up = t.normal * dot(d, t.normal), side = d - up;
      push(out[s.block], s.at, up * t.firm + (side - t.along * dot(side, t.along)) * (t.holds * s.firm * b.tight));
    }
  }
  static void push(Way& w, V at, V f) { w.u += f; add(w.h, f, at, 1); }
  // Грубая обратная: каждый блок сам по себе.
  void easing() {
    Body& b = *body;
    static M3 q[Body::maxBlocks];
    for (int k = 0; k < n; k++) { const Block& o = b.block[k]; light[k] = o.mass / (h * h); q[k] = mass[k] * (1 / (h * h)) + one() * (o.volume * (o.slope.swells / 3 + o.slope.shears)); }
    for (int k = 0; k < b.seams; k++) {
      const Seam& s = b.seam[k]; const D firm = s.firm * s.keeps * s.area;
      for (int e = 0; e < 2; e++) {
        const int i = e ? s.b : s.a; const V at = e ? s.at_b : s.at_a; const Slope& o = b.block[i].slope;
        light[i] += firm + (o.swells / 3 + o.shears) * s.area * s.area / (4 * b.block[i].volume);
        add(q[i], at, at, firm); q[i] = q[i] + s.spread * firm;
      }
    }
    for (int k = 0; k < b.touches; k++) { const Skin& s = b.skin[b.touch[k].skin]; const D firm = most(b.touch[k].firm, s.firm * b.tight * b.touch[k].holds); light[s.block] += firm; add(q[s.block], s.at, s.at, firm); }
    for (int k = 0; k < n; k++) ease[k] = inverse(q[k]), light[k] = 1 / light[k];
  }
  // Движение тела целиком – сдвиг и поворот. Внутренние силы его не чувствуют, поэтому поиск по блокам находит его дольше всего. Шесть чисел решаем сразу.
  V hub; double whole_[6][6];
  static void six(V f, V t, double* o) { o[0] = f.x; o[1] = f.y; o[2] = f.z; o[3] = t.x; o[4] = t.y; o[5] = t.z; }
  void gather() {
    Body& b = *body;
    D all = 0; hub = {};
    for (int k = 0; k < n; k++) hub += b.block[k].x() * b.block[k].mass, all += b.block[k].mass;
    hub = hub * (1 / all);
    for (auto& row : whole_) for (double& x : row) x = 0;
    auto put = [&](V at, V n_, D firm) { double j[6]; six(n_, cross(at - hub, n_), j); for (int u = 0; u < 6; u++) for (int w = 0; w < 6; w++) whole_[u][w] += firm * j[u] * j[w]; };
    for (int k = 0; k < n; k++) for (int a = 0; a < 3; a++) {
      const V axis{a == 0 ? D(1) : 0, a == 1 ? D(1) : 0, a == 2 ? D(1) : 0};
      const D m = b.block[k].mass / (h * h), wide = root(mass[k].a[a][a] / b.block[k].mass);
      for (int e = -1; e < 2; e += 2) for (int o = 0; o < 3; o++) put(b.block[k].x() + axis * (wide * e), V{o == 0 ? D(1) : 0, o == 1 ? D(1) : 0, o == 2 ? D(1) : 0}, m / 6);
    }
    for (int k = 0; k < b.touches; k++) {
      const Touch& t = b.touch[k]; const Skin& s = b.skin[t.skin]; const V at = b.block[s.block].place(s.at);
      put(at, t.normal, most(0, t.firm - s.firm * b.tight * t.holds));
      for (int o = 0; o < 3; o++) put(at, V{o == 0 ? D(1) : 0, o == 1 ? D(1) : 0, o == 2 ? D(1) : 0}, s.firm * b.tight * t.holds);
    }
    for (int i = 0; i < 6; i++) for (int j = 0; j <= i; j++) {  // Cholesky
      double x = whole_[i][j];
      for (int k = 0; k < j; k++) x -= whole_[i][k] * whole_[j][k];
      whole_[i][j] = i == j ? __builtin_sqrt(x) : x / whole_[j][j];
    }
  }
  // Грубый ответ на неуравновешенные силы: блоки поодиночке и тело целиком. inner – мера одной внутренней части: у свободного тела движение целиком её заслоняет.
  double inner = 0;
  void relax() {
    Body& b = *body;
    V f, t; inner = 0;
    for (int k = 0; k < n; k++) {
      eased[k] = {rest[k].u * light[k], rest[k].h * ease[k]};
      inner += dot(rest[k].u, eased[k].u) + dot(rest[k].h, eased[k].h);
      const M3 w = rest[k].h * flip(b.block[k].whole);
      f += rest[k].u; t += cross(b.block[k].x() - hub, rest[k].u) + V{w.a[2][1] - w.a[1][2], w.a[0][2] - w.a[2][0], w.a[1][0] - w.a[0][1]};
    }
    double x[6]; six(f, t, x);
    for (int i = 0; i < 6; i++) { for (int k = 0; k < i; k++) x[i] -= whole_[i][k] * x[k]; x[i] /= whole_[i][i]; }
    for (int i = 5; i >= 0; i--) { for (int k = i + 1; k < 6; k++) x[i] -= whole_[k][i] * x[k]; x[i] /= whole_[i][i]; }
    const V go_all{D(x[0]), D(x[1]), D(x[2])}, turn{D(x[3]), D(x[4]), D(x[5])};
    M3 spin; spin.a[0][1] = -turn.z; spin.a[0][2] = turn.y; spin.a[1][0] = turn.z; spin.a[1][2] = -turn.x; spin.a[2][0] = -turn.y; spin.a[2][1] = turn.x;
    for (int k = 0; k < n; k++) { eased[k].u += go_all + cross(turn, b.block[k].x() - hub); eased[k].h = eased[k].h + spin * b.block[k].whole; }
  }
  double both(const Way* a, const Way* c) const { double s = 0; for (int k = 0; k < n; k++) s += dot(a[k].u, c[k].u) + dot(a[k].h, c[k].h); return s; }
  Way first[Body::maxBlocks];
  void was_rest() { for (int k = 0; k < n; k++) first[k] = rest[k]; }
  double push_ = 0;  // работа неуравновешенных сил вдоль поправки
  void solve() {
    easing();
    was_rest();
    gather(); relax();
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
