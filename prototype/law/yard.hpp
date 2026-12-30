// Двор: тела летают, лежат и сталкиваются. Пока след от удара был бы не виден, тело жёсткое, и ведёт его мир жёстких тел.
// Сильный удар двух тел берёт себе закон: прямым счётом, вживую, с той формой, какая осталась от прошлых. Потом тела возвращаются в мир.
// Так же поступают Mercier-Aubin и др. (Adaptive rigidification, 2022).
// Раскололось – каждый кусок становится таким же телом. Кусок в один блок – обломок (crumb.hpp), дальше песок: его уже не дробим.
// Чего пока нет: закон ведёт одну пару за раз, остальные в эти доли миллисекунды для него жёсткие; стены закон не мнут и о них не колется крупное.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "crumb.hpp"
#include "slow.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
inline M3 wide(const stiff::Mat3& r) { M3 m; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) m.a[u][w] = r(u, w); return m; }

class Yard {
 public:
  static constexpr int most_ = 72, stones_ = 400;  // тел закона; обломков в один блок
  struct Motion { V velocity, spin; };             // целиком, в осях мира
  // Тело закона. from – от какого оно бруска: куски одного бросают вместе.
  struct Thing {
    Small body; int stuff, from, id; bool alive = false, fresh = false;  // id – тело мира, пока ведёт мир; fresh – только что появилось, рисунку пора взглянуть
    Place place; V start;                         // место наших осей, когда тело отдали миру, и место того тела тогда
    bool lively; D owed, stride;                  // ещё дрожит после удара; сколько не додрожало, с; самый длинный шаг, который удаётся
  };
  struct Stone { Crumb crumb; Polyhedron shape; V middle; int stuff, from, id; bool alive = false; };  // форма и середина – в осях своего бруска
  stiff::World& world;
  Thing thing[most_]; int things = 0;
  Stone stone[stones_]; int stones = 0;
  double clock = 0; int blows = 0, crumbled = 0;   // время двора, с; сколько ударов посчитал закон; сколько обломков стало песком
  bool busy = false; double met = 0, told = 0, extra = 0;  // идёт ли удар; когда начался; сколько он длился, с; какая доля энергии лишняя после последнего
  explicit Yard(stiff::World& w) : world(w) {}

  void clear() { for (Thing& t : thing) t.alive = false; for (Stone& s : stone) s.alive = false; things = stones = blows = crumbled = 0; clock = 0; busy = false; }
  // Новый брусок. Номера веществ мира: само вещество – stuff, его песок – dust.
  int add(const Matter& m, int stuff, int dust, Vec3 half, const Grain& grain, unsigned dice, int from) {
    const int k = room();
    Thing& t = thing[k];
    t.body.facing = 2; t.body.open(m, half, grain, dice); t.stuff = stuff; t.from = from; t.id = -1; t.alive = t.fresh = true; t.lively = false;
    matter[stuff] = m; dust_[stuff] = dust; blocks_[from] = t.body.blocks;
    return k;
  }
  // Поставить всё, что было бруском from, в новое место с новой скоростью. Песок остаётся лежать.
  void put(int from, const Place& p, V velocity) {
    if (busy) release();
    for (int k = 0; k < things; k++) if (Thing& t = thing[k]; t.alive && t.from == from) { drop(t); calmly(t.body); t.lively = false; t.place = p; give(t, {velocity, {}}, false); }
    for (int k = 0; k < stones; k++) if (Stone& s = stone[k]; s.alive && s.from == from) { world.remove(s.id); lay(s, p, {velocity, {}}); }
  }
  Place where(const Thing& t) const {
    if (t.id < 0) return t.place;
    const stiff::Body& b = world.body[t.id]; const M3 r = wide(b.q.matrix());
    return {r * t.place.turn, wide(b.x) + r * (t.place.at - t.start)};
  }
  // Сколько от бруска осталось: тел закона и обломков.
  int parts(int from) const { int n = 0; for (int k = 0; k < things; k++) n += thing[k].alive && thing[k].from == from; for (int k = 0; k < stones; k++) n += stone[k].alive && stone[k].from == from; return n; }
  bool whole(int from) const { for (int k = 0; k < things; k++) if (thing[k].alive && thing[k].from == from) return thing[k].body.blocks == blocks_[from]; return false; }
  // Прожить один такт, но не дальше until; на закон – не больше steps прямых шагов. Сколько тактов поместится в кадр, решает тот, кто смотрит на часы:
  // спешить двору некуда, не успел – замедлится время, а не картинка.
  void go(double until, int& steps) {
    if (busy) {
      const double was = clock;
      while (busy && clock < until && steps > 0) { steps--; blow(); }
      if (clock > was) world.step(float(clock - was));
      return;  // кончился удар – мир жёстких тел начнёт со своего такта, а не поверх удара
    }
    D when = least(D(until - clock), tact()); const bool hit = foresee(when);
    // Мир столкнул бы тела сам, ещё не доведя: поэтому забираем их до шага, а до касания они долетают без него.
    if (hit) seize(when);
    if (when > 0) { world.step(when); clock += when; feel(); for (int k = 0; k < things; k++) if (Thing& t = thing[k]; t.alive && t.lively && t.id >= 0 && (t.owed += when) > least_) quiver(t); }
    else if (!hit) clock = until;
    met = busy ? clock : met;
  }

  static constexpr D near_ = 2e-4f;  // м до касания, когда закон берёт тела себе. Точность
  static constexpr D reach_ = 2.2e-3f;  // м, на столько вперёд сталкивает мир жёстких тел, с запасом

 private:
  // Самый длинный такт мира: за него самый быстрый кусок пролетает не больше leap. Иначе он «ударился» бы за такт о нескольких сразу, и дробление зависело бы от частоты кадров.
  static constexpr D leap = 0.04f;    // м, размер обломка. Точность
  D tact() const {
    D fast = leap;
    for (int k = 0; k < things; k++) if (thing[k].alive && thing[k].id >= 0) fast = most(fast, len(wide(world.body[thing[k].id].v)));
    for (int k = 0; k < stones; k++) if (stone[k].alive) fast = most(fast, len(wide(world.body[stone[k].id].v)));
    return leap / fast;
  }
  static constexpr D least_ = 1e-5f;  // с; короче числа обычной точности не различают
  Matter matter[stiff::World::maxStuff]; int dust_[stiff::World::maxStuff], blocks_[most_];  // вещество и его песок; сколько блоков было в бруске
  int pair[2];                        // кого сейчас ведёт закон
  D short_ = near_;                   // м, сколько оставалось до касания, когда закон взял тела
  double had = 0;
  Meeting meet; Slow slow; double calm = 0, wait = 0; bool touched = false;  // сколько тишина; сколько ждать касания; коснулись ли уже
  int room() { for (int k = 0; k < things; k++) if (!thing[k].alive) return k; return things < most_ ? things++ : -1; }
  void drop(Thing& t) { if (t.id >= 0) world.remove(t.id); t.id = -1; }
  V velocity(const stiff::Body& b, V x) const { return wide(b.v) + cross(wide(b.w), x - wide(b.x)); }
  static D volume(const Body& b) { D v = 0; for (int i = 0; i < b.blocks; i++) v += b.block[i].volume; return v; }

  // Какая пара тел первой столкнётся за время when так, что останется след. Если есть – when станет временем касания.
  bool foresee(D& when) {
    D first = when, next = when; bool found = false;
    for (int i = 0; i < things; i++) for (int j = i + 1; j < things; j++) if (thing[i].alive && thing[j].alive) {
      D t = first; const int told_ = foresee(thing[i], thing[j], t);
      if (told_ > 0) found = true, first = t, pair[0] = i, pair[1] = j; else if (told_ < 0) next = least(next, t);
    }
    if (found && first <= next) { when = first; short_ = most(ahead, near_); return true; }
    when = next;
    return false;
  }
  D ahead = 0;
  // 1 – столкнутся через when; 0 – нет; –1 – за when ручаемся, дальше смотреть снова.
  int foresee(Thing& p, Thing& q, D& when) {
    const stiff::Body &a = world.body[p.id], &b = world.body[q.id];
    const V rush = wide(a.v) - wide(b.v);
    const D swing = len(wide(a.w)) * a.radius + len(wide(b.w)) * b.radius, fast = len(rush) + swing, heavy = 1 / (a.inverseMass + b.inverseMass);
    if (len(wide(a.x) - wide(b.x)) > a.radius + b.radius + fast * when) return 0;
    if (!felt(p, q, heavy * fast * fast / 2)) return 0;
    // Идём вперёд на столько, на сколько можно точно не коснуться (conservative advancement).
    D t = 0;
    for (int k = 0; k < 24; k++) {
      const bool last = t >= when; if (last) t = when;  // дальше этого шага не смотрим, но мир столкнёт тела уже за reach_
      const Place there = later(q, t);
      meet.open(p.body, later(p, t), q.body, there);
      const D gap = meet.apart();
      if (gap < (last ? reach_ : near_)) {
        const M3 home = flip(there.turn); const V ax = there.in(wide(a.x) + wide(a.v) * t), bx = there.in(wide(b.x) + wide(b.v) * t), aw = home * wide(a.w), bw = home * wide(b.w);
        const Meeting::Strike s = meet.strike(home * rush - cross(aw, ax) + cross(bw, bx), aw - bw, fast, 2 * reach_);
        if (s.into > 0) {  // войдут сейчас, а не разминутся. Хватит ли этого на след
          if (!felt(p, q, heavy * s.into * s.into / 2)) return 0;
          when = t; ahead = s.after * fast;
          return 1;
        }
      }
      if (last) return 0;
      t += most(gap, near_) / fast;
    }
    when = t;
    return -1;
  }
  static bool felt(const Thing& p, const Thing& q, D joules) { return marks(p.body.m, joules, volume(p.body)) || marks(q.body.m, joules, volume(q.body)); }
  Place later(const Thing& q, D t) const {
    const Place p = where(q); const stiff::Body& b = world.body[q.id];
    const V w = wide(b.w), x = wide(b.x); const D a = len(w) * t;
    M3 r = one();
    if (a > D(1e-6)) { const M3 s = spinning(w * (1 / len(w))); r = r + s * sine(a) + s * s * (1 - sine(a + D(1.5707963))); }
    return {r * p.turn, x + wide(b.v) * t + r * (p.at - x)};
  }
  static D sine(D x) { x -= D(6.2831853) * __builtin_floorf(x / D(6.2831853) + D(.5)); if (x > D(1.5707963)) x = D(3.1415927) - x; if (x < -D(1.5707963)) x = -D(3.1415927) - x; const D q = x * x; return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); }

  // Закон забирает оба тела у мира вместе с их движением, какими они будут через when.
  void seize(D when) {
    Thing *t[2] = {&thing[pair[0]], &thing[pair[1]]};
    const D rush = len(wide(world.body[t[0]->id].v) - wide(world.body[t[1]->id].v)) + D(1e-3);
    had = 0;
    for (Thing* q : t) {
      const Place p = later(*q, when); stiff::Body b = world.body[q->id]; b.x += b.v * when; const M3 home = flip(p.turn), spin = home * spinning(wide(b.w)) * p.turn;
      for (int i = 0; i < q->body.blocks; i++) { Block& o = q->body.block[i]; const V v = home * velocity(b, p.out(o.x())); const M3 df = spin * o.f(); o.v = q->lively ? o.v + v : v; o.df = q->lively ? o.df + df : df; }
      q->lively = false; q->body.calm = 0; q->body.weight = {&world.gravity, p};
      drop(*q); q->place = p; had += q->body.energy();
    }
    meet.open(t[0]->body, t[0]->place, t[1]->body, t[1]->place);
    busy = true; calm = 0; touched = false; wait = 5 * short_ / rush; blows++;
  }
  // Один прямой шаг удара.
  void blow() {
    Body &a = thing[pair[0]].body, &b = thing[pair[1]].body;
    if (touched ? calm > settling() : calm > wait + 3 * a.dt) { release(); return; }
    a.forces(0); b.forces(0);
    a.dt = b.dt = least(a.dt, b.dt);
    meet.press(a.dt);
    a.go(); b.go();
    clock += a.dt; told = clock - met;
    touched |= meet.grips > 0; calm = meet.grips ? 0 : calm + a.dt;
    if (touched && meet.grips && ++since >= often) { since = 0; if (spent()) release(); }
  }
  // Касаются, но мять уже нечем: ни встречного движения, ни упругого запаса на видимый след не осталось. Дальше справится мир жёстких тел.
  static constexpr int often = 100; int since = 0;  // раз во сколько шагов проверять. Точность
  bool spent() {
    double left = 0; D mass = 0; V all;
    for (int k : pair) for (int i = 0; i < thing[k].body.blocks; i++) { const Block& q = thing[k].body.block[i]; left += q.energy(thing[k].body.m); mass += q.mass; all += thing[k].place.turn * q.v * q.mass; }
    return !felt(thing[pair[0]], thing[pair[1]], D(left - dot(all, all) / (2 * mass)));  // общее движение ничего не мнёт
  }
  // Сколько Дж в самой форме: упругий запас и дрожь.
  static double alive(const Body& b) { double e = 0; for (int i = 0; i < b.blocks; i++) e += b.block[i].energy(b.m); return e; }
  // Дрожь после удара идёт в осях летящего тела; для столкновений мир узнаёт новую форму, когда она успокоится.
  void quiver(Thing& t) {
    const D dt = least(t.owed, t.stride); t.owed = 0;
    if (!slow.quiver(t.body, dt)) { t.stride = dt / 4; if (t.stride > least_) return; }  // не далось: в следующем кадре проживёт меньше, форма отстанет от полёта, но кадр не ждёт
    else {
      t.stride *= 2; turnOut(t);
      if (marks(t.body.m, D(alive(t.body)), volume(t.body))) return;
    }
    const stiff::Body& o = world.body[t.id]; const Motion m = {wide(o.v), wide(o.w)};
    t.place = where(t); drop(t); calmly(t.body); t.lively = false; give(t, m, true);
  }
  // Крупный шаг оставляет в дрожи немного движения целиком. Оно принадлежит полёту: иначе тело поворачивалось бы внутри своих осей, и мир видел бы не то, что нарисовано.
  void turnOut(Thing& t) {
    stiff::Body& o = world.body[t.id];
    const Motion m = motion(t.body, t.place, t.body.block[0].group); strip(t, m);
    const M3 since_ = where(t).turn * flip(t.place.turn);
    o.v += narrow(since_ * m.velocity); o.w += narrow(since_ * m.spin);
    centre(t, true);
  }
  static void calmly(Body& b) { for (int i = 0; i < b.blocks; i++) b.block[i].v = {}, b.block[i].df = {}; }
  // Сколько ждать после касания: поперечная волна проходит полдлины – за это время смятый конец перестаёт течь. Дальше форма только пружинит.
  D settling() const { return most(thing[pair[0]].body.quietness(), thing[pair[1]].body.quietness()) / 8; }
  void release() {
    busy = false;
    extra = (thing[pair[0]].body.energy() + thing[pair[1]].body.energy()) / had - 1;
    for (int k : pair) {
      Thing& t = thing[k]; D share;
      if (t.body.pieces(share) > 1) shatter(t); else settle(t);
    }
  }
  // Мир ведёт тело целиком, а то, что движется внутри, остаётся в блоках и додрожит в полёте.
  void settle(Thing& t) {
    const Motion m = motion(t.body, t.place, t.body.block[0].group);
    strip(t, m); t.owed = 0; t.stride = 1;
    t.lively = marks(t.body.m, D(alive(t.body)), volume(t.body));
    if (!t.lively) calmly(t.body);
    give(t, m, true);
  }
  // Каждый кусок – своё тело; кусок в один блок – обломок.
  void shatter(Thing& t) {
    Body& b = t.body;
    for (int g = 0; g < b.blocks; g++) if (b.block[g].group == g) {
      int count = 0;
      for (int n = 0; n < b.blocks; n++) count += b.block[n].group == g;
      const int k = count > 1 ? room() : -1;
      if (count > 1 && k >= 0) {
        Thing& q = thing[k];
        q.body.take(b, g); q.stuff = t.stuff; q.from = t.from; q.id = -1; q.alive = q.fresh = true; q.place = t.place;
        settle(q);
      } else for (int n = 0; n < b.blocks; n++) if (b.block[n].group == g) chip(t, n);  // места нет – распадается на блоки
    }
    t.alive = false;
  }
  void chip(Thing& t, int n) {
    int k = 0; while (k < stones && stone[k].alive) k++;
    if (k == stones_) return;
    if (k == stones) stones++;
    Stone& s = stone[k]; const Block& q = t.body.block[n]; const int was = q.group;
    s.crumb.open(matter[t.stuff], q.volume); s.stuff = t.stuff; s.from = t.from; s.alive = true; s.middle = q.x();
    shaped(t.body, n, one(), s.shape, [](int) { return -1; }, {});
    t.body.block[n].group = -1;  // один-единственный: так motion увидит только его
    lay(s, t.place, motion(t.body, t.place, -1));
    t.body.block[n].group = was;
  }
  // Поставить обломок: p – место осей его бруска.
  void lay(Stone& s, const Place& p, const Motion& m) {
    static Polyhedron one_; one_ = s.shape;
    for (int v = 0; v < one_.vertices; v++) one_.vertex[v] = narrow(p.turn * wide(one_.vertex[v]));
    for (int e = 0; e < one_.faces; e++) one_.face[e].normal = narrow(p.turn * wide(one_.face[e].normal));
    s.id = world.addLump(s.stuff, &one_, 1, narrow(p.out(s.middle)), narrow(m.velocity), narrow(m.spin));
  }
  // Что почувствовали обломки за шаг мира: самый быстрый удар каждой пары и его энергия. Она делится по податливости: мягкому достаётся больше.
  void feel() {
    static int whose[stiff::World::maxBodies];
    for (int i = 0; i < world.bodies; i++) whose[i] = -1;
    bool any = false;
    for (int k = 0; k < stones; k++) if (stone[k].alive) whose[stone[k].id] = k, any = true;
    if (!any) return;
    static D got[stones_]; for (int k = 0; k < stones; k++) got[k] = 0;
    for (int i = 0; i < world.contacts;) {
      const stiff::Contact& c = world.contact[i]; D into = 0;
      int j = i;
      for (; j < world.contacts && world.contact[j].a == c.a && world.contact[j].b == c.b; j++) if (world.contact[j].total > 0) into = most(into, world.contact[j].approach);
      const int p = whose[c.a], q = c.b < 0 ? -1 : whose[c.b];
      if ((p >= 0 || q >= 0) && into > 0) {
        const stiff::Body& a = world.body[c.a]; const D loose = a.inverseMass + (c.b < 0 ? 0 : world.body[c.b].inverseMass);
        const D joules = into * into / (2 * loose), own = springy(a.stuff), other = c.b < 0 ? D(1e30) : springy(world.body[c.b].stuff);
        if (p >= 0) got[p] = most(got[p], joules * other / (own + other));
        if (q >= 0) got[q] = most(got[q], joules * own / (own + other));
      }
      i = j;
    }
    for (int k = 0; k < stones; k++) if (stone[k].alive && got[k] > 0 && stone[k].crumb.hit(got[k])) crumble(stone[k]);
  }
  D springy(int stuff) const { const Matter& m = matter[stuff]; return 9 * m.bulk * m.shear / (3 * m.bulk + m.shear); }  // модуль Юнга
  // Обломок рассыпается: столько же вещества и то же движение, но песчинками.
  void crumble(Stone& s) {
    const stiff::Body b = world.body[s.id]; const Polyhedron shape = world.piece[b.piece].shape;
    world.remove(s.id); s.alive = false; crumbled++;
    const int count = int(s.crumb.volume / (D(0.5235988) * Crumb::sand * Crumb::sand * Crumb::sand) + D(0.5));
    if (count < 1) return;
    const D radius = power(s.crumb.volume / (count * D(4.18879)), D(1) / 3);
    // Точки внутри куска, по возможности дальше друг от друга: из проб берём самую далёкую от уже взятых.
    static V spot[256]; const M3 turn = wide(b.q.matrix()); unsigned dice = 77123u + unsigned(crumbled) * 911u;
    const int n = count < 256 ? count : 256;
    auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return D(dice & 0xffffff) / 8388608 - 1; };
    for (int k = 0; k < n; k++) {
      D best = -1;
      for (int t = 0, tries = 0; t < 12 && tries < 200; tries++) {
        const V x{chance() * b.radius, chance() * b.radius, chance() * b.radius};
        bool in = true;
        for (int f = 0; f < shape.faces && in; f++) in = dot(wide(shape.face[f].normal), x) < shape.face[f].distance;
        if (!in) continue;
        t++; D far = 1;
        for (int o = 0; o < k; o++) far = least(far, len(spot[o] - x));
        if (far > best) best = far, spot[k] = x;
      }
      const V r = turn * spot[k];
      world.addBall(dust_[s.stuff], narrow(wide(b.x) + r), radius, narrow(wide(b.v) + cross(wide(b.w), r)));
    }
  }

  static Motion motion(const Body& b, const Place& at_, int g) {
    D mass = 0; V c, p, l; M3 i;
    for (int n = 0; n < b.blocks; n++) if (const Block& q = b.block[n]; q.group == g) mass += q.mass, c += q.x() * q.mass, p += q.v * q.mass;
    c = c * (1 / mass); p = p * (1 / mass);
    for (int n = 0; n < b.blocks; n++) {  // момент импульса и инерции блока, как он сейчас изогнут: второй момент F·S·Fᵀ, скорость его – Ḟ·S·Fᵀ
      const Block& q = b.block[n];
      if (q.group != g) continue;
      const M3 s = inverse(q.lazy), now = q.f() * s * flip(q.f()), turns = q.df * s * flip(q.f()); const V r = q.x() - c;
      const D all = now.a[0][0] + now.a[1][1] + now.a[2][2] + dot(r, r) * q.mass, at[3] = {r.x, r.y, r.z};
      l += cross(r, q.v - p) * q.mass + V{turns.a[2][1] - turns.a[1][2], turns.a[0][2] - turns.a[2][0], turns.a[1][0] - turns.a[0][1]};
      for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) i.a[u][w] += (u == w ? all : 0) - now.a[u][w] - q.mass * at[u] * at[w];
    }
    return {at_.turn * p, at_.turn * (inverse(i) * l)};
  }
  // Вычесть из скоростей блоков движение тела целиком.
  static void strip(Thing& t, const Motion& m) {
    Body& b = t.body;
    const V p = flip(t.place.turn) * m.velocity, w = flip(t.place.turn) * m.spin; const M3 turns = spinning(w);
    D mass = 0; V c;
    for (int n = 0; n < b.blocks; n++) mass += b.block[n].mass, c += b.block[n].x() * b.block[n].mass;
    c = c * (1 / mass);
    for (int n = 0; n < b.blocks; n++) { Block& q = b.block[n]; q.v = q.v - p - cross(w, q.x() - c); q.df = q.df - turns * q.f(); }
  }
  // Сдвиг и поворот целиком перенести из блоков в место тела: сдвиги внутри остаются малыми. moves – сдвигать и само место; иначе важна только форма.
  static void centre(Thing& t, bool moves) {
    Body& b = t.body;
    D mass = 0; V c, c0; M3 lean;
    for (int n = 0; n < b.blocks; n++) { const Block& q = b.block[n]; mass += q.mass; c += q.x() * q.mass; c0 += q.rest * q.mass; lean = lean + q.f() * q.mass; }
    c = c * (1 / mass); c0 = c0 * (1 / mass);
    const M3 r = rotation(lean * (1 / mass)), home = flip(r), old = t.place.turn;
    for (int n = 0; n < b.blocks; n++) { Block& q = b.block[n]; const V x = home * (q.x() - c) + c0; q.moved = x - q.rest; q.bent = home * q.f() - one(); q.v = home * q.v; q.df = home * q.df; }
    for (int n = 0; n < b.joints; n++) b.joint[n].slid = home * b.joint[n].slid;
    if (moves) t.place = {old * r, t.place.at + old * c - old * r * c0};
  }
  // Блок n, как он сейчас изогнут и повёрнут turn, вокруг точки off от своей середины. own – номера соседей в новом теле.
  template <class Own> static void shaped(const Body& b, int n, const M3& turn, Polyhedron& s, Own&& own, V off) {
    const Block& q = b.block[n]; const M3 f = turn * q.f(), up = upturned(f);
    s = b.shape[n];
    for (int v = 0; v < s.vertices; v++) s.vertex[v] = narrow(off + f * wide(s.vertex[v]));
    for (int e = 0; e < s.faces; e++) {
      stiff::Face& a = s.face[e]; const V u = up * wide(a.normal);
      a.normal = narrow(u * (1 / len(u))); a.distance = stiff::dot(a.normal, s.vertex[s.loop[a.first]]);
      if (a.neighbour >= 0) { a.neighbour = own(a.neighbour); a.fresh |= a.neighbour < 0; }
    }
  }
  // Отдать тело миру с этим движением. moves – где тело стоит, решают блоки; иначе его ставят в place, и важна только форма.
  void give(Thing& t, const Motion& m, bool moves) {
    static Polyhedron part[Body::maxBlocks];
    Body& b = t.body;
    centre(t, moves);
    for (int n = 0; n < b.outer; n++) { b.skin[n].met = {}; for (V& u : b.skin[n].bent) u = {}; }
    V middle; D heavy = 0;
    for (int n = 0; n < b.blocks; n++) middle += t.place.out(b.block[n].x()) * b.block[n].mass, heavy += b.block[n].mass;
    middle = middle * (1 / heavy);
    for (int n = 0; n < b.blocks; n++) shaped(b, n, t.place.turn, part[n], [](int o) { return o; }, t.place.out(b.block[n].x()) - middle);
    t.id = world.addLump(t.stuff, part, b.blocks, narrow(middle), narrow(m.velocity), narrow(m.spin));
    t.start = wide(world.body[t.id].x);
  }
};
}
