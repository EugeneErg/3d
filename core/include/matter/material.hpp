// What a substance is made of (constants) and what a piece of it remembers (state).
#pragma once
#include "math.hpp"

namespace matter {

// SI units everywhere: kg/m3, Pa, Pa*s, K.
struct Material {
  int law = 0;
  real density = 1000;
  real bulk = 1e5f;      // resistance to compression
  real shear = 0;        // resistance to change of shape
  real strength = 0;     // yield stress for metal, tensile strength for brittle bodies
  real friction = 0;     // internal friction of grains and rubble
  real grip = 0;         // dry friction against walls; liquids and gases have none
};

struct State {
  Sym3 stretch = Sym3::identity();  // volume-preserving part of elastic stretch
  real volume = 1;                  // current volume / initial volume
  real room = 1;                    // the same, but measured from how much matter is around
  real damage = 0;                  // 0 intact, 1 broken
  real flaw = 1;                    // local strength relative to the material: nothing real is uniform
};

inline real soundSpeed(const Material& m) {
  return sqrt((m.bulk + 4 * m.shear / 3) / m.density);
}

}  // namespace matter
