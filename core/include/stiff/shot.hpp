// What flies faster than its own size in a small step is followed along its whole way at once. In matter it is slowed by
// Poncelet's law, area * (hardness + density v^2 / 2), one for steel, wood, ice, sand and stone; what is left of the struck body follows from
// what that force does to it.
#pragma once

namespace stiff {

// --- thin sheets ---------------------------------------------------------------------------------------------------
inline int World::addSheet(int material, Vec3 at, Vec3 h, bool fixed) {
  const int i = newBody();
  if (i < 0 || sheets >= maxSheets) return -1;
  Sheet& s = sheet[sheets];
  const int n = h.x <= h.y && h.x <= h.z ? 0 : h.y <= h.z ? 1 : 2, u = (n + 1) % 3, v = (n + 2) % 3;
  s.origin = {};
  s.frame = {};
  s.frame.column[0][u] = s.frame.column[1][v] = s.frame.column[2][n] = 1;
  s.half = h[n];
  s.open(h[u], h[v]);
  s.learn();
  s.body = i;
  Body& b = body[i];
  b.x = at; b.stuff = material; b.fixed = fixed; b.sheet = sheets++;
  slabs(s);
  return i;
}
// Makes the slabs of a sheet anew from its net.
inline void World::slabs(Sheet& s) {
  Body& b = body[s.body];
  for (int p = b.piece; p >= 0;) { const int next = piece[p].next; freePiece(p); p = next; }
  b.piece = -1;
  const Vec3 across = s.frame.column[2];
  for (int t = 0; t < s.tris; t++) {
    const int p = s.tri[t].piece = newPiece();
    if (p < 0) { s.tris = t; break; }
    piece[p].body = s.body;
    piece[p].next = b.piece;
    piece[p].shift = s.origin * -1;
    b.piece = p;
    Polyhedron& o = piece[p].shape;
    o = Polyhedron{};
    const int n[3] = {s.tri[t].a, s.tri[t].b, s.tri[t].c};
    for (int k = 0; k < 6; k++) o.vertex[k] = s.at(n[k % 3]) + across * (k < 3 ? s.half : -s.half);
    o.vertices = 6;
    auto face = [&](Vec3 normal, int neighbour, int count, const int* ring) {
      Face& f = o.face[o.faces++];
      f.normal = normal; f.distance = dot(normal, o.vertex[ring[0]]); f.neighbour = neighbour;
      f.first = short(o.loops); f.count = short(count);
      for (int k = 0; k < count; k++) o.loop[o.loops++] = (unsigned char)ring[k];
    };
    Vec3 up = Polyhedron::unit(cross(o.vertex[1] - o.vertex[0], o.vertex[2] - o.vertex[0]));
    if (dot(up, across) < 0) up = up * -1;
    const int top[3] = {0, 1, 2}, low[3] = {3, 4, 5};
    face(up, -1, 3, top); face(up * -1, -1, 3, low);
    const Vec3 middle = (o.vertex[0] + o.vertex[1] + o.vertex[2]) * (real(1) / 3);
    for (int k = 0; k < 3; k++) {
      const int j = (k + 1) % 3, ring[4] = {k, j, j + 3, k + 3};
      Vec3 out = Polyhedron::unit(cross(o.vertex[j] - o.vertex[k], across));
      if (dot(out, o.vertex[k] - middle) < 0) out = out * -1;
      face(out, s.across(t, n[k], n[j]), 4, ring);  // a triangle for now, its slab below
    }
  }
  for (int t = 0; t < s.tris; t++) {
    const int p = s.tri[t].piece;
    for (int f = 2; f < 5; f++) {
      Face& a = piece[p].shape.face[f];
      const int o = a.neighbour;
      if (o >= s.tris) a.neighbour = -1;
      if (o < 0 || o >= s.tris) continue;
      a.neighbour = s.tri[o].piece;
      real area;
      const Vec3 c = piece[p].shape.middle(a, area);
      if (o > t && bonds < maxBonds) bond[bonds++] = {p, a.neighbour, c, a.normal, area, a.distance};
    }
  }
  weigh(s.body);
  b.calm = 0;
}

// Holes in a row cut a sheet in two: what no longer hangs on the largest part goes its own way.
inline void World::fallApart(int k) {
  static short group[Sheet::maxTris];
  const int many = sheet[k].groups(group);
  if (many < 2) return;
  static real area[Sheet::maxTris];
  for (int g = 0; g < many; g++) area[g] = 0;
  for (int t = 0; t < sheet[k].tris; t++) area[group[t]] += sheet[k].area(t);
  int largest = 0;
  for (int g = 1; g < many; g++) if (area[g] > area[largest]) largest = g;
  const Sheet whole = sheet[k];
  const Body was = body[whole.body];
  for (int g = 0; g < many; g++) {
    if (g == largest) continue;
    const real volume = area[g] * 2 * whole.half;
    const int i = area[g] > real(4e-4) && sheets < maxSheets ? newBody() : -1;
    if (i < 0) {  // a scrap
      Vec3 at;
      real sum = 0;
      for (int t = 0; t < whole.tris; t++) if (group[t] == g) at += whole.at(whole.tri[t].a), sum += 1;
      const Vec3 where = was.x + was.q.matrix() * (at * (1 / sum));
      const int b = addBall(was.stuff, where, real(0.62035) * exp(log(volume) / 3), was.at(where - was.x));
      if (b >= 0) body[b].temperature = was.temperature, body[b].angular = true;
      continue;
    }
    Sheet& s = sheet[sheets];
    s = whole;
    s.tris = 0;
    for (int t = 0; t < whole.tris; t++) if (group[t] == g) { s.tri[s.tris] = whole.tri[t]; s.tri[s.tris++].piece = -1; }
    s.tidy();
    s.body = i;
    body[i] = was;
    body[i].fixed = false;
    body[i].piece = -1;
    body[i].sheet = sheets++;
    slabs(s);
  }
  Sheet& s = sheet[k];
  int left = 0;
  for (int t = 0; t < s.tris; t++) if (group[t] == largest) s.tri[left++] = s.tri[t];
  s.tris = left;
  s.tidy();
  slabs(s);
  broken++;
}

// --- cutting a shape out of matter ------------------------------------------------------------------------------------
// Takes a convex shape, given by planes in the frame of the body, out of all its pieces. Returns the volume taken.
inline real World::carve(int i, const Vec3* normal, const real* distance, int planes) {
  static int own[maxPieces];
  int n = 0;
  real taken = 0;
  for (int p = body[i].piece; p >= 0; p = piece[p].next) own[n++] = p;
  for (int q = 0; q < n; q++) {
    const int p = own[q];
    Polyhedron rest = piece[p].shape;
    for (int k = 0; k < planes && rest.faces; k++) rest.cut(normal[k], distance[k], -1, true);
    if (!rest.faces) continue;
    Moments gone;
    gone.add(rest);
    if (gone.volume < real(1e-10) || !spare(16)) continue;
    int child[16], cut_[16], children = 0;
    static Polyhedron part[16];
    rest = piece[p].shape;
    for (int k = 0; k < planes && children < 16; k++) {
      Polyhedron& out = part[children];
      out = rest;
      if (out.cut(normal[k] * -1, -distance[k], -1, true) && out.faces) {
        Moments m;
        m.add(out);
        if (m.volume > real(1e-9)) cut_[children++] = k; else taken += m.volume;
      }
      if (!rest.cut(normal[k], distance[k], -1, true)) break;
    }
    // ties to the pieces around are handed over to the parts
    static Bond kept[64];
    int ties = 0;
    for (int k = 0; k < bonds;) if ((bond[k].a == p || bond[k].b == p) && ties < 64) { kept[ties++] = bond[k]; bond[k] = bond[--bonds]; } else k++;
    for (int c = 0; c < children; c++) {
      child[c] = c ? newPiece() : p;
      if (child[c] < 0) { children = c; break; }
      Piece& o = piece[child[c]];
      if (c) { o.body = i; o.next = body[i].piece; body[i].piece = child[c]; o.shift = piece[p].shift; o.skin = piece[p].skin; o.burnt = piece[p].burnt; o.damp = piece[p].damp; o.shrunk = piece[p].shrunk; o.shed = piece[p].shed; }
      o.shape = part[c];
      Moments m;
      m.add(o.shape);
      o.whole = o.volume = m.volume; o.centre = m.centre();
    }
    if (!children) { unlink(p); continue; }
    taken += gone.volume;
    for (int c = 0; c < children; c++) {
      Polyhedron& s = piece[child[c]].shape;
      for (int f = 0; f < s.faces; f++) {
        Face& a = s.face[f];
        real area;
        const Vec3 at = s.middle(a, area);
        if (area < real(1e-8) || bonds >= maxBonds) continue;
        for (int o = 0; o < c; o++)  // the side a later part shares with an earlier one
          if (a.neighbour < 0 && dot(a.normal, normal[cut_[o]]) > real(0.99999) && abs(a.distance - distance[cut_[o]]) < real(1e-5)) { a.neighbour = child[o]; bond[bonds++] = {child[c], child[o], at, a.normal, area, a.distance}; break; }
        for (int t = 0; t < ties && bonds < maxBonds; t++) {
          const real side = dot(a.normal, kept[t].normal);
          if (abs(side) < real(0.9995) || abs(a.distance - side * kept[t].distance) > real(2e-4)) continue;
          Bond b = kept[t];
          b.area = shared(s, a, piece[b.a == p ? b.b : b.a].shape, b.centre);
          if (b.area < real(1e-7)) continue;
          (b.a == p ? b.a : b.b) = child[c];
          bond[bonds++] = b;
        }
      }
    }
  }
  return taken;
}
// The part of a face that another piece touches from the other side: its area and middle.
inline real World::shared(const Polyhedron& s, const Face& a, const Polyhedron& other, Vec3& centre) {
  Vec3 ring[Polyhedron::maxVertices * 2], next[Polyhedron::maxVertices * 2];
  int n = 0;
  for (int k = 0; k < a.count; k++) ring[n++] = s.vertex[s.loop[a.first + k]];
  for (int f = 0; f < other.faces && n > 2; f++) {
    const Face& w = other.face[f];
    if (abs(dot(w.normal, a.normal)) > real(0.999)) continue;
    int m = 0;
    for (int k = 0; k < n && m + 2 < Polyhedron::maxVertices * 2; k++) {
      const Vec3 p = ring[k], q = ring[(k + 1) % n];
      const real u = dot(w.normal, p) - w.distance, v = dot(w.normal, q) - w.distance;
      if (u <= 0) next[m++] = p;
      if ((u <= 0) != (v <= 0)) next[m++] = p + (q - p) * (u / (u - v));
    }
    n = m;
    for (int k = 0; k < n; k++) ring[k] = next[k];
  }
  real area = 0;
  Vec3 sum;
  for (int k = 1; k + 1 < n; k++) { const real t = length(cross(ring[k] - ring[0], ring[k + 1] - ring[0])) / 2; area += t; sum += (ring[0] + ring[k] + ring[k + 1]) * (t / 3); }
  if (area > 0) centre = sum * (1 / area);
  return area;
}
// Pressed harder than this, matter gives way at that spot.
inline real World::hardnessOf(int s, real temperature, real rate) const {
  const Stuff& m = stuff[s];
  return m.hardness < real(1e29) ? m.hardness : m.yield < real(1e29) ? 3 * m.flow(temperature, rate) : 3 * min(m.tensile, real(1e9));
}
inline void World::unlink(int p) {
  int* at = &body[piece[p].body].piece;
  while (*at >= 0 && *at != p) at = &piece[*at].next;
  if (*at == p) *at = piece[p].next;
  freePiece(p);
}
// A round hole from a place along a direction, narrowing to `end` of its width; both in the frame of the body.
inline real World::drill(int i, Vec3 from, Vec3 way, real radius, real deep, real end) {
  constexpr int sides = 8;
  Vec3 n[sides + 2];
  real d[sides + 2];
  const Vec3 u = Polyhedron::unit(cross(way, abs(way.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), v = cross(way, u);
  n[0] = way; d[0] = dot(way, from) + deep;
  n[1] = way * -1; d[1] = -dot(way, from) + real(0.02);
  const real slope = radius * (1 - end) / deep;
  for (int k = 0; k < sides; k++) {
    const real a = (k + real(0.13)) * real(6.2831853) / sides;
    const Vec3 out = u * cosine(a) + v * cosine(a - real(1.5707963));
    n[k + 2] = Polyhedron::unit(out + way * slope);
    d[k + 2] = dot(n[k + 2], from + out * radius);
  }
  return carve(i, n, d, sides + 2);
}

// --- flight ---------------------------------------------------------------------------------------------------------
inline void World::spray(int stuff_, Vec3 at, Vec3 way, real speed, real volume, real temperature, Vec3 own) {
  if (volume < real(1e-9)) return;
  const int bits = int(clamp(volume / real(2e-7), 3, 10));
  for (int k = 0; k < bits; k++) {
    const Vec3 any = {uniform() * 2 - 1, uniform() * 2 - 1, uniform() * 2 - 1};
    const int g = addBall(stuff_, at + any * real(0.006), real(0.62035) * exp(log(volume / bits) / 3), own + (way * (real(0.4) + uniform()) + any * real(0.5)) * speed);
    if (g < 0) return;
    body[g].temperature = temperature; body[g].angular = true;
  }
}
// Where a straight way through a body begins and ends, in its own frame; without gaps wider than a millimetre.
inline bool World::chord(int j, Vec3 x, Vec3 way, real far, real& in, real& out) const {
  const Body& b = body[j];
  if (b.lump >= 0) {
    const Lump& l = frozen.lump[b.lump];
    const real step = l.h / 3;
    in = -1;
    const real near = max(-dot(x, way) - b.radius, 0);
    for (real t = near; t < near + 2 * b.radius + step; t += step) {
      const bool full = frozen.full(l, x + way * t) >= real(0.5);
      if (in < 0) { if (t > far) return false; if (full) in = out = t; } else if (full) out = t; else if (t - out > step * 2) break;
    }
    return in >= 0;
  }
  static real from[maxPieces], to[maxPieces];
  int n = 0;
  for (int p = b.piece; p >= 0; p = piece[p].next) {
    const Vec3 d = piece[p].centre - x;
    const real along = dot(d, way);
    if (dot(d, d) - along * along > piece[p].radius * piece[p].radius) continue;
    real lo = -1e30f, hi = 1e30f;
    for (int f = 0; f < piece[p].shape.faces && lo < hi; f++) {
      const Face& a = piece[p].shape.face[f];
      const real gap = dot(a.normal, x) - a.distance, pace = dot(a.normal, way);
      if (abs(pace) < real(1e-6)) { if (gap > 0) lo = 1e30f; continue; }
      if (pace < 0) lo = max(lo, -gap / pace); else hi = min(hi, -gap / pace);
    }
    if (lo < hi && hi > real(1e-4)) from[n] = lo, to[n] = hi, n++;
  }
  in = 1e30f;
  for (int k = 0; k < n; k++) if (from[k] < in) in = from[k], out = to[k];
  if (in > far) return false;
  for (bool more = true; more;) { more = false; for (int k = 0; k < n; k++) if (from[k] <= out + real(0.001) && to[k] > out) out = to[k], more = true; }
  in = max(in, 0);
  return n > 0;
}
// The slab of a sheet that a ball touches first with its skin.
inline bool World::meets(int j, Vec3 x, Vec3 u, real radius, real dt, real& t) const {
  const Sheet& s = sheet[body[j].sheet];
  const Vec3 y = back_(s.frame, x - s.origin), w = back_(s.frame, u);
  t = 1e30f;
  for (int k = 0; k < s.tris; k++) {
    const Vec3 p[3] = {{s.node[s.tri[k].a].x, s.node[s.tri[k].a].y, s.node[s.tri[k].a].w}, {s.node[s.tri[k].b].x, s.node[s.tri[k].b].y, s.node[s.tri[k].b].w}, {s.node[s.tri[k].c].x, s.node[s.tri[k].c].y, s.node[s.tri[k].c].w}};
    Vec3 n = cross(p[1] - p[0], p[2] - p[0]);
    n = n * (1 / length(n));
    real gap = dot(n, y - p[0]);
    if (gap < 0) n = n * -1, gap = -gap;
    const real pace = -dot(n, w), when = (gap - s.half - radius) / max(pace, real(1e-6));
    if (pace < real(1.5) || when > dt || when > t || gap < radius * real(0.5)) continue;
    const Vec3 at = y + w * max(when, 0) - n * (radius + s.half);
    bool in = true;
    for (int e = 0; e < 3 && in; e++) in = dot(cross(p[(e + 1) % 3] - p[e], at - p[e]), n) * dot(cross(p[1] - p[0], p[2] - p[0]), n) >= -real(1e-9);
    if (in) t = max(when, 0);
  }
  return t < real(1e29);
}
inline Vec3 World::back_(const Mat3& r, Vec3 v) { return back(r, v); }

inline void World::shots(real dt) {
  const int had = bodies;
  for (int i = 0; i < had; i++) {
    Body& b = body[i];
    if (!b.alive || !b.ball || b.fixed || b.asleep()) continue;
    const real speed = length(b.v);
    if (speed > quickest) fly(i, dt);
    else if (sheets && speed > 2 && b.radius > real(0.004)) fly(i, dt);
  }
}
inline void World::kick(int j, Vec3 at, Vec3 push) {
  Body& b = body[j];
  b.calm = 0;
  b.v += push * b.inverseMass;
  b.w += b.inverseInertia * cross(at - b.x, push);
}
inline void World::fly(int i, real dt) {
  Vec3 x = body[i].x;
  real left = dt;
  int last = -1;
  bool struck_ = false;
  const real own = hardnessOf(body[i].stuff, body[i].temperature, 1);
  for (int hop = 0; hop < 12 && left > 0; hop++) {
    const Vec3 v = body[i].v;
    const real speed = length(v);
    const bool fast = speed > quickest;
    if (speed < real(0.5)) break;
    int met = -1;
    real when = left, in = 0, out = 0;
    for (int j = 0; j < bodies; j++) {
      const Body& o = body[j];
      if (!o.alive || j == i || j == last || (!fast && o.sheet < 0)) continue;
      const Vec3 d = o.x - x, u = v - o.v;
      if (o.ball) {
        if (o.radius < body[i].radius) continue;
        const real a = dot(u, u), h = dot(d, u), all = o.radius + body[i].radius, root = h * h - a * (dot(d, d) - all * all);
        if (h > 0 && root > 0 && (h - sqrt(root)) / a < when) met = j, when = max((h - sqrt(root)) / a, 0);
        continue;
      }
      const real pace = length(u), along = clamp(dot(d, u) / max(pace, real(0.01)), 0, pace * left);
      const real reach = o.radius + body[i].radius + real(0.005);
      if (dot(d - u * (along / max(pace, real(0.01))), d - u * (along / max(pace, real(0.01)))) > reach * reach || pace < 1) continue;
      const Mat3 r = o.q.matrix();
      const Vec3 y = back(r, x - o.x), w = back(r, u);
      if (o.sheet >= 0) { real t; if (meets(j, y, w, body[i].radius, when, t) && t < when) met = j, when = t; continue; }
      real a, z;
      if (chord(j, y, w * (1 / pace), when * pace, a, z) && a / pace < when) met = j, when = a / pace, in = a, out = z;
    }
    if (fast && met < 0 && dune.here()) {  // sand: until it is slow enough for the ordinary laws of a heap
      const real step = body[i].radius;
      for (real t = 0; t < left * speed; t += step) {
        const Vec3 y = x + v * (t / speed);
        if (y.y > dune.at(y.x, y.z)) continue;
        x = y; left = 0; struck_ = true;
        body[i].v = v * (real(12) / speed);
        body[i].temperature += (speed * speed - 144) / 4 / stuff[body[i].stuff].heatCapacity;
        const real thrown = min(real(3.14159) * body[i].radius * body[i].radius * real(0.05), real(2e-4));
        spray(dune.stuff, y + Vec3{0, real(0.01), 0}, {0, 1, 0}, 2, thrown, 293, {});
        break;
      }
      if (left <= 0) break;
    }
    if (met < 0) { x += v * left; left = 0; break; }
    if (body[met].ball) { body[i].x = x + v * max(when - real(0.001) / speed, 0); return; }  // two balls meet by the ordinary laws
    struck_ = true;
    x += v * when;
    left -= when;
    last = met;
    // Of the two the softer gives way: a splinter of wood does nothing to steel, it is crushed itself and falls.
    if (own < hardnessOf(body[met].stuff, body[met].temperature, 1) * real(0.7)) {
      const Vec3 with = body[met].at(x - body[met].x), u = v - with;
      if (!body[met].fixed) kick(met, x, u * (1 / body[i].inverseMass));
      body[i].v = with - u * min(real(0.05), 3 / speed);
      body[i].temperature += dot(u, u) / 2 / stuff[body[i].stuff].heatCapacity;
      x = x - v * ((body[i].radius + real(0.001)) / speed);
      break;
    }
    if (body[met].sheet >= 0) dent(i, met, x); else strike(i, met, x, out - in);
    if (!body[i].alive) return;
  }
  if (!struck_ && length(body[i].v) <= quickest) return;  // nothing has happened: ordinary laws go on
  // The walls of the vessel catch a bullet.
  if (walls) for (int a = 0; a < 3; a++) {
    const real lo = body[i].radius, hi = size[a] - body[i].radius;
    if (x[a] >= lo && (x[a] <= hi || a == 1)) continue;
    const real go = body[i].v[a], over = x[a] < lo ? x[a] - lo : x[a] - hi;
    if (go != 0) x = x - body[i].v * (over / go);
    x[a] = clamp(x[a], lo, hi);
    if (length(body[i].v) > quickest) body[i].v = body[i].v * (real(3) / length(body[i].v)), body[i].v[a] *= real(-0.3);
  }
  Body& b = body[i];
  b.calm = 0;
  b.x = x - b.v * dt;  // where it will be is known already: the step will bring it there, and nothing may touch it on the way
  b.flown = true;
}

// A ball meets a sheet: Dent finds what happens across the sheet, friction along it is small and left out.
inline void World::dent(int i, int j, Vec3& x) {
  Body &b = body[i], &o = body[j];
  Sheet& s = sheet[o.sheet];
  const Mat3 r = o.q.matrix();
  const Vec3 y = back(s.frame, back(r, x - o.x) - s.origin);
  // the way across is that of the slab under it
  const real side = y.z >= 0 ? real(1) : real(-1);
  const Vec3 across = r * (s.frame.column[2] * -side), u = b.v - o.at(x - o.x);
  const real into = dot(u, across), mass = 1 / b.inverseMass;
  if (into < 1) return;
  const Stuff& m = stuff[o.stuff];
  const real reach = max(min(s.wide[0] - abs(y.x), s.wide[1] - abs(y.y)), 2 * b.radius);
  static Dent d;
  d.press(mass, b.radius, into, 2 * s.half, m.density, m.flow(o.temperature, into / b.radius), m.stretch, reach, o.fixed);
  blows++;
  const Vec3 push = across * (mass * (into - d.speed));
  if (!o.fixed) kick(j, x + across * b.radius, push);
  b.v = b.v - across * (into - d.speed);
  const real heat = mass * (into * into - d.speed * d.speed) / 2;
  o.temperature += heat / (m.density * volumeOf(j) * m.heatCapacity);
  if (!d.torn && d.deep(0) < real(0.0004)) { x += across * -real(0.0005); return; }
  if (spare(Sheet::maxTris - s.tris)) s.refine(y.x, y.y, b.radius);
  for (int k = 0; k < s.nodes; k++) {
    const real p = s.node[k].x - y.x, q = s.node[k].y - y.y;
    s.node[k].w -= side * d.deep(sqrt(p * p + q * q));
  }
  if (d.torn) {
    s.punch(y.x, y.y, b.radius * real(1.05));
    s.tidy();
    spray(o.stuff, x + across * (2 * b.radius), across, max(d.speed, 1) * real(0.5), real(3.14159) * b.radius * b.radius * 2 * s.half, o.temperature + 100, b.v * real(0.4));
    x += across * (2 * b.radius + d.deep(0) + 2 * s.half);
  } else x += across * (d.deep(0) - real(0.0005));
  slabs(s);
  if (d.torn) fallApart(o.sheet);
}

// A ball meets a body with depth.
inline void World::strike(int i, int j, Vec3& x, real deep) {
  const Body o = body[j];
  const Stuff& m = stuff[o.stuff];
  const real a = body[i].radius, area = real(3.14159) * a * a, mass = 1 / body[i].inverseMass;
  const Vec3 u = body[i].v - o.at(x - o.x);
  const real speed = length(u);
  const Vec3 way = u * (1 / speed);
  const Mat3 r = o.q.matrix();
  const Vec3 from = back(r, x - o.x), dir = back(r, way);
  // outward normal at the place
  Vec3 out = way * -1;
  if (o.lump >= 0) out = r * frozen.outward(frozen.lump[o.lump], from);
  else {
    real nearest = 1e30f;
    for (int p = o.piece; p >= 0; p = piece[p].next) { int f; const real s = abs(depth(piece[p], from, f, real(0.001))); if (f >= 0 && s < nearest && dot(piece[p].shape.face[f].normal, dir) < 0) nearest = s, out = r * piece[p].shape.face[f].normal; }
  }
  const real slant = clamp(-dot(out, way), real(0.02), 1);
  const bool metal = m.yield < real(1e29), brittle = !metal && m.tensile < real(1e29);
  const real hard = hardnessOf(o.stuff, o.temperature, speed / a);
  const real press = hard + m.density * speed * speed / 2, force = area * press, scale = mass / (m.density * area);
  real goes = scale * log(1 + m.density * speed * speed / 2 / hard);
  // A crack goes no faster than about 0.4 of sound, and in a thick body only while it is pressed; a plate it has gone through opens by itself.
  const real lasts = 2 * min(goes, deep) / speed, sound = sqrt(m.young / m.density);
  real crack_ = brittle && m.toughness < real(1e29) ? crackOf(force, o.stuff) : real(0);
  const bool plug = crack_ > deep && deep < 4 * a;
  if (!plug) crack_ = min(crack_, max(real(0.4) * sound * lasts, 2 * a));
  real leaves = 0;
  blows++;
  const real warmth = o.lump >= 0 ? m.melting + frozen.chill(o.lump) : o.temperature;
  Vec3 after;
  if (plug || goes > deep) {  // through
    if (plug) { const real wide = a + deep / 2; leaves = speed * mass / (mass + m.density * real(3.14159) * wide * wide * deep); }
    else leaves = sqrt(max((m.density * speed * speed / 2 + hard) * exp(-deep / scale) - hard, 0) * 2 / m.density);
    after = way * leaves;
  } else if (goes * slant < a * real(0.6)) {  // glances off, leaving a pit
    const real back_ = min(m.bounce, real(0.35));
    after = u - out * (dot(u, out) * (1 + back_));
    after = after - (after - out * dot(after, out)) * min(m.friction * (1 + back_) * slant, 1);
    leaves = length(after);
  }
  const real gone = (speed * speed - leaves * leaves) * mass / 2;
  body[i].temperature += gone / 2 / (mass * stuff[body[i].stuff].heatCapacity);
  body[i].v = o.at(x - o.x) + after;
  if (!o.fixed) kick(j, x, (u - after) * mass);
  const bool through = plug || goes > deep, pitted = !through && goes * slant < a * real(0.6);
  // The hole.
  real taken = 0;
  if (o.lump < 0) {
    if (brittle && !through) {
      const real wide = clamp(crack_, a, 3 * a);
      taken = drill(j, from, back(r, out) * -1, wide, wide * real(0.4), real(0.35));
      spray(o.stuff, x + out * real(0.012), out, 4, taken, warmth, body[j].v);
    } else if (through) {
      taken = drill(j, from, dir, a * real(1.03), deep + real(0.02), brittle ? real(1.15) : real(1));
      spray(o.stuff, x + way * (deep + a), way, leaves * real(0.35), taken, warmth, body[j].v);
    } else if (pitted) { if (goes * slant > real(0.0005)) drill(j, from, back(r, out) * -1, sqrt(2 * a * goes * slant), goes * slant, real(0.3)); }
    else taken = drill(j, from, dir, a * real(1.03), goes, real(0.85));
    if (body[j].piece < 0) { body[j].alive = false; }
    else {
      const bool still = o.fixed;
      separate(j);
      if (still) keepFixed(j);
    }
  }
  if (brittle && body[j].alive) {
    target = j; targetContact = 0; hit = back(r, x - body[j].x) + dir * min(deep, a) * real(0.5);
    felt = 1;
    rush = speed; tip = a;
    feel[0] = {hit, dir * force};
    if (o.lump >= 0) {
      if (through || goes > a || crack_ > real(0.03)) breakIce(j);
      bore(x, way, a * real(1.1), min(goes, deep) + (through ? a : real(0)), warmth, o.stuff, through ? way : out);
    } else if (plug || crack_ > deep / 2) {
      int near_ = -1;
      real nearest = 1e30f;
      for (int p = body[j].piece; p >= 0; p = piece[p].next) if (piece[p].volume > smallest * 2) { const real d = length(piece[p].centre - hit) - piece[p].radius; if (d < nearest) nearest = d, near_ = p; }
      for (int round = 0; round < 6 && near_ >= 0; round++) {  // everything within reach of the cracks
        shatter(near_);
        near_ = -1;
        for (int p = body[j].piece; p >= 0; p = piece[p].next) if (piece[p].volume > smallest * 6 && length(piece[p].centre - hit) - piece[p].radius < 0) near_ = p;
      }
      for (int k = bonds - 1; k >= 0; k--) if (piece[bond[k].a].body == j && length(bond[k].centre - hit) < crack_) loosen(k);
      broken++;
      separate(j);
    }
  }
  if (through) x += way * (deep + a * real(1.05));
  else if (pitted || (brittle && goes < a)) x += out * (a + real(0.001));
  else x += way * max(goes - a, -a);
}
// What was bolted stays bolted: its largest part.
inline void World::keepFixed(int j) {
  if (!body[j].alive) return;
  body[j].fixed = true;
  body[j].v = body[j].w = {};
  weigh(j);
}
// The same hole in ice of small cells, whatever lumps it has fallen into.
inline void World::bore(Vec3 x, Vec3 way, real radius, real deep, real temperature, int stuff_, Vec3 out) {
  real all = 0;
  for (int n = 0; n < Frozen::maxLumps; n++) {
    Lump& l = frozen.lump[n];
    if (l.body < 0) continue;
    const Body& b = body[l.body];
    const Mat3 r = b.q.matrix();
    const Vec3 from = back(r, x - b.x), dir = back(r, way);
    real got = 0;
    for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int i = 0; i < l.n[0]; i++) {
      real& f = frozen.fill[l.at(i, j, k)];
      if (f <= 0) continue;
      const Vec3 d = l.middle(i, j, k) - from;
      const real t = dot(d, dir), off = length(d - dir * t);
      const real take = f * clamp((radius - off) / l.h + real(0.5), 0, 1) * clamp((deep - t) / l.h + real(0.5), 0, 1) * clamp(t / l.h + 1, 0, 1);
      f -= take; got += take;
    }
    if (got <= 0) continue;
    all += got * l.h * l.h * l.h;
    l.changed = true;
    if (frozen.volume(n) < real(1e-7)) { all += frozen.volume(n); remove(l.body); continue; }
    weigh(l.body);
    body[l.body].calm = 0;
  }
  for (real got = 0; got < all; got += real(4e-6)) spray(stuff_, x + (out.x * way.x + out.y * way.y + out.z * way.z > 0 ? way * deep : out * real(0.01)), out, 6, min(all - got, real(4e-6)), temperature, {});
}

}  // namespace stiff
