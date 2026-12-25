#pragma once
#include "elasticity.hpp"

namespace matter {

// Springs back from a small bend, keeps a large one (von Mises plasticity).
struct Metal {
  static constexpr int id = 1;
  static Sym3 stress(const Material& m, State& s, const Mat3& velocityGradient, real dt) {
    elasticity::deform(s, velocityGradient, dt);
    real limit = m.strength * real(0.8164966);  // sqrt(2/3)
    Sym3 shape = elasticity::yieldTo(m, s, elasticity::shape(m, s), limit);
    return shape + Sym3::identity(elasticity::volumetric(m, s));
  }
};

}  // namespace matter
