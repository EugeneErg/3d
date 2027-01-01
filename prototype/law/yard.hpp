// Двор: тела летают, лежат и сталкиваются. Пока след от удара был бы не виден, тело жёсткое, и ведёт его мир жёстких тел.
// Сильный удар двух тел берёт себе закон: прямым счётом, вживую, с той формой, какая осталась от прошлых. Потом тела возвращаются в мир.
// Так же поступают Mercier-Aubin и др. (Adaptive rigidification, 2022).
// Раскололось – каждый кусок становится таким же телом. Кусок в один блок – обломок (crumb.hpp), дальше песок: его уже не дробим.
// Чего пока нет: закон ведёт одну пару за раз, остальные в эти доли миллисекунды для него жёсткие; о мелкие обломки крупное не колется.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "crumb.hpp"
#include "strike.hpp"
#include "solid.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
inline M3 wide(const stiff::Mat3& r) { M3 m; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) m.a[u][w] = r(u, w); return m; }

// То, во что погружён двор: вода или воздух. Перед каждым шагом мира говорит телам, как их толкает (push и twist).
struct Medium { virtual void press(stiff::World& world, double dt) = 0; };

class Yard {
 public:
  Medium* medium = nullptr; D smallest = 0;  // м, самое мелкое тело, которое здесь лежит на своих углах; ноль – мельче обломка таких нет
  static constexpr int most_ = 72, stones_ = 400, blocks = Small::blocks_most;  // тел закона; обломков в один блок; блоков в теле
  struct Motion { V velocity, spin; };             // целиком, в осях мира
  // Тело закона. from – от какого оно бруска: куски одного бросают вместе.
  struct Thing {
    Small body; int stuff, from, id; bool alive = false, fresh = false;  // id – тело мира, пока ведёт мир; fresh – только что появилось, рисунку пора взглянуть
    Place place; V start;                         // место наших осей, когда тело отдали миру, и место того тела тогда
    Vec3 half; unsigned dice; bool raw;           // из какого бруска; ещё ни разу не ударен: можно нарезать заново
    bool lively; D owed, stride;                  // ещё дрожит после удара; сколько не додрожало, с; самый длинный шаг, который удаётся
  };
  struct Shot { Ball ball; int stuff, id; V spin; bool alive = false; };  // шар, который сам не мнётся; ball – пока его ведёт закон, id – пока мир
  struct Wall { V at, normal; D elastic, slides; };  // неподвижна и не ломается, но пружинит; elastic – E/(1 – ν²), Па
  struct Stone { Crumb crumb; Polyhedron shape; V middle; int stuff, from, id; bool alive = false; M3 turn; };  // форма и середина – в осях своего бруска; turn – как те были повёрнуты, когда обломок отдали миру
  stiff::World& world;
  Thing thing[most_]; int things = 0;
  Stone stone[stones_]; int stones = 0;
  static constexpr int shots_ = 40; Shot shot[shots_]; int shots = 0;
  Wall wall[8]; int walls = 0;
  double clock = 0; int blows = 0, crumbled = 0;   // время двора, с; сколько ударов посчитал закон; сколько обломков измельчилось в песчинки
  bool busy = false; double met = 0, told = 0, extra = 0, taken = 0;  // идёт ли удар; когда начался; сколько он длился, с; какая доля энергии лишняя после последнего и сколько её было, Дж
  explicit Yard(stiff::World& w) : world(w) {}

  void clear() { for (Thing& t : thing) t.alive = false; for (Stone& s : stone) s.alive = false; for (Shot& s : shot) s.alive = false; things = stones = shots = walls = blows = crumbled = 0; clock = 0; smallest = 0; busy = false; idle[0] = idle[1] = -1; }
  // Новый брусок. Номера веществ мира: само вещество – stuff, его песок – dust.
  int add(const Matter& m, int stuff, int dust, Vec3 half, const Grain& grain, unsigned dice, int from) {
    const int k = room();
    Thing& t = thing[k];
    t.body.facing = 2; t.body.open(m, half, grain, dice); t.stuff = stuff; t.from = from; t.id = -1; t.alive = t.fresh = t.raw = true; t.lively = false; t.half = half; t.dice = dice;
    matter[stuff] = m; dust_[stuff] = dust; blocks_[from] = t.body.blocks;
    return k;
  }
  // Бросить шар из вещества мира stuff. fine – до какого размера мельчить у места удара тело, которого ещё не били. –1 – места нет. Возвращает его номер.
  int fling(int stuff, V at, D radius, V velocity, stiff::real fine) {
    int k = 0; while (k < shots && shot[k].alive) k++; if (k == shots_) return -1;  // место растаявшего достаётся новому
    const int id = world.addBall(stuff, narrow(at), radius, narrow(velocity));
    if (id < 0) return -1;
    if (k == shots) shots++; Shot& s = shot[k]; s.ball = Ball{}; s.ball.radius = radius; s.ball.mass = 1 / world.body[id].inverseMass; s.stuff = stuff; s.id = id; s.alive = true; fine_ = fine;
    return k;
  }
  // Где шар, которого сейчас ведёт закон: в мире его в это время нет. Нет такого – false.
  bool flying(V& at, D& radius, int& stuff) const { if (!busy || hitter < 0) return false; const Shot& s = shot[hitter]; at = thing[pair[0]].place.out(s.ball.x()); radius = s.ball.radius; stuff = s.stuff; return true; }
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
  // Как едет тело целиком и где его середина, кто бы его сейчас ни вёл.
  Motion moving(const Thing& t) const {
    if (t.id >= 0) { const stiff::Body& b = world.body[t.id]; return {wide(b.v), wide(b.w)}; }
    const Solid s = solid(t.body); return {t.place.turn * s.velocity, t.place.turn * s.spin};
  }
  Motion moving(const Shot& s) const { if (s.id >= 0) return {wide(world.body[s.id].v), wide(world.body[s.id].w)}; return {thing[pair[0]].place.turn * s.ball.v, s.spin}; }
  // Прибавить движение телу и шару. В ударе их нет в мире: тогда оно достаётся блокам.
  void urge(Thing& t, const Motion& m) {
    if (t.id >= 0) { world.body[t.id].v += narrow(m.velocity); world.body[t.id].w += narrow(m.spin); return; }
    const M3 home = flip(t.place.turn); law::strip(t.body, solid(t.body).middle, home * m.velocity * -1, home * m.spin * -1);
  }
  void urge(Shot& s, const Motion& m) {
    if (s.id >= 0) { world.body[s.id].v += narrow(m.velocity); world.body[s.id].w += narrow(m.spin); return; }
    s.ball.v += flip(thing[pair[0]].place.turn) * m.velocity; s.spin += m.spin;
  }
  bool alone() const { return pair[1] < 0; }  // последний удар – о стену
  // Сколько от бруска осталось: тел закона и обломков.
  int parts(int from) const { int n = 0; for (int k = 0; k < things; k++) n += thing[k].alive && thing[k].from == from; for (int k = 0; k < stones; k++) n += stone[k].alive && stone[k].from == from; return n; }
  bool whole(int from) const { for (int k = 0; k < things; k++) if (thing[k].alive && thing[k].from == from) return thing[k].body.blocks == blocks_[from]; return false; }
  // Прожить один такт, но не дальше until; на закон – не больше steps прямых шагов. Сколько тактов поместится в кадр, решает тот, кто смотрит на часы:
  // спешить двору некуда, не успел – замедлится время, а не картинка.
  void go(double until, int& steps) {
    if (busy) {
      const double was = clock;
      bool over = false;
      while (!over && clock < until && steps > 0) { steps--; over = blow(); }
      if (clock > was) step(clock - was);  // остальные жили столько же. Пока наших тел в мире нет: иначе он столкнул бы их ещё раз по-своему
      if (over) release();
      return;  // кончился удар – мир жёстких тел начнёт со своего такта, а не поверх удара
    }
    D when = least(D(until - clock), tact()); const bool hit = foresee(when);
    // Мир столкнул бы тела сам, ещё не доведя: поэтому забираем их до шага, а до касания они долетают без него.
    if (hit) seize(when);
    if (when > 0) { step(when); idle[0] = idle[1] = -1; clock += when; feel(); for (int k = 0; k < things; k++) if (Thing& t = thing[k]; t.alive && t.lively && t.id >= 0 && (t.owed += when) > least_) quiver(t); }
    else if (!hit) clock = until;
    met = busy ? clock : met;
  }

  static constexpr D near_ = 2e-4f;  // м до касания, когда закон берёт тела себе. Точность
  static constexpr D reach_ = 2.2e-3f;  // м, на столько вперёд сталкивает мир жёстких тел, с запасом

 private:
  void step(double dt) { if (medium) medium->press(world, dt); world.step(float(dt)); }
  // Самый длинный такт мира: за него самый быстрый кусок пролетает не больше leap. Иначе он «ударился» бы за такт о нескольких сразу, и дробление зависело бы от частоты кадров.
  static constexpr D leap = 0.04f;    // м, размер обломка. Точность
  D tact() const {
    D fast = leap;
    for (int k = 0; k < things; k++) if (thing[k].alive && thing[k].id >= 0) fast = most(fast, len(wide(world.body[thing[k].id].v)));
    for (int k = 0; k < stones; k++) if (stone[k].alive) fast = most(fast, len(wide(world.body[stone[k].id].v)));
    // Тело размером L переваливается с угла на угол за √(L/g). Такт длиннее четверти этого не успевает за ним, и лежащая льдинка дребезжит.
    const D g = len(wide(world.gravity.at(world.size * .5f)));
    return least(leap / fast, smallest * g > 0 ? root(smallest / g) / 4 : 1);
  }
  static constexpr D least_ = 1e-5f;  // с; короче числа обычной точности не различают
  Matter matter[stiff::World::maxStuff]; int dust_[stiff::World::maxStuff], blocks_[most_];  // вещество и его песок; сколько блоков было в бруске
  int pair[2];                        // кого сейчас ведёт закон; второй –1: одно тело о стену или о шар
  int hitter = -1; stiff::real fine_ = 0.03f;  // каким шаром бьют; –1 – не шаром
  Pane pane[2][Skin::most_];          // ближайшие к ним стены в их осях
  D short_ = near_;                   // м, сколько оставалось до касания, когда закон взял тела
  Meeting meet; Strike slow; D stride = 0; bool going = false; double calm = 0, wait = 0; bool touched = false;  // сколько тишина; сколько ждать касания; коснулись ли уже
  int room() { for (int k = 0; k < things; k++) if (!thing[k].alive) return k; return things < most_ ? things++ : -1; }
  void drop(Thing& t) { if (t.id >= 0) world.remove(t.id); t.id = -1; }
  V velocity(const stiff::Body& b, V x) const { return wide(b.v) + cross(wide(b.w), x - wide(b.x)); }
  static D volume(const Body& b) { D v = 0; for (int i = 0; i < b.blocks; i++) v += b.block[i].volume; return v; }

  // Какая пара тел первой столкнётся за время when так, что останется след. Если есть – when станет временем касания.
  bool foresee(D& when) {
    D first = when, next = when; bool found = false;
    for (int i = 0; i < things; i++) for (int j = i + 1; j < things; j++) if (thing[i].alive && thing[j].alive && !(i == idle[0] && j == idle[1])) {
      D t = first; const int told_ = foresee(thing[i], thing[j], t);
      if (told_ > 0) found = true, first = t, pair[0] = i, pair[1] = j, hitter = -1; else if (told_ < 0) next = least(next, t);
    }
    for (int i = 0; i < things; i++) if (thing[i].alive) for (int w = 0; w < walls; w++) {
      D t = first; const int told_ = foresee(thing[i], wall[w], t);
      if (told_ > 0) found = true, first = t, pair[0] = i, pair[1] = hitter = -1; else if (told_ < 0) next = least(next, t);
    }
    for (int i = 0; i < things; i++) if (thing[i].alive) for (int k = 0; k < shots; k++) if (shot[k].alive) {
      D t = first; const int told_ = foresee(thing[i], shot[k], t);
      if (told_ > 0) found = true, first = t, pair[0] = i, pair[1] = -1, hitter = k; else if (told_ < 0) next = least(next, t);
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
    if (!felt(p, q, heavy * fast * fast / 2, fast)) return 0;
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
          if (!felt(p, q, heavy * s.into * s.into / 2, s.into)) return 0;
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
  // Точка входит в стену со скоростью into; loose – 1/кг, насколько легко её остановить: углом бьёт не вся масса.
  static bool bites(const Thing& p, D into, D loose) { return into > 0 && marks(p.body.m, into * into / (2 * loose), volume(p.body), into); }
  // То же о стене: все точки тела против плоскости.
  int foresee(Thing& p, const Wall& w, D& when) {
    const stiff::Body& a = world.body[p.id];
    const V v = wide(a.v), spin = wide(a.w); const D fast = most(0, -dot(v, w.normal)) + len(spin) * a.radius, mass = 1 / a.inverseMass;
    if (dot(wide(a.x) - w.at, w.normal) > a.radius + fast * when + reach_ || !marks(p.body.m, mass * fast * fast / 2, volume(p.body), fast)) return 0;
    D t = 0;
    for (int k = 0; k < 24; k++) {
      const bool last = t >= when; if (last) t = when;
      const Place there = later(p, t); const V n = flip(there.turn) * w.normal, x = wide(a.x) + v * t; const D off = dot(w.at - there.at, w.normal);
      D gap = 9; int low = 0;
      for (int i = 0; i < p.body.outer; i++) { const Skin& s = p.body.skin[i]; const D d = dot(p.body.block[s.block].place(s.at), n) - off; if (d < gap) gap = d, low = i; }
      if (gap < (last ? reach_ : near_)) {
        const V r = there.out(p.body.block[p.body.skin[low].block].place(p.body.skin[low].at)) - x, turns = cross(r, w.normal);
        if (!bites(p, -dot(v + cross(spin, r), w.normal), a.inverseMass + dot(turns, wide(a.inverseInertia * narrow(turns))))) return 0;
        when = t; ahead = gap;
        return 1;
      }
      if (last) return 0;
      t += most(gap, near_) / fast;
    }
    when = t;
    return -1;
  }
  // То же о шаре: он встречает точки кожи, как встретит их в законе.
  int foresee(Thing& p, const Shot& s, D& when) {
    const stiff::Body &a = world.body[p.id], &b = world.body[s.id];
    const V rush = wide(b.v) - wide(a.v), spin = wide(a.w); const D fast = len(rush) + len(spin) * a.radius, radius = s.ball.radius;
    if (len(wide(a.x) - wide(b.x)) > a.radius + radius + fast * when + reach_ || !bites(p, fast, a.inverseMass + b.inverseMass)) return 0;
    D t = 0;
    for (int k = 0; k < 24; k++) {
      const bool last = t >= when; if (last) t = when;
      const Place there = later(p, t); const V x = wide(b.x) + wide(b.v) * t, y = there.in(x);
      D gap = 9; V low;
      for (int i = 0; i < p.body.outer; i++) { const Skin& q = p.body.skin[i]; const V z = p.body.block[q.block].place(q.at); const D d = len(z - y) - radius; if (d < gap) gap = d, low = z; }
      if (gap < (last ? reach_ : near_)) {
        const V hit = there.out(low), n = (hit - x) * (1 / len(hit - x)), r = hit - wide(a.x) - wide(a.v) * t, turns = cross(r, n);
        if (!bites(p, dot(rush - cross(spin, r), n), b.inverseMass + a.inverseMass + dot(turns, wide(a.inverseInertia * narrow(turns))))) return 0;
        when = t; ahead = gap;
        return 1;
      }
      if (last) return 0;
      t += most(gap, near_) / fast;
    }
    when = t;
    return -1;
  }
  // Поставить телу три ближайшие стены. Если мир уже чуть вдавил его в стену, она начинается там, где тело: сжатый упор взял бы энергию из ничего. Пятно касания – кожа, которую прижмёт, пока волна идёт по телу: за это время оно проходит rush · (размер / скорость волны).
  void surround(int e, Thing& t, D rush, int room) {
    Body& b = t.body; b.obstacles = 0;
    D far[8]; bool took[8] = {};
    for (int w = 0; w < walls; w++) {
      const V n = flip(t.place.turn) * wall[w].normal; const D off = dot(wall[w].at - t.place.at, wall[w].normal);
      far[w] = 9; for (int i = 0; i < b.outer; i++) { const Skin& s = b.skin[i]; far[w] = least(far[w], dot(b.block[s.block].place(s.at), n) - off); }
    }
    for (int o = 0; o < room && o < walls; o++) {
      int best = -1; for (int w = 0; w < walls; w++) if (!took[w] && (best < 0 || far[w] < far[best])) best = w;
      took[best] = true; const Wall& w = wall[best]; Pane& p = pane[e][o];
      p.normal = flip(t.place.turn) * w.normal; p.at = t.place.in(w.at) + p.normal * least(0, far[best]); p.slides = w.slides;
      const D layer = rush * b.quietness() / 4; D area = 0, low = 9, own = 0;  // own – ближайшая точка: пятно не меньше её
      for (int i = 0; i < b.outer; i++) { const Skin& s = b.skin[i]; const D off = dot(b.block[s.block].place(s.at) - p.at, p.normal); if (off - most(0, far[best]) < layer) area += s.area; if (off < low) low = off, own = s.area; }
      p.lay(w.elastic, most(area, own)); b.meet(p);
    }
  }
  static bool felt(const Thing& p, const Thing& q, D joules, D speed) { return marks(p.body.m, joules, volume(p.body), speed) || marks(q.body.m, joules, volume(q.body), speed); }
  Place later(const Thing& q, D t) const {
    const Place p = where(q); const stiff::Body& b = world.body[q.id];
    const V w = wide(b.w), x = wide(b.x); const D a = len(w) * t;
    M3 r = one();
    if (a > D(1e-6)) { const M3 s = spinning(w * (1 / len(w))); r = r + s * sine(a) + s * s * (1 - sine(a + D(1.5707963))); }
    return {r * p.turn, x + wide(b.v) * t + r * (p.at - x)};
  }
  static D sine(D x) { x -= D(6.2831853) * __builtin_floorf(x / D(6.2831853) + D(.5)); if (x > D(1.5707963)) x = D(3.1415927) - x; if (x < -D(1.5707963)) x = -D(3.1415927) - x; const D q = x * x; return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); }

  // Тело уходит из мира, а движение целиком возвращается блокам: каким оно будет через when.
  void claim(Thing& q, D when) {
    const Place p = later(q, when); stiff::Body b = world.body[q.id]; b.x += b.v * when; const M3 home = flip(p.turn), spin = home * spinning(wide(b.w)) * p.turn;
    for (int i = 0; i < q.body.blocks; i++) { Block& o = q.body.block[i]; const V v = home * velocity(b, p.out(o.x())); const M3 df = spin * o.f(); o.v = q.lively ? o.v + v : v; o.df = q.lively ? o.df + df : df; }
    q.lively = q.raw = false; q.body.calm = 0; q.body.weight = {&world.gravity, p};
    drop(q); q.place = p;
  }
  // Тело, которого ещё не били, ничего не помнит: его можно нарезать заново, мельче там, куда ударят.
  void recut(Thing& t, V hit) {
    hit = where(t).in(hit); const V box = hit - V{0, t.half.y, 0};
    t.body.facing = 2; t.body.open(matter[t.stuff], t.half, {narrow(box), fine_, fine_ * 2}, t.dice); blocks_[t.from] = t.body.blocks; t.fresh = true;
  }
  // Закон забирает тела у мира вместе с их движением, какими они будут через when.
  void seize(D when) {
    Shot* s = hitter < 0 ? nullptr : &shot[hitter]; const stiff::Body thrown = s ? world.body[s->id] : stiff::Body{};
    if (s && thing[pair[0]].raw) recut(thing[pair[0]], wide(thrown.x) + wide(thrown.v) * when);
    const D rush = (s ? len(wide(world.body[thing[pair[0]].id].v) - wide(thrown.v)) : pair[1] < 0 ? len(wide(world.body[thing[pair[0]].id].v)) + len(wide(world.body[thing[pair[0]].id].w)) * world.body[thing[pair[0]].id].radius : len(wide(world.body[thing[pair[0]].id].v) - wide(world.body[thing[pair[1]].id].v))) + D(1e-3);
    taken = 0;
    for (int e = 0; e < 2; e++) if (pair[e] >= 0) {
      Thing& q = thing[pair[e]];
      claim(q, when); surround(e, q, rush, Skin::most_ - (s ? 1 : 0));
      if (s) {
        s->ball.start = q.place.in(wide(thrown.x) + wide(thrown.v) * when); s->ball.moved = {}; s->ball.v = flip(q.place.turn) * wide(thrown.v); s->ball.weight = q.body.weight; s->spin = wide(thrown.w);
        world.remove(s->id); s->id = -1; q.body.meet(s->ball);
        for (int k = 0; k < q.body.outer; k++) q.body.skin[k].sunk[q.body.obstacles - 1] = -1;  // пока шар занимался другим куском, он мог зайти в этот: касание начинается с нуля
      }
      q.body.forces(0, false); taken += q.body.energy();  // силы – чтобы у нового куска был сосчитан запас в гранях
    }
    if (pair[1] >= 0) meet.open(thing[pair[0]].body, thing[pair[0]].place, thing[pair[1]].body, thing[pair[1]].place);
    busy = true; going = false; stride = settling(); calm = 0; touched = resting = false; cracks_ = 0; first_ = rush; wait = 5 * short_ / rush; blows++;
  }
  // Один круг удара. true – удар кончился.
  bool blow() {
    Body &a = thing[pair[0]].body, *b = pair[1] < 0 ? nullptr : &thing[pair[1]].body; Ball* ball = hitter < 0 ? nullptr : &shot[hitter].ball;
    if (!going) {
      if (!touched ? calm > wait + 3 * settling() : calm > lasting()) {
        const double now = a.book.cracks + (b ? b->book.cracks : 0);
        if (!touched || !brittle() || now - cracks_ < grown * a.m.price * a.seam[0].area) return true;
        calm = 0; cracks_ = now;  // ещё рвётся: ждём следующую волну
      }
      Body* list[2] = {&a, b}; slow.begin(list, b ? 2 : 1, b ? &meet : nullptr, ball, stride); going = true;
    }
    const V was = ball ? ball->v : V{};
    const Strike::Now now_ = slow.round();
    if (now_ == Strike::seeking) return false;
    going = false;
    if (now_ == Strike::failed) { stride /= 4; return stride < least_ / 100; }  // не нашлось и на тысячной доле шага – отдаём миру как есть
    const D dt = slow.lasted; stride = least(settling(), stride * 2);
    clock += dt; told = clock - met;
    bool struck = false; if (ball) for (int k = 0; k < a.touches; k++) struck |= a.around[a.touch[k].obstacle] == ball;
    const bool on = ball ? struck : a.leaning || (b && (b->leaning || meet.grips));
    if (on && !touched) touched = true, looked = clock, last_ = between();
    const bool rests = on && spent();  // касаются, но сила уже ничего не меняет
    if (rests && !brittle()) return true;
    if (on && !rests && !resting) calm = 0; else calm += dt;
    if (on && !resting && !rests) cracks_ = a.book.cracks + (b ? b->book.cracks : 0);
    resting = on && (rests || (resting && clock - looked < settling()));
    return false;
  }
  // Встречное движение: разность скоростей середин или скорость одного тела, м/с.
  V between() const {
    V v[2];
    for (int e = 0; e < 2; e++) if (pair[e] >= 0) {
      const Thing& t = thing[pair[e]]; D mass = 0;
      for (int i = 0; i < t.body.blocks; i++) { const Block& q = t.body.block[i]; mass += q.mass; v[e] += q.v * q.mass; }
      v[e] = t.place.turn * v[e] * (1 / mass);
    }
    if (hitter >= 0) v[1] = thing[pair[0]].place.turn * shot[hitter].ball.v;
    return v[0] - v[1];
  }
  // Касаются, но сила уже ничего не меняет: за время волны встречное движение осталось тем же. Отпускаем; если они всё-таки идут друг в друга, foresee тут же возьмёт их снова.
  // Судить по запасу упругости нельзя: у железа он мал, а весь отскок – в нём.
  static constexpr D still = 0.01f;  // какая доля скорости встречи считается «не изменилась». Точность
  double looked = 0, cracks_ = 0; V last_; D first_ = 0; bool resting = false;
  int idle[2] = {-1, -1};  // пара, которой закон больше ничего не меняет: скользят или толкаются. Один такт её ведёт мир, иначе foresee взял бы их снова, и так сотни раз
  bool spent() {
    if (clock - looked < settling()) return false;
    const V now = between(); const bool same = len(now - last_) < still * first_;
    looked = clock; last_ = now;
    if (same && pair[1] >= 0) idle[0] = pair[0], idle[1] = pair[1];
    return same && !(hitter >= 0 ? sinking() : pair[1] < 0 && biting());
  }
  // Идёт ли ещё угол в стену. Отпусти его сейчас – foresee тут же взял бы снова, и так сотню раз, теряя точность на каждом стыке.
  bool biting() const {
    const Thing& t = thing[pair[0]]; const Body& b = t.body; const Solid s = solid(b, b.block[0].group); const Motion m = {t.place.turn * s.velocity, t.place.turn * s.spin};
    for (int o = 0; o < b.obstacles; o++) {
      D gap = 9; V low; const Pane& p = pane[0][o];
      for (int i = 0; i < b.outer; i++) { const V x = b.block[b.skin[i].block].place(b.skin[i].at); const D d = dot(x - p.at, p.normal); if (d < gap) gap = d, low = x; }
      if (gap > near_) continue;
      const V n = t.place.turn * p.normal, r = t.place.turn * (low - s.middle), turns = cross(low - s.middle, p.normal);
      if (bites(t, -dot(m.velocity + cross(m.spin, r), n), 1 / s.mass + dot(turns, s.loose * turns))) return true;
    }
    return false;
  }
  // Идёт ли шар ещё внутрь: то же, что biting о стене.
  bool sinking() const {
    const Thing& t = thing[pair[0]]; const Body& b = t.body; const Ball& o = shot[hitter].ball; const Solid s = solid(b, b.block[0].group);
    D gap = 9; V low;
    for (int i = 0; i < b.outer; i++) { const V x = b.block[b.skin[i].block].place(b.skin[i].at); const D d = -o.feel(x).deep; if (d < gap) gap = d, low = x; }
    if (gap > near_) return false;
    const V n = o.feel(low).normal, turns = cross(low - s.middle, n);
    return bites(t, dot(o.v - s.velocity - cross(s.spin, low - s.middle), n), 1 / o.mass + 1 / s.mass + dot(turns, s.loose * turns));
  }
  // Сколько Дж в самой форме: упругий запас и дрожь.
  static double alive(const Body& b) { double e = 0; for (int i = 0; i < b.blocks; i++) e += b.block[i].energy(b.of(i), b.along); return e; }
  // Дрожь после удара идёт в осях летящего тела; для столкновений мир узнаёт новую форму, когда она успокоится.
  void quiver(Thing& t) {
    const D dt = least(t.owed, t.stride); t.owed = 0;
    if (!slow.quiver(t.body, dt)) { t.stride = dt / 4; if (t.stride > least_) return; }  // не далось: в следующем кадре проживёт меньше, форма отстанет от полёта, но кадр не ждёт
    else {
      D share;
      if (t.body.cracked() && t.body.pieces(share) > 1) { claim(t, 0); shatter(t); return; }  // распалось уже в полёте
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
  static constexpr double grown = 0.01;  // рвётся, пока за обход волны трещины берут больше этой доли работы одной грани (как в snap.hpp). Точность
  // Может ли хоть одно тело расколоться на этой скорости. Не может – ждать, пока изгиб обойдёт его, незачем.
  bool brittle() const { return first_ > splits(thing[pair[0]].body.m) || (pair[1] >= 0 && first_ > splits(thing[pair[1]].body.m)); }
  // Излом приходит позже удара: тело ещё гнётся, когда его уже отпустили. Ждём, пока волна обойдёт его туда и обратно.
  D lasting() const { return brittle() ? most(thing[pair[0]].body.quietness(), pair[1] < 0 ? 0 : thing[pair[1]].body.quietness()) : settling(); }
  // Сколько ждать после касания: поперечная волна проходит полдлины – за это время смятый конец перестаёт течь. Дальше форма только пружинит.
  D settling() const { return most(thing[pair[0]].body.quietness(), pair[1] < 0 ? 0 : thing[pair[1]].body.quietness()) / 8; }
  void release() {
    busy = false;
    double now = 0; for (int k : pair) if (k >= 0) now += thing[k].body.energy();
    extra = now / taken - 1;
    if (hitter >= 0) { Shot& s = shot[hitter]; const Place& p = thing[pair[0]].place; s.id = world.addBall(s.stuff, narrow(p.out(s.ball.x())), s.ball.radius, narrow(p.turn * s.ball.v)); if (s.id >= 0) world.body[s.id].w = narrow(s.spin); else s.alive = false; }
    for (int k : pair) if (k >= 0) {
      Thing& t = thing[k]; D share; t.body.obstacles = 0;
      for (int n = 0; n < t.body.blocks; n++) t.body.block[n].reclaim();  // раскрошенные летят дальше со своей скоростью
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
    s.turn = p.turn;
    s.id = world.addLump(s.stuff, &one_, 1, narrow(p.out(s.middle)), narrow(m.velocity), narrow(m.spin));
  }
  // Что почувствовали обломки за шаг мира: самый быстрый удар каждой пары и его энергия. Она делится по податливости: мягкому достаётся больше.
  void feel() {
    static int whose[stiff::World::maxBodies];
    for (int i = 0; i < world.bodies; i++) whose[i] = -1;
    bool any = false;
    for (int k = 0; k < stones; k++) if (stone[k].alive) whose[stone[k].id] = k, any = true;
    if (!any) return;
    static D got[stones_]; static V along[stones_]; for (int k = 0; k < stones; k++) got[k] = 0;
    for (int i = 0; i < world.contacts;) {
      const stiff::Contact& c = world.contact[i]; D into = 0, bears = 0;  // bears – какая масса упирается: угол, попавший мимо середины, больше раскручивает, чем давит
      int j = i;
      for (; j < world.contacts && world.contact[j].a == c.a && world.contact[j].b == c.b; j++) if (const stiff::Contact& at = world.contact[j]; at.total > 0 && at.approach > into) into = at.approach, bears = at.normalMass;
      const int p = whose[c.a], q = c.b < 0 ? -1 : whose[c.b];
      if ((p >= 0 || q >= 0) && into > 0) {
        const stiff::Body& a = world.body[c.a];
        const D joules = into * into * bears / 2, own = springy(a.stuff), other = c.b >= 0 ? springy(world.body[c.b].stuff) : walls ? wall[0].elastic : D(1e30);  // стены у комнаты одинаковые
        auto feels = [&](int k, D share) { if (k >= 0 && joules * share > got[k]) got[k] = joules * share, along[k] = wide(c.normal); };
        feels(p, other / (own + other)); feels(q, own / (own + other));
      }
      i = j;
    }
    for (int k = 0, now = stones; k < now; k++) if (stone[k].alive && got[k] > 0 && stone[k].crumb.hit(got[k]) && stone[k].crumb.parts(matter[stone[k].stuff], got[k])) cleave(stone[k], got[k], along[k]);
  }
  D springy(int stuff) const { const Matter& m = matter[stuff]; return young(m); }  // модуль Юнга
  // Обломок лопнул от joules вдоль way (в осях мира). Сжатое рвётся поперёк: трещина идёт вдоль силы и поперёк самого длинного, что осталось (Hiramatsu и Oka).
  // Раскол забрал свою работу, остаток – половинкам поровну: хватит и на них – расколются тоже. Так размер осколков выходит из энергии удара.
  void cleave(Stone& s, D joules, V way) {
    const stiff::Body b = world.body[s.id]; const Motion m{wide(b.v), wide(b.w)};
    s.turn = wide(b.q.matrix()) * s.turn;
    world.remove(s.id); s.id = -1;
    split(s, {s.turn, wide(b.x) - s.turn * s.middle}, m, wide(b.x), joules, flip(s.turn) * way);
  }
  // s – обломок, которого сейчас нет в мире; hub – вокруг чего он вращался; way – в осях бруска.
  void split(Stone& s, const Place& p, const Motion& m, V hub, D joules, V way) {
    auto rest = [&](Stone& one_) {
      const V x = p.out(one_.middle), v = m.velocity + cross(m.spin, x - hub);
      if (one_.crumb.dust()) { world.addBall(dust_[one_.stuff], narrow(x), power(one_.crumb.volume / D(4.18879), D(1) / 3), narrow(v)); one_.alive = false; crumbled++; }
      else lay(one_, p, {v, m.spin});
    };
    int k = 0; while (k < stones && stone[k].alive) k++;
    V tip; for (int v = 0; v < s.shape.vertices; v++) { const V r = wide(s.shape.vertex[v]), side = r - way * dot(r, way); if (dot(side, side) > dot(tip, tip)) tip = side; }
    if (k == stones_ || s.crumb.dust() || dot(tip, tip) == 0) { rest(s); return; }
    if (k == stones) stones++;
    const D left = (joules - s.crumb.holds) / 2;
    Stone& other = stone[k]; other = s; const V n = tip * (1 / len(tip));
    s.shape.cut(narrow(n), 0, -1, true); other.shape.cut(narrow(n * -1), 0, -1, true);
    Stone* const both[2] = {&s, &other};
    for (Stone* half : both) {
      stiff::Moments all; all.add(half->shape); const Vec3 c = all.centre();
      half->shape.move(c * -1); half->middle += wide(c); half->crumb.open(matter[s.stuff], all.volume);
    }
    for (Stone* half : both) if (half->crumb.hit(left) && half->crumb.parts(matter[s.stuff], left)) split(*half, p, m, hub, left, way); else rest(*half);
  }

  // Движение куска g целиком, в осях мира.
  static Motion motion(const Body& b, const Place& at, int g) { const Solid s = solid(b, g); return {at.turn * s.velocity, at.turn * s.spin}; }
  // Вычесть из скоростей блоков движение тела целиком. Тело здесь из одного куска.
  static void strip(Thing& t, const Motion& m) { const M3 home = flip(t.place.turn); law::strip(t.body, solid(t.body, t.body.block[0].group).middle, home * m.velocity, home * m.spin); }
  // Сдвиг и поворот целиком перенести из блоков в место тела: сдвиги внутри остаются малыми. moves – сдвигать и само место; иначе важна только форма.
  static void centre(Thing& t, bool moves) {
    Body& b = t.body;
    D mass = 0; V c, c0; M3 lean;
    for (int n = 0; n < b.blocks; n++) { const Block& q = b.block[n]; mass += q.mass; c += q.x() * q.mass; c0 += q.rest * q.mass; lean = lean + q.f() * q.mass; }
    c = c * (1 / mass); c0 = c0 * (1 / mass);
    // Половинки, ещё держащиеся за точку, бывают повёрнуты почти навстречу: среднее из поворотов тогда не поворот, а отражение. Годится поворот любого блока.
    const M3 r = rotation(det(lean) > mass * mass * mass / 8 ? lean * (1 / mass) : b.block[0].f()), home = flip(r), old = t.place.turn;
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
