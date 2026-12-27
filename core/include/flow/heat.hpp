// Heat flows from warm to cold, conductivity x gradient, and melting takes its share (it is part of the heat content). What it flows
// through is in cells, whose it is stays with the parcels.
#pragma once
#include "gas.hpp"

namespace flow {

class Heat {
 public:
  // A plate under the floor, and the room behind the glass.
  struct Plate { Vec3 lo, hi; real warmth = 293; bool on = false; } plate;
  real room = 293, touch = 10, glass = 0.008f;  // K; W/(m2 K) to the air of the room outside, its glow included; thickness of the walls over their conductivity, m2 K/W
  void close() { plate = Plate{}; room = 293; touch = 10; glass = 0.008f; given = 0; for (int e = 0; e < Grid::most; e++) { lent[e] = skin[e] = faces[e] = sun[e] = ember[e] = 0; for (auto& s : seethes) s[e] = 0; } }
  double given = 0;  // J taken from outside in all, for checks

  void flow(const Grid& g, const Fields& f, Matter& m, real dt, Gas* gas = nullptr, real weight = 0, real airTension = 0) {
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
    skins(g, f, m, gas, weight, dt);
    const int parts = 1 + int(quick * dt * 7);
    const real h = dt / parts, area = g.h * g.h;
    for (int e = 0; e < g.all; e++) before[e] = warmth[e];
    for (int e = 0; e < g.all; e++) veil[e] = leads[e] <= 0 && holds[e] > 0 && f.full[e] - f.firm[e] > real(0.002) ? film(f.full[e]) : real(0);
    if (gas && gas->on && touch > 0) g.cells([&](int e, const int*) { if (leads[e] <= 0 && holds[e] > 0 && f.full[e] - f.firm[e] > real(0.002)) gas->touches(e, e, Gas::rubs(warmth[e], gas->warmth[e], max(weight, real(0.01)), false) * area * film(f.full[e]), warmth[e]); });
    // what glowing things have sent here
    for (int e = 0; e < g.all; e++) if (lent[e] != 0) { if (holds[e] > 0) warmth[e] += clamp(lent[e] / holds[e], -real(0.3) * warmth[e], 500); lent[e] = 0; }
    for (int part = 0; part < parts; part++) {
      for (int e = 0; e < g.all; e++) gains[e] = 0;
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        const int o = e - g.step[a];
        if (c[a] == 0 || c[a] == g.n[a]) { const int in = c[a] ? o : e; if (leads[in] > 0) outside(g, c, a, in, h * area); return; }
        if (leads[e] <= 0 || leads[o] <= 0) { const int in = leads[e] > 0 ? e : o; if (leads[in] <= 0) return;
          const int out = in == e ? o : e;
          const bool dry = gas && gas->on && f.firm[in] > real(0.5);
          const real rub = gas && gas->on ? gas->rubsAt(g, leads, in, out, skin[in], max(weight, real(0.01)), a) : touch, by = h * area / (1 / rub + (dry ? real(0) : g.h / 2 / leads[in]));
          if (touch <= 0) return;
          if (!gas || !gas->on) { take(in, by * (room - warmth[in])); return; }
          if (!part) gas->touches(in, out, by / h, dry ? skin[in] : warmth[in]);
          return;
        }
        if (gas && gas->on && weight > 0) seethe(g, f, m, *gas, e, o, h * area, weight, airTension);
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
  real veil[Grid::most] = {};  // so much of a cell a film too thin to be a body covers
  static real film(real full) { return min(full * 10, 1); }  // how much of the floor of a cell so little matter covers

  real leads[Grid::most];  // W/(m K), nought where there is no matter

 real seethes[Matter::kinds][Grid::most] = {};  // kg of steam that walls have made, to be taken from the liquid there

 private:
  real rubs_[Grid::most], brings[Grid::most], glow_[Grid::most], thin[Grid::most], hot[Grid::most];
  // K of a skin that hands on, W/(m2 K), all that comes to it.
  real surface(int e, real in, real behind, real t) const {
    for (int q = 0; q < 4; q++) t = clamp(t - ((in + rubs_[e]) * t + glow_[e] * t * t * t * t - in * behind - brings[e] - sun[e] - ember[e]) / (in + rubs_[e] + 4 * glow_[e] * t * t * t), 100, 3000);
    return t;
  }
  real holds[Grid::most], has[Grid::most], bears[Grid::most], full[Grid::most], hard[Grid::most], warmth[Grid::most], before[Grid::most], gains[Grid::most], change[Grid::most], own[Matter::most];  // J/K of each parcel

  // Where a liquid lies on what is hotter than its boiling point, bubbles spring from the wall and carry far more heat than would be
  // conducted: by the cube of the excess (Rohsenow 1952), up to what the rising steam still lets the liquid through (Zuber 1959). On a wall
  // much hotter steam lies as a film (Leidenfrost) that carries little; its least, and the excess at which it breaks, are Berenson's (1961),
  // and between the two points the flow of heat is a straight line on logarithmic paper, as he measured. W/m2.
 public:
  static real seething(const Substance& s, real over, real pull, real weight) {
    const real steam = Gas::press * s.molar / (Gas::R * s.boils), thin = sqrt(weight * s.liquid / pull), prandtl = s.viscosity * s.heatLiquid / s.leads;
    const real k = real(0.013) * s.steams * prandtl / s.heatLiquid, most = real(0.131) * s.steams * sqrt(steam) * sqrt(sqrt(pull * weight * s.liquid));
    const real one = s.viscosity * s.steams * thin, top = k * exp(log(most / one) / 3);  // the excess at the greatest flow
    if (over <= top) { const real x = over / k; return one * x * x * x; }
    const real kv = s.vapourLeads(s.boils + over / 2), mu = s.vapourThick(s.boils + over / 2), length = 1 / thin, r = weight * s.liquid;
    auto third = [](real x) { return exp(log(x) / 3); };
    auto film = [&](real d) { return real(0.425) * sqrt(sqrt(kv * kv * kv * steam * r * (s.steams + real(0.5) * 1900 * d) / (mu * d * length))) * d; };
    const real breaks = max(real(0.127) * steam * s.steams / kv * third(weight) * third(weight) * length * third(mu / r), top * real(1.5)), least = min(film(breaks), most);
    if (over >= breaks) return film(over);
    return exp(log(most) + (log(least) - log(most)) * (log(over) - log(top)) / (log(breaks) - log(top)));
  }
  real lent[Grid::most] = {};  // J from rays, to be taken in
  // The skin of a solid is hotter or colder than the half of a cell behind it. All that comes to it goes on inwards: the heat of the gas that
  // rubs it, of rays, and of its own burning.
  real skin[Grid::most] = {}, faces[Grid::most] = {};  // K; how many sides of the cell are bare
  real sun[Grid::most] = {}, ember[Grid::most] = {};   // W/m2 that it takes in of rays, and that it makes by burning; means of the last steps
  void skins(const Grid& g, const Fields& f, Matter& m, Gas* gas, real weight, real dt) {
    if (!gas || !gas->on) { for (int e = 0; e < g.all; e++) skin[e] = warmth[e], faces[e] = 0; return; }
    for (int e = 0; e < g.all; e++) { faces[e] = rubs_[e] = brings[e] = thin[e] = hot[e] = 0; if (skin[e] <= 0) skin[e] = warmth[e]; }
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      const int o = e - g.step[a];
      if (c[a] == 0 || c[a] == g.n[a] || (leads[e] > 0) == (leads[o] > 0)) return;
      const int in = leads[e] > 0 ? e : o, out = in == e ? o : e;
      if (f.firm[in] <= real(0.5)) return;
      const real r = gas->rubsAt(g, leads, in, out, skin[in], max(weight, real(0.01)), a);
      faces[in] += 1; rubs_[in] += r; brings[in] += r * gas->warmth[out];
    });
    for (int e = 0; e < g.all; e++) {
      if (faces[e] <= 0) { skin[e] = warmth[e]; sun[e] = ember[e] = 0; continue; }
      real glows = 0, all = 0;
      for (int k = 0; k < m.substances; k++) all += f.share[k][e], glows += f.share[k][e] * m.substance[k].gives;
      glow_[e] = glows * real(5.67e-8) / max(all, real(1e-6));
      rubs_[e] /= faces[e]; brings[e] /= faces[e];
      if (sun[e] <= 0) sun[e] = glow_[e] * room * room * room * room;
      skin[e] = surface(e, leads[e] / (g.h / 2), warmth[e], skin[e]);
    }
    // Where matter leads badly the warmth of a whole cell says little of its skin: thin layers of each outer parcel are followed by themselves,
    // along the way inwards (as FDS does). What all of them get is what the parcel gets; here is only how it is spread.
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      const bool was = p.bare;
      p.bare = false;
      const Substance& s = m.substance[p.what];
      if (!p.piece || s.leads > 3 || s.melts < 5000) continue;
      const int e = g.cellOf(p.x);
      if (faces[e] <= 0) continue;
      const int c[3] = {e % g.step[1], e % g.step[2] / g.step[1], e / g.step[2]};
      for (int a = 0; a < 3 && !p.bare; a++) { const int up = p.x[a] / g.h - c[a] > real(0.5) ? 1 : -1; if (c[a] + up >= 0 && c[a] + up < g.n[a]) p.bare = leads[e + up * g.step[a]] <= 0; }
      if (!p.bare) continue;
      constexpr int L = Parcel::layers;
      if (!was) for (real& x : p.over) x = 0;
      const real all = g.h / 2, own = m.warmth(p), far = s.charred(p.part);
      const Substance& to = s.into >= 0 ? m.substance[s.into] : s;
      real k[L], c_[L], t[L], from = 0;
      for (int l = 0; l < L; l++) {
        const real mid = from + Parcel::layer[l] / 2; from += Parcel::layer[l];
        const bool coal = mid < far;
        k[l] = coal ? to.leads : s.leads; c_[l] = (coal ? to.solid * to.heatSolid : s.solid * s.heatSolid) * Parcel::layer[l] * all; t[l] = own + p.over[l];
      }
      const real in = k[0] / (Parcel::layer[0] * all / 2), at = surface(e, in, t[0], clamp(t[0], 150, 3000));
      // heat into the first layer as it would change with its warmth; then the rest, all at once (Thomas)
      const real rate = rubs_[e] + 4 * glow_[e] * at * at * at, gives = in * rate / (in + rate), q = in * (at - t[0]);
      real low[L], mid[L], up[L], right[L];
      for (int l = 0; l < L; l++) {
        const real before = l ? 2 / (Parcel::layer[l - 1] * all / k[l - 1] + Parcel::layer[l] * all / k[l]) : real(0), after = l + 1 < L ? 2 / (Parcel::layer[l] * all / k[l] + Parcel::layer[l + 1] * all / k[l + 1]) : real(0);
        low[l] = -before * dt; up[l] = -after * dt; mid[l] = c_[l] + (before + after) * dt; right[l] = c_[l] * t[l];
      }
      mid[0] += gives * dt; right[0] += (q + gives * t[0]) * dt;
      for (int l = 1; l < L; l++) { const real w = low[l] / mid[l - 1]; mid[l] -= w * up[l - 1]; right[l] -= w * right[l - 1]; }
      real mean = 0, sum = 0;
      for (int l = L - 1; l >= 0; l--) { t[l] = (right[l] - (l + 1 < L ? up[l] * t[l + 1] : real(0))) / mid[l]; mean += c_[l] * t[l]; sum += c_[l]; }
      mean /= sum;
      for (int l = 0; l < L; l++) p.over[l] = clamp(t[l] - mean, -500, 2500);
      thin[e] += surface(e, in, own + p.over[0], at); hot[e] += 1;
    }
    for (int e = 0; e < g.all; e++) if (hot[e] > 0) skin[e] = thin[e] / hot[e];
  }

 private:
  void seethe(const Grid& g, const Fields& f, const Matter& m, Gas&, int e, int o, real at, real weight, real airTension) {
    const int wall = f.firm[e] > real(0.6) ? e : f.firm[o] > real(0.6) ? o : -1, wet = wall == e ? o : e;
    if (wall < 0 || f.firm[wet] > real(0.4)) return;
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.boils <= 0 || f.share[k][wet] < real(0.3)) continue;
      const real over = warmth[wall] - s.boils;
      if (over <= real(0.5)) return;
      const real j = min(seething(s, over, s.tension + airTension, weight) * at, holds[wall] * over / 8);
      // liquid colder than its boiling point quenches the bubbles and is warmed by them
      const real can = max(s.boils - warmth[wet], 0) * holds[wet] / 4, cold = min(j, can);
      gains[wall] -= j; gains[wet] += cold;
      seethes[k][wet] += (j - cold) / s.steams;
      return;
    }
  }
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
