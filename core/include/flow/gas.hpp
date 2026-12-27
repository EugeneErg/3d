// What fills the room that liquids and solids leave: air and the vapours of all that is in the vessel, in the same cells. Its pressure is found
// together with that of liquids, in one solution (see Pressure), so steam pushes water aside and warm air goes up by itself. Mass and heat
// pass from cell to cell through their sides, none is lost. As it moves far slower than sound, it is everywhere at the pressure of the room,
// and takes the volume it has at that pressure: more heat or more vapour, and it needs more room and makes it.
#pragma once
#include "parcels.hpp"
#include "cover.hpp"

namespace flow {

class Gas {
 public:
  static constexpr int kinds = Matter::kinds, Air = kinds, N = Grid::most;
  static constexpr real R = 8.314f, press = 101325, airMolar = 0.029f, airHeat = 1005, vapourHeat = 1900;
  // Hot gas takes more heat for each kelvin: 1005 J/(kg K) of air at 20 degrees, 1350 on the mean up to 1900. `deep` is the heat content of
  // a kilogram over its heat capacity in the cold, and `level` the warmth that has it.
  static constexpr real grows = 3.6e-4f;
  static real deep(real t) { const real d = max(t - 293, 0); return t + grows / 2 * d * d; }
  static real level(real d) { return d <= 293 ? d : 293 + (sqrt(1 + 2 * grows * (d - 293)) - 1) / grows; }
  static constexpr int skinsMost = 60000;
  static constexpr real chink = 0.03f;  // a side with less of it open lets no gas through
  bool on = false;
  real room = 293, damp = 0.5f;          // of the room above: K, share of the vapour of water it could hold
  int humid = -1;                        // which substance the room is damp with
  real speed[3][N] = {};                 // on sides, m/s
  real kg[kinds + 1][N] = {}, mist[kinds][N] = {}, joule[N] = {};
  real burnt[N] = {}, soot[N] = {};      // kg: air whose oxygen is spent, and soot
  real flame[N] = {};                    // W/m3 of fire
  unsigned ripe[N] = {};                 // by a bit for each substance: over a skin here its vapour is thick enough to burn, though a cell may be thin on the mean
  real lit[N] = {};                      // kg of soot that glows in it before it burns away
  real rho[N] = {}, swell[N] = {}, warmth[N] = {}, free[N] = {};  // kg/m3; what it still lacks of room, 1/s; K; share of a cell it fills
  real around = 1.2f;                    // density of the air of the room
  real most = 0;                         // fastest, m/s

  static real holds(const Substance& s, real t) { return s.boils > 0 ? press * exp(s.steams * s.molar / R * (1 / s.boils - 1 / t)) : real(0); }  // pressure of full vapour, Pa (Clausius and Clapeyron)
  static real thick(const Substance& s, real t) { return holds(s, t) * s.molar / (R * t); }  // the same as density

  void open(const Grid& g, const Fields& f, const Matter& m, const bool* wet) {
    for (auto& a : speed) for (int e = 0; e < g.all; e++) a[e] = 0;
    for (int k = 0; k < kinds; k++) for (int e = 0; e < g.all; e++) kg[k][e] = mist[k][e] = 0;
    for (int e = 0; e < g.all; e++) kg[Air][e] = joule[e] = burnt[e] = soot[e] = flame[e] = 0;
    fresh(m);
    g.cells([&](int e, const int*) { if (!wet[e]) put(e, max(1 - f.full[e], 0) * g.h * g.h * g.h); });  // no air in water to begin with
    started = true;
  }
  bool started = false;
  static constexpr real thin = 1300;  // K: a mixture that would warm itself by less does not carry a flame (Burgess and Wheeler 1911)
  double gone[kinds] = {}, lost = 0;  // kg of vapour and J that have left over the brim
  // Heat goes between it and the skins that it blows past while it moves, as a cell of gas may be gone many times in a step.
  struct Skin { int in, out; real rubs, warmth; } skin[skinsMost];  // W/K, K
  int skins = 0;
  void touches(int in, int out, real by, real t) { if (skins < skinsMost) skin[skins++] = {in, out, by, t}; }
  void close() { started = on = false; skins = 0; lost = 0; for (double& x : gone) x = 0; }

  // What there is in each cell, how dense it is and what room it wants.
  void ready(const Grid& g, const Fields& f, const Matter& m, const bool* wet, real dt) {
    fresh(m);
    const real cell = g.h * g.h * g.h;
    g.cells([&](int e, const int*) {
      real mass = kg[Air][e] + burnt[e], moles = mass / airMolar, heat = mass * airHeat, fog = soot[e];
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) mass += kg[k][e], moles += kg[k][e] / m.substance[k].molar, heat += kg[k][e] * vapourHeat, fog += mist[k][e];
      warmth[e] = heat > real(1e-12) ? clamp(level(joule[e] / heat), 100, 4000) : room;
      const real wants = moles * R * warmth[e] / press / cell, has = max(1 - f.full[e], 0);
      free[e] = wants;
      rho[e] = wants > real(1e-6) ? (mass + fog) / (wants * cell) : around;
      const real lacks = wet[e] ? max(wants - has, 0) : wants - has;
      swell[e] = wet[e] ? clamp(lacks / (3 * dt), -real(0.3) / dt, real(0.5) / dt) : clamp(lacks / dt, -real(0.3) / dt, real(100) / dt);
    });
  }
  // A side that solid takes lets no gas through.
  void shut(const Grid& g, const Cover& s) { for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { if (c[a] == 0 || (c[a] == g.n[a] ? a != 1 : s.open(a, e) < chink)) speed[a][e] = 0; }); }
  void drive(const Grid& g, Vec3 gravity, real dt) {
    for (int a = 0; a < 3; a++) if (gravity[a] != 0) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0) return;
      const real r = c[a] == g.n[a] ? rho[e - g.step[a]] : (rho[e] + rho[e - g.step[a]]) / 2;
      speed[a][e] += gravity[a] * (1 - around / max(r, real(0.02))) * dt;
    });
  }
  // Its speed goes with it (Stam 1999), not farther than two cells at a time: whirls smaller than the way of a step would feed themselves.
  void flowOn(const Grid& g, real time) {
    real fast = 0;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) fast = max(fast, abs(speed[a][e]));
    const int parts = min_(1 + int(fast * time / (2 * g.h)), 12);
    for (int k = 0; k < parts; k++) flowPart(g, time / parts);
  }
  static int min_(int a, int b) { return a < b ? a : b; }
  void flowPart(const Grid& g, real dt) {
    most = 0;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) had.speed[a][e] = speed[a][e], most = max(most, abs(speed[a][e]));
    if (most < real(1e-4)) return;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0) return;
      // the flow through the middle of this side
      Vec3 v;
      for (int b = 0; b < 3; b++) {
        if (b == a) { v[b] = had.speed[a][e]; continue; }
        const int o = c[a] == g.n[a] ? 0 : e, p = e - g.step[a], q = p + g.step[b];
        v[b] = o ? (had.speed[b][o] + had.speed[b][o + g.step[b]] + had.speed[b][p] + had.speed[b][q]) / 4 : (had.speed[b][p] + had.speed[b][q]) / 2;
      }
      if (max(max(abs(v.x), abs(v.y)), abs(v.z)) * dt < g.h * real(0.01)) return;
      // back along it, in cells from this side
      real at[3];
      int to[3], count[3] = {g.n[0], g.n[1], g.n[2]};
      count[a]++;
      for (int b = 0; b < 3; b++) { at[b] = clamp(c[b] - v[b] * dt / g.h, 0, real(count[b] - 1) - real(1e-4)); to[b] = int(at[b]); at[b] -= to[b]; }
      const real* f = had.speed[a] + g.at(to[0], to[1], to[2]);
      const int Y = g.step[1], Z = g.step[2];
      const real p = (f[0] * (1 - at[0]) + f[1] * at[0]) * (1 - at[1]) + (f[Y] * (1 - at[0]) + f[Y + 1] * at[0]) * at[1], q = (f[Z] * (1 - at[0]) + f[Z + 1] * at[0]) * (1 - at[1]) + (f[Z + Y] * (1 - at[0]) + f[Z + Y + 1] * at[0]) * at[1];
      speed[a][e] = p * (1 - at[2]) + q * at[2];
    });
  }
  // Mass and heat go through the sides of cells with the flow; `rises`: how fast bubbles too small for a cell go up through liquid.
  void carry(const Grid& g, const Fields& f, const Cover& s, const Matter& m, const bool* wet, Vec3 up, real rises, real dt) {
    fresh(m);
    most = 0;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) most = max(most, abs(speed[a][e]));
    // In a cell of the surface gas lies over the liquid, and does not go down with it: only what does not fit there is in bubbles.
    for (int e = 0; e < g.all; e++) sinks[e] = 1;
    g.cells([&](int e, const int* c) {
      if (!wet[e]) return;
      bool top = false;
      for (int a = 0; a < 3; a++) top |= (c[a] && !wet[e - g.step[a]] && f.firm[e - g.step[a]] < real(0.5)) || (c[a] + 1 < g.n[a] && !wet[e + g.step[a]] && f.firm[e + g.step[a]] < real(0.5));
      if (top) sinks[e] = free[e] > real(1e-6) ? clamp(1 - max(1 - f.full[e], 0) / free[e], 0, 1) : real(0);
    });
    for (int e = 0; e < g.all; e++) rub[e] = meets[e] = took[e] = 0;
    for (int k = 0; k < skins; k++) rub[skin[k].out] += skin[k].rubs, meets[skin[k].out] += skin[k].rubs * skin[k].warmth;
    int list = 0;
    for (int e = 0; e < g.all; e++) if (rub[e] > 0) meets[e] /= rub[e], beside[list++] = e;
    // All that there is of it at all, cell by cell side by side
    real* all[scalars];
    real out[scalars], holds_[scalars];
    int n = 0, leaves[scalars];  // whose loss over the brim it is
    auto takes = [&](real* x, real room_, real heat, int who, bool always) {
      bool is = always;
      for (int e = 0; e < g.all && !is; e++) is = x[e] != 0;
      if (is) out[n] = room_, holds_[n] = heat, leaves[n] = who, all[n++] = x;
    };
    takes(kg[Air], fill_[Air], airHeat, -1, true); takes(joule, fillHeat, 0, -2, true); takes(burnt, 0, airHeat, -1, false); takes(soot, 0, 0, -1, false);
    for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) takes(kg[k], fill_[k], vapourHeat, k, false), takes(mist[k], 0, 0, k, false);
    for (int e = 0; e < g.all; e++) for (int q = 0; q < n; q++) mix[e * n + q] = all[q][e];
    // What goes through each side in a part of the step, in shares of the cell that it leaves
    real loses = 0;
    for (int e = 0; e < g.all; e++) lost_[e] = 0;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      real& w = through[a][e];
      w = 0;
      if (c[a] == 0 || (c[a] == g.n[a] && a != 1)) return;
      const bool lid = c[a] == g.n[a];
      const int o = e - g.step[a];
      real u = speed[a][e] * (lid ? real(1) : s.open(a, e));
      if (!lid && (wet[e] || wet[o])) u += up[a] * rises;
      if (u == 0) return;
      if (lid && u < 0) { w = u * dt / g.h; return; }
      const int from = u > 0 ? o : e, into = u > 0 ? e : o;
      w = u * dt / g.h / max(1 - f.firm[from], real(0.1)) * (!lid && wet[from] && wet[into] ? sinks[from] : real(1));
      lost_[from] += abs(w);
    });
    for (int e = 0; e < g.all; e++) loses = max(loses, lost_[e]);
    // In a part of the step a cell gives no more than it has. Where gas is so fast that this would take too many parts, it lags a little.
    const int parts = 1 + int(min(loses * real(1.6), real(11)));
    const real part_ = real(1) / parts;
    for (int e = 0; e < g.all; e++) lost_[e] = min(part_, real(0.62) / max(lost_[e], real(1e-6)));
    double left[scalars] = {};
    const real brim = part_ * g.h * g.h * g.h;
    for (int part = 0; part < parts; part++) {
      for (int k = 0; k < g.all * n; k++) alters[k] = 0;
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        const real u = through[a][e];
        if (u == 0) return;
        const bool lid = c[a] == g.n[a];
        const int o = e - g.step[a];
        if (lid && u < 0) { for (int q = 0; q < n; q++) alters[o * n + q] -= u * brim * out[q], left[q] += u * brim * out[q]; return; }
        const int from = u > 0 ? o : e, into = u > 0 ? e : o;
        const real w = abs(u) * lost_[from], *x = mix + from * n;
        real* gives = alters + from * n;
        if (lid) { for (int q = 0; q < n; q++) { const real t = x[q] * w; gives[q] -= t; left[q] += t; } return; }
        real* gets = alters + into * n;
        // What goes through a side is not the mean of the cell behind but what a slope in it has there (van Leer 1974), one share for all that
        // goes, so that a mixture stays what it was; first order beside liquids and solids.
        const int back = u > 0 ? from - g.step[a] : from + g.step[a], at = c[a] - (u > 0 ? 1 : 0) + (u > 0 ? -1 : 1);
        real slope = 0;
        const real *y = mix + into * n, *z = mix + back * n;
        if (at >= 0 && at < g.n[a] && f.full[from] < real(0.02) && f.full[into] < real(0.02) && f.full[back] < real(0.02)) {
          slope = 2;
          bool even = true;
          for (int q = 0; q < n; q++) {
            const real d = y[q] - x[q], b = x[q] - z[q];
            if (abs(d) <= real(1e-4) * x[q]) continue;
            even = false;
            if (b * d <= 0) { slope = 0; break; }
            slope = min(slope, 2 * b / (d + b));
          }
          slope = even ? real(0) : slope * real(0.5) * (1 - w);
        }
        for (int q = 0; q < n; q++) { const real t = max(x[q] + slope * (y[q] - x[q]), 0) * w; gives[q] -= t; gets[q] += t; }
      });
      for (int k = 0; k < g.all * n; k++) mix[k] = max(mix[k] + alters[k], 0);
      for (int q = 0; q < list; q++) {
        const int e = beside[q];
        real* x = mix + e * n;
        real c = 0;
        for (int k = 0; k < n; k++) c += x[k] * holds_[k];
        if (c <= real(1e-12)) continue;
        const real t = level(x[1] / c), to = t + (meets[e] - t) * (1 - exp(-rub[e] * dt / parts / c)), j = c * (deep(t) - deep(to));
        x[1] -= j; took[e] += j;
      }
    }
    for (int e = 0; e < g.all; e++) for (int q = 0; q < n; q++) all[q][e] = mix[e * n + q];
    for (int q = 0; q < n; q++) { if (leaves[q] >= 0) gone[leaves[q]] += left[q]; if (leaves[q] == -2) lost += left[q]; }
  }
  // What each skin has got of it, J: as much as a gas of one warmth would give them all.
  template <class F>
  void gave(real dt, F&& f) { for (int k = 0; k < skins; k++) { const Skin& s = skin[k]; f(s.in, s.rubs * ((meets[s.out] - s.warmth) * dt + took[s.out] / rub[s.out])); } skins = 0; }
  // Vapour above what gas so warm can hold becomes mist, and mist dries where it can hold more.
  void cloud(const Grid& g, const Matter& m) {
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.boils <= 0) continue;
      g.cells([&](int e, const int*) {
        if (kg[k][e] <= 0 && mist[k][e] <= 0) return;
        real heat = (kg[Air][e] + burnt[e]) * airHeat;
        for (int j = 0; j < m.substances; j++) heat += kg[j][e] * vapourHeat;
        if (heat <= real(1e-12)) return;
        const real t = clamp(level(joule[e] / heat), 150, 4000), all = molesOf(m, e);
        // of so many moles so much of it can stay vapour at such warmth: its share of the pressure is that of full vapour
        auto can = [&](real then, real d) { return min(holds(s, then) / press, 1) * max(all - d / s.molar, 0) * s.molar; };
        // condensing warms, so only a part of the excess goes: one step of Newton, and halving where that would be too rough
        const real now = can(t, 0), steep = s.steams * s.molar / (R * t * t);
        real d = clamp((kg[k][e] - now) / (1 + s.steams * now * steep / heat), -mist[k][e], kg[k][e]);
        if (abs(d) * s.steams > heat * 2) {
          real lo = d > 0 ? real(0) : -mist[k][e], hi = d > 0 ? kg[k][e] : real(0);
          for (int q = 0; q < 12; q++) { d = (lo + hi) / 2; if (kg[k][e] - d > can(max(t + d * s.steams / heat, 150), d)) lo = d; else hi = d; }
        }
        kg[k][e] -= d; mist[k][e] += d; joule[e] += d * (s.steams - vapourHeat * deep(t));
        if (mist[k][e] < real(1e-14)) mist[k][e] = 0;
      });
    }
  }
  // Vapour burns where it is hot enough and there is oxygen: 3 MJ for each kg of air that is spent, whatever burns (Thornton 1917). It goes as
  // fast as the two mix within a cell: by spreading, h^2 / D, by the flow through it, h / u, or by the fall of what is heavier, sqrt(2 h / g),
  // whichever is the soonest (McDermott, McGrattan and Floyd 2011, the mixing times of FDS).
  void fire(const Grid& g, const Matter& m, real weight, real dt) {
    constexpr real air = 3e6f;
    power = 0;
    // Fire lights what is beside it, and goes out where what is to be warmed (the air that it needs with all that is mixed into it) would leave
    // it colder than a flame can be, about 1600 K: with less than some 15 % of oxygen, or in much steam (Beyler; as FDS has it).
    for (int e = 0; e < g.all; e++) had.speed[0][e] = flame[e], flame[e] = lit[e] = 0;
    const real* burnt_ = had.speed[0];
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.burns <= 0) continue;
      g.cells([&](int e, const int* c) {
        if (kg[k][e] <= real(1e-12) || kg[Air][e] <= real(1e-12)) return;
        if (warmth[e] < s.fires) {
          bool near = burnt_[e] > 1e4f;
          for (int a = 0; a < 3 && !near; a++) near = (c[a] && burnt_[e - g.step[a]] > 1e4f) || (c[a] + 1 < g.n[a] && burnt_[e + g.step[a]] > 1e4f);
          real all = burnt[e] + kg[Air][e];
          for (int j = 0; j < m.substances; j++) all += kg[j][e];
          if (!near || (!(ripe[e] >> k & 1) && kg[k][e] * s.burns < all * airHeat * thin)) return;
        }
        real rest = burnt[e];
        for (int j = 0; j < m.substances; j++) if (j != k) rest += kg[j][e] * (vapourHeat / airHeat);
        if (s.burns < (vapourHeat + s.burns / air * airHeat * (1 + rest / kg[Air][e])) * max(deep(1600) - deep(warmth[e]), 0)) return;
        const real fuel = min(kg[k][e], kg[Air][e] * air / s.burns) * (1 - exp(-dt / mixes(g, e, weight))), used = fuel * s.burns / air, heat = fuel * (s.burns * (1 - s.soots) - vapourHeat * deep(warmth[e])) + (fuel * (1 - s.soots)) * airHeat * deep(warmth[e]);
        kg[k][e] -= fuel; kg[Air][e] -= used; burnt[e] += used + fuel * (1 - s.soots); soot[e] += fuel * s.soots;
        joule[e] += heat;
        const real watts = fuel * s.burns / dt;
        lit[e] += fuel / dt * s.soots * mixes(g, e, weight);  // it lives while air has not got to it
        flame[e] += watts / (g.h * g.h * g.h);
        power += watts;
      });
    }
    // soot burns away in what is still hot and has air
    g.cells([&](int e, const int*) { if (soot[e] > 0 && warmth[e] > 1100 && kg[Air][e] > 0) { const real d = min(soot[e] * (1 - exp(-dt / mixes(g, e, weight))), kg[Air][e] / 11); soot[e] -= d; kg[Air][e] -= 11 * d; burnt[e] += 12 * d; joule[e] += d * real(3.3e7); } });
  }
  real power = 0, shines = 0;  // W of all fire, and what of it leaves as light and warmth
  Vec3 heart;      // the middle of it
  real mixes(const Grid& g, int e, real weight) const {
    const real u = max(max(abs(speed[0][e]) + abs(speed[0][e + 1]), abs(speed[1][e]) + abs(speed[1][e + g.step[1]])), abs(speed[2][e]) + abs(speed[2][e + g.step[2]])) / 2;
    const real spreads = real(2e-5) * exp(log(warmth[e] / 293) * real(1.75));  // m2/s of one gas in another
    return min(min(g.h * g.h / spreads, g.h / max(u, real(1e-3))), sqrt(2 * g.h / max(weight, real(0.01))));
  }
  // How much light of its own heat a metre of it stops: carbon dioxide and steam about 1.5 / m where all is burnt, soot 1200 m2/kg.
  real stops(int e, real cell) const { const real all = burnt[e] + kg[Air][e]; return (all > 0 ? real(1.5) * burnt[e] / all : real(0)) + (soot[e] + lit[e]) / cell * 1200; }
  // W/(m2 K) from a surface to it by its own rising: 0.15 k (g dT / (T nu a))^(1/3) over a warm plate, 0.10 beside an upright one (McAdams 1954;
  // Churchill and Chu 1975); no length of the body comes into it. Numbers of air at the mean of both warmths.
  static real rubs(real surface, real gas, real weight, bool upright) {
    const real t = (surface + gas) / 2, k = real(0.026) * exp(log(t / 300) * real(0.82)), nu = real(1.6e-5) * exp(log(t / 300) * real(1.7)), x = weight * abs(surface - gas) / (t * nu * nu / real(0.71));
    return max(k * (upright ? real(0.10) : real(0.15)) * exp(log(max(x, real(1))) / 3), real(0.5));
  }
  // The same where it blows along the skin of `in`, which it has done from the edge of that skin, x metres upwind: Nu = 0.332 Re^(1/2) Pr^(1/3)
  // (Pohlhausen 1921), whichever is more.
  real rubsAt(const Grid& g, const real* solid, int in, int e, real surface, real weight, int axis) const {
    real own = rubs(surface, warmth[e], weight, axis != 1);
    // a stream that strikes it head on and turns aside within the cell: 0.763 k Pr^0.4 (b / nu)^(1/2), b the speed over that way (Sibulkin 1952)
    const real strikes = in < e ? -speed[axis][e + g.step[axis]] : speed[axis][e];
    if (strikes > real(0.05)) {
      const real t = (surface + warmth[e]) / 2, k = real(0.026) * exp(log(t / 300) * real(0.82)), nu = real(1.6e-5) * exp(log(t / 300) * real(1.7));
      own = max(own, real(0.763) * real(0.87) * k * sqrt(strikes / (g.h * nu)));
    }
    const int b = (axis + 1) % 3, d = (axis + 2) % 3;
    const real u = (speed[b][e] + speed[b][e + g.step[b]]) / 2, v = (speed[d][e] + speed[d][e + g.step[d]]) / 2, blows = sqrt(u * u + v * v);
    if (blows < real(0.02)) return own;
    const int along = abs(u) > abs(v) ? b : d, back = (abs(u) > abs(v) ? u : v) > 0 ? -1 : 1, c = along == 0 ? e % g.step[1] : along == 1 ? e % g.step[2] / g.step[1] : e / g.step[2];
    int far = 0;
    while (far < 24 && c + back * (far + 1) >= 0 && c + back * (far + 1) < g.n[along] && solid[in + back * (far + 1) * g.step[along]] > 0 && solid[e + back * (far + 1) * g.step[along]] <= 0) far++;
    const real t = (surface + warmth[e]) / 2, k = real(0.026) * exp(log(t / 300) * real(0.82)), nu = real(1.6e-5) * exp(log(t / 300) * real(1.7));
    return max(own, real(0.332) * real(0.89) * k * sqrt(blows / (nu * (far + real(0.5)) * g.h)));
  }
  // A burner: air and gas that have burnt in it already, 3 MJ for each kg of that air, come out at the speed that they have as they swell.
  void burner(const Grid& g, const Cover& s, Vec3 x, Vec3 way, real wide, real watts, real dt) {
    const real mass = watts * dt / 3e6f * real(1.07), hot = level(watts * dt / (mass * airHeat) * real(0.8) + 293), fast = watts / 3e6f * R * hot / (press * airMolar) / (real(3.14) * wide * wide);
    const real reach = max(wide, g.h);
    real all = 0;
    for (int turn = 0; turn < 2; turn++) g.cells([&](int e, const int* c) {
      const Vec3 d = Vec3{real(c[0]) + real(0.5), real(c[1]) + real(0.5), real(c[2]) + real(0.5)} * g.h - x;
      const real w = (1 - dot(d, d) / (reach * reach)) * free[e];
      if (w <= 0) return;
      if (!turn) { all += w; return; }
      lit[e] += watts / 4.6e7f * real(0.01) * mixes(g, e, 9.81f) * w / all;  // a trace of soot by which such a flame is seen
      burnt[e] += mass * w / all; joule[e] += mass * airHeat * deep(hot) * w / all;
    });
    if (all <= 0) return;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a] || s.open(a, e) < real(0.5)) return;
      Vec3 at = Vec3{real(c[0]) + real(0.5), real(c[1]) + real(0.5), real(c[2]) + real(0.5)} * g.h; at[a] -= g.h / 2;
      const Vec3 d = at - x;
      if (dot(d, d) < reach * reach) speed[a][e] += (way[a] * fast - speed[a][e]) * (1 - dot(d, d) / (reach * reach));
    });
  }
  // Heat from outside put into the gas around a place.
  void warm(const Grid& g, Vec3 x, real reach, real j) {
    real all = 0;
    for (int turn = 0; turn < 2; turn++) g.cells([&](int e, const int* c) {
      const Vec3 d = Vec3{real(c[0]) + real(0.5), real(c[1]) + real(0.5), real(c[2]) + real(0.5)} * g.h - x;
      const real w = (1 - dot(d, d) / (reach * reach)) * free[e];
      if (w <= 0) return;
      if (turn) joule[e] += j * w / all; else all += w;
    });
  }
  // Takes in `mass` of vapour of substance k at a temperature, or gives it up if less than nothing.
  void add(int e, int k, real mass, real t) { if (mass < 0) { mass = max(mass, -kg[k][e]); } kg[k][e] += mass; joule[e] += mass * vapourHeat * deep(t); }
  real capacity(int e, int n) const { real c = (kg[Air][e] + burnt[e]) * airHeat; for (int k = 0; k < n; k++) c += kg[k][e] * vapourHeat; return c; }
  real molesOf(const Matter& m, int e) const { real n = (kg[Air][e] + burnt[e]) / airMolar; for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) n += kg[k][e] / m.substance[k].molar; return n; }
  real vapour(int k, int e, real cell) const { return free[e] > real(1e-4) ? kg[k][e] / (free[e] * cell) : real(0); }

 private:
  static constexpr int scalars = 2 * kinds + 4;
  Fields had;
  real sinks[N], rub[N], meets[N], took[N];
  int beside[N];
  real fill_[kinds + 1] = {}, fillHeat = 0;  // a cubic metre of the air of the room
  real mix[scalars * N], alters[scalars * N], through[3][N], lost_[N];
  void fresh(const Matter& m) {
    real moles = press / (R * room);
    fillHeat = 0;
    for (int k = 0; k < kinds; k++) fill_[k] = 0;
    if (humid >= 0 && humid < m.substances && m.substance[humid].boils > 0) { const Substance& s = m.substance[humid]; fill_[humid] = damp * thick(s, room); moles -= fill_[humid] / s.molar; fillHeat += fill_[humid] * vapourHeat * room; }
    fill_[Air] = moles * airMolar; fillHeat += fill_[Air] * airHeat * room;
    around = fill_[Air] + (humid >= 0 ? fill_[humid] : real(0));
  }
  void put(int e, real volume) { for (int k = 0; k <= kinds; k++) kg[k][e] = fill_[k] * volume; joule[e] = fillHeat * volume; }
};

}  // namespace flow
