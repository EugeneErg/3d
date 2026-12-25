#pragma once
#include "../material.hpp"

namespace matter {

// Ideal gas at constant temperature: pressure is proportional to density, so it fills any vessel.
struct Gas {
  static constexpr int id = 4;
  static constexpr real settling = 100;
  static Sym3 stress(const Material& m, State& s, const Mat3& velocityGradient, real dt) {
    s.volume *= 1 + velocityGradient.trace() * dt;
    s.volume += (s.room - s.volume) * min(1, dt * settling);
    s.volume = clamp(s.volume, real(0.05), real(1000));
    return Sym3::identity(-m.bulk);  // Kirchhoff stress = -p * J, and p * J is constant (Boyle)
  }
};

}  // namespace matter
