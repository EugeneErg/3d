// Convex polyhedra: cutting, volume, moments. Pure geometry.
#pragma once
#include "math.hpp"

namespace stiff {

struct Face {
  Vec3 normal;       // outward
  real distance = 0; // normal . x = distance on the face
  int neighbour = -1;  // piece on the other side while they hold together, -1 for a free surface
  bool fresh = false;  // appeared by fracture
  short first = 0, count = 0;
  float skin = 293, coal = 0;  // of matter that burns: K; kg/m2 of gas that has left through it
};

struct Polyhedron {
  static constexpr int maxVertices = 72, maxFaces = 40, maxLoop = 220;
  int vertices = 0, faces = 0, loops = 0;
  Vec3 vertex[maxVertices];
  Face face[maxFaces];
  unsigned char loop[maxLoop];

  static Polyhedron box(Vec3 h) {
    Polyhedron p;
    for (int i = 0; i < 8; i++) p.vertex[i] = {i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z};
    p.vertices = 8;
    static constexpr unsigned char ring[6][4] = {{0, 4, 6, 2}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 2, 3, 1}, {4, 5, 7, 6}};
    for (int f = 0; f < 6; f++) {
      Face& a = p.face[p.faces++];
      a.normal = Vec3{};
      a.normal[f / 2] = f & 1 ? real(1) : real(-1);
      a.distance = h[f / 2];
      a.first = short(p.loops);
      a.count = 4;
      for (int k = 0; k < 4; k++) p.loop[p.loops++] = ring[f][k];
    }
    return p;
  }

  // Six quadrilaterals over eight corners, numbered as in a box.
  static Polyhedron block(const Vec3 corner[8]) {
    Polyhedron p = box({1, 1, 1});
    for (int i = 0; i < 8; i++) p.vertex[i] = corner[i];
    for (int f = 0; f < 6; f++) {
      Face& a = p.face[f];
      const Vec3 v[4] = {corner[p.loop[a.first]], corner[p.loop[a.first + 1]], corner[p.loop[a.first + 2]], corner[p.loop[a.first + 3]]};
      a.normal = unit(cross(v[2] - v[0], v[3] - v[1]));
      a.distance = dot(a.normal, v[0] + v[1] + v[2] + v[3]) / 4;
    }
    return p;
  }

  // Draws it together towards a point, by its own share along each axis.
  void squeeze(Vec3 to, Vec3 scale) {
    for (int v = 0; v < vertices; v++) for (int a = 0; a < 3; a++) vertex[v][a] = to[a] + (vertex[v][a] - to[a]) * scale[a];
    for (int f = 0; f < faces; f++) {
      Face& o = face[f];
      for (int a = 0; a < 3; a++) o.normal[a] /= scale[a];
      o.normal = unit(o.normal);
      real sum = 0;
      for (int k = 0; k < o.count; k++) sum += dot(o.normal, vertex[loop[o.first + k]]);
      o.distance = sum / o.count;
    }
  }

  // Keeps the part where normal . x <= distance. Returns false when nothing is left.
  bool cut(Vec3 normal, real distance, int neighbour, bool fresh) {
    real side[maxVertices], far = -1e30f, near = 1e30f;
    for (int i = 0; i < vertices; i++) {
      side[i] = dot(normal, vertex[i]) - distance;
      far = max(far, side[i]);
      near = min(near, side[i]);
    }
    constexpr real tiny = 1e-6f;
    if (far <= tiny) return true;
    if (near >= -tiny) { vertices = faces = loops = 0; return false; }

    Polyhedron out;
    int kept[maxVertices];
    for (int i = 0; i < vertices; i++) {
      kept[i] = -1;
      if (side[i] <= 0) kept[i] = out.vertices, out.vertex[out.vertices++] = vertex[i];
    }
    struct Edge { unsigned char a, b, v; } edge[maxVertices];
    int edges = 0;
    auto crossing = [&](int a, int b) {
      if (a > b) { int t = a; a = b; b = t; }
      for (int e = 0; e < edges; e++) if (edge[e].a == a && edge[e].b == b) return int(edge[e].v);
      if (out.vertices >= maxVertices) return -1;
      real t = side[a] / (side[a] - side[b]);
      out.vertex[out.vertices] = vertex[a] + (vertex[b] - vertex[a]) * t;
      edge[edges++] = {(unsigned char)a, (unsigned char)b, (unsigned char)out.vertices};
      return out.vertices++;
    };
    for (int f = 0; f < faces; f++) {
      Face a = face[f];
      int start = out.loops;
      for (int k = 0; k < a.count; k++) {
        int u = loop[a.first + k], w = loop[a.first + (k + 1) % a.count];
        if (out.loops + 2 >= maxLoop) return true;  // too complex: leave uncut
        if (kept[u] >= 0) out.loop[out.loops++] = (unsigned char)kept[u];
        if ((side[u] <= 0) != (side[w] <= 0)) {
          int v = crossing(u, w);
          if (v < 0) return true;
          out.loop[out.loops++] = (unsigned char)v;
        }
      }
      if (out.loops - start < 3) { out.loops = start; continue; }
      a.first = short(start);
      a.count = short(out.loops - start);
      out.face[out.faces++] = a;
    }
    if (edges < 3 || out.faces >= maxFaces || out.loops + edges >= maxLoop) return edges < 3 ? (*this = out, true) : true;
    // The new face: crossing points in order around their middle.
    Vec3 middle;
    for (int e = 0; e < edges; e++) middle += out.vertex[edge[e].v] * (1 / real(edges));
    Vec3 u = unit(abs(normal.x) < real(0.6) ? cross(normal, Vec3{1, 0, 0}) : cross(normal, Vec3{0, 1, 0})), w = cross(normal, u);
    real key[maxVertices];
    for (int e = 0; e < edges; e++) {
      Vec3 d = out.vertex[edge[e].v] - middle;
      real a = dot(d, u), b = dot(d, w), s = abs(a) + abs(b) + real(1e-20);
      key[e] = b >= 0 ? 1 - a / s : 3 + a / s;
    }
    for (int e = 1; e < edges; e++)
      for (int k = e; k > 0 && key[k] < key[k - 1]; k--) {
        real t = key[k]; key[k] = key[k - 1]; key[k - 1] = t;
        Edge s = edge[k]; edge[k] = edge[k - 1]; edge[k - 1] = s;
      }
    Face cap;
    cap.normal = normal; cap.distance = distance; cap.neighbour = neighbour; cap.fresh = fresh;
    cap.first = short(out.loops); cap.count = short(edges);
    for (int e = 0; e < edges; e++) out.loop[out.loops++] = edge[e].v;
    out.face[out.faces++] = cap;
    *this = out;
    return true;
  }

  void move(Vec3 by) {
    for (int i = 0; i < vertices; i++) vertex[i] += by;
    for (int f = 0; f < faces; f++) face[f].distance += dot(face[f].normal, by);
  }

  void turn(const Mat3& r, Vec3 by) {
    for (int i = 0; i < vertices; i++) vertex[i] = r * vertex[i] + by;
    for (int f = 0; f < faces; f++) face[f].normal = r * face[f].normal, face[f].distance += dot(face[f].normal, by);
  }
  static Vec3 unit(Vec3 v) { return v * (1 / length(v)); }

  Vec3 middle(const Face& f, real& area) const {
    Vec3 o = vertex[loop[f.first]], sum;
    area = 0;
    for (int k = 1; k + 1 < f.count; k++) {
      Vec3 a = vertex[loop[f.first + k]], b = vertex[loop[f.first + k + 1]];
      real s = length(cross(a - o, b - o)) / 2;
      sum += (o + a + b) * (s / 3);
      area += s;
    }
    return area > 0 ? sum * (1 / area) : o;
  }
};

// Volume, centre and second moment (integral of x x^T) about the origin.
struct Moments {
  real volume = 0;
  Vec3 first;
  Sym3 second;

  void add(const Polyhedron& p, real share = 1) {  // share: how much of its matter is still there
    Vec3 o = p.vertex[0];
    for (int f = 0; f < p.faces; f++) {
      const Face& a = p.face[f];
      for (int k = 1; k + 1 < a.count; k++) {
        Vec3 v[4] = {o, p.vertex[p.loop[a.first]], p.vertex[p.loop[a.first + k]], p.vertex[p.loop[a.first + k + 1]]};
        real six = abs(dot(v[1] - o, cross(v[2] - o, v[3] - o))), vol = six / 6 * share;
        Vec3 s = v[0] + v[1] + v[2] + v[3];
        volume += vol;
        first += s * (vol / 4);
        auto square = [](Vec3 q) { return Sym3{q.x * q.x, q.y * q.y, q.z * q.z, q.x * q.y, q.x * q.z, q.y * q.z}; };
        second = second + (square(v[0]) + square(v[1]) + square(v[2]) + square(v[3]) + square(s)) * (vol / 20);
      }
    }
  }
  Vec3 centre() const { return first * (1 / volume); }
  // Inertia about the centre for unit density.
  Sym3 inertia() const {
    Vec3 c = centre();
    Sym3 m = second + Sym3{c.x * c.x, c.y * c.y, c.z * c.z, c.x * c.y, c.x * c.z, c.y * c.z} * -volume;
    real t = m.trace();
    return {t - m.xx, t - m.yy, t - m.zz, -m.xy, -m.xz, -m.yz};
  }
};

inline Sym3 inverse(Sym3 a) {
  Sym3 c = {a.yy * a.zz - a.yz * a.yz, a.xx * a.zz - a.xz * a.xz, a.xx * a.yy - a.xy * a.xy,
            a.xz * a.yz - a.xy * a.zz, a.xy * a.yz - a.xz * a.yy, a.xy * a.xz - a.xx * a.yz};
  return c * (1 / (a.xx * c.xx + a.xy * c.xy + a.xz * c.xz));
}
inline Vec3 operator*(Sym3 m, Vec3 v) {
  return {m.xx * v.x + m.xy * v.y + m.xz * v.z, m.xy * v.x + m.yy * v.y + m.yz * v.z, m.xz * v.x + m.yz * v.y + m.zz * v.z};
}

}  // namespace stiff
