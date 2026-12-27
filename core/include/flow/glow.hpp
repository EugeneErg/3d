// Every surface and every hot gas glows as the fourth power of its warmth (Stefan and Boltzmann), and what it meets takes it. Rays are sent at
// random, more of them along the normal (Lambert), and each pair exchanges the difference both ways at once, so none is lost and at one
// warmth nothing flows (Modest, Radiative Heat Transfer: Monte Carlo with reciprocity). Glass lets no such rays through: it, and the open
// brim, are as warm as the room.
#pragma once
#include "heat.hpp"

namespace flow {

class Glow {
 public:
  static constexpr real sigma = 5.67e-8f;
  real shines = 0;   // W that gas has sent out
  Vec3 heart;        // the middle of that

  // Watts-seconds go into `heat.lent`, J for each cell of matter, and out of the gas.
  void pass(const Grid& g, const Fields& f, const Matter& m, Heat& heat, Gas* gas, real dt, real own) {
    const real area = g.h * g.h, cell = area * g.h;
    shines = 0; heart = {};
    for (int e = 0; e < g.all; e++) got[e] = 0;
    g.cells([&](int e, const int*) {
      real all = 0, by = 0;
      for (int k = 0; k < m.substances; k++) all += f.share[k][e], by += f.share[k][e] * m.substance[k].gives;
      gives[e] = all > 0 ? by / all : real(0.9);
    });
    for (int a = 0; a < 3; a++) g.sides(a, [&](int e, const int* c) {
      if (c[a] == 0 || c[a] == g.n[a]) return;
      const int o = e - g.step[a];
      if ((heat.leads[e] > 0) == (heat.leads[o] > 0)) return;
      const bool up = heat.leads[o] > 0;  // matter is below this side, gas over it
      const int from = up ? o : e;
      const real t = heat.faces[from] > 0 ? heat.skin[from] : heat.at(from);
      if (abs(t - heat.room) < 3 && !hot) return;
      Vec3 n;
      n[a] = up ? real(1) : real(-1);
      Vec3 x = Vec3{c[0] + real(0.5), c[1] + real(0.5), c[2] + real(0.5)};
      x[a] = real(c[a]) + n[a] * real(1e-3);
      const int b = (a + 1) % 3, d = (a + 2) % 3;
      x[b] += chance() - real(0.5); x[d] += chance() - real(0.5);
      real p, q;
      do p = 2 * chance() - 1, q = 2 * chance() - 1; while (p * p + q * q >= 1);
      Vec3 way = n * sqrt(1 - p * p - q * q);
      way[b] = p; way[d] = q;
      send(g, heat, gas, from, gives[from] * sigma * area * dt, t, x, way, cell, dt);
    });
    hot = false;
    if (!gas || !gas->on) return;
    // hot gas sends its own; what a ray from a surface has passed through was not counted there
    g.cells([&](int e, const int* c) {
      const real t = gas->warmth[e], stops = gas->stops(e, cell);
      if (t < 600 || stops <= 0) return;
      hot = true;
      const real c_ = gas->capacity(e, m.substances), all = min(4 * stops * sigma * t * t * t * t * cell * own, c_ * t * real(0.3));
      Vec3 x = Vec3{c[0] + chance(), c[1] + chance(), c[2] + chance()}, way;
      real l;
      do way = {2 * chance() - 1, 2 * chance() - 1, 2 * chance() - 1}, l = dot(way, way); while (l > 1 || l < real(0.01));
      way = way * (1 / sqrt(l));
      const int to = run(g, heat, x, way);
      gas->joule[e] -= all;
      if (to >= 0) heat.lent[to] += all * gives[to] * (dt / own), got[to] += all * gives[to] * (dt / own);  // the rest is thrown back and leaves
      shines += all / own; heart += x * (g.h * all / own);
    });
    if (shines > 0) heart = heart * (1 / shines);
    // what a skin takes in is known by a ray or two in a step: the mean of the last ten
    for (int e = 0; e < g.all; e++) if (heat.faces[e] > 0) { const real t = heat.skin[e]; heat.sun[e] += (max(got[e] / (heat.faces[e] * area * dt) + gives[e] * sigma * t * t * t * t, 0) - heat.sun[e]) * real(0.1); }
  }

 private:
  real gives[Grid::most], got[Grid::most];
  bool hot = false;
  unsigned seed = 362436069u;
  real chance() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return real(seed & 0xffffff) / 16777216; }
  // The cell of matter that a ray meets, or -1 if it leaves (Amanatides and Woo 1987). In cells.
  static int run(const Grid& g, const Heat& heat, Vec3 x, Vec3 way) {
    int c[3], go[3];
    real next[3], step[3];
    for (int a = 0; a < 3; a++) {
      c[a] = int(x[a]); if (x[a] < 0 || c[a] >= g.n[a]) return -1;
      go[a] = way[a] > 0 ? 1 : -1; step[a] = abs(way[a]) > real(1e-6) ? 1 / abs(way[a]) : real(1e9);
      next[a] = (way[a] > 0 ? c[a] + 1 - x[a] : x[a] - c[a]) * step[a];
    }
    for (;;) {
      const int e = g.at(c[0], c[1], c[2]);
      if (heat.leads[e] > 0 || heat.veil[e] > real(0.5)) return e;
      const int a = next[0] < next[1] ? (next[0] < next[2] ? 0 : 2) : (next[1] < next[2] ? 1 : 2);
      c[a] += go[a]; next[a] += step[a];
      if (c[a] < 0 || c[a] >= g.n[a]) return a == 1 && c[1] < 0 ? -2 : -1;
    }
  }
  void send(const Grid& g, Heat& heat, Gas*, int from, real black, real t, Vec3 x, Vec3 way, real, real) {
    const int to = run(g, heat, x, way);
    if (to == -2) return;  // the bare floor gives back what it gets
    const real other = to >= 0 ? (heat.faces[to] > 0 ? heat.skin[to] : heat.at(to)) : heat.room, j = black * (to >= 0 ? gives[to] : real(0.9)) * (other * other * other * other - t * t * t * t);
    heat.lent[from] += j; got[from] += j;
    if (to >= 0) heat.lent[to] -= j, got[to] -= j; else heat.given += j;
  }
};

}  // namespace flow
