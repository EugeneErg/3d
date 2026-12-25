#pragma once
#include "../material.hpp"

namespace matter {

// Ideal gas: pressure = density * gasConstant * temperature, so it fills any vessel and pushes harder when hot.
struct Gas {
  static constexpr real settling = 100;
  static Sym3 stress(const Material& m, State& s, const Mat3& gradient, real dt) {
    s.volume *= 1 + gradient.trace() * dt;
    s.volume += (s.room - s.volume) * min(1, dt * settling);
    s.volume = clamp(s.volume, real(0.05), real(1000));
    return Sym3::identity(-m.density * m.gasConstant * s.temperature);  // Kirchhoff stress = -p * volume
  }
};

}  // namespace matter
