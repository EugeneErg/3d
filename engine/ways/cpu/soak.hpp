// Твёрдое в воде. Воду ведёт видеокарта, и тело внутри кадра едет там же, вместе с водой (gpu/shore); касания, удары и трещины – здесь.
// Кадр: hear – сколько скорости вода дала телам на самом деле; start – с чем они его начали; двор живёт; tell – что отдать видеокарте.
// Почему так, а не силой с опозданием: docs/core-one-core.md.
#pragma once
#include "../../../prototype/law/yard.hpp"
namespace law {
class Soak : public Medium {
 public:
  static constexpr int hulks = 4095, points = 65536;  // тел, которые чувствуют воду, и точек во всех; больше таблица воды не держит (records.wgsl)
  // Тело глазами воды, как в shore/hulk.wgsl.
  struct alignas(16) Hulk {
    float at[3], light, turn[4], speed[3], bulk, spin[3]; unsigned first; float ease[3]; unsigned many; float skew[3], spare0;
    float drive[3], spare1, whirl[3], spare2, goal[3], spare3, aim[4], water[3], spare4, swirl[3], spare5;
  };
  struct alignas(16) Point { float at[3], bulk; unsigned who, spare[3]; };  // в осях тела от его середины, м; м³
  static_assert(sizeof(Hulk) == 192 && sizeof(Point) == 32);
  Hulk hulk[hulks]; int many = 0;
  int laid = 0; bool moved = false;  // сколько точек и сменились ли они с прошлого раза
  const Point* spread() const { return list[now]; }

  explicit Soak(Yard& y) : yard(y), world(y.world) {}
  void open(D step_) { step = step_; many = laid = 0; span = 0; frame = 1; now = 0; for (Holder& h : holder) h = Holder{}; yard.medium = step > 0 ? this : nullptr; }

  // Видеокарта ответила: в hulk лежит, сколько скорости и вращения набрало от воды каждое тело.
  void hear() {
    if (span <= 0) return;
    for (int i = 0; i < many; i++) {
      Holder& h = holder[who[i]]; const Hulk& q = hulk[i]; const V water{q.water[0], q.water[1], q.water[2]}, swirl{q.swirl[0], q.swirl[1], q.swirl[2]};
      const Yard::Motion off{water - h.along * span, swirl - h.about * span};
      correct(who[i], off);
      // На следующий кадр ждём той же силы, но не больше, чем нужно, чтобы держать вес: плеск и толчок от удара не повторяются. Ошибёмся – поправит следующий ответ.
      const D most_g = len(wide(world.gravity.at({q.goal[0], q.goal[1], q.goal[2]})));
      h.along = held(water * (1 / span), most_g); h.about = held(swirl * (1 / span), most_g / power(h.bulk, D(1) / 3));
    }
    span = 0;
  }
  void start() {
    frame++;
    each([&](int k) { Holder& h = holder[k]; const Yard::Motion m = moving(k); h.v = m.velocity; h.w = m.spin; h.frame = frame; });
  }
  // Мир жёстких тел сейчас шагнёт на dt. Спящего будим, если опора его больше не держит: вода подняла или понесла.
  void press(stiff::World&, double dt) override {
    each([&](int k) {
      const int id = body(k); if (id < 0) return; stiff::Body& b = world.body[id]; const Holder& h = holder[k];
      b.push = narrow(h.along * D(dt)); b.twist = narrow(h.about * D(dt)); const Vec3 left = world.gravity.at(b.x) * float(dt) + b.push;
      if (b.asleep() && stiff::dot(b.push, b.push) > stiff::dot(left, left)) b.calm = stiff::World::floatCalm;
    });
  }
  // Двор прожил lived секунд. Куда тела пришли, известно; видеокарта поведёт их туда же от начала кадра – вместе с водой.
  void tell(double lived) {
    span = D(lived); const int was = many, before = laid; const Point* old = list[now]; now ^= 1; many = laid = 0; int block = 0; moved = false;
    each([&](int k) {
      const int first = block, parts = k < stones_ ? yard.thing[k].body.blocks : 1; block += parts;
      if (many == hulks) return;
      Holder& h = holder[k]; lay(h, k, old, before); if (who[many] != k) moved = true; who[many] = k;
      Hulk& q = hulk[many++]; q = Hulk{}; q.first = unsigned(first); q.many = unsigned(parts);
      const Yard::Motion m = moving(k); V at; M3 turn; pose(k, at, turn); const V g = wide(world.gravity.at(narrow(at)));
      // Только что отколовшийся кусок начал кадр уже отдельным: скачка от опоры у него нет.
      const bool known = h.frame == frame && h.mass < h.was * (1 + same) && h.mass > h.was * (1 - same); h.was = h.mass;
      if (!known) h.along = h.about = {}, h.v = m.velocity - g * span, h.w = m.spin;
      const V drive = (m.velocity - h.v) * (1 / span) - h.along, whirl = (m.spin - h.w) * (1 / span) - h.about, back_ = at - (h.v + m.velocity) * (span / 2);
      stiff::Quat aim = quatOf(turn), from = aim; from.turn(narrow((h.w + m.spin) * (-span / 2)));
      put(q.at, back_); q.light = 1 / h.mass; put(q.turn, from); put(q.speed, h.v); q.bulk = h.bulk; put(q.spin, h.w);
      put(q.ease, V{h.loose.a[0][0], h.loose.a[1][1], h.loose.a[2][2]}); put(q.skew, V{h.loose.a[0][1], h.loose.a[0][2], h.loose.a[1][2]});
      put(q.drive, drive); put(q.whirl, whirl); put(q.goal, at); put(q.aim, aim);
    });
    moved |= many != was || laid != before;
  }
  // Всё, что едет целиком: середина, масса, скорость и вещество мира.
  template <class Tell> void roll(Tell&& say) {
    each([&](int k) {
      const int id = body(k); if (id >= 0) { const stiff::Body& b = world.body[id]; say(wide(b.x), b.inverseMass > 0 ? 1 / b.inverseMass : 0, wide(b.v), b.stuff); return; }
      V at; D r; int stuff; if (k < stones_) { const Yard::Thing& t = yard.thing[k]; const Solid s = solid(t.body); say(t.place.out(s.middle), s.mass, moving(k).velocity, t.stuff); } else if (yard.flying(at, r, stuff)) say(at, yard.shot[k - shots_].ball.mass, moving(k).velocity, stuff);
    });
  }
  // Ближайший поворот к матрице.
  static stiff::Quat quatOf(const M3& m) {
    const D t = m.a[0][0] + m.a[1][1] + m.a[2][2]; stiff::Quat q; int i = 0; for (int k = 1; k < 3; k++) if (m.a[k][k] > m.a[i][i]) i = k;
    float v[4];
    if (t > m.a[i][i]) { v[3] = 1 + t; v[0] = m.a[2][1] - m.a[1][2]; v[1] = m.a[0][2] - m.a[2][0]; v[2] = m.a[1][0] - m.a[0][1]; }
    else { const int j = (i + 1) % 3, k = (i + 2) % 3; v[i] = 1 + m.a[i][i] - m.a[j][j] - m.a[k][k]; v[j] = m.a[i][j] + m.a[j][i]; v[k] = m.a[i][k] + m.a[k][i]; v[3] = m.a[k][j] - m.a[j][k]; }
    const float l = 1 / stiff::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]); q.x = v[0] * l; q.y = v[1] * l; q.z = v[2] * l; q.w = v[3] * l; return q;
  }

 private:
  // Кто бы ни ехал – брусок, обломок, брошенный шар, песчинка, – у него одно место в этом списке, пока он жив.
  static constexpr int stones_ = Yard::most_, shots_ = stones_ + Yard::stones_, dust_ = shots_ + Yard::shots_, all = dust_ + stiff::World::maxBodies;
  static constexpr D same = 0.02f;  // настолько меняется масса тела, от которого откололась крошка: дальше это уже другое тело. Точность
  static constexpr int tries = 4;   // проб вдоль стороны доли. Точность
  struct Holder {
    int form = -1, frame = 0, first = 0, count = 0;    // по какому телу мира снята форма; в каком кадре видели; где его точки
    D mass = 0, was = 0, bulk = 0; V middle; M3 loose;  // форма: масса, объём, середина и обращённый момент инерции в осях тела
    V v, w, along, about;                               // с чем начал кадр; как его ускоряет вода
  } holder[all];
  Yard& yard; stiff::World& world; D step = 0, span = 0; int frame = 0, who[hulks], now = 0; Point list[2][points];

  static V held(V a, D most_) { const D l = len(a); return l > most_ ? a * (most_ / l) : a; }
  static void put(float* to, V v) { to[0] = v.x; to[1] = v.y; to[2] = v.z; }
  static void put(float* to, const stiff::Quat& q) { to[0] = q.x; to[1] = q.y; to[2] = q.z; to[3] = q.w; }
  // Порядок тот же, в каком тела раскладывает картинке lay (law.cpp): по нему видеокарта находит блоки тела.
  template <class Do> void each(Do&& act) {
    static bool thrown[stiff::World::maxBodies]; static int shot[stiff::World::maxBodies]; for (int i = 0; i < world.bodies; i++) thrown[i] = false;
    for (int k = 0; k < yard.shots; k++) if (yard.shot[k].alive && yard.shot[k].id >= 0) thrown[yard.shot[k].id] = true, shot[yard.shot[k].id] = k;
    for (int k = 0; k < yard.things; k++) if (yard.thing[k].alive) act(k);
    for (int k = 0; k < yard.stones; k++) if (yard.stone[k].alive) act(stones_ + k);
    for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && world.body[i].ball) act(thrown[i] ? shots_ + shot[i] : dust_ + i);
    for (int k = 0; k < yard.shots; k++) if (yard.shot[k].alive && yard.shot[k].id < 0) act(shots_ + k);
  }
  int body(int k) const { return k < stones_ ? yard.thing[k].id : k < shots_ ? yard.stone[k - stones_].id : k < dust_ ? yard.shot[k - shots_].id : k - dust_; }
  Yard::Motion moving(int k) const {
    if (k < stones_) return yard.moving(yard.thing[k]); const int id = body(k); if (id >= 0) return {wide(world.body[id].v), wide(world.body[id].w)};
    return yard.moving(yard.shot[k - shots_]);
  }
  void correct(int k, const Yard::Motion& off) {
    const int id = body(k); if (id >= 0 && !world.body[id].asleep()) world.body[id].x += narrow(off.velocity * (span / 2));
    if (k < stones_) { if (yard.thing[k].alive) yard.urge(yard.thing[k], off); } else if (k >= shots_ && k < dust_) yard.urge(yard.shot[k - shots_], off);
    else if (world.body[id].alive) world.body[id].v += narrow(off.velocity), world.body[id].w += narrow(off.spin);
  }
  void pose(int k, V& at, M3& turn) const {
    if (k < stones_) { const Yard::Thing& t = yard.thing[k]; const Place p = yard.where(t); turn = p.turn; at = p.out(t.id < 0 ? solid(t.body).middle : holder[k].middle); return; }  // закон двигает тело внутри его осей
    const int id = body(k); if (id < 0) { D r; int s; yard.flying(at, r, s); turn = one(); return; }
    const stiff::Body& b = world.body[id]; at = wide(b.x); turn = wide(b.q.matrix()); if (k < shots_) turn = turn * yard.stone[k - stones_].turn;
  }
  // Форма тела k: та же, что раньше, – точки переезжают; другая – снимаем заново.
  void lay(Holder& h, int k, const Point* old, int olds) {
    const int id = body(k), to = laid; const bool ball = k >= shots_;
    // Пока тело ведёт закон, оно меняется на доли миллиметра: вода увидит новую форму, когда мир получит его обратно. Шар формы не меняет.
    const bool kept = h.count && h.frame == frame && (h.form == id || id < 0 || (k >= shots_ && k < dust_)) && h.first + h.count <= olds;
    if (kept) { for (int i = 0; i < h.count && laid < points; i++) { Point& p = list[now][laid++] = old[h.first + i]; p.who = unsigned(many); } h.first = to; return; }
    moved = true; h.form = id;
    if (ball) { V at; M3 turn; pose(k, at, turn); D r; int stuff; if (id >= 0) r = world.body[id].radius, stuff = world.body[id].stuff; else yard.flying(at, r, stuff); h.bulk = D(4.18879) * r * r * r; h.mass = h.bulk * world.stuff[stuff].density; h.loose = one() * (1 / (D(0.4) * h.mass * r * r)); round(r, h.bulk); }
    else if (k < stones_) {
      const Body& b = yard.thing[k].body; const Solid s = solid(b); h.mass = s.mass; h.middle = s.middle; h.loose = s.loose; h.bulk = s.mass / b.m.density;
      part = 0; for (int i = 0; i < b.blocks; i++) block(b.shape[i], b.block[i].f(), b.block[i].x() - s.middle); grid(h.bulk);
    } else {
      const Yard::Stone& s = yard.stone[k - stones_]; stiff::Moments all_; all_.add(s.shape); const D density = world.stuff[s.stuff].density; h.bulk = all_.volume; h.mass = h.bulk * density;
      const stiff::Mat3 i = stiff::inverse(all_.inertia() * density).full(); h.loose = wide(i); part = 0; block(s.shape, one(), {}); grid(h.bulk);
    }
    h.first = to; h.count = laid - to;
  }
  // Тело разложено на выпуклые части, каждая – грани и ящик вокруг неё.
  struct Convex { V low, high; int first, sides; }; Convex convex[Yard::blocks]; int part = 0; V face[Yard::blocks * 24]; D far[Yard::blocks * 24];
  void block(const Polyhedron& s, const M3& f, V at) {
    Convex& c = convex[part]; c.first = part ? convex[part - 1].first + convex[part - 1].sides : 0; c.sides = 0; c.low = {9, 9, 9}; c.high = {-9, -9, -9};
    for (int v = 0; v < s.vertices; v++) { const V x = at + f * wide(s.vertex[v]); c.low = {least(c.low.x, x.x), least(c.low.y, x.y), least(c.low.z, x.z)}; c.high = {most(c.high.x, x.x), most(c.high.y, x.y), most(c.high.z, x.z)}; }
    const M3 up = upturned(f); for (int e = 0; e < s.faces && c.first + c.sides < Yard::blocks * 24; e++) { const V n = up * wide(s.face[e].normal); const D l = 1 / len(n); face[c.first + c.sides] = n * l; far[c.first + c.sides++] = s.face[e].distance * l + dot(n, at) * l; }
    part++;
  }
  // Ящик вокруг тела разделён поровну, не крупнее шага частиц. Точка отвечает за ту часть своей доли, что внутри тела, и стоит в её середине. Доли приведены к точному объёму.
  static constexpr int cells = 32768; V sum[cells]; int in[cells]; int n[3]; V low, edge;
  void split(V from, V to) { low = from; for (int a = 0, room = cells; a < 3; a++) { const D wide_ = pick(to, a) - pick(from, a); n[a] = int(wide_ / step + D(.999)); n[a] = n[a] < 1 ? 1 : n[a] > room ? room : n[a]; room /= n[a]; set(edge, a, wide_ / n[a]); } for (int i = 0; i < n[0] * n[1] * n[2]; i++) sum[i] = {}, in[i] = 0; }
  static D pick(V v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
  static void set(V& v, int a, D x) { v = {a == 0 ? x : v.x, a == 1 ? x : v.y, a == 2 ? x : v.z}; }
  template <class Inside> void probe(V from, V to, Inside&& inside) {
    int a_[3], b_[3]; for (int a = 0; a < 3; a++) { const D e = pick(edge, a) / tries, lo = (pick(from, a) - pick(low, a)) / e, hi = (pick(to, a) - pick(low, a)) / e; a_[a] = int(most(0, lo - D(.5))); b_[a] = int(hi) + 1; if (b_[a] > n[a] * tries) b_[a] = n[a] * tries; }
    for (int z = a_[2]; z < b_[2]; z++) for (int y = a_[1]; y < b_[1]; y++) for (int x = a_[0]; x < b_[0]; x++) {
      const V at = low + V{(x + D(.5)) * edge.x / tries, (y + D(.5)) * edge.y / tries, (z + D(.5)) * edge.z / tries}; if (!inside(at)) continue;
      const int i = x / tries + n[0] * (y / tries + n[1] * (z / tries)); sum[i] += at; in[i]++;
    }
  }
  void settle(D bulk) {
    int got = 0; const int all_ = n[0] * n[1] * n[2]; for (int i = 0; i < all_; i++) got += in[i];
    if (!got) { add({}, bulk); return; }
    for (int i = 0; i < all_; i++) if (in[i]) add(sum[i] * (D(1) / in[i]), bulk * in[i] / got);
  }
  void add(V at, D bulk) { if (laid == points) return; Point& p = list[now][laid++]; put(p.at, at); p.bulk = bulk; p.who = unsigned(many); }
  void grid(D bulk) {
    V from = convex[0].low, to = convex[0].high; for (int i = 1; i < part; i++) { const Convex& c = convex[i]; from = {least(from.x, c.low.x), least(from.y, c.low.y), least(from.z, c.low.z)}; to = {most(to.x, c.high.x), most(to.y, c.high.y), most(to.z, c.high.z)}; }
    split(from, to);
    for (int i = 0; i < part; i++) { const Convex& c = convex[i]; probe(c.low, c.high, [&](V x) { for (int f = c.first; f < c.first + c.sides; f++) if (dot(face[f], x) > far[f]) return false; return true; }); }
    settle(bulk);
  }
  void round(D r, D bulk) { if (2 * r < step) { add({}, bulk); return; } split({-r, -r, -r}, {r, r, r}); probe({-r, -r, -r}, {r, r, r}, [r](V x) { return dot(x, x) < r * r; }); settle(bulk); }
};
}
