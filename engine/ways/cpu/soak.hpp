// Твёрдое в воде. Воду ведёт видеокарта, и тело внутри кадра едет там же, вместе с водой (gpu/shore); касания, удары и трещины – здесь.
// Кадр: hear – сколько скорости вода дала телам на самом деле; start – с чем они его начали; двор живёт; tell – что отдать видеокарте.
// Почему так, а не силой с опозданием: docs/core-one-core.md.
#pragma once
#include "riders.hpp"
namespace law {
class Soak : public Medium {
 public:
  static constexpr int hulks = 4095;  // тел, которые чувствуют воду; больше таблица воды не держит (records.wgsl)
  // Тело глазами воды, как в shore/shore.wgsl. light – ноль: стоит или едет, как сказано, и ничему не поддаётся.
  struct alignas(16) Hulk {
    float at[3], light, turn[4], speed[3], bulk, spin[3]; unsigned first; float ease[3]; unsigned many; float skew[3], spare0;
    float drive[3], spare1, whirl[3], spare2, goal[3], spare3, aim[4], water[3], spare4, swirl[3], spare5;
  };
  static_assert(sizeof(Hulk) == 192);
  Hulk hulk[hulks]; int many = 0; Folk folk; Riders riders;

  explicit Soak(Yard& y) : folk(y), riders(folk), world(y.world) {}
  void open(D step) { many = 0; span = 0; cell = 8 * step * step * step; frame = 1; pull = {}; for (Holder& h : holder) h = Holder{}; riders.open(step); folk.yard.medium = step > 0 ? this : nullptr; folk.yard.smallest = 2 * step; }
  // С какой скоростью ведут тело, которое держат.
  void lead(V speed) { pull = speed; }

  // Видеокарта ответила: в hulk лежит, сколько скорости и вращения набрало от воды каждое тело.
  void hear() {
    if (span <= 0) return;
    for (int k = 0; k < Folk::all; k++) if (Holder& h = holder[k]; h.seat >= 0 && folk.alive(k)) {
      const Hulk& q = hulk[h.seat]; h.fluid = h.mote ? q.swirl[0] : 0; if (h.mote) h.stream = seen(q.water), h.thick = q.swirl[1]; if (q.light <= 0) continue;
      // Смёрзшиеся для воды – одно тело: каждому достаётся его часть общего движения.
      const V swirl = seen(q.swirl), water = seen(q.water) + cross(swirl, h.far); const Yard::Motion off{water - h.along * span, swirl - h.about * span};
      const int id = folk.body(k); if (id >= 0 && !world.body[id].asleep()) world.body[id].x += narrow(off.velocity * (span / 2)); folk.urge(k, off);
      // На следующий кадр ждём той же силы, но не больше, чем нужно, чтобы держать вес: плеск и толчок от удара не повторяются. Ошибёмся – поправит следующий ответ.
      const D most_g = len(wide(world.gravity.at(narrow(seen(q.goal)))));
      h.along = held(water * (1 / span), most_g); h.about = held(swirl * (1 / span), most_g / power(q.bulk, D(1) / 3));
    }
    span = 0;
  }
  void start() {
    frame++;
    folk.each([&](int k) { Holder& h = holder[k]; const Yard::Motion m = folk.moving(k); h.v = m.velocity; h.w = m.spin; h.frame = frame; if (const int id = folk.body(k); id >= 0) h.from = wide(world.body[id].x); });
  }
  // Мир жёстких тел сейчас шагнёт на dt. Спящего будим, если опора его больше не держит: вода подняла или понесла. Кого держат, едет, как ведут.
  void press(stiff::World&, double dt) override {
    tact = D(dt);
    riders.tie();
    folk.each([&](int k) {
      const int id = folk.body(k); if (id < 0) return; stiff::Body& b = world.body[id]; const Holder& h = holder[k]; if (k == riders.holding()) { b.x += narrow(pull * D(dt)); return; } if (b.fixed) return;
      b.push = narrow((h.fluid > 0 ? carried(b, h) : h.along) * D(dt)); b.twist = narrow(h.about * D(dt)); const Vec3 left = world.gravity.at(b.x) * float(dt) + b.push;
      if (b.asleep() && stiff::dot(b.push, b.push) > stiff::dot(left, left)) b.calm = stiff::World::floatCalm;
    });
  }
  // Двор прожил lived секунд. Куда тела пришли, известно; видеокарта поведёт их туда же от начала кадра – вместе с водой.
  void tell(double lived) {
    span = D(lived); many = 0; riders.settle(); riders.tie(); for (Holder& h : holder) h.seat = -1; int block = 0, crew = 0;
    folk.each([&](int k) {
      const int first = block, parts = folk.blocks(k); block += parts; const int id = folk.body(k), lump = id >= 0 ? world.ties.top(id) : -1; int c = crew; if (lump >= 0) for (c = 0; c < crew && team[c].lump != lump;) c++;
      if (c == hulks) return; if (c == crew) team[crew++] = {lump}; Team& t = team[c]; Holder& h = holder[k]; h.seat = c; const Folk::Weight& w = weigh(h, k); const Place p = folk.axes(k); h.at = p.out(w.middle); h.mass = w.mass;
      t.bulk += w.bulk; t.mass += w.mass; t.at += h.at * w.mass; if (!folk.lumpy(k) && (t.most < 0 || parts > t.parts)) t.first = first, t.parts = parts; if (t.most < 0 || w.mass > holder[t.most].mass) t.most = k; t.fixed |= id >= 0 && world.body[id].fixed; t.pulled |= k == riders.holding(); t.crew++;
    });
    many = crew;
    for (int c = 0; c < crew; c++) { Team& t = team[c]; t.at = t.at * (1 / t.mass); t.v = t.v0 = t.along = {}; t.heft = M3{}; }
    folk.each([&](int k) {
      Holder& h = holder[k]; if (h.seat < 0) return; Team& t = team[h.seat]; h.far = h.at - t.at; h.mote = t.bulk < cell; const bool met = h.frame == frame; if (!met) h.fluid = 0; if (h.mote) { t.from += (met ? h.from : h.at) * (h.mass / t.mass); h.along = h.about = {}; return; } if (t.fixed) { h.along = h.about = {}; return; } const Yard::Motion m = folk.moving(k);
      // Только что отколовшийся кусок начал кадр уже отдельным: скачка от опоры у него нет.
      const bool known = h.frame == frame && h.mass < h.was * (1 + same) && h.mass > h.was * (1 - same); h.was = h.mass;
      if (!known) h.along = h.about = {}, h.v = m.velocity - wide(world.gravity.at(narrow(h.at))) * span, h.w = m.spin;
      const D part = h.mass / t.mass; t.v += m.velocity * part; t.v0 += h.v * part; t.along += h.along * part;
      if (t.crew > 1) { const M3 turn = folk.axes(k).turn; t.heft = t.heft + turn * inverse(h.weight.loose) * flip(turn) + leverage(h.far) * h.mass; }
    });
    for (int c = 0; c < crew; c++) {
      const Team& t = team[c]; Hulk& q = hulk[c]; q = Hulk{}; q.first = unsigned(t.first); q.many = unsigned(t.parts); q.bulk = t.bulk; const Place p = folk.axes(t.most); const Holder& h = holder[t.most];
      // У смёрзшихся свои оси – оси мира в конце кадра: общих у них нет.
      const stiff::Quat aim = t.crew > 1 ? stiff::Quat{} : quatOf(p.turn); put(q.goal, t.at); put(q.aim, aim);
      if (t.bulk < cell) { put(q.at, t.from); put(q.turn, aim); put(q.speed, (t.at - t.from) * (1 / span)); continue; }  // мелочь едет, куда её увёл процессор
      if (t.fixed) { const V speed = t.pulled ? pull : V{}; put(q.at, t.at - speed * span); put(q.turn, aim); put(q.speed, speed); continue; }
      const V spin = folk.moving(t.most).spin, drive = (t.v - t.v0) * (1 / span) - t.along, whirl = (spin - h.w) * (1 / span) - h.about; stiff::Quat from = aim; from.turn(narrow((h.w + spin) * (-span / 2))); const M3 loose = t.crew > 1 ? inverse(t.heft) : h.weight.loose;
      put(q.at, t.at - (t.v0 + t.v) * (span / 2)); q.light = 1 / t.mass; put(q.turn, from); put(q.speed, t.v0); put(q.spin, h.w);
      put(q.ease, V{loose.a[0][0], loose.a[1][1], loose.a[2][2]}); put(q.skew, V{loose.a[0][1], loose.a[0][2], loose.a[1][2]}); put(q.drive, drive); put(q.whirl, whirl);
    }
    static Place axes[Folk::all]; folk.each([&](int k) { axes[k] = folk.axes(k); });
    riders.lay([&](int k) { return holder[k].seat; }, [&](int k, V at) { const Holder& h = holder[k]; const Team& t = team[h.seat]; return t.crew > 1 ? axes[k].out(at) - t.at : at - h.weight.middle; });
  }
  // Всё, что едет целиком: середина, масса, скорость и вещество мира.
  template <class Tell> void roll(Tell&& say) { folk.each([&](int k) { const Folk::Weight w = folk.weight(k); say(folk.axes(k).out(w.middle), w.mass, folk.moving(k).velocity, folk.stuff(k)); }); }

 private:
  static constexpr D same = 0.02f;  // настолько меняется масса тела, от которого откололась крошка: дальше это уже другое тело. Точность
  // Те, кто для воды одно тело: само тело или смёрзшиеся. most – самый тяжёлый из них: его вращение – общее; parts – чьи грани не пускают воду.
  struct Team { int lump; int crew = 0, most = -1, first = 0, parts = 0; bool fixed = false, pulled = false; D mass = 0, bulk = 0; V at, v, v0, along, from; M3 heft; } team[hulks];
  static M3 leverage(V r) { M3 m = one() * dot(r, r); const D x[3] = {r.x, r.y, r.z}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m.a[i][j] -= x[i] * x[j]; return m; }
  struct Holder { int frame = 0, form = -1, seat = -1; D was = 0; Folk::Weight weight{}; V v, w, along, about, at, far, from; D mass = 0; bool mote = false; D fluid = 0, thick = 0; V stream; } holder[Folk::all];  // в каком кадре видели; по какому телу мира взвешен; с чем начал кадр; как его ускоряет вода
  stiff::World& world; D span = 0, tact = 0; D cell = 0; int frame = 0; V pull;
  // Тело мельче клетки: жидкость выталкивает его по объёму и тянет за собой (Шиллер и Науман, 1935), а разгонять ему приходится и половину вытесненной (Стокс). Ускорение сверх тяжести.
  // Обратно на жидкость оно не действует: пока такого мало, она этого не замечает (Elghobashi, 1994).
  V carried(const stiff::Body& b, const Holder& h) const {
    const V off = h.stream - wide(b.v), g = wide(world.gravity.at(b.x)); const D dense = world.stuff[b.stuff].density, ratio = h.fluid / dense, big = power(D(1.9099) * h.mass / dense, D(1) / 3), fast = len(off);
    const D re = most(fast * big * h.fluid / h.thick, D(1e-3)), drags = most(24 / re * (1 + D(.15) * power(re, D(.687))), D(.44)), heavy = 1 + ratio / 2, rate = D(.75) * drags * ratio * fast / (big * heavy);
    return ((g * (1 - ratio)) * (1 / heavy) + off * rate) * (1 / (1 + rate * tact)) - g;
  }
  static V held(V a, D most_) { const D l = len(a); return l > most_ ? a * (most_ / l) : a; }
  // Большое тело взвешиваем, только когда мир получил его новую форму; в ударе у него едет и середина.
  const Folk::Weight& weigh(Holder& h, int k) { const int id = k < Folk::stones ? folk.body(k) : -1; if (id < 0 || h.form != id) h.weight = folk.weight(k), h.form = id; return h.weight; }
};
}
