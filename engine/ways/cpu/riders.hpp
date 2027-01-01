// Частицы тепла, которые тело возит с собой. Ими вода чувствует тело, ими же оно греется, тает и растёт: сколько их осталось, столько и тела.
// Тепло считает видеокарта, здесь – чьи они, где стоят и какую форму дают телу, которое подтаяло или наросло (docs/core-one-core.md).
#pragma once
#include "folk.hpp"
namespace law {
class Riders {
 public:
  static constexpr int most_ = 65536, nobody = -1;  // столько точек держит берег (shore/coast.ts)
  struct alignas(16) Point { float at[3], bulk; unsigned who, mate, spare[2]; };  // в осях тела от середины, м; свой объём, м³, или меньше нуля – как у частицы mate
  static_assert(sizeof(Point) == 32);
  Point point[most_]; int spread = 0; bool moved = false;  // сколько точек и сменились ли они с прошлого раза
  float born[most_][6]; int births = 0;  // кого надо завести среди частиц: место, объём, вещество мира, температура, К
  D warmth(int k) const { return kin[k].warmth; }

  explicit Riders(Folk& f) : folk(f), world(f.world) {}
  void open(D step_) { step = step_; riders = spread = births = 0; moved = true; held = nobody; for (Kin& q : kin) q = Kin{}; }

  // Новое тело: расставить по нему частицы с температурой warm.
  void enroll(int k, D warm) {
    if (step <= 0) return; const Folk::Weight w = folk.weight(k); owner = k; heat = warm; middle = w.middle; Kin& q = kin[k]; q = Kin{}; q.warmth = warm; q.form = form(k); q.has = true; q.was = folk.axes(k);
    sample(k, w.bulk); tally();
  }
  // То же брусок, который сразу сложен из клеток: закон этого вещества ещё не знает.
  void enroll(int k, D warm, Vec3 half) {
    if (step <= 0) return; owner = k; heat = warm; middle = {}; Kin& q = kin[k]; q = Kin{}; q.warmth = warm; q.has = true; q.was = folk.axes(k); part = 0; block(Polyhedron::box(half), one(), {}); spread_(8 * D(half.x) * half.y * half.z); tally(); fill(k);
  }
  // Частицы заведены подряд, начиная с номера first; места хватило на many.
  void mated(int first, int many) { for (int i = 0; i < births; i++) rider[newborn[i]].mate = i < many ? first + i : nobody; births = 0; moved = true; }

  // Что видеокарта узнала о каждой точке: сколько от неё осталось, м³ (меньше нуля – растаяла и утекла), и температура.
  void hear(const float (*told)[2]) {
    for (int r = 0; r < riders; r++) if (Rider& q = rider[r]; q.owner >= 0 && q.mate >= 0) { if (told[r][0] < 0) q.owner = q.mate = nobody, moved = true; else q.left = told[r][0], q.warm = told[r][1]; }
    tally();
    for (int k = 0; k < Folk::all; k++) if (Kin& q = kin[k]; q.has && folk.alive(k)) {
      if (q.now <= 0) { leave(k); continue; }
      if (q.now > q.shown * (1 + seen_) || q.now < q.shown * (1 - seen_)) reshape(k);
    }
    if (++beat % often == 0) fuse();
  }
  // Два куска одного вещества коснулись, и на одном из них ещё есть расплав, – он застывает между ними, и они срастаются (у льда это заметил Фарадей, 1850).
  void fuse() {
    bool wet = false; auto melts = [&](const Rider& q) { return q.owner >= 0 && !q.mute && q.mate >= 0 && q.warm > world.stuff[folk.stuff(q.owner)].melting - D(.05); };
    for (int r = 0; r < riders && !wet; r++) wet = melts(rider[r]); if (!wet) return; hash(); const D reach = reach_ * step; bool any = false;
    for (int r = 0; r < riders; r++) if (melts(rider[r]) && folk.body(rider[r].owner) >= 0) {
      int other = nobody; const int k = rider[r].owner, stuff = folk.stuff(k);
      around(place[r], [&](int o) { const Rider& q = rider[o]; if (q.owner < 0 || q.owner == k || q.mute || folk.body(q.owner) < 0 || folk.stuff(q.owner) != stuff) return; const V d = place[o] - place[r]; if (dot(d, d) < reach * reach) other = q.owner; });
      if (other >= 0) merge(k, other), any = true;
    }
    if (any) tally(), regrow();
  }
  // Застыла вода: где, какого вещества, как ехала, какая это частица, сколько её, м³, и какая, К; у стенки ли. Цепляется к соседу из того же вещества; соседей двое – они срослись; никого – новое тело.
  struct alignas(16) Stray { float at[3]; int stuff; float speed[3]; int mate; float bulk, warm; int wall, spare; };
  void join(const Stray* stray, int many) {
    if (!many) return; hash(); const D reach = reach_ * step;
    for (int i = 0; i < many; i++) {
      const Stray& s = stray[i]; const V at = seen(s.at); int one_ = nobody, two = nobody, alien = nobody; const D cling = cling_ * step; D near_ = cling * cling;
      around(at, [&](int r) { const Rider& q = rider[r]; if (q.owner < 0 || q.mute || folk.body(q.owner) < 0) return; const V d = place[r] - at; const D l = dot(d, d); if (folk.stuff(q.owner) != s.stuff) { if (l < near_) near_ = l, alien = r; return; } if (l > reach * reach) return; if (one_ < 0) one_ = q.owner; else if (q.owner != one_) two = q.owner; });
      const bool fresh = one_ < 0; if (fresh) one_ = found(at, s.stuff, s.bulk, seen(s.speed)); const int r = one_ < 0 ? nobody : room(); if (r < 0) continue;
      if (two >= 0) one_ = merge(one_, two);
      if (!fresh) { const Folk::Weight w = folk.weight(one_); const Yard::Motion m = folk.moving(one_); const V far = at - folk.axes(one_).out(w.middle); folk.urge(one_, {(seen(s.speed) - m.velocity - cross(m.spin, far)) * (s.bulk / (w.bulk + s.bulk)), {}}); }
      rider[r] = {one_, folk.axes(one_).in(at), s.mate, s.bulk, s.warm, bool(s.wall), false, folk.from(one_), {}}; give(r, one_);
      if (alien >= 0) { const Rider& o = rider[alien]; const Place p = folk.axes(o.owner); rider[r].glue = alien; rider[r].whose = o.mate; rider[r].off = p.in(at) - o.at; } Kin& q = kin[one_]; q.now += s.bulk; q.grew = true; place[r] = at; link(r);
    }
    tally(); regrow();
  }
  // Кто к кому примёрз: держит лёд между ними, пока не растает. На пару тел хватает четырёх точек, самых далёких друг от друга.
  void tie() {
    world.ties.clear(); int pairs = 0; const V way[4] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}};
    for (int r = 0; r < riders; r++) {
      Rider& q = rider[r]; if (q.glue < 0 || q.owner < 0) continue; const Rider& o = rider[q.glue]; if (o.owner < 0 || o.mate != q.whose) { q.glue = nobody; continue; } if (o.owner == q.owner || folk.body(q.owner) < 0 || folk.body(o.owner) < 0) continue;
      int n = 0; while (n < pairs && (pair[n].a != q.owner || pair[n].b != o.owner)) n++; if (n == pairs) { if (pairs == pairs_) continue; pair[pairs++] = {q.owner, o.owner, {r, r, r, r}}; continue; }
      for (int e = 0; e < 4; e++) if (dot(way[e], q.at) > dot(way[e], rider[pair[n].best[e]].at)) pair[n].best[e] = r;
    }
    for (int n = 0; n < pairs; n++) for (int e = 0; e < 4; e++) {
      const Pair& p = pair[n]; bool again = false; for (int i = 0; i < e; i++) again |= p.best[i] == p.best[e]; if (again) continue; const Rider& q = rider[p.best[e]]; const Rider& o = rider[q.glue];
      world.ties.add(folk.body(p.a), folk.body(p.b), narrow(local(p.a, q.at)), narrow(local(p.b, o.at + q.off)));
    }
  }
  // Тело, которое держат: стоит, где скажут.
  void hold(int k) { held = k; if (folk.body(k) >= 0) anchor(k); }
  int last() const { return owner; }  // кому последнему расставляли частицы
  int holding() const { return held; }

  // Двор пожил: кто раскололся, чьи теперь частицы. seat[k] – под каким номером тело k знает видеокарта, where(k, x) – где в его записи точка x его осей.
  void settle() {
    static bool dirty[Yard::most_]; for (bool& d : dirty) d = false; bool any = false;
    for (int k = 0; k < Folk::shots; k++) if (kin[k].has && (!folk.alive(k) || form(k) != kin[k].form)) { const int f = kin[k].from; if (f >= 0) dirty[f] = any = true; }
    for (int k = Folk::stones; k < Folk::shots; k++) if (folk.alive(k) && !kin[k].has && folk.from(k) >= 0) dirty[folk.from(k)] = any = true;
    if (!any) return;
    for (int r = 0; r < riders; r++) if (Rider& q = rider[r]; q.owner >= 0 && q.owner < Folk::shots && q.from >= 0 && dirty[q.from]) q.last = kin[q.owner].was.out(q.at), q.owner = heir(q);
    for (int k = 0; k < Folk::shots; k++) if (const int f = folk.alive(k) ? folk.from(k) : kin[k].from; f >= 0 && dirty[f]) { const D warm = kin[k].warmth; kin[k] = Kin{}; if (folk.alive(k)) kin[k].has = true, kin[k].form = form(k), kin[k].from = f, kin[k].warmth = warm; }
    tally(); for (int k = 0; k < Folk::all; k++) if (k < Folk::shots || kin[k].shown <= 0) kin[k].shown = kin[k].now; moved = true;
  }
  // Разложить точки для видеокарты. Тела без единой частицы – песчинки – вода чувствует одной точкой в середине.
  template <class Seat, class Where> void lay(Seat&& seat, Where&& where) {
    const int before = spread; spread = riders;
    for (int r = 0; r < riders; r++) {
      Rider& q = rider[r]; Point p{}; p.who = q.owner >= 0 ? unsigned(seat(q.owner)) : ~0u; p.mate = q.mate >= 0 ? unsigned(q.mate) : ~0u; p.bulk = q.mute ? 0 : q.mate >= 0 ? -1 : q.left;
      if (p.who != ~0u) put(p.at, where(q.owner, q.at)); note(r, p);
      if (p.who == ~0u) q.owner = q.mate = nobody;  // тела больше нет: видеокарта отпустит частицу, и если та твёрдая – назовёт её застывшей
    }
    folk.each([&](int k) { if (spread < most_ && !counted[k]) { Point p{}; p.who = unsigned(seat(k)); p.mate = ~0u; const Folk::Weight w = folk.weight(k); p.bulk = w.bulk; if (p.who != ~0u) put(p.at, where(k, w.middle)); note(spread++, p); } });
    moved |= spread != before; for (int k = 0; k < Folk::shots; k++) if (kin[k].has && folk.alive(k)) kin[k].was = folk.axes(k);
  }
  int count() const { return riders; }

 private:
  // glue – к какой частице чужого вещества примёрзла, whose – её номер у видеокарты, off – насколько стоит от неё, в осях того тела.
  // wall – застыла у стенки и держится за неё; mute – от тела осталась пыль: частица едет с одной из песчинок, но места в воде не занимает.
  struct Rider { int owner; V at; int mate; D left, warm; bool wall, mute; int from = -1; V last; int glue = nobody, whose = nobody; V off; } rider[most_];
  struct Kin { bool has = false, grew = false; int form = -1, from = -1, many = 0; bool wall = false; D shown = 0, now = 0, warmth = 0; Place was; } kin[Folk::all];
  static constexpr int pairs_ = 1000; struct Pair { int a, b, best[4]; } pair[pairs_];
  // Место в осях тела – в оси его записи в мире.
  V local(int k, V at) const { const Place p = folk.axes(k); const stiff::Body& b = world.body[folk.body(k)]; return Place{wide(b.q.matrix()), wide(b.x)}.in(p.out(at)); }
  static constexpr D seen_ = 0.004f;  // насколько должно убыть или прибыть, чтобы форму сняли заново. Точность
  static constexpr D reach_ = 1.3f;    // на сколько шагов частиц тянется сосед: дальше соседней, но ближе второй. Точность
  static constexpr D cling_ = 1.66f;   // то же до частицы чужого тела: застывшая – не дальше шага от его поверхности, как и у стенки (strays.wgsl), та – в полушаге под ней, и вбок они разошлись до 0,7. Точность
  static constexpr int few = 8;         // из скольких частиц складывается форма; меньше – капля. Точность
  static constexpr int few_ = 10;       // точек опоры у чешуйки, как в world.step. Точность
  static constexpr int often = 4;       // раз во сколько кадров смотрим, кто с кем сросся. Точность
  static constexpr int tries = 4;     // проб вдоль стороны доли. Точность
  Folk& folk; stiff::World& world; D step = 0; int riders = 0, beat = 0, newborn[most_], held = nobody; bool counted[Folk::all]; V place[most_];

  int form(int k) const { return k < Folk::stones ? folk.yard.thing[k].id < 0 ? kin[k].form : folk.yard.thing[k].id : 0; }  // пока тело ведёт закон, оно меняется на доли миллиметра: новую форму увидим, когда мир получит его обратно
  void note(int i, const Point& p) { const float* a = point[i].at; if (a[0] != p.at[0] || a[1] != p.at[1] || a[2] != p.at[2] || point[i].bulk != p.bulk || point[i].who != p.who || point[i].mate != p.mate) point[i] = p, moved = true; }
  // Чьи частицы – цепочкой: у тела первая, у частицы следующая.
  int chain[Folk::all], after[most_];
  void give(int r, int k) { rider[r].owner = k; after[r] = chain[k]; chain[k] = r; }
  template <class Do> void own(int k, Do&& act) { for (int r = chain[k], n; r >= 0; r = n) { n = after[r]; act(rider[r], r); } }
  // Всё, что было у k, раздать: to говорит кому.
  template <class To> void hand(int k, To&& to) { int r = chain[k]; chain[k] = nobody; for (int n; r >= 0; r = n) { n = after[r]; if (const int k2 = to(rider[r], r); k2 >= 0) give(r, k2); else rider[r].owner = nobody; } }
  void count(int k) {
    Kin& q = kin[k]; q.now = 0; q.many = 0; q.wall = false; counted[k] = false; D sum = 0;
    own(k, [&](Rider& r, int) { counted[k] |= !r.mute; q.now += r.left; q.many++; q.wall |= r.wall; sum += r.left * r.warm; }); if (q.now > 0) q.warmth = sum / q.now;
  }
  void tally() {
    for (int& c : chain) c = nobody; for (int r = riders - 1; r >= 0; r--) if (rider[r].owner >= 0) give(r, rider[r].owner);
    for (int k = 0; k < Folk::all; k++) if (chain[k] >= 0 || kin[k].has) count(k); else counted[k] = false;
  }
  int room() { static int hint = 0; if (riders < most_) return riders++; for (int i = 0; i < most_; i++) { hint = (hint + 1) % most_; if (rider[hint].owner < 0) return hint; } return nobody; }

  // Кому достанется частица расколовшегося бруска: тому, чей блок к ней ближе. Осталась одна пыль – ближней песчинке.
  int heir(Rider& q) {
    int best = nobody; D far = D(1e9); const auto& y = folk.yard;
    for (int k = 0; k < y.things; k++) if (y.thing[k].alive && y.thing[k].from == q.from) for (int i = 0; i < y.thing[k].body.blocks; i++) { const V d = y.thing[k].body.block[i].rest - q.at; if (const D l = dot(d, d); l < far) far = l, best = k; }
    for (int k = 0; k < y.stones; k++) if (y.stone[k].alive && y.stone[k].from == q.from) { const V d = y.stone[k].middle - q.at; if (const D l = dot(d, d); l < far) far = l, best = Folk::stones + k; }
    if (best >= 0) return best;
    for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && b.ball) { const V d = wide(b.x) - q.last; if (const D l = dot(d, d); l < far) far = l, best = Folk::grains + i; }
    if (best >= 0) q.at = {}, q.mute = true, kin[best].has = true; return best;
  }
  void leave(int k) {
    kin[k] = Kin{}; const int id = folk.body(k); if (id < 0) return; world.rouse(world.body[id].x, world.body[id].radius + float(step)); world.remove(id);
    if (k < Folk::stones) folk.yard.thing[k].alive = false; else if (k < Folk::shots) folk.yard.stone[k - Folk::stones].alive = false; else if (k < Folk::grains) folk.yard.shot[k - Folk::shots].alive = false;
  }

  // --- форма из частиц ---
  void regrow() { for (int k = 0; k < Folk::all; k++) if (kin[k].grew) { kin[k].grew = false; if (folk.alive(k)) reshape(k); } moved = true; }
  // Стоит намертво то, что приросло к стенке или что держат; остальное весит, сколько весит.
  void anchor(int k) { const int id = folk.body(k); stiff::Body& b = world.body[id]; const bool was = b.fixed; b.fixed = kin[k].wall || held == k; if (b.fixed || was) b.v = b.w = {}; b.calm = 0; if (b.ball) world.resize(id, b.radius); else world.weigh(id); }
  void reshape(int k) {
    if (folk.body(k) < 0) return;  // закон отдаст – тогда
    if (kin[k].many < few) { small(k); return; }
    if (!folk.lumpy(k)) k = lump(k); fill(k);
  }
  // Мелочь тает и растёт ровно со всех сторон.
  void small(int k) {
    Kin& q = kin[k]; const D part = power(q.now / q.shown, D(1) / 3); const int id = folk.body(k); stiff::Body& b = world.body[id]; q.shown = q.now;
    if (b.ball) {
      V sum; own(k, [&](Rider& r, int) { if (!r.mute) sum += r.at * r.left; }); sum = sum * (1 / q.now); b.x += narrow(wide(b.q.matrix()) * sum);
      own(k, [&](Rider& r, int) { r.at -= sum; }); b.radius *= part; moved = true;
    } else if (b.lump >= 0) { stiff::Lump& l = world.frozen.lump[b.lump]; l.h *= part; l.corner = l.corner * float(part); l.changed = true; } else {
      if (k >= Folk::stones && k < Folk::shots) folk.yard.stone[k - Folk::stones].shape.squeeze({}, {part, part, part});
      for (int p = b.piece; p >= 0; p = world.piece[p].next) world.piece[p].shape.squeeze({}, {part, part, part});
    }
    anchor(k); world.rouse(b.x, b.radius + float(step));
  }
  // Тело переходит от плоскостей к клеткам. Возвращает его новое место в списке.
  int lump(int k) {
    const Place p = folk.axes(k); const Yard::Motion m = folk.moving(k); const V at = p.out(folk.weight(k).middle); const int id = folk.body(k), stuff = folk.stuff(k); if (id < 0) return k;
    V low, high; if (!around_(k, low, high)) return k;
    const int b = make(stuff, p, low, high); if (b < 0) return k; stiff::Body& o = world.body[b]; const Place now = {p.turn, wide(o.x)};
    const int to = Folk::grains + b; hand(k, [&](Rider& r, int) { r.at = now.in(p.out(r.at)); r.from = -1; return to; });
    const Kin was = kin[k]; leave(k); kin[to] = was; kin[to].form = kin[to].from = -1; if (held == k) held = to;
    o.w = narrow(m.spin); o.v = narrow(m.velocity + cross(m.spin, now.at - at)); o.temperature = float(was.warmth); return to;
  }
  // Ящик вокруг частиц тела, в его осях.
  bool around_(int k, V& low, V& high) { bool any = false; own(k, [&](Rider& r, int) { low = any ? least_(low, r.at) : r.at; high = any ? most__(high, r.at) : r.at; any = true; }); return any; }
  // Пустое тело из клеток, в котором поместится всё от low до high в осях p.
  int make(int stuff, const Place& p, V low, V high) {
    const V half = (high - low) * D(.5) + V{step, step, step}, c = (low + high) * D(.5); const int b = world.addIce(stuff, narrow(p.out(c)), narrow(half), float(step), 0, false); if (b < 0) return b;
    stiff::Body& o = world.body[b]; o.q = quatOf(p.turn); o.x = narrow(p.out(c)); return b;
  }
  int found(V at, int stuff, D bulk, V speed) { const int b = world.addBall(stuff, narrow(at), float(power(bulk / D(4.18879), D(1) / 3)), narrow(speed)); if (b < 0) return nobody; Kin& q = kin[Folk::grains + b]; q = Kin{}; q.has = true; q.shown = bulk; return Folk::grains + b; }
  int merge(int a, int b) {
    if (kin[b].now > kin[a].now) { const int c = a; a = b; b = c; }
    const Place p = folk.axes(a), q = folk.axes(b); const Yard::Motion m = folk.moving(a), n = folk.moving(b); const D share = kin[b].now / (kin[a].now + kin[b].now);
    hand(b, [&](Rider& r, int) { r.at = p.in(q.out(r.at)); r.from = folk.from(a); return a; });
    folk.urge(a, {(n.velocity - m.velocity) * share, (n.spin - m.spin) * share}); kin[a].now += kin[b].now; kin[a].grew = true; if (held == b) held = a; leave(b); return a;
  }
  // Клетки наполняются частицами тела. Распалось – каждая часть отдельно.
  void fill(int k) {
    const int id = folk.body(k), start = world.bodies; stiff::Body& b = world.body[id]; const Place p = folk.axes(k); V low, high; if (!around_(k, low, high)) return; own(k, [&](Rider& r, int i) { place[i] = p.out(r.at); });
    { const stiff::Lump& l = world.frozen.lump[b.lump]; const V edge = wide(l.corner), far = edge + V{D(l.n[0]), D(l.n[1]), D(l.n[2])} * step; const D rim = 2 * step;
      if (l.h != float(step) || low.x < edge.x + rim || low.y < edge.y + rim || low.z < edge.z + rim || high.x > far.x - rim || high.y > far.y - rim || high.z > far.z - rim) {
        int n[3]; const V wide_ = high - low; const D w[3] = {wide_.x, wide_.y, wide_.z}; for (int a = 0; a < 3; a++) n[a] = int(w[a] / step) + 9;
        const int l2 = world.frozen.create(id, n, float(step), narrow(low - V{4, 4, 4} * step)); if (l2 < 0) return; world.frozen.release(b.lump); b.lump = l2;
      } }
    { stiff::Lump& l = world.frozen.lump[b.lump]; auto& f = world.frozen.fill; for (int e = l.first; e < l.first + l.total; e++) f[e] = 0;
      const D cell = step * step * step;
      own(k, [&](Rider& q, int) {
        const V y = (q.at - wide(l.corner)) * (1 / step) - V{D(.5), D(.5), D(.5)}; const int c[3] = {int(y.x), int(y.y), int(y.z)}; const D t[3] = {y.x - c[0], y.y - c[1], y.z - c[2]};
        for (int m = 0; m < 8; m++) { const int i = c[0] + (m & 1), j = c[1] + (m >> 1 & 1), n = c[2] + (m >> 2); if (l.holds(i, j, n)) f[l.at(i, j, n)] += q.left / cell * ((m & 1 ? t[0] : 1 - t[0]) * (m >> 1 & 1 ? t[1] : 1 - t[1]) * (m >> 2 ? t[2] : 1 - t[2])); }
      });
      l.changed = true; }
    anchor(k); const int parts = world.bodies;
    if (world.parted(id, [](int, int) { return true; }, few) >= 0 && world.bodies == parts && b.alive && b.lump >= 0) world.weigh(id);
    const int last = world.bodies, stuff = b.stuff; for (int i = start; i < last; i++) kin[Folk::grains + i] = Kin{};
    world.rouse(b.x, b.radius + float(step));
    hand(k, [&](Rider& q, int r) {
      int best = nobody; D most_full = -1, far = D(1e9); auto ask = [&](int i) { const stiff::Body& o = world.body[i]; if (!o.alive) return; const V y = Place{wide(o.q.matrix()), wide(o.x)}.in(place[r]);
          if (o.lump >= 0) { const stiff::Lump& l = world.frozen.lump[o.lump]; const V c = (y - wide(l.corner)) * (1 / step); const D f = l.holds(int(c.x), int(c.y), int(c.z)) && c.x >= 0 && c.y >= 0 && c.z >= 0 ? D(world.frozen.fill[l.at(int(c.x), int(c.y), int(c.z))]) : 0; if (f > most_full) most_full = f, best = Folk::grains + i; }
          else if (o.ball && most_full <= 0) { const D l = dot(y, y); if (l < far) far = l, best = Folk::grains + i; } }; ask(id); for (int i = start; i < last; i++) ask(i);
      // Крошка мельче той, что мир ещё помнит: она сама по себе.
      if (most_full <= 0 && far > 4 * step * step) best = found(place[r], stuff, q.left, {});
      if (best >= 0) q.at = folk.axes(best).in(place[r]), kin[best].has = true; return best;
    });
    count(k); kin[k].shown = kin[k].now; for (int i = start; i < world.bodies; i++) { Kin& q = kin[Folk::grains + i]; count(Folk::grains + i); q.shown = q.now; if (i < last && !q.many && world.body[i].alive) { world.remove(i); continue; } if (q.wall && world.body[i].alive) anchor(Folk::grains + i); } moved = true;
    if (b.alive && b.lump >= 0 && world.frozen.lump[b.lump].knobs < few_) bead(k);
  }
  // Чешуйке, у которой почти нет своей поверхности, стоять не на чем: дальше она капля. То же правило у мира (world.step), но частицы он потерял бы.
  void bead(int k) {
    const stiff::Body o = world.body[folk.body(k)]; const int b = world.addBall(o.stuff, o.x, float(power(kin[k].now / D(4.18879), D(1) / 3)), o.v); if (b < 0) return; world.body[b].q = o.q; world.body[b].w = o.w;
    const int to = Folk::grains + b; hand(k, [&](Rider&, int) { return to; }); kin[to] = kin[k]; if (held == k) held = to; leave(k); anchor(to);
  }

  // --- расстановка ---
  // Тело разложено на выпуклые части, каждая – грани и ящик вокруг неё.
  struct Convex { V low, high; int first, sides; }; Convex convex[Yard::blocks]; int part = 0; V face[Yard::blocks * 24]; D far[Yard::blocks * 24];
  static constexpr int cells = 32768; V sum[cells]; int in[cells]; int n[3]; V low_, edge, middle; int owner = 0; D heat = 0;
  static V least_(V a, V b) { return {least(a.x, b.x), least(a.y, b.y), least(a.z, b.z)}; }
  static V most__(V a, V b) { return {most(a.x, b.x), most(a.y, b.y), most(a.z, b.z)}; }
  void sample(int k, D bulk) {
    if (k >= Folk::shots) { D r = power(bulk / D(4.18879), D(1) / 3); if (2 * r < step) { add({}, bulk); return; } split({-r, -r, -r}, {r, r, r}); probe({-r, -r, -r}, {r, r, r}, [r](V x) { return dot(x, x) < r * r; }); share_(bulk); return; }
    part = 0; if (k < Folk::stones) { const Body& b = folk.yard.thing[k].body; for (int i = 0; i < b.blocks; i++) block(b.shape[i], b.block[i].f(), b.block[i].x()); } else { const Yard::Stone& s = folk.yard.stone[k - Folk::stones]; block(s.shape, one(), s.middle); }
    spread_(bulk);
  }
  void spread_(D bulk) {
    V from = convex[0].low, to = convex[0].high; for (int i = 1; i < part; i++) from = least_(from, convex[i].low), to = most__(to, convex[i].high);
    split(from, to);
    for (int i = 0; i < part; i++) { const Convex& c = convex[i]; probe(c.low, c.high, [&](V x) { for (int f = c.first; f < c.first + c.sides; f++) if (dot(face[f], x) > far[f]) return false; return true; }); }
    share_(bulk);
  }
  void block(const Polyhedron& s, const M3& f, V at) {
    Convex& c = convex[part]; c.first = part ? convex[part - 1].first + convex[part - 1].sides : 0; c.sides = 0; c.low = {9, 9, 9}; c.high = {-9, -9, -9};
    for (int v = 0; v < s.vertices; v++) { const V x = at + f * wide(s.vertex[v]); c.low = least_(c.low, x); c.high = most__(c.high, x); }
    const M3 up = upturned(f); for (int e = 0; e < s.faces && c.first + c.sides < Yard::blocks * 24; e++) { const V u = up * wide(s.face[e].normal); const D l = 1 / len(u); face[c.first + c.sides] = u * l; far[c.first + c.sides++] = s.face[e].distance * l + dot(u, at) * l; }
    part++;
  }
  // Ящик вокруг тела разделён поровну, не крупнее шага частиц. Точка отвечает за ту часть своей доли, что внутри тела, и стоит в её середине. Доли приведены к точному объёму.
  static D pick(V v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
  static void set(V& v, int a, D x) { v = {a == 0 ? x : v.x, a == 1 ? x : v.y, a == 2 ? x : v.z}; }
  void split(V from, V to) { low_ = from; for (int a = 0, left = cells; a < 3; a++) { const D w = pick(to, a) - pick(from, a); n[a] = int(w / step + D(.999)); n[a] = n[a] < 1 ? 1 : n[a] > left ? left : n[a]; left /= n[a]; set(edge, a, w / n[a]); } for (int i = 0; i < n[0] * n[1] * n[2]; i++) sum[i] = {}, in[i] = 0; }
  template <class Inside> void probe(V from, V to, Inside&& inside) {
    int a_[3], b_[3]; for (int a = 0; a < 3; a++) { const D e = pick(edge, a) / tries, lo = (pick(from, a) - pick(low_, a)) / e, hi = (pick(to, a) - pick(low_, a)) / e; a_[a] = int(most(0, lo - D(.5))); b_[a] = int(hi) + 1; if (b_[a] > n[a] * tries) b_[a] = n[a] * tries; }
    for (int z = a_[2]; z < b_[2]; z++) for (int y = a_[1]; y < b_[1]; y++) for (int x = a_[0]; x < b_[0]; x++) {
      const V at = low_ + V{(x + D(.5)) * edge.x / tries, (y + D(.5)) * edge.y / tries, (z + D(.5)) * edge.z / tries}; if (!inside(at)) continue;
      const int i = x / tries + n[0] * (y / tries + n[1] * (z / tries)); sum[i] += at; in[i]++;
    }
  }
  void share_(D bulk) {
    int got = 0; const int all_ = n[0] * n[1] * n[2]; for (int i = 0; i < all_; i++) got += in[i];
    if (!got) { add(middle, bulk); return; }
    for (int i = 0; i < all_; i++) if (in[i]) add(sum[i] * (D(1) / in[i]), bulk * in[i] / got);
  }
  void add(V at, D bulk) {
    const int r = room(); if (r < 0) return; rider[r] = {owner, at, nobody, bulk, heat, false, false, folk.from(owner), {}}; kin[owner].from = folk.from(owner); kin[owner].shown += bulk; newborn[births] = r;
    float* b = born[births++]; put(b, folk.axes(owner).out(at)); b[3] = bulk; b[4] = float(folk.stuff(owner)); b[5] = heat; moved = true;
  }

  // --- кто рядом ---
  static constexpr int heads = 65536; int head[heads], next[most_];
  static unsigned key(int x, int y, int z) { return (unsigned(x) * 73856093u ^ unsigned(y) * 19349663u ^ unsigned(z) * 83492791u) % heads; }
  int cell(D x) const { return int(x / (2 * step) + 1000); }
  void link(int r) { int& h = head[key(cell(place[r].x), cell(place[r].y), cell(place[r].z))]; next[r] = h; h = r; }
  void hash() { for (int& h : head) h = nobody; static Place p[Folk::all]; folk.each([&](int k) { p[k] = folk.axes(k); }); for (int r = 0; r < riders; r++) if (rider[r].owner >= 0) place[r] = p[rider[r].owner].out(rider[r].at), link(r); }
  template <class Do> void around(V at, Do&& act) const { const int x = cell(at.x), y = cell(at.y), z = cell(at.z); for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) for (int k = -1; k < 2; k++) for (int r = head[key(x + i, y + j, z + k)]; r >= 0; r = next[r]) act(r); }
};
}
