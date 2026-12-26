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
  bool on = false;
  real room = 293, damp = 0.5f;          // of the room above: K, share of the vapour of water it could hold
  int humid = -1;                        // which substance the room is damp with
  real speed[3][N] = {};                 // on sides, m/s
  real kg[kinds + 1][N] = {}, mist[kinds][N] = {}, joule[N] = {};
  real rho[N] = {}, swell[N] = {}, warmth[N] = {}, free[N] = {};  // kg/m3; what it still lacks of room, 1/s; K; share of a cell it fills
  real around = 1.2f;                    // density of the air of the room
  real most = 0;                         // fastest, m/s

  static real holds(const Substance& s, real t) { return s.boils > 0 ? press * exp(s.steams * s.molar / R * (1 / s.boils - 1 / t)) : real(0); }  // pressure of full vapour, Pa (Clausius and Clapeyron)
  static real thick(const Substance& s, real t) { return holds(s, t) * s.molar / (R * t); }  // the same as density

  void open(const Grid& g, const Matter& m) {
    for (auto& a : speed) for (int e = 0; e < g.all; e++) a[e] = 0;
    for (int k = 0; k < kinds; k++) for (int e = 0; e < g.all; e++) kg[k][e] = mist[k][e] = 0;
    for (int e = 0; e < g.all; e++) kg[Air][e] = joule[e] = 0;
    fresh(m);
    g.cells([&](int e, const int*) { put(e, g.h * g.h * g.h); });
    started = true;
  }
  bool started = false;
  double gone[kinds] = {};  // kg that have left over the brim
  void close() { started = on = false; for (double& x : gone) x = 0; }

  // What there is in each cell, how dense it is and what room it wants.
  void ready(const Grid& g, const Fields& f, const Matter& m, const bool* wet, real dt) {
    fresh(m);
    const real cell = g.h * g.h * g.h;
    g.cells([&](int e, const int*) {
      real mass = kg[Air][e], moles = mass / airMolar, heat = mass * airHeat, fog = 0;
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) mass += kg[k][e], moles += kg[k][e] / m.substance[k].molar, heat += kg[k][e] * vapourHeat, fog += mist[k][e];
      warmth[e] = heat > real(1e-12) ? clamp(joule[e] / heat, 100, 4000) : room;
      const real wants = moles * R * warmth[e] / press / cell, has = max(1 - f.full[e], 0);
      free[e] = wants;
      rho[e] = wants > real(1e-6) ? (mass + fog) / (wants * cell) : around;
      const real lacks = wet[e] ? max(wants - has, 0) : wants - has;
      swell[e] = clamp(lacks / (3 * dt), -real(0.2) / dt, real(0.2) / dt);
    });
  }
  void drive(const Grid& g, Vec3 gravity, real dt) {
    for (int a = 0; a < 3; a++) if (gravity[a] != 0) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0) return;
      const real r = c[a] == g.n[a] ? rho[e - g.step[a]] : (rho[e] + rho[e - g.step[a]]) / 2;
      speed[a][e] += gravity[a] * (1 - around / max(r, real(0.02))) * dt;
    });
  }
  // Its speed goes with it (Stam 1999).
  void flowOn(const Grid& g, real dt) {
    most = 0;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) had.speed[a][e] = speed[a][e], most = max(most, abs(speed[a][e]));
    if (most < real(1e-4)) return;
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0) return;
      Vec3 x = Vec3{real(c[0]) + real(0.5), real(c[1]) + real(0.5), real(c[2]) + real(0.5)} * g.h;
      x[a] -= g.h / 2;
      const Vec3 half = x - had.flow(g, x) * (dt / 2);
      speed[a][e] = had.sample(g, a, x - had.flow(g, half) * dt);
    });
  }
  // Mass and heat go through the sides of cells with the flow; `rises`: how fast bubbles too small for a cell go up through liquid.
  void carry(const Grid& g, const Fields& f, const Cover& s, const Matter& m, const bool* wet, Vec3 up, real rises, real dt) {
    fresh(m);
    most = 0;
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) most = max(most, abs(speed[a][e]));
    const int parts = 1 + int(3 * (most + rises) * dt / g.h);
    const real way = dt / parts / g.h;
    for (int part = 0; part < parts; part++) {
      int n = 0;
      double left[2 * kinds + 2] = {};
      real* all[2 * kinds + 2];
      real out[2 * kinds + 2];
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) { out[n] = fill_[k]; all[n++] = kg[k]; out[n] = 0; all[n++] = mist[k]; }
      out[n] = fill_[Air]; all[n++] = kg[Air]; out[n] = fillHeat; all[n++] = joule;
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
        const real w = abs(u) * way / max(1 - f.firm[from], real(0.1));
        for (int q = 0; q < n; q++) { const real t = all[q][from] * w; change[q][from] -= t; if (!lid) change[q][u > 0 ? e : o] += t; else left[q] += t; }
      });
      for (int q = 0; q < n; q++) for (int e = 0; e < g.all; e++) all[q][e] = max(all[q][e] + change[q][e], 0);
      int q_ = 0;
      for (int k = 0; k < m.substances; k++) if (m.substance[k].boils > 0) gone[k] += left[q_] + left[q_ + 1], q_ += 2;
    }
  }
  // Vapour above what gas so warm can hold becomes mist, and mist dries where it can hold more.
  void cloud(const Grid& g, const Matter& m) {
    const real cell = g.h * g.h * g.h;
    for (int k = 0; k < m.substances; k++) {
      const Substance& s = m.substance[k];
      if (s.boils <= 0) continue;
      g.cells([&](int e, const int*) {
        if (kg[k][e] <= 0 && mist[k][e] <= 0) return;
        real heat = kg[Air][e] * airHeat;
        for (int j = 0; j < m.substances; j++) heat += kg[j][e] * vapourHeat;
        if (heat <= real(1e-12)) return;
        const real t = clamp(joule[e] / heat, 150, 4000), can = thick(s, t) * max(free[e], real(1e-4)) * cell;
        // condensing warms, so only a part of the excess goes: one step of Newton
        const real steep = s.steams * s.molar / (R * t * t), d = clamp((kg[k][e] - can) / (1 + s.steams * can * steep / heat), -mist[k][e], kg[k][e]);
        kg[k][e] -= d; mist[k][e] += d; joule[e] += d * (s.steams - vapourHeat * t);
        if (mist[k][e] < real(1e-14)) mist[k][e] = 0;
      });
    }
  }
  // Takes in `mass` of vapour of substance k at a temperature, or gives it up if less than nothing.
  void add(int e, int k, real mass, real t) { if (mass < 0) { mass = max(mass, -kg[k][e]); } kg[k][e] += mass; joule[e] += mass * vapourHeat * t; }
  real capacity(int e, int n) const { real c = kg[Air][e] * airHeat; for (int k = 0; k < n; k++) c += kg[k][e] * vapourHeat; return c; }
  real vapour(int k, int e, real cell) const { return free[e] > real(1e-4) ? kg[k][e] / (free[e] * cell) : real(0); }

 private:
  Fields had;
  real fill_[kinds + 1] = {}, fillHeat = 0;  // a cubic metre of the air of the room
  real change[2 * kinds + 2][N];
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
