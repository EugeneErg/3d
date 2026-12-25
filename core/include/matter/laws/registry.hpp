// The only place that knows the full list of laws. A new substance is a new file plus one line here.
#pragma once
#include "brittle.hpp"
#include "gas.hpp"
#include "metal.hpp"
#include "rubber.hpp"
#include "sand.hpp"

namespace matter {

template <class T>
concept Stress = __is_same(T, Sym3);

// What the solver expects from any law. Every law is interchangeable with any other.
template <class Law>
concept ConstitutiveLaw = requires(const Material& m, State& s, const Mat3& gradient, real dt) {
  { Law::stress(m, s, gradient, dt) } -> Stress;
  Law::id;
};

template <ConstitutiveLaw... Laws>
struct LawList {
  // Calls visitor with the law type itself, so the hot loop is compiled per law without virtual calls.
  template <class Visitor>
  static void visit(int id, Visitor&& visitor) {
    ((id == Laws::id ? visitor(Laws{}) : void()), ...);
  }
};

using AllLaws = LawList<Rubber, Metal, Sand, Brittle, Gas>;

}  // namespace matter
