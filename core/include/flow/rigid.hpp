// Where crystals touch each other matter no longer flows: a liquid of endless viscosity. In such matter nothing moves against its
// neighbour, so parcels that have set side by side are one piece, whose only motions are those of a rigid body (Carlson et al. 2004).
// Nothing is built anew: a parcel that sets stays where it is, and one that melts flows on.
#pragma once
#include "parcels.hpp"
#include "../stiff/body.hpp"

namespace flow {

using stiff::Quat;

class Rigid {
 public:
  static constexpr int most = 4000;
  struct Piece { bool used = false; int count = 0; bool lost = false; Quat turn; Vec3 now, rest; } piece[most];
  int pieces = 0;

  void close() { for (int p = 0; p < pieces; p++) piece[p] = Piece{}; pieces = 0; }

  // Which parcels are solid, and which of them hold together.
  void knit(const Grid& g, Matter& m) {
    bool any = false, torn = false;
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const bool solid = m.of(p).rigid(p.heat);
      if (!solid && p.piece) piece[p.piece - 1].lost = torn = true, p.piece = 0;
      any |= solid;
    }
    if (!any) { close(); return; }
    list(g, m);
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (p.piece || !m.of(p).rigid(p.heat)) continue;
      int own = -1;
      near(g, m, i, [&](int o) { const int q = m.parcel[o].piece - 1; if (q >= 0 && q != own) own = own < 0 ? q : merge(m, own, q); });
      if (own < 0) own = fresh();
      if (own < 0) return;
      Piece& q = piece[own];
      if (!q.count) q.now = q.rest = p.x, q.turn = Quat{};
      p.piece = own + 1; p.rest = q.rest + back(q.turn.matrix(), p.x - q.now); q.count++;
    }
    if (torn) part(g, m);
  }

  // The flow has moved each parcel its own way; a piece takes from that its momentum, its turning and the nearest rigid place.
  void hold(const Grid& g, Matter& m) {
    if (!pieces) return;
    for (int p = 0; p < pieces; p++) sum[p] = Sum{};
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      Sum& s = sum[p.piece - 1];
      s.mass += p.mass; s.x += p.x * p.mass; s.rest += p.rest * p.mass; s.v += p.v * p.mass; s.count++;
    }
    for (int p = 0; p < pieces; p++) {
      piece[p].count = sum[p].count;
      if (!sum[p].count) { piece[p].used = false; continue; }
      const real one = 1 / sum[p].mass;
      piece[p].now = sum[p].x * one; piece[p].rest = sum[p].rest * one; sum[p].v = sum[p].v * one;
    }
    const real own = g.h * g.h / 24;  // a parcel is a cube of half a cell: its inertia is m a^2 / 6
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      Sum& s = sum[p.piece - 1];
      const Piece& q = piece[p.piece - 1];
      const Vec3 a = p.x - q.now, b = p.rest - q.rest;
      for (int c = 0; c < 3; c++) s.shape.column[c] += a * (b[c] * p.mass);
      const Vec3 curl = {p.lean[2].y - p.lean[1].z, p.lean[0].z - p.lean[2].x, p.lean[1].x - p.lean[0].y};
      s.spin += (cross(a, p.v - s.v) + curl * (own / 2)) * p.mass;
      const real rr = dot(a, a) + own;
      s.inertia = s.inertia + Sym3{rr - a.x * a.x, rr - a.y * a.y, rr - a.z * a.z, -a.x * a.y, -a.x * a.z, -a.y * a.z} * p.mass;
    }
    for (int p = 0; p < pieces; p++) {
      if (!piece[p].used) continue;
      Sum& s = sum[p];
      s.w = stiff::solve(s.inertia, s.spin);
      if (s.count > 2) for (int k = 0; k < 8; k++) {  // the turn nearest to where parcels are (Mueller et al. 2016)
        const Mat3 r = piece[p].turn.matrix();
        Vec3 by;
        real along = 0;
        for (int c = 0; c < 3; c++) by += cross(r.column[c], s.shape.column[c]), along += dot(r.column[c], s.shape.column[c]);
        by = by * (1 / (abs(along) + s.mass * own * real(0.1)));
        if (dot(by, by) < real(1e-14)) break;
        piece[p].turn.turn(by);
      }
      s.frame = piece[p].turn.matrix();
      s.lo = s.hi = Vec3{};
    }
    const Vec3 size = g.size();
    const real edge = g.h * real(0.01);
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      Sum& s = sum[p.piece - 1];
      const Vec3 a = s.frame * (p.rest - piece[p.piece - 1].rest), w = s.w;
      p.x = piece[p.piece - 1].now + a;
      p.v = s.v + cross(w, a);
      p.lean[0] = {0, -w.z, w.y}; p.lean[1] = {w.z, 0, -w.x}; p.lean[2] = {-w.y, w.x, 0};
      for (int c = 0; c < 3; c++) s.lo[c] = max(s.lo[c], edge - p.x[c]), s.hi[c] = max(s.hi[c], p.x[c] - size[c] + edge);
    }
    // No part of it is let into a wall.
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      const Sum& s = sum[p.piece - 1];
      p.x += s.lo - s.hi;
      for (int c = 0; c < 3; c++) p.x[c] = clamp(p.x[c], edge, size[c] - edge);
    }
    for (int p = 0; p < pieces; p++) if (piece[p].used) piece[p].now += sum[p].lo - sum[p].hi;
  }

 private:
  struct Sum { real mass = 0; int count = 0; Vec3 x, rest, v, spin, w, lo, hi; Mat3 shape{}, frame{}; Sym3 inertia; } sum[most];
  int head[Grid::most], next[Matter::most], stack[Matter::most];
  bool seen[Matter::most], first[most], torn_[most];

  static Vec3 back(const Mat3& r, Vec3 v) { return {dot(r.column[0], v), dot(r.column[1], v), dot(r.column[2], v)}; }
  void list(const Grid& g, const Matter& m) {
    for (int e = 0; e < g.all; e++) head[e] = -1;
    for (int i = 0; i < m.count; i++) if (m.of(m.parcel[i]).rigid(m.parcel[i].heat)) { const int e = g.cellOf(m.parcel[i].x); next[i] = head[e]; head[e] = i; }
  }
  // Solid parcels whose cubes touch: they stand half a cell apart, along a side or a diagonal of it.
  template <class F>
  void near(const Grid& g, const Matter& m, int i, F&& f) const {
    const Vec3 x = m.parcel[i].x;
    const real far = g.h * g.h * real(0.55);
    int c[3];
    for (int a = 0; a < 3; a++) c[a] = int(clamp(x[a] / g.h, 0, real(g.n[a]) - real(0.01)));
    for (int k = c[2] - 1; k <= c[2] + 1; k++) for (int j = c[1] - 1; j <= c[1] + 1; j++) for (int h = c[0] - 1; h <= c[0] + 1; h++) {
      if (h < 0 || j < 0 || k < 0 || h >= g.n[0] || j >= g.n[1] || k >= g.n[2]) continue;
      for (int o = head[g.at(h, j, k)]; o >= 0; o = next[o]) if (o != i && m.parcel[o].what == m.parcel[i].what) { const Vec3 d = m.parcel[o].x - x; if (dot(d, d) < far) f(o); }
    }
  }
  int fresh() { for (int p = 0; p < most; p++) if (!piece[p].used) { piece[p] = Piece{}; piece[p].used = true; if (p >= pieces) pieces = p + 1; return p; } return -1; }
  int merge(Matter& m, int a, int b) {
    if (piece[b].count > piece[a].count) { const int t = a; a = b; b = t; }
    const Mat3 r = piece[a].turn.matrix();
    for (int i = 0; i < m.count; i++) { Parcel& p = m.parcel[i]; if (p.piece == b + 1) p.piece = a + 1, p.rest = piece[a].rest + back(r, p.x - piece[a].now); }
    piece[a].count += piece[b].count; piece[a].lost |= piece[b].lost;
    piece[b] = Piece{};
    return a;
  }
  // Where a neck has melted through there are two.
  void part(const Grid& g, Matter& m) {
    for (int p = 0; p < pieces; p++) torn_[p] = piece[p].used && piece[p].lost, first[p] = true, piece[p].lost = false;
    for (int i = 0; i < m.count; i++) seen[i] = false;
    for (int i = 0; i < m.count; i++) {
      const int p = m.parcel[i].piece - 1;
      if (p < 0 || seen[i] || p >= most || !torn_[p]) continue;
      int to = p;
      if (!first[p]) { to = fresh(); if (to < 0) return; torn_[to] = false; piece[to].turn = piece[p].turn; piece[to].now = piece[p].now; piece[to].rest = piece[p].rest; piece[to].count = 1; }
      first[p] = false;
      int top = 0;
      stack[top++] = i; seen[i] = true;
      while (top) {
        const int k = stack[--top];
        m.parcel[k].piece = to + 1;
        near(g, m, k, [&](int o) { if (!seen[o] && m.parcel[o].piece == p + 1) seen[o] = true, stack[top++] = o; });
      }
    }
  }
};

}  // namespace flow
