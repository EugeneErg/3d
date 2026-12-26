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
  bool flies = false;  // no liquid around: only weight acts on it
  int piece = 0;    // the rigid piece it belongs to, 0 if it flows
  Vec3 rest;        // its place in that piece
};

struct Matter {
  static constexpr int most = FLOW_PARCELS, kinds = 5;
  Substance substance[kinds];
  int substances = 0, count = 0;
  Parcel parcel[most];
  const Substance& of(const Parcel& p) const { return substance[p.what]; }
  real volume(const Parcel& p) const { return p.mass / of(p).density(p.heat); }
  real warmth(const Parcel& p) const { return of(p).warmth(p.heat); }
};

// What parcels amount to in the cells.
struct Fields {
  real speed[3][Grid::most], mass[3][Grid::most], room[3][Grid::most];  // on sides: m/s, kg, m3 of matter
  real full[Grid::most];                    // share of a cell that matter takes
  real share[Matter::kinds][Grid::most];    // of each substance
  real fluid[Grid::most];                   // mean of 1 / viscosity over the matter in a cell, times its share

  real density(int a, int e) const { return room[a][e] > 0 ? mass[a][e] / room[a][e] : real(0); }

  void gather(const Grid& g, const Matter& m) {
    for (int a = 0; a < 3; a++) for (int e = 0; e < g.all; e++) speed[a][e] = mass[a][e] = room[a][e] = 0;
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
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
    for (int e = 0; e < g.all; e++) full[e] = fluid[e] = 0;
    for (int k = 0; k < m.substances; k++) for (int e = 0; e < g.all; e++) share[k][e] = 0;
    const real one = 1 / (g.h * g.h * g.h);
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      const real v = m.volume(p) * one, thin = v / m.of(p).thickness(p.heat);
      real* own = share[p.what];
      g.eight(g.middle(p.x), [&](int e, real w) { own[e] += w * v; full[e] += w * v; fluid[e] += w * thin; });
    }
  }
  // The flow gives its speed back to the parcels.
  void scatter(const Grid& g, Matter& m) const {
    for (int i = 0; i < m.count; i++) {
      Parcel& p = m.parcel[i];
      if (p.flies) continue;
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
