#pragma once
#include "elasticity.hpp"

namespace matter {

// Grains: hold only while pressed together, slide when the shear exceeds friction (Drucker-Prager).
struct Sand {
  static constexpr int id = 2;
  static Sym3 stress(const Material& m, State& s, const Mat3& velocityGradient, real dt) {
    elasticity::deform(s, velocityGradient, dt);
    return grains(m, s);
  }
  // Broken stone and ice obey the same rule, so it is reused by Brittle.
  static Sym3 grains(const Material& m, State& s) {
    if (s.volume >= 1) {
      s.volume = 1;
      s.stretch = Sym3::identity();
      return {};
    }
    real pressure = -elasticity::volumetric(m, s);
    Sym3 shape = elasticity::yieldTo(m, s, elasticity::shape(m, s), m.friction * pressure);
    return shape + Sym3::identity(-pressure);
  }
};

}  // namespace matter
