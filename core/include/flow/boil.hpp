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

  void change(const Grid& g, const Fields& f, Matter& m, Gas& gas, Heat& heat, real touch, real dt) {
    const real cell = g.h * g.h * g.h, whole = cell / 8;
    bool any = false;
    for (int k = 0; k < m.substances; k++) any |= m.substance[k].boils > 0;
    if (!any) return;
    for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) {
      real* made = heat.seethes[k];
      for (int e = 0; e < g.all; e++) has[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && !m.parcel[i].piece) has[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      for (int e = 0; e < g.all; e++) if (made[e] > 0) { const real d = min(made[e], has[e] * real(0.5)); gas.add(e, k, d, m.substance[k].boils); share_[e] = has[e] > 0 ? d / has[e] : real(0); made[e] -= d; } else share_[e] = 0;
      for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && !m.parcel[i].piece) m.parcel[i].mass *= 1 - share_[g.cellOf(m.parcel[i].x)];
    }
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const Substance& s = m.of(p);
      const real t = s.boils > 0 ? s.warmth(p.heat) : real(0);
      if (s.boils <= 0 || t <= s.boils || p.piece) continue;
      const real part = min(s.heatLiquid * (t - s.boils) / s.steams, real(0.3));
      gas.add(g.cellOf(p.x), p.what, p.mass * part, s.boils);
      p.mass *= 1 - part; p.heat -= part * s.steams;
    }
    const real through = touch / (gas.around * Gas::airHeat) * g.h * g.h * dt;  // m3 of gas that comes by each side in the time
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
        real j = through * (over - there);
        if (j > 0) { const real wet = dew[k][in] > 0 ? real(1) : min(f.share[k][in] / max(f.full[in], real(1e-6)), 1); j *= wet; }
        else j = max(j, -gas.kg[k][out] * real(0.3));
        if (j == 0) return;
        if (j > 0) { j = min(j, dew[k][in] + has[in] * real(0.2) - goes[in]); if (j <= 0) return; }
        gas.add(out, k, j, j > 0 ? t : gas.warmth[out]);
        goes[in] += j;
      });
      const real cold = s.steams;  // J for each kg that goes; ice gives up that of melting too, being so much lower in heat
      for (int e = 0; e < g.all; e++) if (goes[e] != 0) {
        if (goes[e] > 0) { const real d = min(dew[k][e], goes[e]); dew[k][e] -= d; share_[e] = has[e] > 0 ? (goes[e] - d) / has[e] : real(0); }
        else if (has[e] > whole * s.liquid / 2) share_[e] = goes[e] / has[e];
        else dew[k][e] -= goes[e], share_[e] = 0;
        extra[e] = -goes[e] * cold;
      }
      for (int e = 0; e < g.all; e++) weight[e] = 0;
      for (int i = 0; i < m.count; i++) weight[g.cellOf(m.parcel[i].x)] += m.parcel[i].mass;
      for (int i = 0; i < m.count; i++) {
        Parcel& p = m.parcel[i];
        const int e = g.cellOf(p.x);
        if (goes[e] == 0) continue;
        p.heat += extra[e] / weight[e];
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
      gas.add(e, p.what, p.mass, s.warmth(p.heat));
      gas.joule[e] -= p.mass * s.steams;
      gas.joule[e] = max(gas.joule[e], 0);
      p = m.parcel[--m.count];
    }
  }
  real kgOfDew(int k, int all) const { double s = 0; for (int e = 0; e < all; e++) s += dew[k][e]; return real(s); }
  real dew[Matter::kinds][Grid::most] = {};  // kg on what stands in the cell

 private:
  real goes[Grid::most], has[Grid::most], extra[Grid::most], share_[Grid::most], weight[Grid::most];
};

}  // namespace flow
