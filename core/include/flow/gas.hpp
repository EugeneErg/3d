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
  bool on = false;
  real room = 293, damp = 0.5f;          // of the room above: K, share of the vapour of water it could hold
  int humid = -1;                        // which substance the room is damp with
  real speed[3][N] = {};                 // on sides, m/s
  real kg[kinds + 1][N] = {}, mist[kinds][N] = {}, joule[N] = {};
  real burnt[N] = {}, soot[N] = {};      // kg: air whose oxygen is spent, and soot
  real flame[N] = {};                    // W/m3 of fire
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
  double gone[kinds] = {}, lost = 0;  // kg of vapour and J that have left over the brim
  void close() { started = on = false; lost = 0; for (double& x : gone) x = 0; }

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
      swell[e] = clamp(lacks / (3 * dt), -real(0.3) / dt, real(0.5) / dt);
    });
  }
  // A side that solid takes lets no gas through.
  void shut(const Grid& g, const Cover& s) { for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) { if (c[a] == 0 || (c[a] == g.n[a] ? a != 1 : s.open(a, e) < real(0.03))) speed[a][e] = 0; }); }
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
    const int parts = 1 + int(3 * (most + rises) * dt / g.h);
    const real way = dt / parts / g.h;
    for (int part = 0; part < parts; part++) {
      int n = 0;
      double left[scalars] = {};
      real* all[scalars];
      real out[scalars];
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) { out[n] = fill_[k]; all[n++] = kg[k]; out[n] = 0; all[n++] = mist[k]; }
      out[n] = fill_[Air]; all[n++] = kg[Air]; out[n] = 0; all[n++] = burnt; out[n] = 0; all[n++] = soot; out[n] = fillHeat; all[n++] = joule;
      for (int q = 0; q < n; q++) for (int e = 0; e < g.all; e++) change[q][e] = 0;
      for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
        if (c[a] == 0 || (c[a] == g.n[a] && a != 1)) return;
        const bool lid = c[a] == g.n[a];
        const int o = e - g.step[a];
        real u = speed[a][e] * (lid ? real(1) : s.open(a, e));
        if (!lid && (wet[e] || wet[o])) u += up[a] * rises;
        if (u == 0) return;
        const int from = u > 0 ? o : e;
        if (lid && from == e) { const real w = -u * way * g.h * g.h * g.h; for (int q = 0; q < n; q++) change[q][o] += w * out[q], left[q] -= w * out[q]; return; }
        const int into = u > 0 ? e : o;
        const real w = abs(u) * way / max(1 - f.firm[from], real(0.1)) * (!lid && wet[from] && wet[into] ? sinks[from] : real(1));
        for (int q = 0; q < n; q++) { const real t = all[q][from] * w; change[q][from] -= t; if (!lid) change[q][u > 0 ? e : o] += t; else left[q] += t; }
      });
      for (int q = 0; q < n; q++) for (int e = 0; e < g.all; e++) all[q][e] = max(all[q][e] + change[q][e], 0);
      int q_ = 0;
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) gone[k] += left[q_] + left[q_ + 1], q_ += 2;
      lost += left[n - 1];
    }
  }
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
    for (int e = 0; e < g.all; e++) flame[e] = lit[e] = 0;
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.burns <= 0) continue;
      g.cells([&](int e, const int*) {
        if (kg[k][e] <= real(1e-12) || kg[Air][e] <= real(1e-12) || warmth[e] < s.fires) return;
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
    const real own = rubs(surface, warmth[e], weight, axis != 1);
    const int b = (axis + 1) % 3, d = (axis + 2) % 3;
    const real u = (speed[b][e] + speed[b][e + g.step[b]]) / 2, v = (speed[d][e] + speed[d][e + g.step[d]]) / 2, blows = sqrt(u * u + v * v);
    if (blows < real(0.02)) return own;
    const int along = abs(u) > abs(v) ? b : d, back = (abs(u) > abs(v) ? u : v) > 0 ? -1 : 1, c = along == 0 ? e % g.step[1] : along == 1 ? e % g.step[2] / g.step[1] : e / g.step[2];
    int far = 0;
    while (far < 24 && c + back * (far + 1) >= 0 && c + back * (far + 1) < g.n[along] && solid[in + back * (far + 1) * g.step[along]] > 0 && solid[e + back * (far + 1) * g.step[along]] <= 0) far++;
    const real t = (surface + warmth[e]) / 2, k = real(0.026) * exp(log(t / 300) * real(0.82)), nu = real(1.6e-5) * exp(log(t / 300) * real(1.7));
    return max(own, real(0.332) * real(0.89) * k * sqrt(blows / (nu * (far + real(0.5)) * g.h)));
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
  real sinks[N];
  real fill_[kinds + 1] = {}, fillHeat = 0;  // a cubic metre of the air of the room
  real change[scalars][N];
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
