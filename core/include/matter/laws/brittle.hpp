#pragma once
#include "sand.hpp"

namespace matter {

// Stone, ice, glass: elastic until pulled harder than it can bear, then it is rubble.
struct Brittle {
  static constexpr int id = 3;
  static Sym3 stress(const Material& m, State& s, const Mat3& velocityGradient, real dt) {
    elasticity::deform(s, velocityGradient, dt);
    if (s.damage < 1) {
      Sym3 total = elasticity::shape(m, s) + Sym3::identity(elasticity::volumetric(m, s));
      if (largestEigenvalue(total) < m.strength * s.flaw * s.volume) return total;
      s.damage = 1;
    }
    return Sand::grains(m, s);
  }
};

}  // namespace matter
