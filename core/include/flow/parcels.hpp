// Matter itself: parcels that keep their mass and substance for ever. All else about them changes only by the laws.
#pragma once
#include "grid.hpp"

#ifndef FLOW_PARCELS
#define FLOW_PARCELS 80000
#endif

namespace flow {

struct Parcel {
  Vec3 x, v;
  Vec3 lean[3];     // how each component of speed changes over a metre (affine carrying, Jiang et al. 2015)
  real mass = 0, heat = 0;  // kg; J/kg, see Substance
  int what = 0;
  real part = 0;    // share of its mass that is already what it turns into
  bool flies = false;  // no liquid around: only weight acts on it
  static constexpr int layers = 5;
  static constexpr real layer[layers] = {0.04f, 0.08f, 0.16f, 0.28f, 0.44f};  // what share of its depth each of them takes, from the skin inwards
  real over[layers] = {};  // K: how much warmer than the whole of it they are, where it has a bare skin
  bool bare = false;
  int piece = 0;    // the rigid piece it belongs to, 0 if it flows
  Vec3 rest;        // its place in that piece
  Vec3 out;         // from it to the skin of the piece, in the frame of the piece
  int skin = 0;     // is it by the skin: 0 no, 1 of a face as it was made, and `out` is square to it, 2 bared since, 3 of an edge as it was made, 4 a bead by itself
  int since = 0;    // when it joined that piece, by the count of such events
  int heater = 0;   // the one inside it, 0 if none
  bool bolted = false;  // holds its piece where it is
};

struct Matter {
  static constexpr int most = FLOW_PARCELS, kinds = 12, steps = 32;
  Substance substance[kinds];
  int substances = 0, count = 0;
  Parcel parcel[most];
  Substance mixed[kinds][steps + 1];  // each with what it turns into
  const Substance& of(const Parcel& p) const { return p.part > 0 ? mixed[p.what][int(p.part * steps + real(0.5))] : substance[p.what]; }
  void blend() { for (int k = 0; k < substances; k++) if (substance[k].into >= 0) for (int q = 0; q <= steps; q++) mixed[k][q] = Substance::blend(substance[k], substance[substance[k].into], real(q) / steps); }
  int kin(int what) const { return substance[what].kin >= 0 ? substance[what].kin : what; }
  real volume(const Parcel& p) const { return p.mass / of(p).density(p.heat); }
  real warmth(const Parcel& p) const { return of(p).warmth(p.heat); }
};

// What parcels amount to in the cells.
struct Fields {
  real speed[3][Grid::most], mass[3][Grid::most], room[3][Grid::most];  // on sides: m/s, kg, m3 of matter
  real full[Grid::most];                    // share of a cell that matter takes
  real firm[Grid::most];                    // and that pieces of solid take
  // How full of liquid a cell is, the surface being where it is a half. What a solid takes of it says nothing of liquid: there it is as
  // full as the room around.
  real level[Grid::most];
  real heavy[Grid::most];                   // kg of liquid for each m3 of it, there and around
  real share[Matter::kinds][Grid::most];    // of each substance
  real fluid[Grid::most];                   // mean of 1 / viscosity over the matter in a cell, times its share

  real pure[Grid::most];
  real density(int a, int e) const { return room[a][e] > 0 ? mass[a][e] / room[a][e] : real(0); }

  void gather(const Grid& g, const Matter& m) {
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) speed[a][e] = mass[a][e] = room[a][e] = 0;
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (p.piece) continue;
      const real v = m.volume(p);
      for (int a = 0; a < 3; a++) {
        const Grid::Near q = g.side(a, p.x);
        // speed at each of the eight places as the parcel sees it: v + lean . (place - x)
        const real base = p.v[a] - dot(p.lean[a], Vec3{q.t[0], q.t[1], q.t[2]} * g.h);
        for (int s = 0; s < 8; s++) {
          const int e = q.first + (s & 1) + (s >> 1 & 1) * g.step[1] + (s >> 2) * g.step[2];
          const real w = (s & 1 ? q.t[0] : 1 - q.t[0]) * (s & 2 ? q.t[1] : 1 - q.t[1]) * (s & 4 ? q.t[2] : 1 - q.t[2]);
          if (w <= 0) continue;
          const real u = base + ((s & 1 ? p.lean[a].x : 0) + (s & 2 ? p.lean[a].y : 0) + (s & 4 ? p.lean[a].z : 0)) * g.h;
          mass[a][e] += w * p.mass; speed[a][e] += w * p.mass * u; room[a][e] += w * v;
        }
      }
    }
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) if (mass[a][e] > 0) speed[a][e] /= mass[a][e];
    fill(g, m);
  }
  void fill(const Grid& g, const Matter& m) {
    for (int e = 0; e < g.all; e++) full[e] = firm[e] = fluid[e] = heavy[e] = 0;
    for (int k = 0; k < m.substances; k++) for (int e = 0; e < g.all; e++) share[k][e] = 0;
    const real one = 1 / (g.h * g.h * g.h);
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      const real v = m.volume(p) * one, thin = p.piece ? real(0) : v / m.of(p).thickness(p.heat), hard = p.piece ? v : real(0), mass = p.piece ? real(0) : p.mass * one;
      real* own = share[p.what];
      g.eight(g.middle(p.x), [&](int e, real w) { own[e] += w * v; full[e] += w * v; fluid[e] += w * thin; firm[e] += w * hard; heavy[e] += w * mass; });
    }
    bool solid = false;
    for (int e = 0; e < g.all; e++) solid |= firm[e] > 0, level[e] = full[e] - firm[e];
    if (!solid) return;
    for (int e = 0; e < g.all; e++) pure[e] = heavy[e];
    g.cells([&](int e, const int* c) {
      if (firm[e] <= 0) return;
      real wet = 0, room = 0, mass = 0;
      for (int k = -1; k < 2; k++) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) {
        if (c[0] + i < 0 || c[1] + j < 0 || c[2] + k < 0 || c[0] + i >= g.n[0] || c[1] + j >= g.n[1] || c[2] + k >= g.n[2]) continue;
        const int o = e + i + j * g.step[1] + k * g.step[2];
        const real w = real(1 << (3 - i * i - j * j - k * k));
        wet += w * max(full[o] - firm[o], 0); room += w * max(1 - firm[o], 0); mass += w * pure[o];
      }
      heavy[e] = wet > 0 ? mass / wet : real(0);
      level[e] += min(firm[e], 1) * (room > real(0.02) ? min(wet / room, 1) : real(0));
    });
  }
  // Beside a solid there may be a gap that no parcel has got into. It is liquid all the same, a film that goes with the solid.
  template <class Share, class Led>
  void film(const Grid& g, Share&& share, Led&& led) {
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a] || mass[a][e] > 0) return;
      const int o = e - g.step[a];
      const real s = share(a, e), rho = max(heavy[e], heavy[o]);
      if (s <= 0 || s >= 1 || rho <= 0 || firm[e] + firm[o] <= 0 || level[e] < real(0.5) || level[o] < real(0.5)) return;
      room[a][e] = real(1e-3) * g.h * g.h * g.h; mass[a][e] = rho * room[a][e]; speed[a][e] = led(a, e) / s;
    });
  }
  // The flow gives its speed back to the parcels.
  void scatter(const Grid& g, Matter& m) const {
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (p.flies || p.piece) continue;
      for (int a = 0; a < 3; a++) p.v[a] = sample(g, a, p.x, &p.lean[a]);
    }
  }
  real sample(const Grid& g, int a, Vec3 x, Vec3* lean = nullptr) const {
    const Grid::Near q = g.side(a, x);
    const real *f = speed[a] + q.first, tx = q.t[0], ty = q.t[1], tz = q.t[2];
    const int Y = g.step[1], Z = g.step[2];
    const real a00 = f[0], a10 = f[1], a01 = f[Y], a11 = f[Y + 1], b00 = f[Z], b10 = f[Z + 1], b01 = f[Z + Y], b11 = f[Z + Y + 1];
    const real x00 = a00 + (a10 - a00) * tx, x01 = a01 + (a11 - a01) * tx, x10 = b00 + (b10 - b00) * tx, x11 = b01 + (b11 - b01) * tx;
    const real y0 = x00 + (x01 - x00) * ty, y1 = x10 + (x11 - x10) * ty;
    if (lean) {
      const real one = 1 / g.h;
      *lean = Vec3{((a10 - a00) * (1 - ty) + (a11 - a01) * ty) * (1 - tz) + ((b10 - b00) * (1 - ty) + (b11 - b01) * ty) * tz, (x01 - x00) * (1 - tz) + (x11 - x10) * tz, y1 - y0} * one;
    }
    return y0 + (y1 - y0) * tz;
  }
  Vec3 flow(const Grid& g, Vec3 x) const { return {sample(g, 0, x), sample(g, 1, x), sample(g, 2, x)}; }
};

}  // namespace flow
