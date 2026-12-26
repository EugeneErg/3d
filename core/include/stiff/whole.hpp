// Matter that keeps its particles when it sets. A drop that has given its latent heat stays the same drop in the same place; drops that
// have set side by side are one piece, and a piece moves as a rigid body. Nothing is built anew when a liquid turns solid or melts, so
// a bubble that sets stays a bubble (Carlson et al. 2002 and 2004: melting and rigid bodies inside one liquid solver; the turn of a
// piece is found as in Mueller et al. 2005 and 2016).
#pragma once
#include "body.hpp"

namespace stiff {

class Whole {
 public:
  static constexpr int most = 2400;
  struct Piece {
    bool used = false;
    int count = 0, lost = 0;
    Quat q;
    Vec3 now, rest;  // its middle in the vessel and in its own frame
  } piece[most];
  int pieces = 0;  // the highest used and one more

  void close() { for (Piece& p : piece) p = Piece{}; pieces = 0; }

  // Drops of a piece have gone each its own way over a step: the nearest rigid motion takes the place of that.
  template <class W>
  void hold(W& w) {
    for (int p = 0; p < pieces; p++) all[p] = Sum{};
    for (int i = 0; i < w.count; i++) {
      const auto& d = w.drop[i];
      if (!d.piece) continue;
      Sum& s = all[d.piece - 1];
      s.m += d.share; s.x += d.x * d.share; s.r += d.rest * d.share; s.v += d.v * d.share; s.count++;
    }
    for (int p = 0; p < pieces; p++) {
      piece[p].count = all[p].count;
      if (!all[p].count) { piece[p].used = false; continue; }
      const real one = 1 / all[p].m;
      piece[p].now = all[p].x * one; piece[p].rest = all[p].r * one; all[p].v = all[p].v * one;
    }
    const real own = w.cell * w.cell * real(0.03);  // turning of a drop about its own middle
    for (int i = 0; i < w.count; i++) {
      const auto& d = w.drop[i];
      if (!d.piece) continue;
      Sum& s = all[d.piece - 1];
      const Piece& p = piece[d.piece - 1];
      const Vec3 a = d.x - p.now, b = d.rest - p.rest, l = cross(a, d.v - s.v);
      for (int c = 0; c < 3; c++) s.turn.column[c] += a * (b[c] * d.share);
      s.l += l * d.share;
      const real rr = dot(a, a) + own;
      s.i = s.i + Sym3{rr - a.x * a.x, rr - a.y * a.y, rr - a.z * a.z, -a.x * a.y, -a.x * a.z, -a.y * a.z} * d.share;
    }
    for (int p = 0; p < pieces; p++) {
      if (!piece[p].used) continue;
      Sum& s = all[p];
      Quat& q = piece[p].q;
      if (s.count > 1) for (int k = 0; k < 6; k++) {
        const Mat3 r = q.matrix();
        Vec3 turn;
        real along = 0;
        for (int c = 0; c < 3; c++) turn += cross(r.column[c], s.turn.column[c]), along += dot(r.column[c], s.turn.column[c]);
        turn = turn * (1 / (abs(along) + s.m * own * real(0.1)));
        if (dot(turn, turn) < real(1e-12)) break;
        q.turn(turn);
      }
      s.w = inverse(s.i) * s.l;
      s.r3 = q.matrix();
      s.lo = s.hi = {};
    }
    const real edge = w.edge();
    for (int i = 0; i < w.count; i++) {
      auto& d = w.drop[i];
      if (!d.piece) continue;
      Sum& s = all[d.piece - 1];
      const Piece& p = piece[d.piece - 1];
      const Vec3 a = s.r3 * (d.rest - p.rest);
      d.x = p.now + a;
      d.v = s.v + cross(s.w, a);
      d.slope[0] = Vec3{0, -s.w.z, s.w.y} * w.cell; d.slope[1] = Vec3{s.w.z, 0, -s.w.x} * w.cell; d.slope[2] = Vec3{-s.w.y, s.w.x, 0} * w.cell;
      for (int c = 0; c < 3; c++) s.lo[c] = max(s.lo[c], edge - d.x[c]), s.hi[c] = max(s.hi[c], d.x[c] - (w.n[c] * w.cell - edge));
    }
    // A piece does not enter a wall with any of its drops: it is moved off as a whole.
    for (int i = 0; i < w.count; i++) {
      auto& d = w.drop[i];
      if (!d.piece) continue;
      const Sum& s = all[d.piece - 1];
      for (int c = 0; c < 3; c++) d.x[c] = clamp(d.x[c] + (s.lo[c] > 0 && s.hi[c] > 0 ? real(0) : s.lo[c] - s.hi[c]), edge, w.n[c] * w.cell - edge);
    }
    for (int p = 0; p < pieces; p++) if (piece[p].used) for (int c = 0; c < 3; c++) if (!(all[p].lo[c] > 0 && all[p].hi[c] > 0)) piece[p].now[c] += all[p].lo[c] - all[p].hi[c];
  }

  // Drops that have set since the last look join what has set beside them; those that have melted leave.
  template <class W>
  void knit(W& w) {
    bool any = false;
    for (int i = 0; i < w.count; i++) {
      auto& d = w.drop[i];
      const bool solid = d.what && w.set_(d);
      if (!solid && d.piece) piece[d.piece - 1].lost++, d.piece = 0;
      any |= solid;
    }
    if (!any) { if (pieces) close(); return; }
    list(w);
    for (int i = 0; i < w.count; i++) {
      if (w.drop[i].piece || !w.drop[i].what || !w.set_(w.drop[i])) continue;
      int own = -1;
      each(w, i, real(0.75), [&](int o) {
        const int p = w.drop[o].piece - 1;
        if (p < 0 || p == own) return;
        own = own < 0 ? p : merged(w, own, p);
      });
      if (own < 0) own = fresh();
      if (own < 0) continue;
      auto& d = w.drop[i];
      Piece& p = piece[own];
      if (!p.count) p.now = d.x, p.rest = d.x, p.q = Quat{};
      d.piece = own + 1;
      d.rest = p.rest + back(p.q.matrix(), d.x - p.now);
      p.count++;
    }
    if (++turn_ % 4) return;
    bool broken = false;
    for (int p = 0; p < pieces; p++) if (piece[p].used && piece[p].lost) piece[p].lost = 0, look[p] = broken = true; else look[p] = false;
    if (broken) part(w);
  }

 private:
  struct Sum { real m = 0; int count = 0; Vec3 x, r, v, l, w, lo, hi; Mat3 turn{}, r3{}; Sym3 i; } all[most];
  int head[130000], next_[90000], turn_ = 0, stack[90000];
  bool look[most], seen[90000];

  template <class W>
  void list(W& w) {
    const int total = w.at(w.n[0], w.n[1], w.n[2]) + 1;
    for (int e = 0; e < total; e++) head[e] = -1;
    for (int i = 0; i < w.count; i++) if (w.drop[i].what && w.set_(w.drop[i])) { const int e = w.cellOf(w.drop[i].x); next_[i] = head[e]; head[e] = i; }
  }
  // Every drop of the same matter that has set within `far` cells.
  template <class W, class F>
  void each(W& w, int i, real far, F&& f) {
    const Vec3 x = w.drop[i].x;
    int c[3];
    for (int a = 0; a < 3; a++) c[a] = int(x[a] / w.cell);
    for (int k = max(c[2] - 1, 0); k <= c[2] + 1 && k < w.n[2]; k++) for (int j = max(c[1] - 1, 0); j <= c[1] + 1 && j < w.n[1]; j++) for (int h = max(c[0] - 1, 0); h <= c[0] + 1 && h < w.n[0]; h++)
      for (int o = head[w.at(h, j, k)]; o >= 0; o = next_[o]) if (o != i && w.drop[o].what == w.drop[i].what) { const Vec3 d = w.drop[o].x - x; if (dot(d, d) < far * far * w.cell * w.cell) f(o); }
  }
  static int max(int a, int b) { return a > b ? a : b; }
  static real max(real a, real b) { return a > b ? a : b; }
  int fresh() {
    for (int p = 0; p < most; p++) if (!piece[p].used) { piece[p] = Piece{}; piece[p].used = true; if (p >= pieces) pieces = p + 1; return p; }
    return -1;
  }
  template <class W>
  int merged(W& w, int a, int b) {
    if (piece[b].count > piece[a].count) { const int t = a; a = b; b = t; }
    const Piece& p = piece[a];
    const Mat3 r = p.q.matrix();
    for (int i = 0; i < w.count; i++) { auto& d = w.drop[i]; if (d.piece == b + 1) d.piece = a + 1, d.rest = p.rest + back(r, d.x - p.now); }
    piece[a].count += piece[b].count; piece[a].lost += piece[b].lost;
    piece[b].used = false; piece[b].count = 0;
    return a;
  }
  // Where a neck has melted through there are two pieces.
  template <class W>
  void part(W& w) {
    static bool first[most];
    for (int p = 0; p < pieces; p++) first[p] = true;
    for (int i = 0; i < w.count; i++) seen[i] = false;
    for (int i = 0; i < w.count; i++) {
      const int p = w.drop[i].piece - 1;
      if (p < 0 || !look[p] || seen[i]) continue;
      int to = p;
      if (!first[p]) { to = fresh(); if (to < 0) return; look[to] = false; piece[to].q = piece[p].q; piece[to].now = piece[p].now; piece[to].rest = piece[p].rest; piece[to].count = 1; }
      first[p] = false;
      int top = 0;
      stack[top++] = i; seen[i] = true;
      while (top) {
        const int k = stack[--top];
        w.drop[k].piece = to + 1;
        each(w, k, real(0.95), [&](int o) { if (!seen[o] && w.drop[o].piece == p + 1) seen[o] = true, stack[top++] = o; });
      }
    }
  }
};

}  // namespace stiff
