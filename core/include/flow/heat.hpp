// Heat flows from warm to cold, conductivity x gradient, and melting takes its share (it is part of the heat content). What it flows
// through is in cells, whose it is stays with the parcels.
#pragma once
#include "gas.hpp"

namespace flow {

class Heat {
 public:
  // A plate under the floor, and the room behind the glass.
  struct Plate { Vec3 lo, hi; real warmth = 293; bool on = false; } plate;
  real room = 293, touch = 10, glass = 0.008f;  // K; W/(m2 K) of still air; thickness of the walls over their conductivity, m2 K/W
  double given = 0;  // J taken from outside in all, for checks

  void flow(const Grid& g, const Fields& f, Matter& m, real dt, Gas* gas = nullptr) {
    const real cell = g.h * g.h * g.h;
    for (int e = 0; e < g.all; e++) holds[e] = has[e] = bears[e] = gains[e] = hard[e] = full[e] = 0;
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      const Substance& s = m.of(p);
      const real c = p.mass * s.holds(p.heat), b = p.mass * s.plain(p.heat), t = s.warmth(p.heat), r = m.volume(p) / (cell * s.leads);
      g.eight(g.middle(p.x), [&](int e, real w) { holds[e] += w * c; bears[e] += w * b; has[e] += w * b * t; hard[e] += w * r; full[e] += w * r * s.leads; });
    }
    real quick = 0;
    g.cells([&](int e, const int*) {
      warmth[e] = holds[e] > 0 ? has[e] / bears[e] : room;  // not weighed by the heat of melting: a front would spread a cell to its cold side
      leads[e] = full[e] >= real(0.5) && hard[e] > 0 ? full[e] / hard[e] : real(0);
      if (holds[e] > 0) quick = max(quick, leads[e] * g.h / holds[e]);
    });
    const int parts = 1 + int(quick * dt * 7);
    const real h = dt / parts, area = g.h * g.h;
    for (int e = 0; e < g.all; e++) before[e] = warmth[e];
    for (int part = 0; part < parts; part++) {
      for (int e = 0; e < g.all; e++) gains[e] = 0;
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        const int o = e - g.step[a];
        if (c[a] == 0 || c[a] == g.n[a]) { const int in = c[a] ? o : e; if (leads[in] > 0) outside(g, c, a, in, h * area); return; }
        if (leads[e] <= 0 || leads[o] <= 0) { const int in = leads[e] > 0 ? e : o; if (leads[in] <= 0) return;
          const int out = in == e ? o : e;
          const real by = h * area / (1 / touch + g.h / 2 / leads[in]);
          if (!gas || !gas->on) { take(in, by * (room - warmth[in])); return; }
          const real c_ = gas->capacity(out, m.substances), q = min(by, c_ / 6) * (gas->warmth[out] - warmth[in]);
          gains[in] += q; gas->joule[out] -= q; if (c_ > 0) gas->warmth[out] -= q / c_;
          return;
        }
        const real q = h * g.h * 2 * leads[e] * leads[o] / (leads[e] + leads[o]) * (warmth[o] - warmth[e]);
        gains[e] += q; gains[o] -= q;
      });
      g.cells([&](int e, const int*) { if (holds[e] > 0) warmth[e] += gains[e] / holds[e]; });
    }
    // Each parcel takes the change of its place, and evens out with its cell as fast as heat crosses it (Gerya and Yuen 2003).
    for (int e = 0; e < g.all; e++) change[e] = warmth[e] - before[e], gains[e] = 0;
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const Substance& s = m.of(p);
      const real c = p.mass * s.holds(p.heat), t = s.warmth(p.heat);
      real around = 0, by = 0;
      g.eight(g.middle(p.x), [&](int e, real w) { around += w * before[e]; by += w * change[e]; });
      own[i] = c;
      const real joins = (around - t) * (1 - exp(-6 * s.leads * dt / (p.mass / m.volume(p) * s.holds(p.heat) * g.h * g.h))), j = c * (by + joins);
      p.heat += j / p.mass;
      g.eight(g.middle(p.x), [&](int e, real w) { gains[e] += w * c * joins; });
    }
    // What that evening has added to a cell is taken back from all in it.
    for (int e = 0; e < g.all; e++) change[e] = holds[e] > 0 ? gains[e] / holds[e] : real(0);
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      real by = 0;
      g.eight(g.middle(p.x), [&](int e, real w) { by += w * change[e]; });
      p.heat -= own[i] * by / p.mass;
    }
  }

 real at(int e) const { return warmth[e]; }

  real leads[Grid::most];  // W/(m K), nought where there is no matter

 private:
  real holds[Grid::most], has[Grid::most], bears[Grid::most], full[Grid::most], hard[Grid::most], warmth[Grid::most], before[Grid::most], gains[Grid::most], change[Grid::most], own[Matter::most];  // J/K of each parcel

  void take(int e, real j) { gains[e] += j; given += j; }
  void outside(const Grid& g, const int* c, int a, int in, real at) {
    const real half = g.h / 2 / leads[in];
    if (a == 1 && c[1] == 0) {
      const real x = (c[0] + real(0.5)) * g.h, z = (c[2] + real(0.5)) * g.h;
      if (plate.on && x > plate.lo.x && x < plate.hi.x && z > plate.lo.z && z < plate.hi.z) take(in, at / half * (plate.warmth - warmth[in]));
      return;  // the floor lets nothing through
    }
    take(in, at / (1 / max(touch, real(1e-6)) + (touch > 0 ? glass : real(1e9)) + half) * (room - warmth[in]));
  }
};

}  // namespace flow
