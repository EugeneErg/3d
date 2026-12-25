// The one law of everything that is not a gas. Stone, steel, rubber, sand and wax differ only in numbers.
#pragma once
#include "elasticity.hpp"
#include "strength.hpp"

namespace matter {

struct Condensed {
  static Sym3 stress(const Material& m, State& s, const Mat3& gradient, real dt) {
    if (s.phase == Phase::liquid) return liquid(m, s, gradient, dt);
    elasticity::deform(s, gradient, dt);
    Sym3 shape = {};
    real tension = elasticity::volumetric(m, s);
    if (!s.broken) {
      shape = flow(m, s, gradient, never);
      if (m.tensile >= never) return shape + Sym3::identity(tension);
      Sym3 total = shape + Sym3::identity(tension);
      real bearable = m.tensile * s.flaw * s.volume, spare = bearable - tension;
      // No direction is pulled harder than tension + sqrt(2/3) |shape|: usually that settles it.
      if (spare > 0 && normSquared(shape) * real(2.0 / 3) < spare * spare) return total;
      // Flow has already limited the stress. If what is left still tears the matter, it is brittle.
      if (largestEigenvalue(total) < bearable) return total;
      s.broken = true;
    }
    if (s.volume >= 1) {  // broken pieces fly apart freely
      s.volume = 1;
      s.stretch = Sym3::identity();
      return {};
    }
    // Broken pieces hold only while pressed together (Drucker and Prager, 1952), and may still flow themselves.
    return flow(m, s, gradient, m.friction * -tension) + Sym3::identity(tension);
  }

 private:
  // Shape stress, not above what this matter bears at this temperature and speed (von Mises).
  static Sym3 flow(const Material& m, State& s, const Mat3& gradient, real friction) {
    constexpr real toShear = real(0.8164966);  // sqrt(2/3)
    Sym3 shape = elasticity::shape(m, s);
    real n2 = normSquared(shape), limit = min(s.yield * toShear, friction);
    if (n2 <= limit * limit) return shape;
    if (limit < friction) {
      real rate = sqrt(real(2.0 / 3) * normSquared(deviator(symmetric(gradient))));
      limit = min(strength::atRate(m, s, rate) * toShear, friction);
      if (n2 <= limit * limit) return shape;
    }
    return elasticity::yieldTo(m, s, shape, sqrt(n2), limit);
  }

  // Pressure and viscosity. Known to be inaccurate for thin liquids, see docs/decisions.md.
  static Sym3 liquid(const Material& m, State& s, const Mat3& gradient, real dt) {
    s.volume *= 1 + gradient.trace() * dt;
    s.volume = clamp(s.volume, real(0.5), 1);
    return deviator(symmetric(gradient)) * (2 * m.viscosity) + Sym3::identity(elasticity::volumetric(m, s));
  }
};

}  // namespace matter
