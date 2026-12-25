// Measurements of the world. Used by tests and by the interface; never changes anything.
#pragma once
#include "material.hpp"

namespace matter::diagnostics {

template <class World>
double totalMass(const World& w) {
  double m = 0;
  for (int i = 0; i < w.particles.count; i++) m += w.particles.mass[i];
  return m;
}

template <class World>
Vec3 centre(const World& w, int body) {
  const auto& b = w.particles.body[body];
  double c[3] = {}, m = 0;
  for (int i = b.begin; i < b.end; i++) {
    m += w.particles.mass[i];
    for (int a = 0; a < 3; a++) c[a] += double(w.particles.mass[i]) * w.particles.position[i][a];
  }
  return Vec3{real(c[0] / m), real(c[1] / m), real(c[2] / m)} - w.origin();
}

template <class World>
Vec3 momentum(const World& w) {
  double p[3] = {};
  for (int i = 0; i < w.particles.count; i++)
    for (int a = 0; a < 3; a++) p[a] += double(w.particles.mass[i]) * w.particles.velocity[i][a];
  return {real(p[0]), real(p[1]), real(p[2])};
}

// Includes the spin carried by each piece (APIC): x cross v plus the antisymmetric part of the gradient.
template <class World>
Vec3 angularMomentum(const World& w) {
  double l[3] = {};
  double spin = double(w.grid.spacing) * w.grid.spacing / 4;
  for (int i = 0; i < w.particles.count; i++) {
    Vec3 x = w.particles.position[i], v = w.particles.velocity[i];
    const auto& g = w.particles.gradient[i];
    double m = w.particles.mass[i];
    l[0] += m * (double(x.y) * v.z - double(x.z) * v.y + spin * (g(2, 1) - g(1, 2)));
    l[1] += m * (double(x.z) * v.x - double(x.x) * v.z + spin * (g(0, 2) - g(2, 0)));
    l[2] += m * (double(x.x) * v.y - double(x.y) * v.x + spin * (g(1, 0) - g(0, 1)));
  }
  return {real(l[0]), real(l[1]), real(l[2])};
}

template <class World>
double kineticEnergy(const World& w) {
  double e = 0;
  for (int i = 0; i < w.particles.count; i++) e += 0.5 * w.particles.mass[i] * dot(w.particles.velocity[i], w.particles.velocity[i]);
  return e;
}

template <class World>
double heatContent(const World& w) {
  double q = 0;
  for (int i = 0; i < w.particles.count; i++) q += double(w.particles.mass[i]) * w.particles.state[i].heat;
  return q;
}

template <class World>
double meltedShare(const World& w, int body) {
  const auto& b = w.particles.body[body];
  int melted = 0;
  for (int i = b.begin; i < b.end; i++) melted += w.particles.state[i].phase == Phase::liquid;
  return double(melted) / (b.end - b.begin);
}

template <class World>
double brokenShare(const World& w, int body) {
  const auto& b = w.particles.body[body];
  int broken = 0;
  for (int i = b.begin; i < b.end; i++) broken += w.particles.state[i].broken;
  return double(broken) / (b.end - b.begin);
}

}  // namespace matter::diagnostics
