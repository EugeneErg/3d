// Where two convex pieces touch. One direction for the whole pair, that in which they overlap least or stand apart most: a face
// of one, a face of the other, or across two edges (separating axes; the edges are paired on the Gauss map, Gregorius 2013).
// Then the face that meets it is trimmed by the sides of the first, and what is left are the places of contact. When every corner
// chose a direction for itself, corners of thin plates pushed against each other and heaps of splinters never came to rest.
#pragma once
#include "polyhedron.hpp"

namespace stiff {

class Meeting {
 public:
  // Tells `touch(feature, place on b, normal from b to a, gap)` for each place no farther than m.
  // When do two pieces that fly at each other meet, if a moves by u against b? They go on by as much as surely keeps them apart
  // (conservative advancement), so nothing is skipped however fast it is. Returns -1 if not within the time.
  real meets(const Polyhedron& a, Vec3 xa, const Mat3& ra, const Polyhedron& b, Vec3 xb, const Mat3& rb, Vec3 u, real time) {
    place(b, xb, rb, two);
    real t = 0;
    for (int k = 0; k < 24; k++) {
      place(a, xa + u * t, ra, one);
      int fa = -1, fb = -1, ea = -1, eb = -1;
      real sa = -1e30f, sb = -1e30f, se = -1e30f;
      Vec3 axis;
      if (!apart(a, one, b, two, real(1e29), fa, sa) || !apart(b, two, a, one, real(1e29), fb, sb)) return -1;
      pair(a, b, real(1e29), se, ea, eb, axis);
      const real best = max(max(sa, sb), se);
      if (best < real(0.0015)) return t;
      const Vec3 n = best == se ? axis : best == sa ? one.normal[fa] : two.normal[fb] * -1;  // from a to b
      const real pace = dot(u, n);
      if (pace <= real(1e-4)) return -1;
      t += (best - real(0.001)) / pace;
      if (t > time) return -1;
    }
    return t;
  }
  template <class F>
  void operator()(const Polyhedron& a, Vec3 xa, const Mat3& ra, const Polyhedron& b, Vec3 xb, const Mat3& rb, real m, F&& touch, bool flying = false) {
    place(a, xa, ra, one);
    place(b, xb, rb, two);
    int fa = -1, fb = -1, ea = -1, eb = -1;
    real sa = -1e30f, sb = -1e30f, se = -1e30f;
    if (!apart(a, one, b, two, m, fa, sa) || !apart(b, two, a, one, m, fb, sb)) return;
    Vec3 axis;
    pair(a, b, m, se, ea, eb, axis);
    const real best = max(max(sa, sb), se);
    if (best < -real(0.05) || best > m) return;
    // Nearly equal directions all hold, each the less the worse it is. To take only the best meant that a plate leaned now on an
    // edge and now on a face, and dropped a little at every change.
    auto worse = [&](real s) { return 2 * (best - s); };
    constexpr real near = real(0.0015);
    if (ea >= 0 && best - se < near) {  // nearest places of two edges
      const Vec3 p = one.at[one.edge[ea].u], q = two.at[two.edge[eb].u], d1 = one.at[one.edge[ea].v] - p, d2 = two.at[two.edge[eb].v] - q, r = p - q;
      const real aa = dot(d1, d1), bb = dot(d2, d2), ab = dot(d1, d2), c = dot(d1, r), f = dot(d2, r), under = aa * bb - ab * ab;
      const real s = under > real(1e-12) ? clamp((ab * f - c * bb) / under, 0, 1) : real(0.5), t = clamp((ab * s + f) / bb, 0, 1);
      touch(1 << 20 | (ea * 128 + eb), q + d2 * t, axis * -1, se + worse(se));
    }
    if (flying) {
      // After the first touch they will turn, and the rest of the step must not let them through: every place where one hangs
      // over a face of the other is watched.
      trim(b, two, fb, a, one, m, [&](int k, Vec3 x, real gap) { if (gap > -real(0.001)) touch(k, x - two.normal[fb] * gap, two.normal[fb], gap); });
      trim(a, one, fa, b, two, m, [&](int k, Vec3 x, real gap) { if (gap > -real(0.001)) touch(1 << 19 | k, x, one.normal[fa] * -1, gap); });
      return;
    }
    if (best - sb < near) trim(b, two, fb, a, one, m, [&](int k, Vec3 x, real gap) { touch(k, x - two.normal[fb] * gap, two.normal[fb], gap + worse(sb)); });
    if (best - sa < near) trim(a, one, fa, b, two, m, [&](int k, Vec3 x, real gap) { touch(1 << 19 | k, x, one.normal[fa] * -1, gap + worse(sa)); });
  }

 private:
  struct Edge { short u, v, f, g; };
  struct Placed { Vec3 at[Polyhedron::maxVertices], normal[Polyhedron::maxFaces], middle; real distance[Polyhedron::maxFaces]; Edge edge[Polyhedron::maxLoop / 2 + 1]; int edges; } one, two;
  short side[Polyhedron::maxVertices][Polyhedron::maxVertices];

  static void place(const Polyhedron& p, Vec3 x, const Mat3& r, Placed& o) {
    o.middle = {};
    for (int i = 0; i < p.vertices; i++) o.at[i] = x + r * p.vertex[i], o.middle += o.at[i];
    o.middle = o.middle * (1 / real(p.vertices));
    for (int f = 0; f < p.faces; f++) o.normal[f] = r * p.face[f].normal, o.distance[f] = p.face[f].distance + dot(o.normal[f], x);
    o.edges = -1;
  }
  // The face of a that stands farthest from b. False if they are apart by more than m, or if only a cut inside the body of a faces b.
  static bool apart(const Polyhedron& a, const Placed& o, const Polyhedron& b, const Placed& other, real m, int& best, real& most) {
    for (int f = 0; f < a.faces; f++) {
      real least = 1e30f;
      for (int i = 0; i < b.vertices; i++) least = min(least, dot(o.normal[f], other.at[i]));
      least -= o.distance[f];
      if (a.face[f].neighbour >= 0) { if (least > real(0.0005)) return false; continue; }
      if (least > m) return false;
      if (least > most) most = least, best = f;
    }
    return best >= 0;
  }
  void edges(const Polyhedron& p, Placed& o) {
    if (o.edges >= 0) return;
    o.edges = 0;
    for (int i = 0; i < p.vertices; i++) for (int k = 0; k < p.vertices; k++) side[i][k] = -1;
    for (int f = 0; f < p.faces; f++) for (int k = 0; k < p.face[f].count; k++) side[p.loop[p.face[f].first + k]][p.loop[p.face[f].first + (k + 1) % p.face[f].count]] = short(f);
    for (int f = 0; f < p.faces; f++) for (int k = 0; k < p.face[f].count; k++) {
      const int u = p.loop[p.face[f].first + k], v = p.loop[p.face[f].first + (k + 1) % p.face[f].count], g = side[v][u];
      if (u > v || g < 0 || (p.face[f].neighbour >= 0 && p.face[g].neighbour >= 0)) continue;
      o.edge[o.edges++] = {short(u), short(v), short(f), short(g)};
    }
  }
  void pair(const Polyhedron& a, const Polyhedron& b, real m, real& most, int& ea, int& eb, Vec3& axis) {
    edges(a, one);
    edges(b, two);
    for (int i = 0; i < one.edges; i++) {
      const Edge& e = one.edge[i];
      const Vec3 p = one.at[e.u], along = one.at[e.v] - p, n1 = one.normal[e.f], n2 = one.normal[e.g];
      for (int j = 0; j < two.edges; j++) {
        const Edge& h = two.edge[j];
        const Vec3 c = two.normal[h.f] * -1, d = two.normal[h.g] * -1, other = two.at[h.v] - two.at[h.u];
        // arcs of the two edges on the sphere of directions must cross
        const real cba = dot(c, along), dba = dot(d, along), adc = dot(n1, other), bdc = dot(n2, other);
        if (cba * dba >= 0 || adc * bdc >= 0) continue;
        const Vec3 ba = cross(n2, n1), dc = cross(d, c);
        if (dot(c, ba) * dot(n2, dc) <= 0) continue;
        Vec3 n = cross(along, other);
        const real l2 = dot(n, n);
        if (l2 < real(0.01) * dot(along, along) * dot(other, other)) continue;  // nearly parallel: a face tells it better
        n = n * (1 / sqrt(l2));
        if (dot(n, p - one.middle) < 0) n = n * -1;
        const real gap = dot(n, two.at[h.u] - p);
        if (gap > most) { most = gap; ea = i; eb = j; axis = n; if (gap > m) return; }
      }
    }
  }
  // What of the face of b that looks at face f of a lies over it, and how high.
  template <class F>
  void trim(const Polyhedron& a, const Placed& o, int f, const Polyhedron& b, const Placed& other, real m, F&& place_) {
    const Vec3 n = o.normal[f];
    int facing = -1;
    real low = 1e30f;
    for (int g = 0; g < b.faces; g++) if (b.face[g].neighbour < 0) { const real d = dot(n, other.normal[g]); if (d < low) low = d, facing = g; }
    if (facing < 0) return;
    constexpr int room = 96;
    struct Corner { Vec3 x; int id; } now[room], next[room];
    int count = 0;
    const Face& w = b.face[facing];
    for (int k = 0; k < w.count; k++) now[count++] = {other.at[b.loop[w.first + k]], b.loop[w.first + k]};
    const Face& base = a.face[f];
    for (int k = 0; k < base.count && count; k++) {
      const Vec3 u = o.at[a.loop[base.first + k]], v = o.at[a.loop[base.first + (k + 1) % base.count]], out = cross(v - u, n);
      int left = 0;
      for (int i = 0; i < count && left + 2 < room; i++) {
        const Corner &p = now[i], &q = now[(i + 1) % count];
        const real x = dot(out, p.x - u), y = dot(out, q.x - u);
        if (x <= 0) next[left++] = p;
        if ((x <= 0) != (y <= 0)) next[left++] = {p.x + (q.x - p.x) * (x / (x - y)), 128 + k * 128 + (x <= 0 ? p.id : q.id) % 128};
      }
      count = left;
      for (int i = 0; i < count; i++) now[i] = next[i];
    }
    for (int i = 0; i < count; i++) {
      const real gap = dot(n, now[i].x) - o.distance[f];
      if (gap <= m) place_(now[i].id, now[i].x, gap);
    }
  }
};

}  // namespace stiff
