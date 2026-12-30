// Двор: тела летают, лежат и сталкиваются. Пока след от удара был бы не виден, тело жёсткое, и ведёт его мир жёстких тел.
// Сильный удар двух тел берёт себе закон: прямым счётом, вживую, с той формой, какая осталась от прошлых. Потом тела возвращаются в мир.
// Так же поступают Mercier-Aubin и др. (Adaptive rigidification, 2022). Чего пока нет: закон ведёт одну пару; тело, от которого оторвался кусок, дальше только жёсткое.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "slow.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
inline M3 wide(const stiff::Mat3& r) { M3 m; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) m.a[u][w] = r(u, w); return m; }

class Yard {
 public:
  static constexpr int most_ = 2;
  stiff::World& world;
  Body body[most_]; int bodies = 0, stuff[most_];
  double clock = 0; int blows = 0;             // время двора, с; сколько ударов посчитал закон
  bool busy = false; double met = 0, told = 0, extra = 0;  // идёт ли удар; когда начался; сколько он длился, с; какая доля энергии лишняя после последнего
  explicit Yard(stiff::World& w) : world(w) {}

  void clear() { bodies = 0; clock = 0; blows = 0; busy = false; }
  int add(const Matter& m, int material, Vec3 half, const Grain& grain, unsigned dice) {
    const int k = bodies++;
    body[k].facing = 2; body[k].open(m, half, grain, dice); stuff[k] = material; broken[k] = lively[k] = false;
    for (int i = 0; i < body[k].blocks; i++) id[k][i] = -1;
    return k;
  }
  // Поставить тело, какое оно есть, в новое место с новой скоростью.
  void put(int k, const Place& p, V velocity, V spin) {
    drop(k); calmly(body[k]); lively[k] = false;
    busy = false; place[k] = p;
    for (Motion& m : going) m = {velocity, spin};
    give(k, false);
  }
  // Где сейчас ось блока i: целое тело едет одним куском, порванное – каждый своим.
  Place where(int k, int i = 0) const {
    const int o = id[k][i];
    if (o < 0) return place[k];
    const stiff::Body& b = world.body[o]; const M3 r = wide(b.q.matrix());
    return {r * place[k].turn, wide(b.x) + r * (place[k].at - start[k][i])};
  }
  bool torn(int k) const { return broken[k]; }
  // Довести двор до времени until, потратив на закон не больше steps прямых шагов. Не хватило или удар кончился – проживёт меньше: спешить двору некуда, замедлится время, а не картинка.
  void go(double until, int& steps) {
    while (clock < until) {
      if (busy) {
        const double was = clock;
        while (busy && clock < until && steps > 0) { steps--; blow(); }
        if (clock > was) world.step(float(clock - was));
        return;  // не кончился – продолжит в следующий раз; кончился – мир жёстких тел начнёт со своего кадра, а не поверх удара
      }
      D when = D(until - clock); const bool hit = foresee(when);
      // Мир столкнул бы тела сам, ещё не доведя: поэтому забираем их до шага, а до касания они долетают без него.
      if (hit) seize(when);
      if (when > 0) { world.step(when); clock += when; for (int k = 0; k < bodies; k++) if (lively[k] && !busy && (owed[k] += when) > least_) quiver(k); }
      met = busy ? clock : met;
    }
  }

  static constexpr D near_ = 2e-4f;  // м до касания, когда закон берёт тела себе. Точность
  static constexpr D reach_ = 2.2e-3f;  // м, на столько вперёд сталкивает мир жёстких тел, с запасом

 private:
  D short_ = near_;  // м, сколько осталось до касания, когда закон взял тела
  int id[most_][Body::maxBlocks]; Place place[most_]; V start[most_][Body::maxBlocks];  // тело мира, на котором едет блок; место нашего тела и того, жёсткого, когда его отдали
  bool broken[most_], lively[most_];  // порвано; ещё дрожит после удара
  D owed[most_] = {}, stride[most_]; static constexpr D least_ = 1e-5f;  // с, сколько тело ещё не додрожало; самый длинный шаг, который удаётся; короче числа обычной точности не различают
  double had = 0;
  void drop(int k) { for (int i = 0; i < body[k].blocks; i++) if (const int o = id[k][i]; o >= 0) { world.remove(o); for (int j = i; j < body[k].blocks; j++) if (id[k][j] == o) id[k][j] = -1; } }
  Meeting meet; Slow slow; double calm = 0, wait = 0; bool touched = false;  // сколько тишина; сколько ждать касания; коснулись ли уже
  V velocity(const stiff::Body& b, V x) const { return wide(b.v) + cross(wide(b.w), x - wide(b.x)); }
  // Столкнутся ли тела за время when так, что останется след. Если да – when станет временем касания.
  bool foresee(D& when) {
    if (bodies < 2 || broken[0] || broken[1] || id[0][0] < 0 || id[1][0] < 0) return false;
    const stiff::Body &a = world.body[id[0][0]], &b = world.body[id[1][0]];
    const V rush = wide(a.v) - wide(b.v);
    const D swing = len(wide(a.w)) * a.radius + len(wide(b.w)) * b.radius, fast = len(rush) + swing, heavy = 1 / (a.inverseMass + b.inverseMass), energy = heavy * fast * fast / 2;
    if (!marks(body[0].m, energy, volume(0)) && !marks(body[1].m, energy, volume(1))) return false;
    if (len(wide(a.x) - wide(b.x)) > a.radius + b.radius + fast * when) return false;
    // Идём вперёд на столько, на сколько можно точно не коснуться (conservative advancement).
    D t = 0;
    for (int k = 0; k < 24; k++) {
      const bool last = t >= when; if (last) t = when;  // дальше этого шага не смотрим, но мир столкнёт тела уже за reach_
      const Place there = later(1, t);
      meet.open(body[0], later(0, t), body[1], there);
      const D gap = meet.apart();
      if (gap < (last ? reach_ : near_)) {
        const M3 home = flip(there.turn); const V ax = there.in(wide(a.x) + wide(a.v) * t), bx = there.in(wide(b.x) + wide(b.v) * t), aw = home * wide(a.w), bw = home * wide(b.w);
        const Meeting::Strike s = meet.strike(home * rush - cross(aw, ax) + cross(bw, bx), aw - bw, fast, 2 * reach_);
        const D hit = heavy * s.into * s.into / 2;
        if (s.into > 0) {  // войдут сейчас, а не разминутся. Хватит ли этого на след
          if (!marks(body[0].m, hit, volume(0)) && !marks(body[1].m, hit, volume(1))) return false;
          when = t; short_ = most(s.after * fast, near_);
          return true;
        }
      }
      if (last) return false;
      t += most(gap, near_) / fast;
    }
    when = t;  // ещё не дошли: проживём столько и посмотрим снова
    return false;
  }
  Place later(int k, D t) const {
    const Place p = where(k); const stiff::Body& b = world.body[id[k][0]];
    const V w = wide(b.w), x = wide(b.x); const D a = len(w) * t;
    M3 r = one();
    if (a > D(1e-6)) { const M3 s = spinning(w * (1 / len(w))); r = r + s * sine(a) + s * s * (1 - sine(a + D(1.5707963))); }
    return {r * p.turn, x + wide(b.v) * t + r * (p.at - x)};
  }
  static D sine(D x) { x -= D(6.2831853) * __builtin_floorf(x / D(6.2831853) + D(.5)); if (x > D(1.5707963)) x = D(3.1415927) - x; if (x < -D(1.5707963)) x = -D(3.1415927) - x; const D q = x * x; return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))); }
  D volume(int k) const { D v = 0; for (int i = 0; i < body[k].blocks; i++) v += body[k].block[i].volume; return v; }
  // Закон забирает оба тела у мира вместе с их движением, какими они будут через when.
  void seize(D when) {
    const D rush = len(wide(world.body[id[0][0]].v) - wide(world.body[id[1][0]].v)) + D(1e-3);
    Place then[2];
    for (int k = 0; k < 2; k++) {
      const Place p = later(k, when); stiff::Body b = world.body[id[k][0]]; b.x += b.v * when; const M3 home = flip(p.turn), spin = home * spinning(wide(b.w)) * p.turn;
      Body& q = body[k];
      for (int i = 0; i < q.blocks; i++) { Block& o = q.block[i]; o.v = home * velocity(b, p.out(o.x())) + (lively[k] ? o.v : V{}); o.df = lively[k] ? spin * o.f() + o.df : spin * o.f(); }
      lively[k] = false;
      q.calm = 0; q.weight = {&world.gravity, p};
      then[k] = p;
    }
    for (int k = 0; k < 2; k++) place[k] = then[k], drop(k);
    had = body[0].energy() + body[1].energy();
    meet.open(body[0], place[0], body[1], place[1]);
    busy = true; calm = 0; touched = false; wait = 5 * short_ / rush; blows++;
  }
  // Один прямой шаг удара.
  void blow() {
    Body &a = body[0], &b = body[1];
    if (touched ? calm > settling() : calm > wait + 3 * body[0].dt) { release(); return; }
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
    double left = 0; D mass[2]; V way[2];
    for (int k = 0; k < 2; k++) {
      const Body& b = body[k]; mass[k] = 0;
      for (int i = 0; i < b.blocks; i++) { const Block& q = b.block[i]; left += q.energy(b.m); mass[k] += q.mass; way[k] += place[k].turn * q.v * q.mass; }
    }
    const V all = way[0] + way[1]; left -= dot(all, all) / (2 * (mass[0] + mass[1]));  // общее движение ничего не мнёт
    return !marks(body[0].m, D(left), volume(0)) && !marks(body[1].m, D(left), volume(1));
  }
  // Сколько Дж в самой форме: упругий запас и дрожь.
  double alive(const Body& b) const { double e = 0; for (int i = 0; i < b.blocks; i++) e += b.block[i].energy(b.m); return e; }
  // Дрожь после удара идёт в осях летящего тела; для столкновений мир узнаёт новую форму, когда она успокоится.
  void quiver(int k) {
    Body& b = body[k];
    const D dt = least(owed[k], stride[k]); owed[k] = 0;
    if (!slow.quiver(b, dt)) { stride[k] = dt / 4; if (stride[k] > least_) return; }  // не далось: в следующем кадре проживёт меньше, форма отстанет от полёта, но кадр не ждёт
    else {
      stride[k] *= 2; turnOut(k);
      if (marks(b.m, D(alive(b)), volume(k))) return;
    }
    const stiff::Body& o = world.body[id[k][0]];
    going[b.block[0].group] = {wide(o.v), wide(o.w)};
    place[k] = where(k); drop(k); calmly(b); give(k, true); lively[k] = false;
  }
  // Крупный шаг оставляет в дрожи немного движения целиком. Оно принадлежит полёту: иначе тело поворачивалось бы внутри своих осей, и мир видел бы не то, что нарисовано.
  void turnOut(int k) {
    const int g = body[k].block[0].group; stiff::Body& o = world.body[id[k][0]];
    going[g] = motion(k, g); strip(k);
    const M3 since = where(k).turn * flip(place[k].turn);
    o.v += narrow(since * going[g].velocity); o.w += narrow(since * going[g].spin);
    centre(k, true);
  }
  static void calmly(Body& b) { for (int i = 0; i < b.blocks; i++) b.block[i].v = {}, b.block[i].df = {}; }
  // Сколько ждать после касания: поперечная волна проходит полдлины – за это время смятый конец перестаёт течь. Дальше форма только пружинит.
  D settling() const { return most(body[0].quietness(), body[1].quietness()) / 8; }
  void release() {
    busy = false;
    extra = (body[0].energy() + body[1].energy()) / had - 1;
    for (int k = 0; k < 2; k++) {
      D share; body[k].pieces(share);
      for (int g = 0; g < body[k].blocks; g++) if (body[k].block[g].group == g) going[g] = motion(k, g);
      // Мир ведёт тело целиком, а то, что движется внутри, остаётся в блоках. Рваному и утихшему – ничего.
      lively[k] = body[k].pieces(share) == 1;
      owed[k] = 0; stride[k] = 1;
      if (lively[k]) strip(k);
      lively[k] = lively[k] && marks(body[k].m, D(alive(body[k])), volume(k));
      if (!lively[k]) calmly(body[k]);
      give(k, true);
    }
  }
  struct Motion { V velocity, spin; };  // куска целиком, в осях мира
  Motion going[Body::maxBlocks];        // куда летит кусок g
  Motion motion(int k, int g) const {
    const Body& b = body[k]; D mass = 0; V c, p, l; M3 i;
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
    return {place[k].turn * p, place[k].turn * (inverse(i) * l)};
  }
  // Вычесть из скоростей блоков движение тела целиком.
  void strip(int k) {
    Body& b = body[k]; const Motion& m = going[b.block[0].group];
    const V p = flip(place[k].turn) * m.velocity, w = flip(place[k].turn) * m.spin; const M3 turns = spinning(w);
    D mass = 0; V c;
    for (int n = 0; n < b.blocks; n++) mass += b.block[n].mass, c += b.block[n].x() * b.block[n].mass;
    c = c * (1 / mass);
    for (int n = 0; n < b.blocks; n++) { Block& q = b.block[n]; q.v = q.v - p - cross(w, q.x() - c); q.df = q.df - turns * q.f(); }
  }
  // Сдвиг и поворот целиком перенести из блоков в место тела: сдвиги внутри остаются малыми. moves – сдвигать и само место; иначе важна только форма.
  void centre(int k, bool moves) {
    Body& b = body[k];
    D mass = 0; V c, c0; M3 lean;
    for (int n = 0; n < b.blocks; n++) { const Block& q = b.block[n]; mass += q.mass; c += q.x() * q.mass; c0 += q.rest * q.mass; lean = lean + q.f() * q.mass; }
    c = c * (1 / mass); c0 = c0 * (1 / mass);
    const M3 r = rotation(lean * (1 / mass)), home = flip(r), old = place[k].turn;
    for (int n = 0; n < b.blocks; n++) { Block& q = b.block[n]; const V x = home * (q.x() - c) + c0; q.moved = x - q.rest; q.bent = home * q.f() - one(); q.v = home * q.v; q.df = home * q.df; }
    for (int n = 0; n < b.joints; n++) b.joint[n].slid = home * b.joint[n].slid;
    if (moves) place[k] = {old * r, place[k].at + old * c - old * r * c0};
  }
  // Отдать тело миру с движением going.
  // moves – где тело стоит, решают блоки; иначе его ставят в place, и важна только форма.
  void give(int k, bool moves) {
    static Polyhedron part[Body::maxBlocks];
    Body& b = body[k];
    centre(k, moves);
    for (int n = 0; n < b.outer; n++) { b.skin[n].met = {}; for (V& t : b.skin[n].bent) t = {}; }
    const Place& at = place[k];
    D share; broken[k] = b.pieces(share) > 1;
    static int own[Body::maxBlocks];
    for (int g = 0; g < b.blocks; g++) if (b.block[g].group == g) {
      int count = 0; V middle; D heavy = 0;
      for (int n = 0; n < b.blocks; n++) if (const Block& q = b.block[n]; q.group == g) own[n] = count++, middle += at.out(q.x()) * q.mass, heavy += q.mass;
      middle = middle * (1 / heavy);
      for (int n = 0; n < b.blocks; n++) if (const Block& q = b.block[n]; q.group == g) {
        Polyhedron& s = part[own[n]] = b.shape[n]; const M3 f = at.turn * q.f(), up = upturned(f); const V x = at.out(q.x()) - middle;
        for (int v = 0; v < s.vertices; v++) s.vertex[v] = narrow(x + f * wide(s.vertex[v]));
        for (int e = 0; e < s.faces; e++) {
          stiff::Face& a = s.face[e]; const V u = up * wide(a.normal);
          a.normal = narrow(u * (1 / len(u))); a.distance = stiff::dot(a.normal, s.vertex[s.loop[a.first]]);
          if (a.neighbour >= 0) { if (b.block[a.neighbour].group == g) a.neighbour = own[a.neighbour]; else a.neighbour = -1, a.fresh = true; }
        }
      }
      const int o = world.addLump(stuff[k], part, count, narrow(middle), narrow(going[g].velocity), narrow(going[g].spin));
      for (int n = 0; n < b.blocks; n++) if (b.block[n].group == g) id[k][n] = o, start[k][n] = wide(world.body[o].x);
    }
  }
};
}
