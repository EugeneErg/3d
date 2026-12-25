#pragma once
#include "elasticity.hpp"

namespace matter {

// Remembers its shape and always returns to it.
struct Rubber {
  static constexpr int id = 0;
  static Sym3 stress(const Material& m, State& s, const Mat3& velocityGradient, real dt) {
    elasticity::deform(s, velocityGradient, dt);
    return elasticity::shape(m, s) + Sym3::identity(elasticity::volumetric(m, s));
  }
};

}  // namespace matter
