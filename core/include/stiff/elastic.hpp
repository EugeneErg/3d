// Matter that changes shape under ordinary loads and returns: rubber. The body is cut into tetrahedra, and one implicit step
// is the shape of least energy (inertia + elasticity + contacts), found vertex by vertex: Vertex Block Descent, Chen et al. 2024.
// A stiff body it touches is one more block of six numbers, shift and turn (Giles et al. 2025), so any ratio of masses is stable.
// The energy is stable neo-Hookean (Smith et al. 2018; Macklin and Mueller 2021): it stays sensible even turned inside out,
// and since volume is linear in one vertex, every 3x3 system is positive without any repair.
#pragma once
#include "world.hpp"

namespace stiff {

class Elastic {
 public:
  static constexpr int maxNodes = 6000, maxTets = 12000, maxFaces = 9000, maxSolids = 12, maxNear = 64;

  struct Node { Vec3 x, v, rest; real mass; int solid; bool skin; };
  struct Tet { int n[4]; Vec3 slope[4]; real volume; };           // slope: gradient of the vertex's share at rest
  struct Triangle { int n[3]; int side; };                         // side of the box it belongs to, or 0 for a ball
  struct Solid {
    int stuff, node, nodes, tet, tets, face, faces;
    real mu, lambda, spacing;
    bool round;
    Vec3 half, lo, hi;
    real calm = 0, fastest = 0;
    bool asleep = false;
  };
  Node node[maxNodes];
  Tet tet[maxTets];
  Triangle face[maxFaces];
  Solid solid[maxSolids];
  int nodes = 0, tets = 0, faces = 0, solids = 0;
  int substeps = 16, sweeps = 2;  // many small steps do better than many sweeps (Macklin et al. 2019); there and back in each, or it sways

  void open() { nodes = tets = faces = solids = 0; }

  int addBox(const World& w, int stuff, Vec3 centre, Vec3 half, Vec3 velocity, real spacing) { return add(w, stuff, centre, half, velocity, spacing, false); }
  int addBall(const World& w, int stuff, Vec3 centre, real radius, Vec3 velocity, real spacing) { return add(w, stuff, centre, {radius, radius, radius}, velocity, spacing, true); }

  // Stiff bodies met on the way are pushed back: their share acts together with gravity in the world's own step.
  void step(World& w, real dt) {
    if (!solids) return;
    bool still = true;
    for (int s = 0; s < solids; s++) { bounds(solid[s]); if (solid[s].asleep && touched(w, solid[s])) solid[s].asleep = false, solid[s].calm = 0; still &= solid[s].asleep; }
    if (still) return;
    meet(w, dt);
    pierce(w, dt);
    const real h = dt / real(substeps);
    for (int k = 0; k < substeps; k++) substep(w, h);
    for (int k = 0; k < guests; k++) {
      Guest& g = guest[k];
      Body& b = w.body[g.body];
      if (!g.felt) continue;
      // Rubber eats slow trembling of what lies on it.
      const real speed = length(g.v) + length(g.w) * b.radius;
      if (speed < real(0.4)) g.v = g.v * real(0.75), g.w = g.w * real(0.75);
      b.push += g.v - g.v0 - g.fall * dt;
      b.twist += g.w - g.w0 - g.spin * dt;
      // The world will spread this change of speed evenly over the step; the difference from the way really gone is given at once.
      const real share = real(w.substeps + 1) / real(2 * w.substeps);
      b.x += g.x - b.x - (g.v0 + (g.v - g.v0) * share) * dt;
      b.q.turn(g.turned - (g.w0 + (g.w - g.w0) * share) * dt);
      if (length(g.v - g.v0 - g.fall * dt) > real(0.02)) b.calm = min(b.calm, World::floatCalm);
    }
    for (int s = 0; s < solids; s++) if (!solid[s].asleep) rest(w, solid[s], dt);
  }

  real volumeOf(int s) const {
    real v = 0;
    for (int t = solid[s].tet; t < solid[s].tet + solid[s].tets; t++) v += determinant(strain(tet[t])) * tet[t].volume;
    return v;
  }

  // Corners of the drawn surface: place, normal, place at rest. Smooth within one side of a box, sharp between sides.
  template <class F>
  void surface(F&& corner) {
    for (int s = 0; s < solids; s++) {
      const Solid& o = solid[s];
      for (int side = 0; side < (o.round ? 1 : 6); side++) {
        for (int i = o.node; i < o.node + o.nodes; i++) look[i] = {};
        for (int f = o.face; f < o.face + o.faces; f++) {
          if (face[f].side != side) continue;
          const int* n = face[f].n;
          const Vec3 c = cross(node[n[1]].x - node[n[0]].x, node[n[2]].x - node[n[0]].x);
          for (int k = 0; k < 3; k++) look[n[k]] += c;
        }
        for (int f = o.face; f < o.face + o.faces; f++)
          if (face[f].side == side) for (int v : face[f].n) corner(o.stuff, node[v].x, look[v] * (1 / (length(look[v]) + real(1e-20))), node[v].rest);
      }
    }
  }

 private:
  struct Guest { int body; Vec3 x, v, w, v0, w0, fall; real inverseMass; Sym3 inverseInertia; Mat3 turn; bool felt; Vec3 aim, start, bend, turned; Vec3 spin, aimBend; };
  struct Pierced { int node, tet; real share[4]; Vec3 normal, arm; real depth; };

  static Vec3 cof(const Mat3& f, Vec3 b) { return cross(f.column[1], f.column[2]) * b.x + cross(f.column[2], f.column[0]) * b.y + cross(f.column[0], f.column[1]) * b.z; }
  static real determinant(const Mat3& f) { return dot(f.column[0], cross(f.column[1], f.column[2])); }
  Mat3 strain(const Tet& t) const {
    Mat3 f = {};
    const Vec3 o = node[t.n[0]].x;
    for (int k = 1; k < 4; k++) {
      const Vec3 e = node[t.n[k]].x - o, b = t.slope[k];
      f.column[0] += e * b.x; f.column[1] += e * b.y; f.column[2] += e * b.z;
    }
    return f;
  }

  int add(const World& w, int stuff, Vec3 centre, Vec3 half, Vec3 velocity, real spacing, bool round) {
    if (solids >= maxSolids) return -1;
    int n[3], count = 1, cubes = 1;
    for (int a = 0; a < 3; a++) n[a] = int(max(2, 2 * half[a] / spacing + real(0.5))), count *= n[a] + 1, cubes *= n[a];
    if (nodes + count > maxNodes || tets + cubes * 5 > maxTets) return -1;
    const Stuff& m = w.stuff[stuff];
    Solid& s = solid[solids];
    s = Solid{};
    s.stuff = stuff; s.node = nodes; s.tet = tets; s.face = faces; s.half = half; s.round = round;
    s.spacing = spacing;
    s.mu = m.young / (2 * (1 + m.poisson));
    s.lambda = m.young * m.poisson / ((1 + m.poisson) * (1 - 2 * m.poisson));
    auto at = [&](int i, int j, int k) { return s.node + i + (n[0] + 1) * (j + (n[1] + 1) * k); };
    for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) {
      Vec3 p = {real(2 * i) / n[0] - 1, real(2 * j) / n[1] - 1, real(2 * k) / n[2] - 1};
      if (round) {
        const Vec3 q = {p.x * p.x, p.y * p.y, p.z * p.z};
        p = {p.x * sqrt(1 - q.y / 2 - q.z / 2 + q.y * q.z / 3), p.y * sqrt(1 - q.z / 2 - q.x / 2 + q.z * q.x / 3), p.z * sqrt(1 - q.x / 2 - q.y / 2 + q.x * q.y / 3)};
      }
      const Vec3 r = {p.x * half.x, p.y * half.y, p.z * half.z};
      node[nodes++] = {centre + r, velocity, r, 0, solids, i == 0 || j == 0 || k == 0 || i == n[0] || j == n[1] || k == n[2]};
    }
    static const int even[5][4] = {{0, 3, 5, 6}, {1, 0, 3, 5}, {2, 0, 3, 6}, {4, 0, 5, 6}, {7, 3, 5, 6}}, odd[5][4] = {{1, 2, 4, 7}, {0, 1, 2, 4}, {3, 1, 2, 7}, {5, 1, 4, 7}, {6, 2, 4, 7}};
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++)
      for (int q = 0; q < 5; q++) {
        const int* c = ((i + j + k) & 1 ? odd : even)[q];
        Tet& t = tet[tets++];
        int g[4][3];
        for (int v = 0; v < 4; v++) g[v][0] = i + (c[v] & 1), g[v][1] = j + (c[v] >> 1 & 1), g[v][2] = k + (c[v] >> 2), t.n[v] = at(g[v][0], g[v][1], g[v][2]);
        for (int o = 0; o < 4; o++)  // faces that lie on a side of the box
          for (int a = 0; a < 3; a++) for (int end = 0; end < 2; end++) {
            bool on = true;
            for (int v = 0; v < 4; v++) if (v != o) on &= g[v][a] == (end ? n[a] : 0);
            if (on && faces < maxFaces) face[faces++] = {{t.n[(o + 1) & 3], t.n[(o + 2) & 3], t.n[(o + 3) & 3]}, round ? 0 : a * 2 + end};
          }
        const Vec3 o = node[t.n[0]].rest, a = node[t.n[1]].rest - o, b = node[t.n[2]].rest - o, d = node[t.n[3]].rest - o;
        const real six = dot(a, cross(b, d));
        t.slope[1] = cross(b, d) * (1 / six); t.slope[2] = cross(d, a) * (1 / six); t.slope[3] = cross(a, b) * (1 / six);
        t.slope[0] = (t.slope[1] + t.slope[2] + t.slope[3]) * -1;
        t.volume = abs(six) / 6;
        for (int v = 0; v < 4; v++) node[t.n[v]].mass += t.volume * m.density / 4;
      }
    s.nodes = nodes - s.node; s.tets = tets - s.tet; s.faces = faces - s.face;
    for (int f = s.face; f < faces; f++) {  // outward
      Triangle& t = face[f];
      const Vec3 a = node[t.n[0]].rest, b = node[t.n[1]].rest, c = node[t.n[2]].rest;
      if (dot(cross(b - a, c - a), a + b + c) < 0) { int q = t.n[1]; t.n[1] = t.n[2]; t.n[2] = q; }
    }
    // Which tetrahedra meet at each vertex.
    for (int i = 0; i <= nodes; i++) first[i] = 0;
    for (int t = 0; t < tets; t++) for (int v : tet[t].n) first[v + 1]++;
    for (int i = 0; i < nodes; i++) first[i + 1] += first[i];
    for (int i = 0; i < nodes; i++) fill[i] = first[i];
    for (int t = 0; t < tets; t++) for (int v = 0; v < 4; v++) {
      const Tet& e = tet[t];
      Corner& c = corner[fill[e.n[v]]++];
      for (int q = 0; q < 3; q++) c.slope[q] = four(e.slope[q + 1]);
      c.own = four(e.slope[v]);
      c.own[3] = dot(e.slope[v], e.slope[v]);
      c.volume = e.volume;
      for (int q = 0; q < 4; q++) c.n[q] = e.n[q];
    }
    return solids++;
  }

  void bounds(Solid& s) {
    s.lo = Vec3{1, 1, 1} * real(1e9); s.hi = s.lo * -1;
    for (int i = s.node; i < s.node + s.nodes; i++) for (int a = 0; a < 3; a++) s.lo[a] = min(s.lo[a], node[i].x[a]), s.hi[a] = max(s.hi[a], node[i].x[a]);
  }
  static bool near(const Solid& s, Vec3 x, real r) {
    for (int a = 0; a < 3; a++) if (x[a] + r < s.lo[a] || x[a] - r > s.hi[a]) return false;
    return true;
  }
  bool touched(const World& w, const Solid& s) const {
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (body.alive && !body.fixed && !body.asleep() && length(body.v) > real(0.05) && near(s, body.x, body.radius + length(body.v) * real(0.02))) return true;
    }
    for (int o = 0; o < solids; o++) {
      if (&solid[o] == &s || solid[o].asleep) continue;
      bool apart = false;
      for (int a = 0; a < 3; a++) apart |= solid[o].hi[a] + real(0.01) < s.lo[a] || solid[o].lo[a] - real(0.01) > s.hi[a];
      if (!apart && solid[o].fastest > real(0.15)) return true;
    }
    return false;
  }

  // Stiff bodies near enough to be met during this step. They are followed here at the same small steps.
  void meet(const World& w, real dt) {
    guests = 0;
    for (int b = 0; b < w.bodies && guests < maxNear; b++) {
      const Body& body = w.body[b];
      if (!body.alive) continue;
      bool close = false;
      for (int s = 0; s < solids; s++) close |= !solid[s].asleep && near(solid[s], body.x, body.radius + (length(body.v) + 3) * dt);
      if (!close) continue;
      const bool heavy = body.fixed || body.inverseMass <= 0;
      guest[guests++] = {b, body.x, body.v, body.w, body.v, body.w, heavy ? Vec3{} : w.gravity.at(body.x), heavy ? real(0) : body.inverseMass, heavy ? Sym3{} : body.inverseInertia, body.q.matrix(), false, {}, {}, {}, {}, {}, {}};
    }
    // A board carries what stands on it, and rubber under it must feel that too: the weight others laid on it a moment ago.
    // Without it a heavy cube sank through a light board that rubber held up.
    for (int k = 0; k < w.contacts; k++) {
      const Contact& c = w.contact[k];
      if (c.total <= 0 || c.approach > real(0.5)) continue;
      for (int q = 0; q < guests; q++) {
        Guest& g = guest[q];
        if (g.inverseMass <= 0 || (g.body != c.a && g.body != c.b)) continue;
        const Vec3 push = c.normal * (g.body == c.a ? c.total : -c.total);
        g.fall += push * (g.inverseMass / dt);
        g.spin += g.inverseInertia * cross(g.body == c.a ? c.ra : c.rb, push) * (1 / dt);
      }
    }
  }
  // Distance from the surface of a stiff body and the way out of it.
  // `facing` is where the soft surface looks: it can only meet a face that looks back at it.
  real outside(const World& w, const Guest& g, Vec3 x, Vec3 facing, Vec3& out) const {
    const Body& b = w.body[g.body];
    if (b.ball) {
      out = x - g.x;
      const real l = length(out) + real(1e-9);
      out = out * (1 / l);
      return l - b.radius;
    }
    const Vec3 q = back(g.turn, x - g.x), look = back(g.turn, facing);
    real best = 1e30f;
    for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      const Piece& s = w.piece[p];
      if (length(q - s.centre) > s.radius + real(0.02)) continue;
      real most = -1e30f, chosen = -1e30f;
      int f = -1;
      for (int k = 0; k < s.shape.faces && most < real(2e-3); k++) {
        const Face& a = s.shape.face[k];
        const real d = dot(a.normal, q) - a.distance;
        most = max(most, d);
        if (a.neighbour < 0 && d > chosen && dot(a.normal, look) < real(-0.35)) chosen = d, f = k;
      }
      if (f >= 0 && most < real(2e-3) && chosen < best) best = max(chosen, most > 0 ? most : chosen), out = g.turn * s.shape.face[f].normal;
    }
    return best;
  }

  // Points inside a soft body: vertices of another one, or corners of a stiff one. Depth is known in the undeformed
  // shape, where it is a formula, and the way out is carried into the present shape.
  bool within(const Solid& q, Vec3 x, Pierced& c) const {
    for (int t = q.tet; t < q.tet + q.tets; t++) {
      const Tet& e = tet[t];
      const Vec3 o = node[e.n[0]].x, d = x - o;
      if (dot(d, d) > 9 * q.spacing * q.spacing) continue;
      const Vec3 u = node[e.n[1]].x - o, v = node[e.n[2]].x - o, s = node[e.n[3]].x - o;
      const real six = dot(u, cross(v, s));
      if (abs(six) < real(1e-12)) continue;
      const real y = dot(d, cross(v, s)) / six, z = dot(d, cross(s, u)) / six, r = dot(d, cross(u, v)) / six;
      if (min(y, min(z, r)) < real(-1e-3) || y + z + r > real(1.001)) continue;
      c.tet = t;
      c.share[0] = 1 - y - z - r; c.share[1] = y; c.share[2] = z; c.share[3] = r;
      Vec3 rest, n;
      for (int k = 0; k < 4; k++) rest += node[e.n[k]].rest * c.share[k];
      if (q.round) { const real l = length(rest) + real(1e-6); n = rest * (1 / l); c.depth = q.half.x - l; }
      else {
        c.depth = 1e9f;
        for (int k = 0; k < 3; k++) if (q.half[k] - abs(rest[k]) < c.depth) c.depth = q.half[k] - abs(rest[k]), n = {}, n[k] = rest[k] < 0 ? real(-1) : real(1);
      }
      c.normal = cof(strain(e), n);
      c.normal = c.normal * (1 / (length(c.normal) + real(1e-9)));
      return true;
    }
    return false;
  }
  void pierce(const World& w, real dt) {
    pierced = corners = 0;
    for (int i = 0; i < nodes; i++) facing[i] = {}, own[i] = 0;
    for (int f = 0; f < faces; f++) {
      const Triangle& t = face[f];
      const Vec3 n = cross(node[t.n[1]].x - node[t.n[0]].x, node[t.n[2]].x - node[t.n[0]].x);
      for (int v : t.n) facing[v] += n;
    }
    for (int i = 0; i < nodes; i++) if (node[i].skin) facing[i] = facing[i] * (1 / (length(facing[i]) + real(1e-12)));
    for (int b = 0; b < solids; b++) {
      const Solid& q = solid[b];
      for (int a = 0; a < solids; a++) {
        if (a == b || (solid[a].asleep && q.asleep)) continue;
        const Solid& p = solid[a];
        bool apart = false;
        for (int k = 0; k < 3; k++) apart |= p.hi[k] < q.lo[k] || p.lo[k] > q.hi[k];
        if (apart) continue;
        for (int i = p.node; i < p.node + p.nodes && pierced < maxPierced; i++)
          if (node[i].skin && near(q, node[i].x, 0) && within(q, node[i].x, piercing[pierced])) piercing[pierced].node = i, own[i] = ++pierced;
      }
      if (q.asleep) continue;
      for (int g = 0; g < guests; g++) {
        const Body& body = w.body[guest[g].body];
        if (body.ball) continue;
        for (int p = body.piece; p >= 0; p = w.piece[p].next)
          for (int v = 0; v < w.piece[p].shape.vertices && corners < maxCorners; v++) {
            const Vec3 arm = guest[g].turn * w.piece[p].shape.vertex[v];
            Pierced& c = poke[corners];
            const Vec3 soon = guest[g].x + arm + (guest[g].v + guest[g].fall * dt) * dt;  // where it will be, or the touch comes late
            if (near(q, soon, 0) && within(q, soon, c) && c.depth < q.spacing) c.node = g, c.arm = arm, corners++;
          }
      }
    }
  }

  typedef real Four __attribute__((vector_size(16)));
  static Four four(Vec3 v) { return {v.x, v.y, v.z, 0}; }
  static Four turned(Four a) { return __builtin_shufflevector(a, a, 1, 2, 0, 3); }
  static Four turned2(Four a) { return __builtin_shufflevector(a, a, 2, 0, 1, 3); }
  static Four times(Four a, Four b) { return turned(a) * turned2(b) - turned2(a) * turned(b); }
  // A tetrahedron as one of its vertices needs it; `own` is the slope of that vertex and its square.
  struct Corner { Four slope[3], own; real volume; int n[4]; };

  struct Pull { Vec3 force; Sym3 stiff; };
  static void press(Pull& p, Vec3 n, real k, real depth) {
    p.force += n * (k * depth);
    p.stiff.xx += k * n.x * n.x; p.stiff.yy += k * n.y * n.y; p.stiff.zz += k * n.z * n.z;
    p.stiff.xy += k * n.x * n.y; p.stiff.xz += k * n.x * n.z; p.stiff.yz += k * n.y * n.z;
  }
  // Coulomb friction, smoothed below `calm` metres of slip.
  static Vec3 rub(Pull& p, Vec3 n, real limit, Vec3 slip, real calm) {
    slip = slip - n * dot(slip, n);
    const real k = limit / max(length(slip), calm);
    const Vec3 f = slip * -k;
    p.force += f;
    p.stiff.xx += k; p.stiff.yy += k; p.stiff.zz += k;
    press(p, n, -k, 0);  // only along the surface
    return f;
  }

  void substep(World& w, real h) {
    const real inv = 1 / (h * h), slack = h * real(0.004);
    for (int i = 0; i < nodes; i++) {
      Node& n = node[i];
      if (solid[n.solid].asleep) continue;
      was[i] = n.x;
      aim[i] = n.x + n.v * h + w.gravity.at(n.x) * (h * h);
      n.x = aim[i];
    }
    for (int k = 0; k < guests; k++) {
      Guest& g = guest[k];
      g.start = g.x;
      g.x = g.aim = g.x + g.v * h + g.fall * (h * h);
      g.bend = g.aimBend = g.w * h + g.spin * (h * h);
    }
    find(w);
    for (int turn = 0; turn < sweeps + 2 * (met > 0); turn++) {
      for (int q = 0; q < nodes; q++) {
        const int i = turn & 1 ? nodes - 1 - q : q;
        Node& n = node[i];
        const Solid& s = solid[n.solid];
        if (s.asleep) continue;
        const Stuff& m = w.stuff[s.stuff];
        const real heavy = n.mass * inv;
        Pull p;
        p.force = (aim[i] - n.x) * heavy;
        const real alpha = 1 + s.mu / s.lambda;
        real sum = 0;
        // Forces and stiffness of the tetrahedra around, four numbers at a time.
        Four pull = {}, across = {}, crossed = {};  // force; xx yy zz; yz zx xy
        for (int a = first[i]; a < first[i + 1]; a++) {
          const Corner& c = corner[a];
          const Four o = four(node[c.n[0]].x), e1 = four(node[c.n[1]].x) - o, e2 = four(node[c.n[2]].x) - o, e3 = four(node[c.n[3]].x) - o;
          const Four fx = e1 * c.slope[0][0] + e2 * c.slope[1][0] + e3 * c.slope[2][0];
          const Four fy = e1 * c.slope[0][1] + e2 * c.slope[1][1] + e3 * c.slope[2][1];
          const Four fz = e1 * c.slope[0][2] + e2 * c.slope[1][2] + e3 * c.slope[2][2];
          const Four gx = times(fy, fz), gy = times(fz, fx), gz = times(fx, fy), whole = fx * gx;
          const Four g = gx * c.own[0] + gy * c.own[1] + gz * c.own[2];
          const real k = s.lambda * c.volume, shear = s.mu * c.volume;
          pull -= (fx * c.own[0] + fy * c.own[1] + fz * c.own[2]) * shear + g * (k * (whole[0] + whole[1] + whole[2] - alpha));
          across += g * g * k;
          crossed += turned(g) * turned2(g) * k;
          sum += shear * c.own[3];
        }
        p.force += Vec3{pull[0], pull[1], pull[2]};
        p.stiff.xx = across[0] + sum; p.stiff.yy = across[1] + sum; p.stiff.zz = across[2] + sum;
        p.stiff.yz = crossed[0]; p.stiff.xz = crossed[1]; p.stiff.xy = crossed[2];
        p.stiff.xx += heavy; p.stiff.yy += heavy; p.stiff.zz += heavy;
        if (n.skin) touch(w, i, s, m, p, h, slack);
        for (int k = firstMet[i]; k >= 0; k = next[k]) {
          const real part = meeting[k >> 2].share[k & 3];
          Pull q;
          if (!contact(meeting[k >> 2], slack, q)) continue;
          p.force = p.force - q.force * part;
          p.stiff = p.stiff + q.stiff * (part * part);
        }
        n.x += inverse(p.stiff) * p.force;
      }
      if (met) for (int k = 0; k < guests; k++) settle(guest[k], k, h, slack);
    }
    Vec3 given[maxSolids];  // impulse of stiff bodies on the soft ones, metres times kilograms
    for (int k = 0; k < guests; k++) {
      Guest& g = guest[k];
      real parts[maxSolids] = {}, all = 0;
      for (int c = 0; c < met; c++) if (meeting[c].guest == k) {
        Pull p;
        if (!contact(meeting[c], slack, p)) continue;
        const int o = node[meeting[c].n[0]].solid;
        parts[o] += length(p.force); all += length(p.force);
        if (g.inverseMass <= 0) given[o] = given[o] - p.force * (h * h);
      }
      if (g.inverseMass <= 0) { g.x = g.start + g.v * h; continue; }
      if (all > 0) for (int o = 0; o < solids; o++) given[o] = given[o] - (g.x - g.aim) * (parts[o] / all / g.inverseMass);
      else g.x = g.aim, g.bend = g.aimBend;
      g.v = (g.x - g.start) * (1 / h);
      g.w = g.bend * (1 / h);
      g.turned += g.bend;
    }
    // Four sweeps leave a small error, but inner forces must not move the body as a whole: whatever its momentum
    // has changed beyond gravity and contacts is taken back.
    for (int o = 0; o < solids; o++) {
      const Solid& s = solid[o];
      if (s.asleep) continue;
      const Stuff& m = w.stuff[s.stuff];
      Vec3 extra = given[o] * -1;
      real mass = 0;
      for (int i = s.node; i < s.node + s.nodes; i++) {
        Pull p;
        if (node[i].skin) touch(w, i, s, m, p, h, slack);
        extra += (node[i].x - aim[i]) * node[i].mass - p.force * (h * h);
        mass += node[i].mass;
      }
      extra = extra * (1 / mass);
      for (int i = s.node; i < s.node + s.nodes; i++) node[i].x = node[i].x - extra, node[i].v = (node[i].x - was[i]) * (1 / h);
    }
    for (int k = 0; k < pierced; k++) pushAt(piercing[k], against[k] * -h);
    part(h);
  }

  void touch(const World& w, int i, const Solid& s, const Stuff& m, Pull& p, real h, real slack) {
    Node& n = node[i];
    const real k = 10 * m.young * s.spacing, skin = real(0.001);
    if (w.walls)
      for (int a = 0; a < 3; a++) for (int end = 0; end < 2; end++) {
        const real d = (end ? w.size[a] - n.x[a] : n.x[a]) - skin;
        if (d >= 0) continue;
        Vec3 out;
        out[a] = end ? real(-1) : real(1);
        press(p, out, k, -d);
        rub(p, out, m.friction * k * -d, n.x - was[i], slack);
      }
    if (own[i]) {
      const int q = own[i] - 1;
      const Pierced& c = piercing[q];
      Vec3 there, moved;
      for (int v = 0; v < 4; v++) there += node[tet[c.tet].n[v]].x * c.share[v], moved += node[tet[c.tet].n[v]].v * c.share[v];
      const real d = c.depth - dot(n.x - there, c.normal), soft = min(2 * m.young * s.spacing, n.mass / (h * h));
      against[q] = {};
      if (d > 0) {
        press(p, c.normal, soft, d);
        against[q] = c.normal * (soft * d) + rub(p, c.normal, m.friction * soft * d, n.x - was[i] - moved * h, slack);
      }
    }
  }
  // A force on a point inside a tetrahedron, shared among its vertices.
  void pushAt(const Pierced& c, Vec3 impulse) {
    if (solid[node[tet[c.tet].n[0]].solid].asleep) return;
    real squares = 0;
    for (int v = 0; v < 4; v++) squares += c.share[v] * c.share[v] / node[tet[c.tet].n[v]].mass;
    const real size = length(impulse), most = real(1) / max(squares, real(1e-9));  // no more than a metre per second at once
    if (size > most) impulse = impulse * (most / size);
    for (int v = 0; v < 4; v++) node[tet[c.tet].n[v]].v += impulse * (c.share[v] / node[tet[c.tet].n[v]].mass);
  }
  // Places where a stiff body and a soft one are in each other: a vertex of the soft one, or a corner of the stiff one.
  // `normal` pushes the stiff body away; overlap = offset - normal . (stiff point - soft point).
  struct Met { int guest, count, n[4]; real share[4]; Vec3 arm, normal, soft; real offset, k, friction; };
  void find(const World& w) {
    met = 0;
    for (int i = 0; i < nodes; i++) {
      firstMet[i] = -1;
      const Node& n = node[i];
      if (!n.skin || solid[n.solid].asleep) continue;
      for (int q = 0; q < guests; q++) {
        Vec3 out;
        if (length(n.x - guest[q].x) > w.body[guest[q].body].radius + real(0.03)) continue;
        const real d = outside(w, guest[q], n.x, facing[i], out);
        if (d < real(0.004)) { const int id[4] = {i, i, i, i}; const real one[4] = {1, 0, 0, 0}; join(w, q, n.x - guest[q].x, out * -1, real(0.001) - d, 1, id, one); }
      }
    }
    for (int k = 0; k < corners; k++) {
      const Pierced& c = poke[k];
      const Tet& e = tet[c.tet];
      Vec3 there;
      for (int v = 0; v < 4; v++) there += node[e.n[v]].x * c.share[v];
      join(w, c.node, c.arm, c.normal, c.depth - dot(guest[c.node].x + c.arm - there, c.normal), 4, e.n, c.share);
    }
    for (int k = 0; k < met; k++) for (int v = 0; v < meeting[k].count; v++) { const int i = meeting[k].n[v]; next[k * 4 + v] = firstMet[i]; firstMet[i] = k * 4 + v; }
  }
  void join(const World& w, int g, Vec3 arm, Vec3 normal, real depth, int count, const int* n, const real* share) {
    if (met >= maxMet) return;
    Met& c = meeting[met++];
    c.guest = g; c.count = count; c.arm = arm; c.normal = normal; c.soft = {};
    const Solid& s = solid[node[n[0]].solid];
    const Stuff& m = w.stuff[s.stuff];
    for (int v = 0; v < 4; v++) { c.n[v] = n[v]; c.share[v] = share[v]; if (v < count) c.soft += was[n[v]] * share[v]; }
    c.k = m.young * s.spacing;
    c.friction = min(m.friction, w.stuff[w.body[guest[g].body].stuff].friction * real(1.5));
    Vec3 now;
    for (int v = 0; v < count; v++) now += node[n[v]].x * share[v];
    c.offset = depth + dot(normal, guest[g].x + arm - now);
  }
  // Force on the stiff body, and how it stiffens.
  bool contact(const Met& c, real slack, Pull& p) const {
    const Guest& g = guest[c.guest];
    Vec3 soft;
    for (int v = 0; v < c.count; v++) soft += node[c.n[v]].x * c.share[v];
    const Vec3 stiff_ = g.x + c.arm + cross(g.bend, c.arm);
    const real d = c.offset - dot(c.normal, stiff_ - soft);
    if (d <= 0) return false;
    press(p, c.normal, c.k, d);
    rub(p, c.normal, c.friction * c.k * d, (stiff_ - g.start - c.arm) - (soft - c.soft), slack);
    return true;
  }
  // Correcting an overlap must not throw bodies apart: bodies in touch leave each other only as fast as the rubber moves them
  // together, so their difference of speed is taken away, but by no more than the contact has given.
  void part(real h) {
    for (int round = 0; round < 3; round++)
      for (int k = 0; k < met; k++) {
        const Met& c = meeting[k];
        Guest& g = guest[c.guest];
        Vec3 soft, v = g.v + cross(g.w, c.arm);
        real give = ease(g, c.arm, c.normal);
        for (int q = 0; q < c.count; q++) {
          const Node& n = node[c.n[q]];
          soft += n.x * c.share[q]; v = v - n.v * c.share[q]; give += c.share[q] * c.share[q] / n.mass;
        }
        const real d = c.offset - dot(c.normal, g.x + c.arm + cross(g.bend, c.arm) - soft), away = dot(v, c.normal), given = c.k * d * h;
        if (d <= 0) continue;
        Vec3 p = c.normal * clamp(away / give, -given, given), slide = (v - c.normal * away) * (real(0.5) / give);
        const real size = length(slide), limit = c.friction * given;
        p += size > limit ? slide * (limit / size) : slide;
        g.v = g.v - p * g.inverseMass;
        g.w = g.w - g.inverseInertia * cross(c.arm, p);
        for (int q = 0; q < c.count; q++) node[c.n[q]].v += p * (c.share[q] / node[c.n[q]].mass);
      }
  }
  // How readily a stiff body gives way at a point: 1/kg.
  static real ease(const Guest& g, Vec3 arm, Vec3 n) {
    const Vec3 c = cross(arm, n);
    return g.inverseMass + dot(c, g.inverseInertia * c);
  }
  // The place of a stiff body that balances its inertia and all its contacts: six equations.
  void settle(Guest& g, int q, real h, real slack) {
    if (g.inverseMass <= 0) return;
    const real inv = 1 / (h * h);
    real a[6][7] = {};
    const Mat3 inertia = inverse(g.inverseInertia).full();
    const Vec3 lag = g.aim - g.x, turn = g.aimBend - g.bend;
    const Vec3 torque = inertia * turn * inv;
    for (int r = 0; r < 3; r++) {
      a[r][r] = inv / g.inverseMass;
      a[r][6] = lag[r] * inv / g.inverseMass;
      a[r + 3][6] = torque[r];
      for (int c = 0; c < 3; c++) a[r + 3][c + 3] = inertia(r, c) * inv;
    }
    bool any = false;
    for (int k = 0; k < met; k++) {
      const Met& c = meeting[k];
      if (c.guest != q) continue;
      Pull p;
      if (!contact(c, slack, p)) continue;
      any = true;
      const Mat3 m = p.stiff.full();
      const Vec3 t = cross(c.arm, p.force), r = c.arm;
      const real x[3][3] = {{0, -r.z, r.y}, {r.z, 0, -r.x}, {-r.y, r.x, 0}};  // cross product with the arm
      real mx[3][3] = {};  // stiff * x
      for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int l = 0; l < 3; l++) mx[i][j] += m(i, l) * x[l][j];
      for (int i = 0; i < 3; i++) {
        a[i][6] += p.force[i];
        a[i + 3][6] += t[i];
        for (int j = 0; j < 3; j++) {
          a[i][j] += m(i, j);
          a[i][j + 3] -= mx[i][j];
          a[j + 3][i] -= mx[i][j];
          for (int l = 0; l < 3; l++) a[i + 3][j + 3] += x[l][i] * mx[l][j];
        }
      }
    }
    if (!any) { g.x = g.aim; g.bend = g.aimBend; return; }
    g.felt = true;
    for (int c = 0; c < 6; c++)
      for (int r = c + 1; r < 6; r++) {
        const real f = a[r][c] / a[c][c];
        for (int k = c; k < 7; k++) a[r][k] -= f * a[c][k];
      }
    for (int r = 5; r >= 0; r--) {
      for (int k = r + 1; k < 6; k++) a[r][6] -= a[r][k] * a[k][6];
      a[r][6] /= a[r][r];
    }
    g.x += Vec3{a[0][6], a[1][6], a[2][6]};
    g.bend += Vec3{a[3][6], a[4][6], a[5][6]};
  }

  // Rolling and trembling that is too slow to see fades, and then the body is at rest for good.
  void rest(World& w, Solid& s, real dt) {
    real most = 0;
    auto lies = [&](const Guest& g) { return g.felt && g.inverseMass > 0 && near(s, g.x, w.body[g.body].radius); };
    for (int k = 0; k < guests; k++) if (lies(guest[k])) most = max(most, dot(guest[k].v, guest[k].v));
    for (int i = s.node; i < s.node + s.nodes; i++) most = max(most, dot(node[i].v, node[i].v));
    s.fastest = sqrt(most);
    // Rubber that rolls keeps bending and warming: its rolling friction is about 0.02 of its weight.
    if (w.walls && s.lo.y < real(0.004) && s.fastest > 0) {
      const real keep = max(1 - real(0.02 * 9.81) * dt / s.fastest, 0);
      for (int i = s.node; i < s.node + s.nodes; i++) node[i].v = node[i].v * keep;
    }
    s.calm = most < real(0.1 * 0.1) ? s.calm + dt : real(0);
    if (s.calm < real(0.25)) return;
    const real keep = exp(-6 * dt);
    for (int i = s.node; i < s.node + s.nodes; i++) node[i].v = node[i].v * keep;
    if (s.calm < real(0.9)) return;
    s.asleep = true;
    for (int k = 0; k < guests; k++) if (lies(guest[k])) { Body& b = w.body[guest[k].body]; b.calm = Body::sleepAfter; b.v = b.w = b.push = b.twist = {}; }
    for (int i = s.node; i < s.node + s.nodes; i++) node[i].v = {};
    s.fastest = 0;
  }

  static constexpr int maxPierced = 1500, maxCorners = 400;
  static constexpr int maxMet = 1500;
  Met meeting[maxMet];
  int met = 0, firstMet[maxNodes], next[maxMet * 4];  // contacts of each vertex, chained
  int first[maxNodes + 1], fill[maxNodes];
  Corner corner[maxTets * 4];
  Vec3 was[maxNodes], aim[maxNodes], look[maxNodes];
  Guest guest[maxNear];
  int guests = 0;
  Pierced piercing[maxPierced];
  Pierced poke[maxCorners];
  Vec3 against[maxPierced], facing[maxNodes];
  int pierced = 0, corners = 0, own[maxNodes] = {};  // own: number of the vertex among the pierced, or 0
};

}  // namespace stiff
