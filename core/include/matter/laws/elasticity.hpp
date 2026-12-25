// Compressible neo-Hookean elasticity (Simo, 1988), split into volume and shape.
#pragma once
#include "../material.hpp"

namespace matter::elasticity {

inline void deform(State& s, const Mat3& velocityGradient, real dt) {
  Mat3 f = Mat3::identity() + velocityGradient * dt;
  real j = clamp(determinant(f), real(0.5), real(2));
  s.volume *= j;
  s.stretch = congruent(f * inverseCubeRoot(j), s.stretch);
  s.stretch = s.stretch * inverseCubeRoot(determinant(s.stretch));
}

// Kirchhoff pressure part: positive means the body is pulled apart.
inline real volumetric(const Material& m, const State& s) {
  return m.bulk * (s.volume * s.volume - 1) / 2;
}
inline Sym3 shape(const Material& m, const State& s) { return deviator(s.stretch) * m.shear; }

// Brings the shape stress of size n back to the given limit and forgets the excess: this is plastic flow.
// Nine tenths of the work become heat (Taylor and Quinney, 1934).
inline Sym3 yieldTo(const Material& m, State& s, Sym3 stress, real n, real limit) {
  Sym3 reduced = stress * (limit / n);
  s.stretch = reduced * (1 / m.shear) + Sym3::identity(s.stretch.trace() / 3);
  s.heat += real(0.9) * limit * (n - limit) / (2 * m.shear) / m.density;
  return reduced;
}

}  // namespace matter::elasticity
