// Испытательные машины: что держит образец, что едет, что меряют. Закон о них не знает, страница видит только Rig.
#pragma once
#include "../after.hpp"
#include "../measure.hpp"
#include "../snap.hpp"
namespace law {
constexpr D slides = 0.2f;  // трение гладкой стальной плиты, по памяти
struct Slab { V low, high; };

// Общее: образец, часы, конец опыта и осколки. Высоты – от низа образца; лежит он на base над полом.
class Rig {
 public:
  Large* body = nullptr; Steady* run = nullptr;
  bool ended = false; D gone = 0;  // опыт кончен; на сколько машину отвели после него, м
  void open(Large& b, Steady& r, const Matter& m, D pace_, float grain, unsigned dice) {
    body = &b; run = &r; run->open(); ended = false; gone = peak = 0; pace = pace_;
    build(m, grain, dice);
  }
  // Один шаг опыта, dt – по его часам; limit – прямых шагов за вызов. true – разрыв не досчитан, звать ещё.
  virtual bool step(D dt, int limit) {
    run->go(*body, dt, limit);
    if (run->snapping) return true;
    const D now = shows(); peak = most(peak, now);
    ended = run->parted || (loosens() && body->cracked() && now < peak / 10);  // дальше машина давила бы щебень
    return false;
  }
  virtual D travels() const = 0;                    // ход машины: по горизонтали графика
  virtual D shows() const = 0;                      // что меряют: по вертикали
  virtual D extra() const { return 0; }             // ещё одно число для таблицы
  virtual int slabs(Slab* out) const = 0;           // части машины, как их рисовать
  virtual const Ball* ball() const { return nullptr; }
  virtual bool scatters() const { return true; }    // осколки падают; false – остаются в захватах
  virtual V shift(int) const { return {}; }         // куда уведён блок вместе с захватом
  virtual D base() const { return 0.02f; }
  virtual D top() const = 0;                        // до какой высоты всё это тянется
  virtual void leave(D dt) { gone = least(D(0.03), gone + dt * D(0.06)); }

 protected:
  D pace = 0, peak = 0;
  virtual void build(const Matter& m, float grain, unsigned dice) = 0;
  virtual bool loosens() const { return true; }
  D pushed(int obstacle, V way) const { D f = 0; for (int k = 0; k < body->touches; k++) if (body->touch[k].obstacle == obstacle) f += dot(body->touch[k].force, way); return f; }
};

class Puller : public Rig {
  static constexpr float wide_ = 0.012f, tall = 0.065f;
  Clutch low, high; bool upper[Body::maxBlocks];
 public:
  D travels() const override { return high.moved.y / (2 * tall); }
  D shows() const override { return body->pulled(1).y / (4 * wide_ * wide_); }
  D extra() const override { return 1 - narrow(*body, {0, 1, 0}); }
  bool scatters() const override { return false; }
  V shift(int k) const override { return {0, upper[k] ? gone : 0, 0}; }
  D top() const override { return 2 * tall + high.moved.y + gone; }
  void leave(D dt) override {
    if (gone == 0) for (int k = 0; k < body->bonds; k++) if (const Bond& b = body->bond[k]; b.obstacle == 1) { const int g = body->block[body->skin[b.skin].block].group; for (int i = 0; i < body->blocks; i++) upper[i] |= body->block[i].group == g; }
    gone = least(D(0.02), gone + dt * D(0.04));
  }
  int slabs(Slab* out) const override {
    const V o{2 * wide_, 0, 2 * wide_}, up{0, 0.02f, 0}, at{0, top(), 0};
    out[0] = {o * -1 - up, o}; out[1] = {at - o, at + o + up}; return 2;
  }
 protected:
  bool loosens() const override { return false; }
  void build(const Matter& m, float grain, unsigned dice) override {
    body->open(m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice);
    low = high = Clutch{}; high.pace = {0, pace, 0}; for (bool& u : upper) u = false;
    body->clasp(low, {0, -1, 0}); body->clasp(high, {0, 1, 0});
  }
};

class Presser : public Rig {
  static constexpr float wide_ = 0.015f, tall = 0.03f;
  Plate bed, ram;
 public:
  D travels() const override { return 1 - ram.at.y / (2 * tall); }
  D shows() const override { return pushed(1, {0, -1, 0}) / (4 * wide_ * wide_); }
  D top() const override { return ram.at.y + gone; }
  int slabs(Slab* out) const override {
    const V o{2 * wide_, 0, 2 * wide_}, up{0, 0.02f, 0}, at{0, top(), 0};
    out[0] = {o * -1 - up, o}; out[1] = {at - o, at + o + up}; return 2;
  }
 protected:
  void build(const Matter& m, float grain, unsigned dice) override {
    body->open(m, {wide_, tall, wide_}, {{0, 0, 0}, grain, grain}, dice);
    bed = ram = Plate{}; bed.normal = {0, 1, 0}; ram.at = {0, 2 * tall, 0}; ram.pace = pace; bed.slides = ram.slides = slides;
    body->meet(bed); body->meet(ram);
  }
};

// Гильотина: брусок зажат между опорой и прижимом, нож идёт мимо края опоры.
class Cutter : public Rig {
  static constexpr float half = 0.01f, deep = 0.005f, reach = 0.04f;
  static constexpr D gap = 0.0012f;  // между ножом и опорой: 6 % толщины, как ставят для мягкой стали, по памяти
  Blade die, knife, hold;
 public:
  D travels() const override { return 1 - knife.at.y / (2 * half); }
  D shows() const override { return pushed(1, {0, -1, 0}) / (4 * half * deep); }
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
  bool loosens() const override { return false; }  // сколотый край ещё не срез: режем, пока не разойдётся
  void build(const Matter& m, float grain, unsigned dice) override {
    body->open(m, {reach, half, deep}, {{0, 0, 0}, grain, 0.012f, {0, 0, 1}}, dice);
    die = knife = hold = Blade{}; die.slides = hold.slides = 0.6f;
    die.face = {0, 1, 0}; die.side = {1, 0, 0};
    knife.at = {gap, 2 * half, 0}; knife.face = {0, -1, 0}; knife.side = {-1, 0, 0}; knife.pace = {0, -pace, 0};
    hold.at = {-0.002f, 2 * half, 0}; hold.face = {0, -1, 0}; hold.side = {1, 0, 0};
    body->meet(die); body->meet(knife); body->meet(hold);
  }
};

// Выстрел стальным шаром в брусок, который просто лежит. Здесь важна волна, поэтому весь опыт – прямым счётом.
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
    while (left > 0 && limit-- > 0 && !ended) { body->step(); left -= body->dt; sunk = most(sunk, half - shot.x().x + radius); ended = body->done(); }
    return left > 0 && !ended;
  }
 protected:
  D left = 0; bool flies = true;  // ещё не долетел
  void build(const Matter& m, float grain, unsigned dice) override {
    shot = Ball{}; shot.radius = radius; shot.mass = 7800 * D(4.18879) * radius * radius * radius; left = sunk = 0; flies = true;
    shot.start = {half + radius + ahead, half, 0}; shot.v = {-pace, 0, 0};
    body->open(brisk(m), {half, half, half}, {{half, 0, 0}, grain, 0.02f}, dice);
    body->meet(shot);
  }
};
}
