// Where crystals touch each other matter no longer flows: nothing in it moves against its neighbour, so parcels that have set side by side
// are one piece, whose only motions are those of a rigid body. Nothing is built anew: a parcel that sets stays where it is and keeps its
// momentum, and one that melts flows on. A body put into the scene is the same: parcels of matter that is solid as warm as it is.
#pragma once
#include "parcels.hpp"
#include "../stiff/body.hpp"

namespace flow {

using stiff::Quat;

struct Piece {
  bool used = false, lost = false, fixed = false;
  int count = 0, version[Matter::kinds] = {};  // the last tells that parcels of a substance have joined or left
  Quat turn;
  Vec3 now, rest, v, w;  // middle in the world and in its own frame; speed and spin
  real mass = 0;
  Sym3 inertia, ease;    // about the middle in the world, and what is inverse to it
  Vec3 at(Vec3 r) const { return v + cross(w, r); }
  void push(Vec3 r, Vec3 j) { if (fixed) return; v += j * (1 / mass); w += turned(cross(r, j)); }
  Vec3 turned(Vec3 j) const { return fixed ? Vec3{} : Vec3{ease.xx * j.x + ease.xy * j.y + ease.xz * j.z, ease.xy * j.x + ease.yy * j.y + ease.yz * j.z, ease.xz * j.x + ease.yz * j.y + ease.zz * j.z}; }
};

class Rigid {
 public:
  static constexpr int most = 4000;
  Piece piece[most];
  int pieces = 0, versions = 0;
  int head[Grid::most], next[Matter::most];  // solid parcels by cells
  bool worn = false;                         // parcels have gone from pieces since
  bool stale[Matter::most] = {};             // something has set or melted beside it since its skin was looked for

  void close() { for (int p = 0; p < pieces; p++) piece[p] = Piece{}; pieces = 0; }
  int fresh() { for (int p = 0; p < most; p++) if (!piece[p].used) { piece[p] = Piece{}; piece[p].used = true; if (p >= pieces) pieces = p + 1; return p; } return -1; }

  // Which parcels are solid, and which of them hold together.
  void knit(const Grid& g, Matter& m) {
    bool any = false, torn = worn;
    worn = false;
    int left = 0;
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const bool solid = m.of(p).rigid(p.heat);
      if (!solid && p.piece) { Piece& q = piece[p.piece - 1]; q.lost = torn = true; q.version[m.kin(p.what)] = ++versions; gone[left++] = i; p.piece = 0; p.bolted = false; p.skin = 0; p.out = {}; }
      any |= solid;
    }
    if (!any) { close(); return; }
    list(g, m);
    auto stir = [&](int i) { stale[i] = true; about(g, m.parcel[i].x, [&](int o) { stale[o] = true; }); };
    for (int k = 0; k < left; k++) stir(gone[k]);
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (p.piece || !m.of(p).rigid(p.heat)) continue;
      int own = -1;
      near(g, m, i, [&](int o) { const int q = m.parcel[o].piece - 1; if (q >= 0 && q != own) own = own < 0 ? q : merge(m, own, q); });
      if (own < 0) own = fresh();
      if (own < 0) return;
      const Vec3 size = g.size();
      for (int a = 0; a < 3; a++) p.bolted |= p.x[a] < g.h * real(0.28) || (a != 1 && size[a] - p.x[a] < g.h * real(0.28));  // glass and floor are solids too
      join(m, i, own);
      stir(i);
    }
    if (torn) part(g, m);
  }
  void join(Matter& m, int i, int to) {
    Parcel& p = m.parcel[i];
    Piece& q = piece[to];
    if (!q.count) q.now = q.rest = p.x, q.turn = Quat{};
    p.piece = to + 1; p.flies = false; p.rest = q.rest + back(q.turn.matrix(), p.x - q.now); q.count++; p.since = q.version[m.kin(p.what)] = ++versions;
    q.fixed |= p.bolted;
  }

  // Mass, middle, momentum and spin of each piece are those of its parcels.
  void measure(const Grid& g, const Matter& m) {
    for (int p = 0; p < pieces; p++) sum[p] = Sum{};
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      Sum& s = sum[p.piece - 1];
      s.mass += p.mass; s.x += p.x * p.mass; s.rest += p.rest * p.mass; s.v += p.v * p.mass; s.count++;
    }
    for (int p = 0; p < pieces; p++) {
      Piece& q = piece[p];
      q.count = sum[p].count;
      if (!q.count) { q.used = false; continue; }
      const real one = 1 / sum[p].mass;
      q.mass = sum[p].mass; q.now = sum[p].x * one; q.rest = sum[p].rest * one; q.v = q.fixed ? Vec3{} : sum[p].v * one;
    }
    const real own = g.h * g.h / 24;  // a parcel is a cube of half a cell: its inertia is m a^2 / 6
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!p.piece || piece[p.piece - 1].fixed) continue;
      Sum& s = sum[p.piece - 1];
      const Piece& q = piece[p.piece - 1];
      const Vec3 a = p.x - q.now, curl = {p.lean[2].y - p.lean[1].z, p.lean[0].z - p.lean[2].x, p.lean[1].x - p.lean[0].y};
      s.spin += (cross(a, p.v - q.v) + curl * (own / 2)) * p.mass;
      const real rr = dot(a, a) + own;
      s.inertia = s.inertia + Sym3{rr - a.x * a.x, rr - a.y * a.y, rr - a.z * a.z, -a.x * a.y, -a.x * a.z, -a.y * a.z} * p.mass;
    }
    for (int p = 0; p < pieces; p++) {
      Piece& q = piece[p];
      if (!q.used || q.fixed) { q.w = {}; continue; }
      q.inertia = sum[p].inertia;
      const Vec3 x = stiff::solve(q.inertia, {1, 0, 0}), y = stiff::solve(q.inertia, {0, 1, 0}), z = stiff::solve(q.inertia, {0, 0, 1});
      q.ease = {x.x, y.y, z.z, x.y, x.z, y.z};
      q.w = q.turned(sum[p].spin);
    }
  }
  // Parcels stand where their piece is.
  void place(Matter& m) {
    for (int p = 0; p < pieces; p++) frame[p] = piece[p].turn.matrix();
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (!p.piece) continue;
      const Piece& q = piece[p.piece - 1];
      if (q.fixed) { p.v = {}; for (Vec3& l : p.lean) l = {}; continue; }
      const Vec3 a = frame[p.piece - 1] * (p.rest - q.rest), w = q.w;
      p.x = q.now + a; p.v = q.v + cross(w, a);
      p.lean[0] = {0, -w.z, w.y}; p.lean[1] = {w.z, 0, -w.x}; p.lean[2] = {-w.y, w.x, 0};
    }
  }
  static Vec3 back(const Mat3& r, Vec3 v) { return {dot(r.column[0], v), dot(r.column[1], v), dot(r.column[2], v)}; }
  void list(const Grid& g, const Matter& m) {
    for (int e = 0; e < g.all; e++) head[e] = -1;
    for (int i = 0; i < m.count; i++) if (m.parcel[i].piece || m.of(m.parcel[i]).rigid(m.parcel[i].heat)) { const int e = g.cellOf(m.parcel[i].x); next[i] = head[e]; head[e] = i; }
  }
  // Solid parcels in the cell of a place and in those around it.
  template <class F>
  void about(const Grid& g, Vec3 x, F&& f) const {
    int c[3];
    for (int a = 0; a < 3; a++) c[a] = int(clamp(x[a] / g.h, 0, real(g.n[a]) - real(0.01)));
    for (int k = c[2] - 1; k <= c[2] + 1; k++) for (int j = c[1] - 1; j <= c[1] + 1; j++) for (int h = c[0] - 1; h <= c[0] + 1; h++) {
      if (h < 0 || j < 0 || k < 0 || h >= g.n[0] || j >= g.n[1] || k >= g.n[2]) continue;
      for (int o = head[g.at(h, j, k)]; o >= 0; o = next[o]) f(o);
    }
  }

 private:
  struct Sum { real mass = 0; int count = 0; Vec3 x, rest, v, spin; Sym3 inertia; } sum[most];
  Mat3 frame[most];
  int stack[Matter::most], gone[Matter::most];
  bool seen[Matter::most], first[most], torn_[most];

  // Solid parcels whose cubes touch: they stand half a cell apart, along a side or a diagonal of it. What sets on another solid holds on to it.
  template <class F>
  void near(const Grid& g, const Matter& m, int i, F&& f) const {
    const Vec3 x = m.parcel[i].x;
    const real far = g.h * g.h * real(0.55);
    about(g, x, [&](int o) { if (o != i) { const Vec3 d = m.parcel[o].x - x; if (dot(d, d) < far) f(o); } });
  }
  int merge(Matter& m, int a, int b) {
    if (piece[b].count > piece[a].count) { const int t = a; a = b; b = t; }
    const Mat3 r = piece[a].turn.matrix();
    for (int i = 0; i < m.count; i++) { Parcel& p = m.parcel[i]; if (p.piece == b + 1) p.piece = a + 1, p.since = versions + 1, p.rest = piece[a].rest + back(r, p.x - piece[a].now); }
    versions++;
    for (int k = 0; k < Matter::kinds; k++) if (piece[b].version[k]) piece[a].version[k] = versions;
    piece[a].count += piece[b].count; piece[a].lost |= piece[b].lost; piece[a].fixed |= piece[b].fixed;
    piece[b] = Piece{};
    return a;
  }
  // Where a neck has melted through there are two; only what still holds on to a bolt stays fixed.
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
      bool held = false;
      stack[top++] = i; seen[i] = true;
      while (top) {
        const int k = stack[--top];
        m.parcel[k].piece = to + 1;
        if (to != p) m.parcel[k].since = versions + 1, piece[to].version[m.kin(m.parcel[k].what)] = piece[p].version[m.kin(m.parcel[k].what)] = versions + 1;
        held |= m.parcel[k].bolted;
        near(g, m, k, [&](int o) { if (!seen[o] && m.parcel[o].piece == p + 1) seen[o] = true, stack[top++] = o; });
      }
      versions++;
      piece[to].fixed = held;
    }
  }
};

}  // namespace flow
