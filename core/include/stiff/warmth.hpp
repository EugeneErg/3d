// Heat between bodies, air and empty space where a scene has no water. With water its cells do the same work by the same laws
// (water.hpp): air takes 10 W/(m2 K) and more when it blows, skin shines as T^4, and what touches shares its warmth.
#pragma once
#include "dew.hpp"

namespace stiff {

class Warmth {
 public:
  static constexpr real sigma = real(5.67e-8), sun = 1361;  // W/m2 of sunlight in space, as at the Earth
  static constexpr int most = 320;
  bool airless = false, sunny = true;
  void close() { wait = 0; airless = false; sunny = true; }

  void step(World& w, const Water& water, real dt, real pace) {
    for (int i = 0; i < w.bodies; i++) {
      Body& b = w.body[i];
      if (b.alive && b.watts > 0 && b.lump < 0 && b.temperature < b.upTo) b.temperature = min(b.temperature + b.watts * dt * pace / (w.volumeOf(i) * w.stuff[b.stuff].density * w.stuff[b.stuff].heatCapacity), b.upTo);
    }
    w.inner.step(w, dt * pace);
    wait += dt;
    if (wait < real(0.2) || pace <= 0) return;
    const real h = wait * pace;
    wait = 0;
    count = 0;
    for (int i = 0; i < w.bodies && count < most; i++) {
      const Body& b = w.body[i];
      if (b.alive && b.lump < 0 && b.radius > real(0.008) && b.inverseMass + real(b.fixed) > 0) list[count++] = i;
    }
    for (int k = 0; k < count; k++) {
      Body& b = w.body[list[k]];
      const Stuff& s = w.stuff[b.stuff];
      area[k] = b.skinArea = Dew::area(w, list[k]);
      const real volume = w.volumeOf(list[k]);
      holds[k] = max(volume * s.density * b.left * s.heatCapacity, real(1e-6));
      depth[k] = b.ball ? b.radius / (5 * s.conductivity) : volume / area[k] / s.conductivity / 3;  // from the skin to the heart, m2 K/W
      gains[k] = 0;
      hot[k] = b.temperature > 400;
    }
    if (!water.n[0]) { outside(w, water, h); touching(w, h); }
    shine(w, h);
    for (int k = 0; k < count; k++) w.body[list[k]].temperature += gains[k] / holds[k];
  }

 private:
  real wait = 0;
  int list[most], count = 0;
  real area[most], holds[most], depth[most], gains[most];
  bool hot[most];

  // Air and light. A small body follows them without going past.
  void outside(World& w, const Water& water, real h) {
    for (int k = 0; k < count; k++) {
      Body& b = w.body[list[k]];
      const real t = b.temperature;
      if (airless) {
        // light of the sun falls on a quarter of the skin; the sky gives nothing back
        const real in = sunny ? real(0.7) * sun / 4 * area[k] : real(0), out = real(0.9) * sigma * t * t * t * area[k];  // W, W/K
        const real rate = 4 * out, rest = (in - out * t) / max(rate, real(1e-9));
        gains[k] += rest * holds[k] * (1 - exp(-min(rate * h / holds[k], 50)));
        continue;
      }
      const real skin = 1 / (1 / (water.airTouch + water.shines(t) + w.swept(list[k])) + depth[k]);
      gains[k] += (water.airTemperature - t) * holds[k] * (1 - exp(-min(skin * area[k] * h / holds[k], 50)));
    }
  }

  // Whether a place given in the world lies within a body, or nearer to it than `gap`.
  static bool within(const World& w, int i, Vec3 x, real gap) {
    const Body& b = w.body[i];
    const Vec3 d = x - b.x;
    if (dot(d, d) > (b.radius + gap) * (b.radius + gap)) return false;
    if (b.ball) return true;
    const Vec3 y = back(b.q.matrix(), d);
    for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      const Polyhedron& s = w.piece[p].shape;
      bool in = true;
      for (int f = 0; f < s.faces && in; f++) in = dot(s.face[f].normal, y) < s.face[f].distance + gap;
      if (in) return true;
    }
    return false;
  }
  // How much of the sides of `a` lies against `b`, m2: each side is felt at its middle and half way to its corners.
  static real against(const World& w, int a, int b) {
    const Body& o = w.body[a];
    const Mat3 r = o.q.matrix();
    real sum = 0;
    for (int p = o.piece; p >= 0; p = w.piece[p].next) {
      const Polyhedron& s = w.piece[p].shape;
      for (int f = 0; f < s.faces; f++) {
        const Face& q = s.face[f];
        if (q.neighbour >= 0) continue;
        real size;
        const Vec3 c = s.middle(q, size), n = r * q.normal * real(0.002);
        real got = within(w, b, o.x + r * c + n, 0) ? real(1) : real(0);
        for (int v = 0; v < q.count; v++) got += within(w, b, o.x + r * (c + (s.vertex[s.loop[q.first + v]] - c) * real(0.6)) + n, 0) ? real(1) : real(0);
        sum += size * got / real(q.count + 1);
      }
    }
    return sum;
  }
  void touching(World& w, real h) {
    for (int k = 0; k < count; k++) for (int m = k + 1; m < count; m++) {
      const int a = list[k], b = list[m];
      const Body &p = w.body[a], &q = w.body[b];
      const Vec3 d = p.x - q.x;
      const real reach = p.radius + q.radius + real(0.002), warmer = q.temperature - p.temperature;
      if (dot(d, d) > reach * reach || abs(warmer) < real(0.5)) continue;
      real passes = 0;  // W/K
      if (p.ball || q.ball) {
        const Body& ball = p.ball ? p : q;
        const int other = p.ball ? b : a;
        const real small = p.ball && q.ball ? p.radius * q.radius / (p.radius + q.radius) : ball.radius;
        if (!within(w, other, ball.x, ball.radius + real(0.001))) continue;
        // A ball touches at a point; around it heat goes through a thin wedge of air, whose narrowest place is as wide as the skins are
        // rough, ten micrometres.
        passes = airless ? real(0.02) : real(6.2832) * real(0.026) * small * log(1 + small / real(1e-5));
      } else {
        const real common = max(against(w, a, b), against(w, b, a));
        if (common <= 0) continue;
        passes = common / (1 / real(4000) + depth[k] + depth[m]);
      }
      const real both = holds[k] * holds[m] / (holds[k] + holds[m]), joules = warmer * both * (1 - exp(-min(passes * h / both, 50)));
      gains[k] += joules; gains[m] -= joules;
    }
  }
  // Glowing bodies warm those around them. What they give has already been counted as lost, wherever it falls. Wood is lit through its
  // own skin (fire.hpp).
  void shine(World& w, real h) {
    for (int k = 0; k < count; k++) {
      if (!hot[k]) continue;
      const Body& b = w.body[list[k]];
      const real t = b.temperature, watts = real(0.8) * sigma * (t * t * t * t - real(7.4e9)) * area[k];
      for (int m = 0; m < count; m++) {
        Body& o = w.body[list[m]];
        if (m == k || w.stuff[o.stuff].burns > 0 || o.temperature >= t) continue;
        const Vec3 d = o.x - b.x;
        const real far = max(dot(d, d), b.radius * b.radius), part = min(area[m] / 4 / (real(12.566) * far), real(0.3));  // a quarter of the skin of a convex body is what it covers of the sky
        gains[m] += min(watts * part * h * real(0.8), (t - o.temperature) * holds[m] * real(0.2));
      }
    }
  }
};

}  // namespace stiff
