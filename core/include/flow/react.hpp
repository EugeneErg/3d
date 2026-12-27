// Matter that heat breaks up, and matter whose skin burns away. Wood gives off gas and leaves coal, coal takes oxygen out of the air and
// leaves ash; the law knows only their numbers. The gas goes the shortest way out of the solid.
#pragma once
#include "boil.hpp"
#include "rigid.hpp"

namespace flow {

class React {
 public:
  real given = 0;  // W of burning skins, for checks

  void go(const Grid& g, Matter& m, Gas& gas, Heat& heat, Rigid& r, real weight, real dt, real pace) {
    given = 0;
    bool any = false;
    for (int k = 0; k < m.substances; k++) any |= m.substance[k].breaks > 0 || m.substance[k].glows > 0;
    if (!any) return;
    pores = false;
    for (int e = 0; e < g.all; e++) comes[e] = 0;
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const Substance& s = m.substance[p.what];
      if (s.breaks <= 0) continue;
      // The front goes inwards from the skin: what lies nearest goes first, layer by layer, each at its own warmth.
      const real t = m.warmth(p);
      real goes_ = 0, over = 0;
      if (p.bare) {
        const real whole = s.charred(p.part);
        real from = 0, cools = 0;
        for (int l = 0; l < Parcel::layers; l++) {
          const real w = Parcel::layer[l], still = clamp((from + w - whole) / w, 0, 1), at = t + p.over[l], lost = still * share(s.breaks * exp(-s.needs / max(at, real(200))) * dt);
          from += w;
          if (lost <= 0) continue;
          const real d = lost * s.takes / s.heatSolid;  // K that it takes from that layer; from the whole it is taken below
          p.over[l] -= d; cools += d * w; goes_ += lost * w;
          over = max(over, at - t);
        }
        for (real& x : p.over) x += cools;
        goes_ /= max(1 - whole, real(0.01));
      } else goes_ = share(s.breaks * exp(-s.needs / t) * dt);
      goes_ = min(goes_, 1);
      if (goes_ < real(1e-7)) continue;
      const real d = p.mass * (1 - p.part) * goes_, stays = p.mass * p.part + d * s.left;
      if (!pores) way(g, heat), pores = true;
      p.mass -= d * (1 - s.left); p.part = stays / p.mass;
      if (p.part > real(0.97)) turn(m, p);
      p.heat = m.of(p).heatAt(t) - d * s.takes / p.mass;
      if (s.gas >= 0) gas.add(out[g.cellOf(p.x)], s.gas, d * (1 - s.left) / pace, max(t, t + over));
      if (s.gas >= 0) comes[out[g.cellOf(p.x)]] += d * (1 - s.left);
    }
    // a flame holds on to a skin that gives off more than some 2.5 g/(m2 s) (Rasbash, Drysdale and Deepak 1986)
    for (int k = 0; k < m.substances; k++) if (const int v = m.substance[k].gas; v >= 0) for (int e = 0; e < g.all; e++) if (comes[e] > real(0.0025) * g.h * g.h * dt) gas.ripe[e] |= 1u << v;
    for (int e = 0; e < g.all; e++) hot_[e] = 0;
    for (int k = 0; k < m.substances; k++) if (m.substance[k].glows > 0) burn(g, m, gas, heat, k, weight, dt, pace);
    for (int e = 0; e < g.all; e++) heat.ember[e] += (hot_[e] - heat.ember[e]) * real(0.3);
    crumble(g, m, gas, r);
  }

 private:
  int out[Grid::most], queue[Grid::most];
  real has[Grid::most], goes[Grid::most], warms[Grid::most], load[Grid::most], hot_[Grid::most], comes[Grid::most];
  bool pores = false;

  // 1 - exp(-x), exact for the smallest x too
  static real share(real x) { return x < real(0.02) ? x * (1 - x / 2) : 1 - exp(-x); }
  // kg of substance k in a parcel, which may be what it is or what it is turning into
  static real holds(const Matter& m, const Parcel& p, int k) { return p.what == k ? p.mass * (1 - p.part) : m.substance[p.what].into == k ? p.mass * p.part : real(0); }
  static void turn(const Matter& m, Parcel& p) { const Substance& s = m.substance[p.what]; p.what = s.into; p.part = m.substance[p.what].into >= 0 ? m.substance[p.what].dust : real(0); }
  // For each cell the nearest one that holds gas.
  void way(const Grid& g, const Heat& heat) {
    int n = 0;
    for (int e = 0; e < g.all; e++) out[e] = -1;
    g.cells([&](int e, const int*) { if (heat.leads[e] <= 0) out[e] = e, queue[n++] = e; });
    for (int q = 0; q < n; q++) {
      const int e = queue[q], c[3] = {e % g.step[1], e % g.step[2] / g.step[1], e / g.step[2]};
      for (int a = 0; a < 3; a++) for (int up = -1; up < 2; up += 2) {
        if (c[a] + up < 0 || c[a] + up >= g.n[a]) continue;
        const int o = e + up * g.step[a];
        if (out[o] < 0) out[o] = out[e], queue[n++] = o;
      }
    }
    if (!n) for (int e = 0; e < g.all; e++) out[e] = e;
  }
  // As much oxygen comes to a skin as air brings heat to it (Lewis), and the skin uses no more than its warmth lets it.
  void burn(const Grid& g, Matter& m, Gas& gas, Heat& heat, int k, real weight, real dt, real pace) {
    constexpr real air = 3e6f;
    const Substance& s = m.substance[k];
    for (int e = 0; e < g.all; e++) has[e] = goes[e] = 0;
    bool any = false;
    for (int i = 0; i < m.count; i++) { const Parcel& p = m.parcel[i]; if (const real own = holds(m, p, k); own > 0) has[g.cellOf(p.x)] += own, any = true; }
    if (!any) return;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a];
      if ((heat.leads[e] > 0) == (heat.leads[o] > 0)) return;
      const int in = heat.leads[e] > 0 ? e : o, to = in == e ? o : e;
      const real t = heat.faces[in] > 0 ? heat.skin[in] : heat.at(in);
      if (has[in] <= 0 || t < 500 || gas.kg[Gas::Air][to] <= 0) return;
      real all = gas.kg[Gas::Air][to] + gas.burnt[to];
      for (int j = 0; j < m.substances; j++) all += gas.kg[j][to];
      const real share = gas.kg[Gas::Air][to] / all, area = g.h * g.h * dt;
      const real brings = gas.rubsAt(g, heat.leads, in, to, t, weight, a) / Gas::airHeat * air / s.glows, does = s.bites * exp(-s.stirs / t);
      const real d = min(min(area * share / (1 / brings + 1 / max(does, real(1e-12))), gas.kg[Gas::Air][to] * air / s.glows * real(0.5) * pace), has[in] * real(0.2) - goes[in]);
      if (d <= 0) return;
      const real used = d * s.glows / air / pace;
      gas.kg[Gas::Air][to] -= used; gas.burnt[to] += used + d / pace;
      gas.joule[to] += d / pace * Gas::airHeat * Gas::deep(t);
      goes[in] += d;
      given += d * s.glows / dt;
    });
    for (int e = 0; e < g.all; e++) if (goes[e] > 0) heat.lent[e] += goes[e] * s.glows, hot_[e] += goes[e] * s.glows / (max(heat.faces[e], 1) * g.h * g.h * dt);
    for (int e = 0; e < g.all; e++) load[e] = 0;
    for (int i = 0; i < m.count; i++) load[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const int e = g.cellOf(p.x);
      if (goes[e] <= 0) continue;
      const real t = m.warmth(p), gets = 0;
      const real own = holds(m, p, k), lost = own * goes[e] / has[e];
      if (own > 0) { const real stays = p.mass * p.part - (p.what == k ? real(0) : lost); p.mass -= lost; p.part = clamp(stays / p.mass, 0, 1); if (p.part > real(0.97)) turn(m, p); }
      p.heat = m.of(p).heatAt(t) + gets / p.mass;
    }
  }
  // What is left of a parcel that has nearly gone holds on to the next one, or flies off as dust.
  void crumble(const Grid& g, Matter& m, Gas& gas, Rigid& r) {
    bool listed = false;
    const real whole = g.h * g.h * g.h / 8;
    for (int i = m.count - 1; i >= 0; i--) {
      const Parcel p = m.parcel[i];
      if (m.substance[m.kin(p.what)].breaks <= 0 && m.substance[m.kin(p.what)].glows <= 0) continue;
      if (!p.piece || m.volume(p) > whole * real(0.06)) continue;
      if (!listed) r.list(g, m), listed = true;
      int best = -1;
      real far = 1e30f;
      r.about(g, p.x, [&](int o) { if (o == i || o >= m.count || m.parcel[o].piece != p.piece || (m.parcel[o].what != p.what && m.substance[m.parcel[o].what].into != p.what)) return; const Vec3 d = m.parcel[o].x - p.x; if (dot(d, d) < far) far = dot(d, d), best = o; });
      const int e = g.cellOf(p.x);
      if (best >= 0) {
        Parcel& b = m.parcel[best];
        const real t = m.warmth(b), all = b.mass + p.mass;
        b.part = (b.part * b.mass + (b.what == p.what ? p.part : real(1)) * p.mass) / all;
        b.mass = all; b.heat = m.of(b).heatAt(t);
      } else gas.soot[e] += p.mass;
      r.piece[p.piece - 1].lost = r.worn = true; r.piece[p.piece - 1].version[m.kin(p.what)] = ++r.versions;
      r.about(g, p.x, [&](int o) { if (o < m.count) r.stale[o] = true; });
      const int last = --m.count;
      if (last != i) { m.parcel[i] = m.parcel[last]; r.stale[i] = true; listed = false; }
    }
  }
};

}  // namespace flow
