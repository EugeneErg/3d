// Испытательные машины: что держит образец, что едет, что меряют. Закон о них не знает, страница видит только Rig.
#pragma once
#include "after.hpp"
#include "measure.hpp"
#include "snap.hpp"
#include "stuffs.hpp"
namespace law {
constexpr D slides = 0.2f;  // трение гладкой стальной плиты, по памяти
struct Slab { V low, high; };
constexpr int slabs_ = 6;  // частей у машины, самое большее
struct Barrel { V at; D radius, half; bool upright = false; };  // валик вдоль z или стоймя: середина, радиус, половина длины

// Валик вдоль z: двадцать четыре грани, для мира и для рисунка один и тот же.
inline stiff::Polyhedron barrel(float radius, float half, bool upright = false) {
  stiff::Polyhedron p = upright ? stiff::Polyhedron::box({radius, half, radius}) : stiff::Polyhedron::box({radius, radius, half});
  stiff::Vec3 n{1, 0, 0};
  for (int k = 0; k < 24; k++) { if (k % 6) p.cut(upright ? stiff::Vec3{n.x, 0, n.y} : n, radius, -1, false); n = {n.x * 0.9659258f - n.y * 0.2588190f, n.x * 0.2588190f + n.y * 0.9659258f, 0}; }  // каждый раз на 15°
  return p;
}

// Общее: образец, часы, конец опыта и осколки. Высоты – от низа образца; лежит он на base над полом.
class Rig {
 public:
  Large* body = nullptr; Steady* run = nullptr;
  bool ended = false; D gone = 0;  // опыт кончен; на сколько машину отвели после него, м
  void open(Large& b, Steady& r, const Mix& m, D pace_, float grain, unsigned dice) {
    body = &b; run = &r; run->open(); ended = false; gone = peak = sum = count = reading = 0; pace = pace_;
    build(m, grain, dice);
  }
  // Один шаг опыта, dt – по его часам; limit – прямых шагов за вызов. true – разрыв не досчитан, звать ещё.
  virtual bool step(D dt, int limit) {
    run->go(*body, run->snapping ? 0 : dt, limit);
    // Датчик силы не поспевает за звоном: показывает среднее за кадр. Не нашлось равновесия – верить нечему, остаётся прежнее.
    if (run->lived) sum += force() * run->lived, count += run->lived;
    if (run->snapping) return true;
    if (count > 0) reading = sum / count;
    sum = count = 0;
    const D now = shows(); peak = most(peak, now);
    ended = run->parted || (loosens() && body->cracked() && now < peak * spared());  // дальше машина давила бы щебень
    return false;
  }
  virtual D travels() const = 0;                    // ход машины: по горизонтали графика
  virtual D shows() const { return reading; }       // что меряют: по вертикали
  virtual D extra() const { return 0; }             // ещё одно число для таблицы
  virtual int slabs(Slab* out) const = 0;           // части машины, как их рисовать
  virtual int barrels(Barrel*) const { return 0; }  // валики машины: стоят и после опыта
  virtual const Ball* ball() const { return nullptr; }
  virtual bool stays(int) const { return true; }    // стоит ли часть машины на месте и после опыта: о неё ударяются осколки
  virtual bool holds(int) const { return false; }   // держит ли машина этот блок и после опыта
  virtual V shift(int) const { return {}; }         // куда уведён блок вместе с захватом
  virtual D swells() const { return 1; }            // во сколько раз увеличить на картинке всё, что сдвинулось: у балки прогиб меньше её сотой доли. На счёт не влияет
  virtual D base() const { return 0.02f; }
  virtual D top() const = 0;                        // до какой высоты всё это тянется
  virtual void finish() {}                          // опыт только что кончился
  virtual void leave(D dt) { gone = least(D(0.03), gone + dt * D(0.06)); }

 protected:
  D pace = 0, peak = 0, sum = 0, count = 0, reading = 0;
  virtual D force() const { return 0; }  // сила сейчас на исходную площадь, Па
  virtual void build(const Mix& m, float grain, unsigned dice) = 0;
  virtual bool loosens() const { return true; }
  virtual D spared() const { return D(0.1); }  // упала ниже этой доли наибольшей – опыт кончен
  D pushed(int obstacle, V way) const { D f = 0; for (int k = 0; k < body->touches; k++) if (body->touch[k].obstacle == obstacle) f += dot(body->touch[k].force, way); return f; }
};

class Puller : public Rig {
  static constexpr float wide_ = 0.012f, tall = 0.065f;
  Clutch low, high; bool upper[Body::maxBlocks], kept[Body::maxBlocks];  // какие блоки ушли с верхним захватом; какие держит хоть один
 public:
  D travels() const override { return high.moved.y / (2 * tall); }
  D extra() const override { return 1 - narrow(*body, {0, 1, 0}); }
  bool stays(int i) const override { return i == 0; }
  bool holds(int k) const override { return kept[k]; }
  V shift(int k) const override { return {0, upper[k] ? gone : 0, 0}; }
  D top() const override { return 2 * tall + high.moved.y + gone; }
  void finish() override {
    D share; body->pieces(share);
    for (int k = 0; k < body->bonds; k++) { const Bond& b = body->bond[k]; const int g = body->block[body->skin[b.skin].block].group; for (int i = 0; i < body->blocks; i++) if (body->block[i].group == g) kept[i] = true, upper[i] |= b.obstacle == 1; }
  }
  void leave(D dt) override {
    gone = least(D(0.02), gone + dt * D(0.04));
  }
  int slabs(Slab* out) const override {
    const V o{2 * wide_, 0, 2 * wide_}, up{0, 0.02f, 0}, at{0, top(), 0};
    out[0] = {o * -1 - up, o}; out[1] = {at - o, at + o + up}; return 2;
  }
 protected:
  bool loosens() const override { return false; }
  D force() const override { return body->pulled(1).y / (4 * wide_ * wide_); }
  void build(const Mix& m, float grain, unsigned dice) override {
    body->open(m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice, taper);
    low = high = Clutch{}; high.pace = {0, pace, 0}; for (int k = 0; k < Body::maxBlocks; k++) upper[k] = kept[k] = false;
    body->clasp(low, {0, -1, 0}); body->clasp(high, {0, 1, 0});
  }
};

class Presser : public Rig {
  static constexpr float wide_ = 0.015f, tall = 0.03f;
  D spared() const override { return D(0.7); }  // пресс в лаборатории останавливается сам, когда сила упала на 20–40 %, по памяти
  Plate bed, ram;
 public:
  D travels() const override { return 1 - ram.at.y / (2 * tall); }
  bool stays(int i) const override { return i == 0; }
  D top() const override { return ram.at.y + gone; }
  int slabs(Slab* out) const override {
    const V o{2 * wide_, 0, 2 * wide_}, up{0, 0.02f, 0}, at{0, top(), 0};
    out[0] = {o * -1 - up, o}; out[1] = {at - o, at + o + up}; return 2;
  }
 protected:
  D force() const override { return pushed(1, {0, -1, 0}) / (4 * wide_ * wide_); }
  void build(const Mix& m, float grain, unsigned dice) override {
    body->open(m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice);
    bed = ram = Plate{}; bed.normal = {0, 1, 0}; ram.at = {0, 2 * tall, 0}; ram.pace = pace; bed.slides = ram.slides = slides;
    body->meet(bed); body->meet(ram);
  }
};

// Гильотина: брусок зажат между опорой и прижимом, нож идёт мимо края опоры.
class Cutter : public Rig {
  static constexpr float half = 0.01f, deep = 0.003f, reach = 0.04f;
  static constexpr D gap = 0.0012f;  // между ножом и опорой: 6 % толщины, как ставят для мягкой стали, по памяти
  Blade die, knife, hold; Plate cheek[2];  // щёки: образец – ломтик широкой плиты, вбок ему некуда
 public:
  D travels() const override { return 1 - knife.at.y / (2 * half); }
  bool stays(int i) const override { return i != 1; }
  D top() const override { return 0.05f; }
  D base() const override { return 0.03f; }
  int slabs(Slab* out) const override {
    constexpr D z = 0.012f;
    out[0] = {{-reach, -base(), -z}, {0, 0, z}};
    out[1] = {{gap, knife.at.y + gone, -z}, {gap + 0.006f, knife.at.y + gone + 0.035f, z}};
    out[2] = {{-reach, hold.at.y, -z}, {hold.at.x, hold.at.y + 0.008f, z}};
    return 3;
  }
  bool step(D dt, int limit) override { const bool more = Rig::step(dt, limit); ended |= travels() > D(1.05); return more && !ended; }
 protected:
  D force() const override { return pushed(1, {0, -1, 0}) / (4 * half * deep); }
  bool loosens() const override { return false; }  // сколотый край ещё не срез: режем, пока не разойдётся
  void build(const Mix& m, float grain, unsigned dice) override {
    body->open(m, {reach, half, deep}, {{float(gap / 2), 0, 0}, grain, 0.012f, {1, 0, 0}}, dice);
    die = knife = hold = Blade{}; die.slides = hold.slides = 0.6f;
    die.face = {0, 1, 0}; die.side = {1, 0, 0};
    knife.at = {gap, 2 * half, 0}; knife.face = {0, -1, 0}; knife.side = {-1, 0, 0}; knife.pace = {0, -pace, 0};
    hold.at = {-0.002f, 2 * half, 0}; hold.face = {0, -1, 0}; hold.side = {1, 0, 0};
    body->meet(hold); body->meet(knife); body->meet(die);
    for (int k = 0; k < 2; k++) cheek[k] = Plate{}, cheek[k].normal = {0, 0, k ? D(-1) : D(1)}, cheek[k].at = {0, 0, k ? D(deep) : -D(deep)}, cheek[k].slides = 0, body->meet(cheek[k]);
  }
};

// Изгиб: балка на двух валиках, посередине её держит и опускает планка. Малый образец ASTM D143: 25×25×410 мм, пролёт 356. Планка вместо нажима – чтобы балка не каталась под ним.
class Bender : public Rig {
  static constexpr float half = 0.0125f, reach = 0.205f, wide_ = 0.02f, pad = 0.006f;  // pad – половина планки
  static constexpr D span = 0.356f;
  Clutch hand; Roller prop[2];
 public:
  D travels() const override { return -hand.moved.y; }  // прогиб, м
  D top() const override { return 2 * half + 0.03f; }
  D base() const override { return 2 * half; }
  bool stays(int) const override { return false; }
  int slabs(Slab* out) const override { const D low = 2 * half + hand.moved.y + gone; out[0] = {{-pad, low, -wide_}, {pad, low + 0.03f, wide_}}; return 1; }
  int barrels(Barrel* out) const override { for (int k = 0; k < 2; k++) out[k] = {prop[k].at, prop[k].radius, wide_}; return 2; }
 protected:
  D spared() const override { return D(0.5); }  // сломанной балкой считаем ту, что держит меньше половины
  D force() const override { return -body->pulled(0).y * 3 * span / (2 * 8 * half * half * half); }  // напряжение у края по формуле упругой балки, 3FL/2bh²: так прочность на изгиб пишут в справочниках
  void build(const Mix& m, float grain, unsigned dice) override {
    body->open(m, {reach, half, half}, {{0, 0, 0}, grain, grain}, dice);
    hand = Clutch{}; hand.pace = {0, -pace, 0}; body->clasp(hand, {0, 1, 0}, {1, 0, 0}, pad);
    for (int k = 0; k < 2; k++) prop[k] = Roller{}, prop[k].radius = half, prop[k].at = {(k ? 1 : -1) * span / 2, -half, 0}, body->meet(prop[k]);
  }
};

// Бетонная балка 80×80×400 мм на двух валиках через 360 мм, сверху посередине её опускает планка. caged – внизу стальной прут 8 мм.
class Beam : public Rig {
  static constexpr float half = 0.04f, reach = 0.2f, wide_ = 0.05f, pad = 0.005f, radius = 0.004f, cover = 0.015f, step = 0.025f;  // pad – половина планки; cover – от низа до оси прута; step – длина блока прута
  static constexpr D span = 0.36f, roll = 0.0125f;
  Clutch hand; Roller prop[2];
 public:
  bool caged = false;
  D swells() const override { return 10; }
  D travels() const override { return -hand.moved.y; }
  D top() const override { return 2 * half + 0.03f; }
  D base() const override { return 0.06f; }
  bool stays(int) const override { return false; }
  int slabs(Slab* out) const override { const D low = 2 * half + (ended ? D(1) : swells()) * hand.moved.y + gone; out[0] = {{-pad, low, -wide_}, {pad, low + 0.03f, wide_}}; return 1; }
  int barrels(Barrel* out) const override { for (int k = 0; k < 2; k++) out[k] = {prop[k].at, prop[k].radius, wide_}; return 2; }
 protected:
  D force() const override { return -body->pulled(0).y; }  // Н
  bool loosens() const override { return false; }  // простая висит на последних точках: планка идёт, пока балка не разойдётся
  void build(const Mix& m, float grain, unsigned dice) override {
    Cage cage{iron, gripped}; cage.step = step; if (caged) cage.rod[cage.rods++] = {{0, cover - half, 0}, {1, 0, 0}, radius};
    body->open(m, {reach, half, half}, {{0, 0, 0}, grain, 1.6f * grain, {1, 0, 0}}, dice, 0, cage);
    hand = Clutch{}; hand.pace = {0, -pace, 0}; body->clasp(hand, {0, 1, 0}, {1, 0, 0}, pad);
    for (int k = 0; k < 2; k++) prop[k] = Roller{}, prop[k].radius = roll, prop[k].at = {(k ? 1 : -1) * span / 2, -roll, 0}, body->meet(prop[k]);
  }
};

// Прут из бетона: плита упирается верхом в опору с дырой, прут 10 мм тянут вверх. Заделка – пять диаметров, как в опытах.
class Drawer : public Rig {
  static constexpr float half = 0.025f, wide_ = 0.05f, radius = 0.005f, high = 0.012f;  // high – толщина опоры
  Clutch hand; Collar plate;
 public:
  D travels() const override { return hand.moved.y; }
  bool holds(int k) const override { return body->block[k].stone < 0; }
  V shift(int k) const override { return holds(k) ? V{0, gone, 0} : V{}; }
  void leave(D dt) override { gone = least(D(0.05), gone + dt * D(0.04)); }
  D base() const override { return 0.05f; }
  D top() const override { return 2 * half + 0.06f; }
  int slabs(Slab* out) const override {
    const D y = 2 * half, w = wide_ + 0.008f, r = 2 * radius;
    out[0] = {{-w, y, -w}, {w, y + high, -r}}; out[1] = {{-w, y, r}, {w, y + high, w}}; out[2] = {{-w, y, -r}, {-r, y + high, r}}; out[3] = {{r, y, -r}, {w, y + high, r}}; return 4;
  }
  int barrels(Barrel* out) const override { const D low = 2 * half + hand.moved.y + gone; out[0] = {{0, low + 0.03f, 0}, radius, 0.03f, true}; return 1; }  // прут над бетоном: его держит машина
 protected:
  D force() const override { return body->pulled(0).y / (2 * D(3.1415927) * radius * 2 * half); }  // на поверхность прута в бетоне
  void build(const Mix& m, float grain, unsigned dice) override {
    Cage cage{iron, gripped}; cage.rod[cage.rods++] = {{0, 0, 0}, {0, 1, 0}, radius};
    body->open(m, {wide_, half, wide_}, {{0, 0, 0}, grain, 2 * grain}, dice, 0, cage);
    hand = Clutch{}; hand.pace = {0, pace, 0}; body->clasp(hand, {0, 1, 0}, {}, PLENTY, -1);
    plate = Collar{}; plate.at = {0, 2 * half, 0}; plate.normal = {0, -1, 0}; plate.hole = 2 * radius; plate.slides = slides; body->meet(plate);
  }
};

// Выстрел стальным шаром в брусок, который просто лежит. Здесь важна волна, поэтому шаги короткие.
class Gun : public Rig {
  static constexpr float half = 0.03f, radius = 0.0045f, ahead = 0.03f, near_ = 1e-5f;  // м; ahead – сколько ещё лететь, near_ – отсюда считает закон
  Ball shot; D sunk = 0;
 public:
  D travels() const override { return body->time; }
  D shows() const override { return sunk; }
  D extra() const override { return shot.v.x; }
  const Ball* ball() const override { return &shot; }
  D top() const override { return 2 * half; }
  D base() const override { return 0; }
  int slabs(Slab*) const override { return 0; }
  bool step(D dt, int limit) override {
    left += dt;
    const D away = shot.x().x - radius - half - near_;
    if (flies) { const D fly = least(left, away / pace); shot.move(fly); left -= fly; flies = fly < away / pace; }  // до касания бруску отвечать не на что
    if (left > 0 || run->snapping) { run->go(*body, run->snapping ? 0 : left, limit, &shot); left = 0; sunk = most(sunk, half - shot.x().x + radius); ended = body->done() || run->parted || run->slow.stuck; }
    return run->snapping && !ended;
  }
 protected:
  D left = 0; bool flies = true;  // ещё не долетел
  void build(const Mix& m, float grain, unsigned dice) override {
    shot = Ball{}; shot.radius = radius; shot.mass = iron.density * D(4.18879) * radius * radius * radius; left = sunk = 0; flies = true;
    shot.start = {half + radius + ahead, half, 0}; shot.v = {-pace, 0, 0};
    body->open(m, {half, half, half}, {{half, 0, 0}, grain, 0.02f}, dice);
    body->meet(shot);
  }
};
}
