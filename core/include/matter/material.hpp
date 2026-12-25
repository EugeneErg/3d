// What a substance is (constants) and what a piece of it is like right now (state).
// There is no field saying "brittle" or "metal": behaviour follows from which limit is reached first.
#pragma once
#include "math.hpp"

namespace matter {

constexpr real never = 1e9f;  // a limit that is not reached

// SI units everywhere: kg/m3, Pa, Pa*s, K, J.
struct Material {
  // mechanics
  real density = 1000;
  real bulk = 1e5f;          // resistance to compression
  real shear = 0;            // resistance to change of shape
  real yield = never;        // stress of plastic flow that does not depend on temperature
  real thermalYield = 0;     // the part that heat helps to overcome: its value at absolute zero
  real yieldCooling = 0.007f;  // how fast that part fades with temperature, 1/K
  real yieldHurry = 0.06f;     // how much a fast blow makes up for heat, share per e-fold of rate
  real tensile = never;      // tension that tears it apart
  real friction = 0;         // between broken pieces
  real viscosity = 0;        // when melted
  real grip = 0;             // dry friction against walls
  real loss = 0;             // internal friction: how fast vibrations die out, 1/s
  // heat
  real heatCapacity = 1000;  // J/(kg K)
  real conductivity = 0;     // W/(m K)
  real melting = never;      // K
  real meltingHeat = 0;      // J/kg
  real boiling = never;      // K; matter created hotter than this is a gas
  real gasConstant = 0;      // J/(kg K): pressure = density * gasConstant * temperature
};

enum class Phase { solid, liquid, gas };

struct State {
  Sym3 stretch = Sym3::identity();  // volume-preserving part of elastic stretch
  real volume = 1;                  // current volume / initial volume
  real room = 1;                    // the same, but measured from how much matter is around
  real flaw = 1;                    // local tensile strength relative to the material: nothing real is uniform
  real heat = 0;                    // J/kg above absolute zero, melting heat included
  real temperature = 293;           // follows from heat
  real yield = never;               // flow stress at this temperature, slow deformation
  real thermalYield = 0;            // the part of it that depends on the rate of deformation
  Phase phase = Phase::solid;
  bool broken = false;              // pieces no longer hold on to each other
};

inline real soundSpeed(const Material& m, real temperature = 293) {
  real solid = (m.bulk + 4 * m.shear / 3) / m.density;
  return sqrt(max(solid, m.boiling < temperature ? m.gasConstant * temperature * real(1.4) : real(0)));
}

}  // namespace matter
