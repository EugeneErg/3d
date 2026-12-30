// Тело из блоков, каждый сам меняет форму: место и три оси, 12 чисел. Соседи держатся гранями, снаружи давит кто угодно.
// Прямой шаг по времени: на шаге 1 проверяем закон, а не скорость.
#pragma once
#include "../../core/include/stiff/polyhedron.hpp"
#include "law.hpp"
namespace law {
using stiff::Polyhedron; using stiff::Vec3;
inline V wide(Vec3 v) { return {v.x, v.y, v.z}; }

struct Block {
  Polyhedron shape;       // в покое, от своей середины
  V x, v, rest; M3 f = one(), df;  // место и скорость; место в покое; форма и её скорость
  D mass = 0, volume = 0; M3 lazy;  // обратный момент второго порядка, 1/(кг м²)
  V force; M3 pull;
  Inside in; D stored = 0;
  int group = 0;
};
// Точка на грани двух блоков. Держит, пока целa; потом слабеет, пока не истратит работу трещины; дальше только упирается и трётся.
struct Spot { int a, b; V at_a, at_b, normal; D area, firm, strength, worn = 0; V slid; };  // worn – наибольшее расхождение после надрыва, м; 0 – цела
struct Skin { int block; V at, normal; D area; V floor, ball; };  // floor и ball – насколько точка упруго сдвинута вдоль пола и вдоль шара, пока не заскользила
struct Ball { V x, v; D radius = 0.05, mass = 1; };

class Body {
 public:
  static constexpr int maxBlocks = 220, maxSpots = 9000, maxSkins = 9000;
  static constexpr D firmer = 8;  // во сколько раз связь граней жёстче самого блока: ошибка жёсткости тела 1/8. Точность, не вещество
  Matter m;
  Block block[maxBlocks]; int blocks = 0;
  Spot spot[maxSpots]; int spots = 0;
  Skin skin[maxSkins]; int skins = 0;
  Ball ball;
  D size = 0, dt = 0, time = 0, heat = 0, cracks = 0, rubbed = 0, calm = 0;

  void open(const Matter& matter, Vec3 half, D grain, unsigned dice) {
    m = matter; size = grain; blocks = spots = skins = 0; time = heat = cracks = rubbed = calm = 0;
    static Vec3 seed[maxBlocks];
    auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return stiff::real(dice & 0xffffff) / 16777216; };
    int seeds = 0;
    for (int missed = 0; missed < 4000 && seeds < maxBlocks;) {
      const Vec3 s = {(chance() * 2 - 1) * half.x, (chance() * 2 - 1) * half.y, (chance() * 2 - 1) * half.z};
      bool good = true;
      for (int a = 0; a < 3 && good; a++) good = stiff::abs(s[a]) < half[a] - grain * 0.3f;
      for (int o = 0; o < seeds && good; o++) good = dot(seed[o] - s, seed[o] - s) > grain * grain;
      if (good) seed[seeds++] = s, missed = 0; else missed++;
    }
    for (int k = 0; k < seeds; k++) {
      Polyhedron cell = Polyhedron::box(half);
      for (int o = 0; o < seeds; o++) if (o != k) { const Vec3 d = seed[o] - seed[k]; const stiff::real l = length(d); cell.cut(d * (1 / l), dot(d, (seed[o] + seed[k]) * 0.5f) / l, o, true); }
      add(cell, half.y);
    }
    for (int k = 0; k < blocks; k++) for (int q = 0; q < block[k].shape.faces; q++) sow(k, q, dice);
    pace();
  }
  D energy() const {
    D e = ball.mass * dot(ball.v, ball.v) / 2 + heat + cracks + rubbed + springs;
    for (int k = 0; k < blocks; k++) e += moving(block[k]) + block[k].stored * block[k].volume;
    return e;
  }
  D moving(const Block& b) const {  // энергия движения вместе с изменением формы
    const M3 heavy = inverse(b.lazy, det(b.lazy)), t = b.df * heavy;
    D e = b.mass * dot(b.v, b.v);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) e += t.a[i][j] * b.df.a[i][j];
    return e / 2;
  }
  V place(int k, V at) const { return block[k].x + block[k].f * at; }

  void step() {
    for (int k = 0; k < blocks; k++) {
      Block& b = block[k];
      const Reply r = ask(m, b.f, b.in);
      heat += r.lost * b.volume; b.stored = r.energy;
      const M3 p = r.stress * flip(inverse(b.f, det(b.f)));
      b.force = {0, -9.81 * b.mass, 0};
      for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) b.pull.a[i][j] = -p.a[i][j] * b.volume;
    }
    springs = 0;
    for (int k = 0; k < spots; k++) join(spot[k]);
    bool touched = false;
    for (int k = 0; k < skins; k++) touched |= press(skin[k].block, skin[k].at, skin[k].area, &skin[k]);
    for (int k = 0; k < spots; k++) if (dead(spot[k])) touched |= press(spot[k].a, spot[k].at_a, spot[k].area, nullptr), touched |= press(spot[k].b, spot[k].at_b, spot[k].area, nullptr);
    calm = touched ? 0 : calm + dt;
    for (int k = 0; k < blocks; k++) {
      Block& b = block[k];
      b.v += b.force * (dt / b.mass); b.x += b.v * dt;
      const M3 a = b.pull * b.lazy;
      for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) b.df.a[i][j] += a.a[i][j] * dt, b.f.a[i][j] += b.df.a[i][j] * dt;
    }
    ball.v.y -= 9.81 * dt; ball.x += ball.v * dt;
    time += dt;
  }
  // Удар кончился: каждый кусок летит и вертится целиком, дрожь внутри уже не считаем. Об пол и друг о друга здесь не стукаются – до этого шаг 1 не доходит.
  void drift(D by) {
    D share; pieces(share);
    for (int g = 0; g < blocks; g++) if (block[g].group == g) {
      D all = 0; V c, p, l; M3 i;
      for (int k = 0; k < blocks; k++) if (block[k].group == g) { const Block& b = block[k]; all += b.mass; c += b.x * b.mass; p += b.v * b.mass; }
      c = c * (1 / all); p = p * (1 / all);
      for (int k = 0; k < blocks; k++) if (block[k].group == g) {
        const Block& b = block[k]; const V r = b.x - c; const D own = b.mass * size * size / 6;
        l += cross(r, b.v - p) * b.mass + V{b.df.a[2][1] - b.df.a[1][2], b.df.a[0][2] - b.df.a[2][0], b.df.a[1][0] - b.df.a[0][1]} * (own / 2);
        const D rr = dot(r, r) * b.mass + own, q[3] = {r.x, r.y, r.z};
        for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) i.a[u][w] += (u == w ? rr : 0) - b.mass * q[u] * q[w];
      }
      const V turn = inverse(i, det(i)) * l;
      M3 spin; spin.a[0][1] = -turn.z; spin.a[0][2] = turn.y; spin.a[1][0] = turn.z; spin.a[1][2] = -turn.x; spin.a[2][0] = -turn.y; spin.a[2][1] = turn.x;
      for (int k = 0; k < blocks; k++) if (block[k].group == g) {
        Block& b = block[k];
        b.v = p + cross(turn, b.x - c); b.df = spin * b.f; b.x += b.v * by;
        for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) b.f.a[u][w] += b.df.a[u][w] * by;
      }
    }
    ball.v.y -= 9.81 * by; ball.x += ball.v * by; time += by;
  }
  bool dead(const Spot& s) const { return s.worn > 2 * m.price / s.strength; }
  // Куски – блоки, которые ещё держатся друг за друга. Возвращает их число; share – доля самого большого.
  int pieces(D& share) {
    for (int k = 0; k < blocks; k++) block[k].group = k;
    auto find = [&](int k) { while (block[k].group != k) k = block[k].group = block[block[k].group].group; return k; };
    for (int k = 0; k < spots; k++) if (!dead(spot[k])) block[find(spot[k].a)].group = find(spot[k].b);
    static D held[maxBlocks];
    int n = 0; D all = 0, top = 0;
    for (int k = 0; k < blocks; k++) held[k] = 0;
    for (int k = 0; k < blocks; k++) block[k].group = find(k), held[block[k].group] += block[k].volume, all += block[k].volume;
    for (int k = 0; k < blocks; k++) if (held[k] > 0) n++, top = most(top, held[k]);
    share = top / all;
    return n;
  }

 private:
  D springs = 0;
  void add(Polyhedron cell, stiff::real lift) {
    if (!cell.vertices || blocks >= maxBlocks) return;
    Block& b = block[blocks++];
    b = Block{};
    stiff::Moments all; all.add(cell);
    const Vec3 c = all.centre();
    cell.move(c * -1);
    b.shape = cell; b.volume = all.volume; b.mass = b.volume * m.density;
    b.x = b.rest = wide(c) + V{0, lift, 0};
    stiff::Moments own; own.add(cell);
    // Моменты инерции → моменты второго порядка: ∫xx = (Iyy + Izz – Ixx) / 2, ∫xy = –Ixy.
    M3 i;
    for (int a = 0; a < 3; a++) { const Vec3 e = {a == 0 ? 1.f : 0, a == 1 ? 1.f : 0, a == 2 ? 1.f : 0}, r = own.inertia() * e; i.a[0][a] = r.x; i.a[1][a] = r.y; i.a[2][a] = r.z; }
    const D half = (i.a[0][0] + i.a[1][1] + i.a[2][2]) / 2;
    M3 s;
    for (int a = 0; a < 3; a++) for (int c_ = 0; c_ < 3; c_++) s.a[a][c_] = ((a == c_ ? half : 0) - i.a[a][c_]) * m.density;
    b.lazy = inverse(s, det(s));
  }
  // Точки на грани: треугольники веером, крупные делятся.
  void sow(int k, int q, unsigned& dice) {
    const Polyhedron& s = block[k].shape;
    const stiff::Face& a = s.face[q];
    const int o = a.neighbour;
    if (o >= 0 && o < k) return;
    V mid; for (int c = 0; c < a.count; c++) mid += wide(s.vertex[s.loop[a.first + c]]) * (1. / a.count);
    D whole = 0; V n = wide(a.normal);
    for (int c = 0; c < a.count; c++) whole += len(cross(wide(s.vertex[s.loop[a.first + c]]) - mid, wide(s.vertex[s.loop[a.first + (c + 1) % a.count]]) - mid)) / 2;
    if (whole < 1e-8) return;
    dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5;
    const D reach = o >= 0 ? most(len(block[o].rest - block[k].rest), size / 2) : size, luck = power(-__builtin_log((D(dice & 0xffffff) + .5) / 16777216), 1 / m.spread) * power(1e-4 / (whole * reach), 1 / m.spread);
    for (int c = 0; c < a.count; c++) {
      const V u = wide(s.vertex[s.loop[a.first + c]]), w = wide(s.vertex[s.loop[a.first + (c + 1) % a.count]]);
      const D area = len(cross(u - mid, w - mid)) / 2;
      if (area < 1e-9 * 1) continue;
      auto put = [&](V p, D part) {
        if (o >= 0) { if (spots < maxSpots) spot[spots++] = {k, o, p, p + block[k].rest - block[o].rest, n, part, firmer * (m.bulk + 4 * m.shear / 3) / reach, m.tears * luck, 0, {}}; }
        else if (skins < maxSkins) skin[skins++] = {k, p, n, part};
      };
      // Наружу точек больше: ими чувствуем шар и пол.
      const int cuts = o >= 0 ? 1 : 1 + int(root(area) / (size * 0.3));
      for (int i = 0; i < cuts; i++) for (int j = 0; j < cuts - i; j++) {
        auto on = [&](D x, D y) { return mid + (u - mid) * (x / cuts) + (w - mid) * (y / cuts); };
        put(on(i + 1. / 3, j + 1. / 3), area / (cuts * cuts));
        if (j < cuts - i - 1) put(on(i + 2. / 3, j + 2. / 3), area / (cuts * cuts));
      }
    }
  }
  void push(int k, V at, V f) {
    Block& b = block[k];
    b.force += f;
    b.pull.a[0][0] += f.x * at.x; b.pull.a[0][1] += f.x * at.y; b.pull.a[0][2] += f.x * at.z;
    b.pull.a[1][0] += f.y * at.x; b.pull.a[1][1] += f.y * at.y; b.pull.a[1][2] += f.y * at.z;
    b.pull.a[2][0] += f.z * at.x; b.pull.a[2][1] += f.z * at.y; b.pull.a[2][2] += f.z * at.z;
  }
  V speed(int k, V at) const { return block[k].v + block[k].df * at; }
  void join(Spot& s) {
    const Block &a = block[s.a], &b = block[s.b];
    const V gap = place(s.b, s.at_b) - place(s.a, s.at_a);
    const M3 back = flip(inverse(a.f, det(a.f)));
    V n = back * s.normal; n = n * (1 / len(n));
    const D open = dot(gap, n);
    const V side = gap - n * open;
    V pull;
    if (!dead(s)) {
      const D slide = len(side), t = s.firm * open, q = s.firm * slide;
      const D strain = t > 0 ? t / 2 + root(t * t / 4 + q * q) : 0;  // наибольшее растяжение на грани
      const D wide_ = root(most(open, 0) * most(open, 0) + slide * slide), first = s.strength / s.firm, last = 2 * m.price / s.strength;
      if (s.worn == 0 && strain > s.strength) s.worn = most(wide_, first);
      D left = 1;
      if (s.worn > 0) {
        if (wide_ > s.worn) { const D was = s.worn; s.worn = wide_; cracks += s.area * s.strength / 2 * (least(s.worn, last) - least(was, last)); }
        left = most(0, first / s.worn * (last - s.worn) / most(last - first, 1e-12));  // сила падает с расхождением до нуля; площадь под ней – работа трещины
        left = least(left, 1);
      }
      pull = side * (s.firm * left) + n * (open * s.firm * (open > 0 ? left : 1));
      springs += s.area * s.firm / 2 * (slide * slide * left + open * open * (open > 0 ? left : 1));
      s.slid = side;
    } else if (open < 0) {
      V stretch = side - s.slid;
      const D q = s.firm * len(stretch), limit = m.rubs * s.firm * -open;
      if (q > limit) { const D keep = limit / q; rubbed += s.area * limit * len(stretch) * (1 - keep); s.slid = side - stretch * keep; stretch = stretch * keep; }
      pull = stretch * s.firm + n * (open * s.firm);
      springs += s.area * s.firm / 2 * (dot(stretch, stretch) + open * open);
    } else { s.slid = side; return; }
    push(s.a, s.at_a, pull * s.area); push(s.b, s.at_b, pull * -s.area);
  }
  // Трение – упругий сдвиг вдоль опоры, который не даёт больше, чем rubs · давление (Coulomb).
  V hang(V& bent, V n, V v, D firm, D squeeze) {
    bent += (v - n * dot(v, n)) * dt;
    bent -= n * dot(bent, n);
    const D far = len(bent), limit = m.rubs * squeeze / firm;
    if (far > limit) { rubbed += firm * limit * (far - limit); bent = bent * (limit / far); }
    springs += firm * dot(bent, bent) / 2;
    return bent * -firm;
  }
  // Шар и пол. Возвращает, касается ли шар. Без skin точка не трётся: стенки трещин о шар и пол пока скользят свободно.
  bool press(int k, V at, D area, Skin* skin) {
    const V x = place(k, at), d = x - ball.x;
    const D firm = (m.bulk + 4 * m.shear / 3) * firmer / size * area;
    if (x.y < 0) {
      V f = {0, firm * -x.y, 0};
      springs += f.y * -x.y / 2;
      if (skin) f += hang(skin->floor, {0, 1, 0}, speed(k, at), firm, f.y);
      push(k, at, f);
    } else if (skin) skin->floor = {};
    const D l = len(d);
    if (l >= ball.radius) { if (skin) skin->ball = {}; return false; }
    const V n = d * (1 / l);
    const D f = firm * (ball.radius - l);
    V all = n * f;
    springs += f * (ball.radius - l) / 2;
    if (skin) all += hang(skin->ball, n, speed(k, at) - ball.v, firm, f);
    push(k, at, all);
    ball.v -= all * (dt / ball.mass);
    return true;
  }
  // Шаг: быстрее самого быстрого дрожания блока.
  void pace() {
    static D shake[maxBlocks];
    auto lever = [&](int k, V at) { const V t = block[k].lazy * at; return 1 / block[k].mass + dot(t, at); };
    for (int k = 0; k < blocks; k++) { const M3& l = block[k].lazy; shake[k] = 2 * (m.bulk + 4 * m.shear / 3) * block[k].volume * (l.a[0][0] + l.a[1][1] + l.a[2][2]); }
    for (int k = 0; k < spots; k++) { const Spot& s = spot[k]; const D w = 2 * s.firm * s.area; shake[s.a] += w * lever(s.a, s.at_a); shake[s.b] += w * lever(s.b, s.at_b); }
    for (int k = 0; k < skins; k++) shake[skin[k].block] += 2 * (m.bulk + 4 * m.shear / 3) * firmer / size * skin[k].area * lever(skin[k].block, skin[k].at);
    D worst = 0;
    for (int k = 0; k < blocks; k++) worst = most(worst, shake[k]);
    dt = 1.2 / root(worst);
  }
};
}
