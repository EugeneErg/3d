// Событие за событием: равновесие с инерцией, потом рвётся перегруженное сильнее всех соседей, потом снова равновесие в тот же миг – и только потом время идёт дальше.
// Порядок один на все вещества: потечёт тело или лопнет, решают его числа. Имя способа – sequentially linear analysis; в нагруженной области рождается одна трещина (Koschier и др., 2014).
// Поиск разбит на круги: кадр не ждёт, пока шаг будет найден весь.
#pragma once
#include "slow.hpp"
namespace law {
class Strike : public Slow {
 public:
  enum Now { seeking, found, failed };
  int rounds_ = 0;  // кругов на нынешний шаг
  D lasted = 0;     // сколько прожил последний найденный шаг, с: бывает короче заказанного
  // Начать шаг. ball – ударник или никого; meet – касание двух тел или никого.
  void begin(Body* const* list, int count, Meeting* meet_, Ball* ball, D dt) {
    D slow_ = 0; for (int e = 0; e < count; e++) slow_ = most(slow_, list[e]->quietness());
    part = middle(dt / (slow_ / 4)); dt *= part;
    take(list, count, meet_); hits = ball; step_ = dt; again = false; rounds_ = calm = 0; had = whole(); for (int e = 0; e < bodies; e++) record(e);
    if (ball) kept = *ball, from_ = ball->moved, began = ball->v + ball->weight.at(ball->x()) * dt, goes = began * dt, heavy = ball->mass / (dt * dt);
  }
  // Один круг. failed – шаг не дался, всё как было до него: звать begin с шагом мельче.
  Now round() {
    tried = 0; stuck = broke = false; rounds_++;
    if (!attempt(step_)) { back(step_); for (int e = 0; e < bodies; e++) undo(e); if (hits) *hits = kept; again = false; return failed; }
    int torn = 0, learnt = 0;
    for (int e = 0; e < bodies; e++) { Body& b = *body[e]; const double was_ = b.book.cracks; learnt += b.learn(); torn += tear(b); adopt(e, b.book.cracks - was_); }
    calm = torn ? 0 : calm + 1;
    if (torn || (learnt && calm < patient)) { again = true; return rounds_ < most_rounds ? seeking : done(); }
    return done();
  }

  // Дрожь в полёте рвёт по тому же правилу, что и удар. Без этого две части, которых держал уголок грани в доли квадратного миллиметра, разлетались на метры, а числились одним телом.
  bool quiver(Body& b, D dt) { if (!Slow::quiver(b, dt)) return false; b.learn(); tear(b); return true; }

 private:
  static constexpr int patient = 8, most_rounds = 400;  // кругов ждём, пока уляжется трение; кругов на шаг. Точность
  // Равновесие ищем посреди шага, а дальше тела продолжают то же движение: крупный шаг не съедает энергию (правило средней точки). Но чем медленнее опыт, тем ближе к концу: дрожи там уже нет, и продолжать её незачем.
  // z – сколько раз волна прошла тело за шаг; от ½ до 1 (exponential fitting: Liniger и Willoughby, 1970, по памяти).
  static D middle(D z) { return z < D(0.01) ? D(0.5) + z / 12 : z > 50 ? 1 - 1 / z : 1 / (1 - power(D(exact::exp(1)), -z)) - 1 / z; }
  D part = 1;  // где сейчас середина, доля шага
  D step_ = 0; int calm = 0; Ball kept;
  // Продолжаем, но не дальше, чем позволяет энергия: больше, чем было, минус растраченное за шаг, взяться неоткуда (Dinev, Liu и Kavan, 2018, по памяти).
  // Считаем и сжатые касания: иначе продолжение вгоняло бы летящее в преграду даром, а она потом выстреливала бы его обратно.
  Now done() {
    again = false;
    static Way here[maxAll], fast[maxAll];
    for (int k = 0; k < n; k++) here[k] = {at[k]->moved, at[k]->bent}, fast[k] = {at[k]->v, at[k]->df};
    const V rush = hits ? goes * (1 / step_) : V{}; D gone = 0;
    for (int e = 0; e < bodies; e++) remember(e);
    auto put = [&](D on) {
      for (int k = 0; k < n; k++) { Block& q = *at[k]; const Was& w = was[k]; q.moved = here[k].u + (here[k].u - w.moved) * on; q.bent = here[k].h + (here[k].h - w.bent) * on; q.v = fast[k].u + (fast[k].u - w.v) * on; q.df = fast[k].h + (fast[k].h - w.df) * on; }
      drive(step_ * (on - gone)); gone = on;
      if (hits) hits->v = rush + (rush - kept.v) * on, hits->moved = from_ + goes * (1 + on);
      for (int e = 0; e < bodies; e++) remind(e);
      return whole();
    };
    const double now = put(0), may = had > now ? had : now;
    D on = 1 / part - 1;
    if (put(on) > may) { D low = 0; for (int i = 0; i < 6; i++) { const D mid = (low + on) / 2; (put(mid) > may ? on : low) = mid; } on = low; put(on); }
    for (int e = 0; e < bodies; e++) body[e]->time += step_ * on;
    for (int e = 0; e < bodies; e++) recount(e), body[e]->shed();
    lasted = step_ * (1 + on);
    return found;
  }
  // Память касаний в найденной середине: каждая проба продолжения начинает с неё.
  static inline Bent held[most_][Body::maxSkins]; Ledger paid[most_];
  static inline Touch pushed[most_][Body::maxTouches]; int pushes[most_]; bool touched[most_], leaning[most_];
  void recount(int e) { Body& b = *body[e]; b.touches = pushes[e]; b.touched = touched[e]; b.leaning = leaning[e]; for (int k = 0; k < b.touches; k++) b.touch[k] = pushed[e][k]; }  // сила за шаг – та, что в середине: её и показывают датчики
  void remember(int e) { const Body& b = *body[e]; pushes[e] = b.touches; touched[e] = b.touched; leaning[e] = b.leaning; for (int k = 0; k < b.touches; k++) pushed[e][k] = b.touch[k]; paid[e] = b.book; for (int k = 0; k < b.feeling(); k++) { const Skin& s = b.skin[k]; Bent& t = held[e][k]; for (int o = 0; o < Skin::most_; o++) t.by[o] = s.bent[o], t.sunk[o] = s.sunk[o]; t.met = s.met; } }
  void remind(int e) { Body& b = *body[e]; b.book = paid[e]; for (int k = 0; k < b.feeling(); k++) { Skin& s = b.skin[k]; const Bent& t = held[e][k]; for (int o = 0; o < Skin::most_; o++) s.bent[o] = t.by[o], s.sunk[o] = t.sunk[o]; s.met = t.met; } }
  // Каким тело было до шага. Шаг не дался – значит, его не было, и трещин в нём тоже: иначе упругость вернулась бы, а работа, взятая из неё трещинами, осталась.
  // Память у каждого счёта своя: общая возвращала телу чужие грани (tests/apart.cpp).
  Seam seam0[most_][Body::maxSeams]; Joint joint0[most_][Body::maxJoints]; M3 settled0[most_][Body::maxBlocks]; bool tip0[most_][Body::maxBlocks];
  int opened0[most_]; bool eased0[most_]; Ledger book0[most_];
  void record(int e) {
    const Body& b = *body[e]; opened0[e] = b.opened; eased0[e] = b.eased; book0[e] = b.book;
    for (int k = 0; k < b.seams; k++) seam0[e][k] = b.seam[k];
    for (int k = 0; k < b.joints; k++) joint0[e][k] = b.joint[k];
    for (int k = 0; k < b.blocks; k++) settled0[e][k] = b.block[k].settled, tip0[e][k] = b.block[k].in.tip;
  }
  void undo(int e) {
    Body& b = *body[e]; b.opened = opened0[e]; b.eased = eased0[e]; b.book = book0[e];
    for (int k = 0; k < b.seams; k++) b.seam[k] = seam0[e][k];
    for (int k = 0; k < b.joints; k++) b.joint[k] = joint0[e][k];
    for (int k = 0; k < b.blocks; k++) b.block[k].settled = settled0[e][k], b.block[k].in.tip = tip0[e][k];
  }
  double had = 0;
  // Вся энергия сейчас, Дж: движение, запас в веществе, гранях и касаниях, тепло и трещины.
  double whole() {
    double all = hits ? double(hits->mass) * dot(hits->v, hits->v) / 2 : 0;
    for (int e = 0; e < bodies; e++) { Body& b = *body[e]; b.book.springs = 0; b.dt = 0; b.lean(); }
    if (meet) meet->press(0);
    for (int e = 0; e < bodies; e++) { Body& b = *body[e]; all += b.lively() + b.book.springs + b.book.heat + b.book.cracks + b.book.rubbed; }
    return all;
  }
  // Рвутся те, кто перегружен сильнее всех, с кем делит блок.
  static int tear(Body& b) {
    static D load[Body::maxSeams], top[Body::maxBlocks]; static Body::Fall falls[Body::maxBlocks]; b.fall(falls); static int cut[Body::maxSeams]; int n = 0;
    for (int k = 0; k < b.blocks; k++) top[k] = 1;
    for (int k = 0; k < b.seams; k++) { const Seam& s = b.seam[k]; load[k] = b.strained(s, falls); top[s.a] = most(top[s.a], load[k]); top[s.b] = most(top[s.b], load[k]); }
    for (int k = 0; k < b.seams; k++) if (const Seam& s = b.seam[k]; load[k] > 1 && load[k] >= top[s.a] && load[k] >= top[s.b]) cut[n++] = k;
    for (int k = 0; k < n; k++) b.tear(b.seam[cut[k]]);
    return n;
  }
};
}
