// Thin metal: a net of triangles that is fine where it was struck. Every triangle is a small slab, moved only across the sheet, so
// slabs stay convex and fit each other without gaps.
#pragma once
#include "math.hpp"

namespace stiff {

struct Sheet {
  static constexpr int maxNodes = 1800, maxTris = 2600;
  struct Node { real x, y, w; } node[maxNodes];  // place in the plane and how far it has been pushed out of it
  struct Tri { short a, b, c; int piece; } tri[maxTris];  // a-b is the side that is halved next
  int body = -1, nodes = 0, tris = 0;
  real half = 0, wide[2] = {0, 0};
  Vec3 origin;  // of the net in the frame of the body
  Mat3 frame;   // columns: two along the sheet, one across it

  Vec3 at(int n) const { return origin + frame.column[0] * node[n].x + frame.column[1] * node[n].y + frame.column[2] * node[n].w; }

  void open(real hx, real hy) {
    wide[0] = hx; wide[1] = hy;
    const real cell = min(hx, hy);
    const int nx = int(2 * hx / cell + real(0.5)), ny = int(2 * hy / cell + real(0.5));
    nodes = tris = 0;
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) node[nodes++] = {hx * (2 * real(i) / real(nx) - 1), hy * (2 * real(j) / real(ny) - 1), 0};
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
      const short p = short(i + j * (nx + 1)), q = short(p + 1), r = short(p + nx + 1), s = short(r + 1);
      if ((i + j) & 1) tri[tris++] = {q, r, p, -1}, tri[tris++] = {r, q, s, -1};
      else tri[tris++] = {s, p, q, -1}, tri[tris++] = {p, s, r, -1};
    }
  }
  // The triangle on the other side of an edge.
  int across(int t, int a, int b) const {
    for (int k = 0; k < tris; k++) if (k != t) {
      const Tri& q = tri[k];
      if ((q.a == a || q.b == a || q.c == a) && (q.a == b || q.b == b || q.c == b)) return k;
    }
    return -1;
  }
  bool room() const { return nodes + 2 < maxNodes && tris + 3 < maxTris; }
  // Halving by the newest corner (Mitchell 1989): neighbours are halved together, so no corner ever lies on a side.
  void halve(int t) {
    for (int guard = 0; guard < 40 && room(); guard++) {
      const Tri own = tri[t];
      const int n = across(t, own.a, own.b);
      if (n >= 0 && !((tri[n].a == own.a && tri[n].b == own.b) || (tri[n].a == own.b && tri[n].b == own.a))) { halve(n); continue; }
      const Node &p = node[own.a], &q = node[own.b];
      const short m = short(nodes);
      node[nodes++] = {(p.x + q.x) / 2, (p.y + q.y) / 2, (p.w + q.w) / 2};
      const int both[2] = {t, n};
      for (int k : both) if (k >= 0) { const Tri o = tri[k]; tri[k] = {o.c, o.a, m, -1}; tri[tris++] = {o.b, o.c, m, -1}; }
      return;
    }
  }
  real side(int t) const { const Node &p = node[tri[t].a], &q = node[tri[t].b]; return sqrt((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y)); }
  real far(int t, real x, real y) const {
    const real u = (node[tri[t].a].x + node[tri[t].b].x) / 2 - x, v = (node[tri[t].a].y + node[tri[t].b].y) / 2 - y;
    return sqrt(u * u + v * v);
  }
  void refine(real x, real y, real radius) {
    for (bool more = true; more && room();) {
      more = false;
      for (int t = 0; t < tris && room(); t++) {
        const real l = side(t);
        if (l > max(radius * real(0.75), real(0.9) * (far(t, x, y) - l / 2))) halve(t), more = true;
      }
    }
  }
  // Takes out a round piece; corners near the rim move onto it.
  void punch(real x, real y, real radius) {
    for (int n = 0; n < nodes; n++) {
      const real u = node[n].x - x, v = node[n].y - y, r = sqrt(u * u + v * v);
      if (abs(r - radius) > real(0.3) * radius || abs(abs(node[n].x) - wide[0]) < real(1e-5) || abs(abs(node[n].y) - wide[1]) < real(1e-5)) continue;
      const Node was = node[n];
      node[n].x = x + u * radius / r; node[n].y = y + v * radius / r;
      for (int t = 0; t < tris; t++) if ((tri[t].a == n || tri[t].b == n || tri[t].c == n) && !(sound(t))) { node[n] = was; break; }
    }
    for (int t = 0; t < tris;) {
      const Node &a = node[tri[t].a], &b = node[tri[t].b], &c = node[tri[t].c];
      const real u = (a.x + b.x + c.x) / 3 - x, v = (a.y + b.y + c.y) / 3 - y;
      if (u * u + v * v < radius * radius) tri[t] = tri[--tris]; else t++;
    }
  }
  // Corners that belong to no triangle any more give their places back.
  void tidy() {
    static short now[maxNodes];
    for (int k = 0; k < nodes; k++) now[k] = -1;
    int kept = 0;
    for (int t = 0; t < tris; t++) now[tri[t].a] = now[tri[t].b] = now[tri[t].c] = 0;
    for (int k = 0; k < nodes; k++) if (now[k] == 0) node[kept] = node[k], now[k] = short(kept++);
    nodes = kept;
    for (int t = 0; t < tris; t++) tri[t].a = now[tri[t].a], tri[t].b = now[tri[t].b], tri[t].c = now[tri[t].c];
  }
  real area(int t) const { const Node &a = node[tri[t].a], &b = node[tri[t].b], &c = node[tri[t].c]; return abs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) / 2; }
  // Which triangles still hang together, side by side: a number for each, and how many such parts there are.
  int groups(short* group) const {
    static short stack[maxTris];
    int many = 0;
    for (int t = 0; t < tris; t++) group[t] = -1;
    for (int t = 0; t < tris; t++) {
      if (group[t] >= 0) continue;
      int put = 0;
      stack[put++] = short(t); group[t] = short(many);
      while (put) {
        const Tri o = tri[stack[--put]];
        const int own = stack[put], e[3][2] = {{o.a, o.b}, {o.b, o.c}, {o.c, o.a}};
        for (auto& s : e) { const int n = across(own, s[0], s[1]); if (n >= 0 && group[n] < 0) group[n] = short(many), stack[put++] = short(n); }
      }
      many++;
    }
    return many;
  }
  bool sound(int t) const {  // not turned over and not a needle
    const Node &a = node[tri[t].a], &b = node[tri[t].b], &c = node[tri[t].c];
    const real twice = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x), l = side(t);
    return (twice > 0) == (turned(t) > 0) && abs(twice) > real(0.12) * l * l;
  }
  // Which way round corners go; halving keeps it.
  real turned(int) const { return way; }
  real way = 1;
  void learn() { const Node &a = node[tri[0].a], &b = node[tri[0].b], &c = node[tri[0].c]; way = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0 ? real(1) : real(-1); }
};

// A round thing meets a thin sheet. The sheet is a membrane of metal that flows: a kink runs away from the place at sqrt(flow /
// density), behind it metal is stretched and holds with its full strength, and gives nothing back. A slow heavy ball makes a wide
// dent, a fast small one is through before the rest of the sheet has heard of it: both come out of the same equations.
struct Dent {
  static constexpr int most = 64;
  int rings = 0;
  real r[most], w[most], v[most], m[most];
  bool torn = false;
  real speed = 0;  // of the ball after it

  void press(real mass, real a, real speed_, real thick, real density, real flow, real stretch, real reach, bool held) {
    rings = 0;
    real at = 0, d = a / 6;
    while (rings < most && (at < reach || rings < 8)) { r[rings++] = at; at += d; d *= real(1.09); }
    for (int k = 0; k < rings; k++) {
      const real in = k ? (r[k - 1] + r[k]) / 2 : real(0), out = k + 1 < rings ? (r[k] + r[k + 1]) / 2 : r[k];
      m[k] = density * thick * real(3.14159) * (out * out - in * in); w[k] = v[k] = 0;
    }
    speed = speed_;
    torn = false;
    // Metal holds elastically, up to a thousandth of its length, until it flows; steps are as short as that asks at the slope there is.
    const real hard = 3 * flow, soft = 1000, turn_ = flow * thick * thick / 4 * real(6.28318), wave = sqrt(flow / density);
    const real flap = real(0.4) / sqrt(40 * turn_ / (r[1] * m[1]));
    real z = 0, set[most] = {}, bent[most] = {};  // stretch and slope that stay
    int first = 0;  // rings before it have been torn out
    real steep = 0;
    for (int n = 0; n < 30000; n++) {
      const real step = min(flap, real(0.3) * r[1] / (wave * sqrt(1 + soft * steep * steep)));
      const bool over = torn || speed <= v[0];
      steep = real(0.05);
      real force[most];
      for (int k = first; k < rings; k++) force[k] = 0;
      for (int k = first; k + 1 < rings; k++) {
        const real gap = r[k + 1] - r[k], s = (w[k] - w[k + 1]) / gap, long_ = sqrt(1 + s * s), strain = s * s / (1 + long_);
        if (strain > stretch) { torn = true; first = k + 1; break; }
        steep = max(steep, abs(s));
        real pull = max(soft * (strain - set[k]), 0);
        if (pull > 1) set[k] = strain - 1 / soft, pull = 1;
        pull *= flow * thick * s / long_ * real(3.14159) * (r[k] + r[k + 1]);
        real bend = (s - bent[k]) * 10;  // turning a plate until it flows
        if (abs(bend) > 1) bend = bend > 0 ? real(1) : real(-1), bent[k] = s - bend / 10;
        pull += bend * turn_;
        const real calm = m[k] * m[k + 1] / (m[k] + m[k + 1]) * (v[k] - v[k + 1]) * min(step * wave / r[1] * (over ? real(3) : real(0.2)), real(0.3));
        force[k] -= pull * step + calm; force[k + 1] += pull * step + calm;
      }
      if (!torn)
        for (int k = 0; k < rings && r[k] < a; k++) {
          const real skin = z - (a - sqrt(a * a - r[k] * r[k]));
          if (skin < w[k] || speed <= v[k]) continue;
          const real u = speed - v[k], ring = m[k] / (density * thick);
          // At one speed from the first touch; only where that takes more than metal bears does the ball sink into it.
          const real push = mass * m[k] / (mass + m[k]) * u - force[k], bears = (hard + density * u * u / 2) * ring * step;
          force[k] += min(push, bears); speed -= min(push, bears) / mass;
          if (push <= bears) { w[k] = skin; continue; }
          if (skin - w[k] > thick) { torn = true; first = k; while (first < rings && r[first] < a) first++; break; }
        }
      real fastest = 0;
      for (int k = first; k < rings; k++) {
        v[k] += force[k] / m[k];
        if (held && k + 1 == rings) v[k] = 0;
        w[k] += v[k] * step;
        fastest = max(fastest, abs(v[k] - v[rings - 1]));
      }
      z += speed * step;
      if (fastest < real(0.02) * speed_ && (torn || speed <= v[0] + real(0.02) * speed_)) break;
    }
    for (int k = 0; k < first; k++) w[k] = w[first < rings ? first : rings - 1];
    const real rest = w[rings - 1];
    for (int k = 0; k < rings; k++) w[k] -= rest;
  }
  real deep(real x) const {
    for (int k = 1; k < rings; k++) if (x < r[k]) return w[k - 1] + (w[k] - w[k - 1]) * (x - r[k - 1]) / (r[k] - r[k - 1]);
    return 0;
  }
};

}  // namespace stiff
