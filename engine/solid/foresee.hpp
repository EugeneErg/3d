// Предвидение: кто первым столкнётся так, что останется след, и когда. Ничего не меняет – только смотрит вперёд по движению тел.
#pragma once
#include "ground.hpp"
#include "meet.hpp"
namespace law {
class Foresight {
 public:
  static constexpr D near_ = 2e-4f;  // м до касания, когда закон берёт тела себе. Точность
  static constexpr D reach_ = 2.2e-3f;  // м, на столько вперёд сталкивает мир жёстких тел, с запасом
  int body = -1, other = -1, ball = -1; D gap = near_;  // кто: тело; другое тело или –1; шар или –1, оба –1 – стена. И сколько останется до касания, м
  explicit Foresight(Ground& g) : on(g), world(g.world) {}

  // Какая пара тел первой столкнётся за время when так, что останется след. Если есть – when станет временем касания.
  bool look(D& when, const int* idle) {
    D first = when, next = when; bool found = false;
    for (int i = 0; i < on.things; i++) for (int j = i + 1; j < on.things; j++) if (on.thing[i].alive && on.thing[j].alive && !(i == idle[0] && j == idle[1])) {
      D t = first; const int told_ = touch(on.thing[i], on.thing[j], t);
      if (told_ > 0) found = true, first = t, body = i, other = j, ball = -1; else if (told_ < 0) next = least(next, t);
    }
    for (int i = 0; i < on.things; i++) if (on.thing[i].alive) for (int w = 0; w < on.walls; w++) {
      D t = first; const int told_ = touch(on.thing[i], on.wall[w], t);
      if (told_ > 0) found = true, first = t, body = i, other = ball = -1; else if (told_ < 0) next = least(next, t);
    }
    for (int i = 0; i < on.things; i++) if (on.thing[i].alive) for (int k = 0; k < on.shots; k++) if (on.shot[k].alive) {
      D t = first; const int told_ = touch(on.thing[i], on.shot[k], t);
      if (told_ > 0) found = true, first = t, body = i, other = -1, ball = k; else if (told_ < 0) next = least(next, t);
    }
    if (found && first <= next) { when = first; gap = most(ahead, near_); return true; }
    when = next;
    return false;
  }
  // Точка входит в стену со скоростью into; loose – 1/кг, насколько легко её остановить: углом бьёт не вся масса.
  static bool bites(const Ground::Thing& p, D into, D loose) { return into > 0 && marks(p.body.m, into * into / (2 * loose), Ground::volume(p.body), into); }
  // Где тело будет через t, если его не трогать.
  Place later(const Ground::Thing& q, D t) const {
    const Place p = on.where(q); const stiff::Body& b = world.body[q.id];
    const V w = wide(b.w), x = wide(b.x); const D a = len(w) * t;
    M3 r = one();
    if (a > D(1e-6)) { const M3 s = spinning(w * (1 / len(w))); r = r + s * sine(a) + s * s * (1 - sine(a + D(1.5707963))); }
    return {r * p.turn, x + wide(b.v) * t + r * (p.at - x)};
  }

 private:
  Ground& on; stiff::World& world; Meeting meet; D ahead = 0;
  // 1 – столкнутся через when; 0 – нет; –1 – за when ручаемся, дальше смотреть снова.
  int touch(Ground::Thing& p, Ground::Thing& q, D& when) {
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
  // То же о стене: все точки тела против плоскости.
  int touch(const Ground::Thing& p, const Ground::Wall& w, D& when) {
    const stiff::Body& a = world.body[p.id];
    const V v = wide(a.v), spin = wide(a.w); const D fast = most(0, -dot(v, w.normal)) + len(spin) * a.radius, mass = 1 / a.inverseMass;
    if (dot(wide(a.x) - w.at, w.normal) > a.radius + fast * when + reach_ || !marks(p.body.m, mass * fast * fast / 2, Ground::volume(p.body), fast)) return 0;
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
  int touch(const Ground::Thing& p, const Ground::Shot& s, D& when) {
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
  static bool felt(const Ground::Thing& p, const Ground::Thing& q, D joules, D speed) { return marks(p.body.m, joules, Ground::volume(p.body), speed) || marks(q.body.m, joules, Ground::volume(q.body), speed); }
  static D sine(D x) { x -= D(6.2831853) * __builtin_floorf(x / D(6.2831853) + D(.5)); if (x > D(1.5707963)) x = D(3.1415927) - x; if (x < -D(1.5707963)) x = -D(3.1415927) - x; const D q = x * x; return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); }
};
}
