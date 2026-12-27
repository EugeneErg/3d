// Liquids and solids turn into vapour and back. At a surface so much goes as vapour spreads off it: as fast as heat does by the same air
// (Lewis), from the density that stands over a surface so warm to that in the gas; when that is less than nothing it is dew. Hotter than its
// boiling point a liquid cannot be: what heat it has above that makes steam at once, wherever it is.
#pragma once
#include "gas.hpp"
#include "heat.hpp"

namespace flow {

class Boil {
 public:
  void close() { for (auto& d : dew) for (real& x : d) x = 0; }

  // Matter may live `pace` times faster than the gas over it, which gets the true stream of vapour, kg/s, and no more.
  void change(const Grid& g, const Fields& f, Matter& m, Gas& gas, Heat& heat, real weight, real dt, real pace) {
    const real cell = g.h * g.h * g.h, whole = cell / 8;
    bool any = false;
    for (int e = 0; e < g.all; e++) gas.ripe[e] = 0;
    for (int k = 0; k < m.substances; k++) any |= m.substance[k].boils > 0;
    if (!any) return;
    for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) {
      real* made = heat.seethes[k];
      for (int e = 0; e < g.all; e++) has[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && !m.parcel[i].piece) has[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      for (int e = 0; e < g.all; e++) if (made[e] > 0) { const real d = min(made[e], has[e] * real(0.5)); gas.add(e, k, d / pace, m.substance[k].boils); share_[e] = has[e] > 0 ? d / has[e] : real(0); made[e] -= d; } else share_[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && !m.parcel[i].piece) m.parcel[i].mass *= 1 - share_[g.cellOf(m.parcel[i].x)];
    }
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const Substance& s = m.of(p);
      const real t = s.boils > 0 ? s.warmth(p.heat) : real(0);
      if (s.boils <= 0 || t <= s.boils || p.piece) continue;
      const real part = min(s.heatLiquid * (t - s.boils) / s.steams, real(0.3));
      gas.add(g.cellOf(p.x), p.what, p.mass * part / pace, s.boils);
      p.mass *= 1 - part; p.heat -= part * s.steams;
    }
    within(g, f, m, gas, heat, dt / pace);
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.boils <= 0) continue;
      for (int e = 0; e < g.all; e++) goes[e] = has[e] = extra[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k) has[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        if (c[a] == 0 || c[a] == g.n[a]) return;
        const int o = e - g.step[a];
        if ((heat.leads[e] > 0) == (heat.leads[o] > 0)) return;
        const int in = heat.leads[e] > 0 ? e : o, out = in == e ? o : e;
        if (gas.free[out] < real(0.02)) return;
        const real t = heat.at(in), over = Gas::thick(s, t), there = gas.vapour(k, out, cell);
        const real through = gas.rubsAt(g, heat.leads, in, out, t, weight, a) / (gas.around * Gas::airHeat) * g.h * g.h * dt;  // m3 of gas that comes by this side in the time
        real j = through * (over - there);
        if (s.burns > 0 && f.share[k][in] > real(0.3) && over * s.burns > gas.around * Gas::airHeat * Gas::thin) gas.ripe[out] |= 1u << k;
        if (j > 0) { const real wet = dew[k][in] > 0 ? real(1) : min(f.share[k][in] / max(f.full[in], real(1e-6)), 1); j *= wet; }
        else j = max(j, -gas.kg[k][out] * real(0.3) * pace);
        if (j == 0) return;
        if (j > 0) { j = min(j, dew[k][in] + has[in] * real(0.2) - goes[in]); if (j <= 0) return; }
        gas.add(out, k, j / pace, j > 0 ? t : gas.warmth[out]);
        goes[in] += j;
      });
      // A film or drops too thin to fill half a cell have a skin too, as wide as the cell if there is a millimetre or so of them.
      g.cells([&](int e, const int*) {
        if (heat.leads[e] > 0 || has[e] <= 0 || gas.free[e] < real(0.02)) return;
        const real t = heat.at(e), wide = Heat::film(f.full[e]), through = Gas::rubs(t, gas.warmth[e], weight, false) / (gas.around * Gas::airHeat) * g.h * g.h * wide * dt;
        real j = through * (Gas::thick(s, t) - gas.vapour(k, e, cell));
        if (s.burns > 0 && Gas::thick(s, t) * s.burns > gas.around * Gas::airHeat * Gas::thin) gas.ripe[e] |= 1u << k;
        j = j > 0 ? min(j, has[e] * real(0.2)) : max(j, -gas.kg[k][e] * real(0.3) * pace);
        gas.add(e, k, j / pace, j > 0 ? t : gas.warmth[e]);
        goes[e] += j;
      });
      const real cold = s.steams;  // J for each kg that goes; ice gives up that of melting too, being so much lower in heat
      for (int e = 0; e < g.all; e++) if (goes[e] != 0) {
        if (goes[e] > 0) { const real d = min(dew[k][e], goes[e]); dew[k][e] -= d; share_[e] = has[e] > 0 ? (goes[e] - d) / has[e] : real(0); }
        else if (has[e] > whole * s.liquid / 2 || heat.leads[e] <= 0) share_[e] = goes[e] / has[e];
        else dew[k][e] -= goes[e], share_[e] = 0;
        extra[e] = -goes[e] * cold;
      }
      for (int e = 0; e < g.all; e++) load[e] = 0;
      for (int i = 0; i < m.count; i++) load[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      for (int i = 0; i < m.count; i++) {
        Parcel& p = m.parcel[i];
        const int e = g.cellOf(p.x);
        if (goes[e] == 0) continue;
        p.heat += extra[e] / load[e];
        if (p.what == k && share_[e] != 0) p.mass *= 1 - share_[e];
      }
      // Dew enough for a drop runs together.
      g.cells([&](int e, const int* c) {
        const real drop = whole * s.liquid / 2;
        if (dew[k][e] < drop || m.count >= Matter::most) return;
        Vec3 x = Vec3{real(c[0]) + real(0.5), real(c[1]) + real(0.5), real(c[2]) + real(0.5)} * g.h;
        for (int a = 0; a < 3; a++) for (int up = -1; up < 2; up += 2) { const int o = e + up * g.step[a]; if (c[a] + up >= 0 && c[a] + up < g.n[a] && heat.leads[o] <= 0) x[a] += up * g.h * real(0.6); }
        Parcel& p = m.parcel[m.count++];
        p = Parcel{};
        p.x = x; p.mass = dew[k][e]; p.heat = s.heatAt(heat.at(e)); p.what = k; p.flies = true;
        dew[k][e] = 0;
      });
    }
    // The last of a drop goes with the rest.
    for (int i = m.count - 1; i >= 0; i--) {
      Parcel& p = m.parcel[i];
      const Substance& s = m.of(p);
      if (s.boils <= 0 || p.piece || p.mass > whole * s.liquid * real(0.08)) continue;
      const int e = g.cellOf(p.x);
      gas.add(e, p.what, p.mass / pace, s.warmth(p.heat));
      gas.joule[e] -= p.mass * s.steams / pace;
      gas.joule[e] = max(gas.joule[e], 0);
      p = m.parcel[--m.count];
    }
  }
  real kgOfDew(int k, int all) const { double s = 0; for (int e = 0; e < all; e++) s += dew[k][e]; return real(s); }
  real dew[Matter::kinds][Grid::most] = {};  // kg on what stands in the cell

 private:
  // Gas inside a liquid is in bubbles of a few millimetres. It takes the warmth of the liquid in d^2 / (4 pi^2 a), some hundredths of a second;
  // and vapour goes in or out through their skin until its share of the pressure is that of full vapour at such warmth: steam that has got
  // into cold water collapses. How fast that is the liquid decides, by the heat it can bring to the skin: Nu = 2 + 0.6 Re^(1/2) Pr^(1/3)
  // (Ranz and Marshall 1952).
  void within(const Grid& g, const Fields& f, Matter& m, Gas& gas, const Heat& heat, real dt) {
    constexpr real wide = 0.003f, rises = 0.25f, air = 2.2e-5f;
    const real joins = 1 - exp(-dt * real(39.5) * air / (wide * wide));
    for (int e = 0; e < g.all; e++) extra[e] = 0;
    // in the uppermost cells gas lies over the liquid, not in it
    g.cells([&](int e, const int* c) {
      inner[e] = f.full[e] - f.firm[e] > real(0.5);
      for (int a = 0; a < 3 && inner[e]; a++) for (int up = -1; up < 2; up += 2) if (c[a] + up >= 0 && c[a] + up < g.n[a] && f.full[e + up * g.step[a]] < real(0.5)) inner[e] = false;
    });
    auto deep = [&](int e) { return inner[e]; };
    g.cells([&](int e, const int*) {
      if (!deep(e)) return;
      const real c = gas.capacity(e, m.substances), t = heat.at(e), q = c * (Gas::deep(gas.warmth[e]) - Gas::deep(t)) * joins;
      gas.joule[e] -= q; extra[e] += q;
    });
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.boils <= 0) continue;
      for (int e = 0; e < g.all; e++) has[e] = share_[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && !m.parcel[i].piece) has[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      const real prandtl = s.viscosity * s.heatLiquid / s.leads, by = (2 + real(0.6) * sqrt(rises * wide * s.liquid / s.viscosity) * exp(log(prandtl) / 3)) * s.leads / wide;
      g.cells([&](int e, const int*) {
        if (!deep(e)) return;
        const real t = heat.at(e), full = Gas::holds(s, t) / Gas::press, kg = gas.kg[k][e];
        const real moles = gas.molesOf(m, e), others = max(moles - kg / s.molar, 0);
        if (moles <= real(1e-14)) return;
        const real part = max(kg / s.molar / moles, real(1e-6)), dew_ = 1 / max(1 / s.boils - Gas::R / (s.steams * s.molar) * log(part), real(1e-4));  // K at which it would begin to condense
        const real wants = full < real(0.95) ? others * full / (1 - full) * s.molar - kg : real(1);
        real j = by * 6 / wide * moles * Gas::R * t / Gas::press * (t - dew_) / s.steams * dt;
        j = j > 0 ? min(j, max(min(wants, has[e] * real(0.2)), 0)) : max(j, min(max(wants, -kg), 0));
        const real own = gas.capacity(e, m.substances), gone = j < 0 && own > 0 ? Gas::level(gas.joule[e] / own) : t;  // it goes with the warmth it has
        if (j < 0 && has[e] <= 0) { dew[k][e] -= j; gas.add(e, k, j, gone); extra[e] -= j * s.steams; }
        else { gas.add(e, k, j, gone); extra[e] -= j * s.steams; share_[e] = has[e] > 0 ? j / has[e] : real(0); }
        // mist in a bubble settles on its skin
        if (gas.mist[k][e] > 0) { const real d = gas.mist[k][e] * joins; gas.mist[k][e] -= d; if (has[e] > 0) share_[e] -= d / has[e]; else dew[k][e] += d; }
      });
      for (int i = 0; i < m.count; i++) { Parcel& p = m.parcel[i]; if (p.what == k && !p.piece) p.mass *= 1 - share_[g.cellOf(p.x)]; }
    }
    for (int e = 0; e < g.all; e++) load[e] = 0;
    for (int i = 0; i < m.count; i++) load[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
    for (int i = 0; i < m.count; i++) { Parcel& p = m.parcel[i]; const int e = g.cellOf(p.x); if (extra[e] != 0) p.heat += extra[e] / load[e]; }
    for (int e = 0; e < g.all; e++) if (extra[e] != 0 && load[e] <= 0) gas.joule[e] += extra[e];
  }

  bool inner[Grid::most];
  real goes[Grid::most], has[Grid::most], extra[Grid::most], share_[Grid::most], load[Grid::most];
};

}  // namespace flow
