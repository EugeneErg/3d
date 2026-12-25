// Masses without a floor: everything pulls everything with one constant, and loose matter gathers.
#pragma once

namespace stiff {

// Grains of loose matter in flight.
inline bool World::speck(const Body& b) const { return attraction > 0 && b.ball && b.mantle < 0 && !b.fixed && b.radius < real(0.012) && b.stuff == loose; }

// The pull of all masses on all: near ones by themselves, crowds of far grains as one mass in their middle.
inline void World::attract(real dt) {
  if (attraction <= 0) return;
  constexpr int side = 20;
  static struct Crowd { Vec3 middle, pull; real mass; int first; } crowd[side * side * side];
  static int next[maxBodies], used[side * side * side], major[maxBodies];
  int crowds = 0, majors = 0;
  static bool clean = false;
  if (!clean) { for (Crowd& c : crowd) c.first = -1; clean = true; }
  const real box = max(size.x, max(size.y, size.z)) * real(1.6) / side;
  const Vec3 low = size * real(0.5) - Vec3{1, 1, 1} * (box * side / 2);
  auto index = [&](Vec3 x) { const Vec3 q = (x - low) * (1 / box); return int(clamp(q.x, 0, side - real(0.5))) + side * (int(clamp(q.y, 0, side - real(0.5))) + side * int(clamp(q.z, 0, side - real(0.5)))); };
  for (int i = 0; i < bodies; i++) {
    const Body& b = body[i];
    if (!b.alive) continue;
    if (!speck(b)) { major[majors++] = i; continue; }
    const int e = index(b.x);
    Crowd& c = crowd[e];
    if (c.first < 0) used[crowds++] = e, c.middle = {}, c.mass = 0;
    const real m = 1 / b.inverseMass;
    c.middle += b.x * m; c.mass += m;
    next[i] = c.first; c.first = i;
  }
  for (int k = 0; k < crowds; k++) { Crowd& c = crowd[used[k]]; c.middle = c.middle * (1 / c.mass); }
  auto pull = [&](Vec3 d, real m, real near) { const real r = max(length(d), near); return d * (attraction * m / (r * r * r)); };
  // A fixed ball stands for the mass that the scene has given as a source of gravity; only what has fallen on it is new.
  auto weight = [&](int i) { const Body& b = body[i]; return (b.fixed ? real(0) : 1 / b.inverseMass) + (b.fixed && b.mantle >= 0 ? mantle[b.mantle].density * mantle[b.mantle].volume() : real(0)); };
  // Inside each other two bodies do not pull harder than when they touch; the bound is one for both, or the pair would drive itself.
  auto wide = [&](int i) { return body[i].mantle >= 0 ? mantle[body[i].mantle].top : body[i].radius; };
  static real mass[maxBodies];
  for (int k = 0; k < majors; k++) mass[k] = weight(major[k]);
  for (int k = 0; k < crowds; k++) {
    const int e = used[k], x = e % side, y = e / side % side, z = e / side / side;
    Crowd& c = crowd[e];
    c.pull = {};
    static int close[27];
    int closes = 0;
    for (int o = 0; o < crowds; o++) {
      const int u = used[o], p = u % side - x, q = u / side % side - y, s = u / side / side - z;
      if (p * p < 2 && q * q < 2 && s * s < 2) { close[closes++] = u; continue; }
      c.pull += pull(crowd[u].middle - c.middle, crowd[u].mass, real(0.02));
    }
    for (int i = c.first; i >= 0; i = next[i]) {
      Vec3 a = c.pull;
      for (int o = 0; o < closes; o++) for (int j = crowd[close[o]].first; j >= 0; j = next[j]) if (j != i) a += pull(body[j].x - body[i].x, 1 / body[j].inverseMass, body[i].radius + body[j].radius);
      for (int o = 0; o < majors; o++) if (mass[o] > 0) a += pull(body[major[o]].x - body[i].x, mass[o], wide(major[o]) + real(0.01));
      body[i].v += a * dt;
    }
  }
  for (int k = 0; k < majors; k++) {
    Body& b = body[major[k]];
    if (b.fixed) continue;
    Vec3 a;
    const real own = wide(major[k]);
    for (int o = 0; o < crowds; o++) a += pull(crowd[used[o]].middle - b.x, crowd[used[o]].mass, own + real(0.01));
    for (int o = 0; o < majors; o++) if (o != k && mass[o] > 0) a += pull(body[major[o]].x - b.x, mass[o], own + wide(major[o]));
    b.v += a * dt;
  }
  for (int k = 0; k < crowds; k++) crowd[used[k]].first = -1;
}

inline int World::cover(int i, int stuff_) {  // loose matter begins to lie around a ball
  int m = 0;
  while (m < maxMantles && mantle[m].body >= 0) m++;
  if (m == maxMantles) return -1;
  mantle[m].open(i, stuff_, body[i].radius, stuff[stuff_].friction, stuff[stuff_].density);
  body[i].mantle = m;
  bare[m] = body[i].inverseMass > 0 ? 1 / body[i].inverseMass : real(0);
  return m;
}
// Mass and inertia of a ball with all that lies on it. That its centre of mass is a little off the core is left out.
inline void World::reckon(int m) {
  const Mantle& o = mantle[m];
  Body& b = body[o.body];
  if (b.fixed) return;
  real mass = bare[m];
  Sym3 whole = Sym3::identity(real(0.4) * bare[m] * o.core * o.core);
  const real inner = Mantle::cube(o.core) * o.core * o.core;
  for (int e = 0; e < Mantle::cells; e++) {
    const real r = o.high[e], w = Mantle::net.solid[e] * o.density;
    mass += w * (Mantle::cube(r) - Mantle::cube(o.core)) / 3;
    const real j = w * (Mantle::cube(r) * r * r - inner) / 5;
    const Vec3 d = Mantle::net.way[e];
    whole.xx += j * (1 - d.x * d.x); whole.yy += j * (1 - d.y * d.y); whole.zz += j * (1 - d.z * d.z);
    whole.xy -= j * d.x * d.y; whole.xz -= j * d.x * d.z; whole.yz -= j * d.y * d.z;
  }
  b.inverseMass = 1 / mass;
  // Balls are turned by one number in the solver.
  b.localInverse = b.inverseInertia = Sym3::identity(3 / whole.trace());
}

inline void World::gather(real dt) {
  if (attraction <= 0) return;
  bool changed[maxMantles] = {}, gained[maxMantles] = {};
  Vec3 turn[maxMantles];  // spin brought by what has come down
  int flying = 0;
  // 1. A grain that has come down slowly stays; a fast one jumps on with what loose ground gives back.
  for (int i = 0; i < bodies; i++) {
    Body& b = body[i];
    if (!b.alive || !speck(b)) continue;
    flying++;
    for (int m = 0; m < maxMantles; m++) {
      Mantle& o = mantle[m];
      if (o.body < 0) continue;
      Body& c = body[o.body];
      const Vec3 d = b.x - c.x;
      const real far2 = dot(d, d);
      if (far2 > (o.top + b.radius + real(0.003)) * (o.top + b.radius + real(0.003))) continue;
      const real far = sqrt(far2);
      const Mat3 r = c.q.matrix();
      const Vec3 way = back(r, d) * (1 / max(far, real(1e-6)));
      const real over = far - b.radius - o.at(way);
      if (over > real(0.002)) continue;
      const Vec3 n = r * o.normal(way), u = b.v - c.at(d);
      const real into = dot(u, n);
      const Vec3 along = u - n * into;
      if (length(along) < real(0.8) && into > -3) {
        const real mass = 1 / b.inverseMass;
        o.add(way, volumeOf(i) / Mantle::packed, 2 * b.radius);
        if (!c.fixed) {  // hundreds may come in one step: each meets a body already heavier by those before it
          c.inverseMass = 1 / (1 / c.inverseMass + mass);
          c.v += u * (mass * c.inverseMass); turn[m] += cross(d, (b.v - c.v) * mass); c.calm = 0;
        }
        changed[m] = gained[m] = true;
        b.alive = false;
        break;
      }
      if (over < 0) b.x = b.x + n * -over;
      b.v = c.at(d) + along * real(0.6) + n * max(-into * real(0.15), 0);
    }
  }
  // A heap that comes down on a large bare ball begins to cover it.
  for (int m = 0; m < maxMantles; m++) if (mantle[m].body >= 0) for (int i = 0; i < bodies; i++)
    if (body[i].alive && body[i].ball && body[i].mantle < 0 && volumeOf(i) >= real(1e-3) && length(body[i].x - body[mantle[m].body].x) < body[i].radius + mantle[m].top) cover(i, mantle[m].stuff);
  // 2. Two heaps that meet: the smaller goes over to the larger, layer by layer, as deep as it has sunk into it.
  for (int m = 0; m < maxMantles; m++) for (int k = 0; k < maxMantles; k++) {
    Mantle &big = mantle[m], &small = mantle[k];
    if (m == k || big.body < 0 || small.body < 0 || big.volume() + big.core * big.core * big.core * 4 <= small.volume() + small.core * small.core * small.core * 4) continue;
    Body &a = body[big.body], &b = body[small.body];
    const Vec3 d = b.x - a.x;
    if (length(d) > big.top + small.top) continue;
    const Mat3 ra = a.q.matrix(), rb = b.q.matrix();
    const Vec3 u = b.v - a.at(d);
    const bool sunk = length(d) < big.at(back(ra, d)) + small.core;
    real moved = 0;
    for (int e = 0; e < Mantle::cells; e++) {
      const Vec3 way = rb * Mantle::net.way[e];
      real keep = small.high[e];
      const Vec3 end = back(ra, d + way * keep);
      const real deep = big.at(end) - length(end);
      if (!sunk && deep <= 0) continue;
      const real was = keep;
      keep = sunk ? small.core : max(keep - deep, small.core);
      const real v = Mantle::net.solid[e] * (Mantle::cube(was) - Mantle::cube(keep)) / 3;
      if (v <= 0) continue;
      moved += v;
      small.high[e] = keep;
      const int to = Mantle::cellAt(back(ra, d + way * ((was + keep) / 2)));
      big.high[to] = Mantle::root(Mantle::cube(big.high[to]) + 3 * v / Mantle::net.solid[to]);
    }
    if (moved <= 0 && !sunk) continue;
    big.restless = small.restless = true;
    changed[m] = gained[m] = changed[k] = true;
    if (!a.fixed) {
      const real mass = moved * small.density;
      a.inverseMass = 1 / (1 / a.inverseMass + mass);
      a.v += u * (mass * a.inverseMass); turn[m] += cross(d, (b.v - a.v) * mass); a.calm = 0;
    }
    const real fast = length(u);
    if (fast > 1) {  // a part of what has been struck out flies
      const Vec3 n = ra * big.normal(back(ra, d) * (1 / max(length(d), real(1e-6))));
      const real grain_ = real(0.009), one_ = real(4.18879) * grain_ * grain_ * grain_;
      for (int q = 0; q < int(min(moved * real(0.1) / one_, 30)); q++) {
        const Vec3 any = {uniform() * 2 - 1, uniform() * 2 - 1, uniform() * 2 - 1}, side = any - n * dot(any, n);
        const int g = addBall(small.stuff, a.x + d - n * small.core + side * small.top + n * real(0.03), grain_, a.at(d) + (n * (real(0.3) + uniform() * real(0.5)) + side * real(0.5)) * fast);
        if (g < 0) break;
        const int from = Mantle::cellAt(back(ra, d));
        for (real need = one_ / Mantle::packed, t = 0; need > 0 && t < 1; t = 1) { const real has = Mantle::net.solid[from] * (Mantle::cube(big.high[from]) - Mantle::cube(big.core)) / 3; if (has < need) { body[g].alive = false; break; } big.high[from] = Mantle::root(Mantle::cube(big.high[from]) - 3 * need / Mantle::net.solid[from]); }
      }
    }
    if (sunk) { b.mantle = -1; b.inverseMass = 1 / max(bare[k], real(1e-6)); small.body = -1; changed[k] = false; }
  }
  // 3. Things that have sunk in push sand aside.
  for (int m = 0; m < maxMantles; m++) if (mantle[m].body >= 0) for (int i = 0; i < bodies; i++) {
    Mantle& o = mantle[m];
    const Body &b = body[i], &c = body[o.body];
    if (!b.alive || !b.ball || i == o.body || b.mantle >= 0 || speck(b)) continue;
    const Vec3 d = back(c.q.matrix(), b.x - c.x);
    const real far = length(d);
    if (far - b.radius > o.top) continue;
    real moved = 0;
    for (int e = 0; e < Mantle::cells; e++) {
      const real along = dot(d, Mantle::net.way[e]), half = b.radius * b.radius - (far * far - along * along);
      if (along <= 0 || half <= 0) continue;
      const real low = max(along - sqrt(half), o.core);
      if (low >= o.high[e] - real(0.0003) || along + sqrt(half) < o.high[e]) continue;
      moved += Mantle::net.solid[e] * (Mantle::cube(o.high[e]) - Mantle::cube(low)) / 3;
      o.high[e] = low;
    }
    if (moved <= 0) continue;
    changed[m] = true;
    const real reach = b.radius * real(1.7) + real(0.02);
    real all = 0;
    bool lost_ = false;  // no rim to put it on: a ball larger than the heap; then it goes all around
    for (int pass = 0; pass < 2; pass++) { if (pass && all < real(1e-3)) { all = 0; if (lost_) break; lost_ = true; pass = 0; } for (int e = 0; e < Mantle::cells; e++) {
      const real along = dot(d, Mantle::net.way[e]), off = sqrt(max(far * far - along * along, 0));
      if (!lost_ && (along <= 0 || off < b.radius || off > reach)) continue;
      if (!pass) all += Mantle::net.solid[e]; else o.high[e] = Mantle::root(Mantle::cube(o.high[e]) + 3 * moved / all);
    } }
    o.restless = true;
  }
  // 4. New heaps: on a large ball where a grain touches it, and in the thick of a cloud that has drawn together.
  if (flying && ++looked % 5 == 0) {
    for (int i = 0; i < bodies; i++) {
      const Body& b = body[i];
      if (!b.alive || !b.ball || b.mantle >= 0 || volumeOf(i) < real(1e-3)) continue;
      for (int g = 0; g < bodies; g++) if (body[g].alive && speck(body[g]) && length(body[g].x - b.x) < b.radius + body[g].radius + real(0.003)) { cover(i, body[g].stuff); break; }
    }
    int best = -1, most = 30;
    for (int k = 0; k < 60; k++) {  // looks at a few grains: how many slow neighbours has it?
      const int i = int(uniform() * real(bodies));
      if (i >= bodies || !body[i].alive || !speck(body[i])) continue;
      int near = 0;
      for (int g = 0; g < bodies; g++) if (body[g].alive && speck(body[g]) && length(body[g].x - body[i].x) < real(0.045) && length(body[g].v - body[i].v) < real(0.5)) near++;
      if (near > most) most = near, best = i;
    }
    if (best >= 0) {
      bool free_ = true;
      for (const Mantle& o : mantle) if (o.body >= 0 && length(body[o.body].x - body[best].x) < o.top + real(0.15)) free_ = false;
      if (free_) cover(best, body[best].stuff);
    }
  }
  for (int m = 0; m < maxMantles; m++) if (mantle[m].body >= 0) {
    mantle[m].slide(dt);
    if (!changed[m]) continue;
    Body& b = body[mantle[m].body];
    const real before = b.inverseInertia.xx > 0 ? 1 / b.inverseInertia.xx : real(0);
    reckon(m);
    if (gained[m] && !b.fixed) b.w = (b.w * before + turn[m]) * b.inverseInertia.xx;
  }
}

// Bodies stand on such a heap as on any loose ground.
inline void World::mantleContacts(real dt) {
  if (attraction <= 0) return;
  for (int m = 0; m < maxMantles; m++) {
    const Mantle& o = mantle[m];
    if (o.body < 0) continue;
    const int j = o.body;
    const Body& c = body[j];
    const Mat3 r = c.q.matrix();
    for (int i = 0; i < bodies; i++) {
      const Body& b = body[i];
      if (!b.alive || i == j || b.mantle >= 0 || speck(b) || resting(b) || length(b.x - c.x) > o.top + b.radius + real(0.01) + length(b.v - c.v) * dt) continue;
      const real g = length(gravity.at(b.x)) + attraction * o.density * o.volume() / max(dot(b.x - c.x, b.x - c.x), real(1e-4));
      const real sine = o.slope / sqrt(1 + o.slope * o.slope), nq = exp(real(3.1416) * o.slope) * (1 + sine) / (1 - sine), ny = 2 * (nq + 1) * o.slope;
      soles(i, [&](Vec3 x, Vec3 n, real area, int feature) {
        const Vec3 d = x - c.x, way = back(r, d) * (1 / max(length(d), real(1e-6)));
        const real over = length(d) - o.at(way), fast = max(dot(b.at(x - b.x) - c.at(d), n), 0);
        const Vec3 up = d * (1 / max(length(d), real(1e-6)));
        if (over > real(0.0015) + fast * dt || dot(n, up) > real(0.3)) return;
        const int had = contacts;
        touch(i, j, 1 << 20 | feature, x, n * -1, max(over, 0));
        if (contacts == had) return;
        Contact& k = contact[had];
        k.most = (o.density * g * (nq * max(-over, 0) + ny * sqrt(area)) + o.density * fast * fast) * area * dt / real(substeps);
        if (length(b.v - c.v) > real(0.25)) k.normalPush = 0, k.tangentPush = k.spinPush = {};
        k.normalPush = min(k.normalPush, k.most);
        k.friction = min(sqrt(stuff[b.stuff].friction * o.slope), o.slope);
        k.bounce = 0;
        k.rolling = b.ball ? real(0.25) * b.radius : real(0);
        k.round = false;
      });
    }
  }
}

}  // namespace stiff
