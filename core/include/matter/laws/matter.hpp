// What the solver asks of any law, and the law of this world.
#pragma once
#include "condensed.hpp"
#include "gas.hpp"

namespace matter {

template <class T>
concept Stress = __is_same(T, Sym3);

template <class Law>
concept ConstitutiveLaw = requires(const Material& m, State& s, const Mat3& gradient, real dt) {
  { Law::stress(m, s, gradient, dt) } -> Stress;
};

struct AnyMatter {
  static Sym3 stress(const Material& m, State& s, const Mat3& gradient, real dt) {
    return s.phase == Phase::gas ? Gas::stress(m, s, gradient, dt) : Condensed::stress(m, s, gradient, dt);
  }
};

}  // namespace matter
