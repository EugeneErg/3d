// Substances for tests. Stiffness is lowered so that sound is slower than in nature, see docs/decisions.md.
#pragma once
#include "matter/world.hpp"

namespace substances {
using namespace matter;
inline Material rubber() { Material m; m.density = 1100; m.bulk = 2e5f; m.shear = 4e4f; m.grip = 0.8f; return m; }
inline Material stone() { Material m; m.density = 2600; m.bulk = 1.5e6f; m.shear = 1e6f; m.tensile = 6e4f; m.friction = 0.8f; m.grip = 0.6f; return m; }
// Loose from the start, see Beginning::broken.
inline Material sand() { Material m = stone(); m.density = 1600; m.bulk = 4e5f; m.shear = 2.5e5f; return m; }
inline Material air() { Material m; m.density = 100; m.bulk = 0; m.boiling = 80; m.gasConstant = 1e4f / 100 / 293; m.heatCapacity = 1005; return m; }
// Iron of Zerilli and Armstrong (1987) with every stress divided by the same number.
inline Material steel() {
  Material m; m.density = 7800; m.bulk = 4e6f; m.shear = 1.5e6f; m.grip = 0.3f; m.friction = 0.6f;
  const float scale = 1.f / 1650;
  m.yield = 65e6f * scale; m.thermalYield = 1033e6f * scale; m.yieldCooling = 0.00698f; m.yieldHurry = 0.000415f / 0.00698f;
  m.tensile = 650e6f * scale;
  m.heatCapacity = 460; m.conductivity = 50; m.melting = 1800; m.meltingHeat = 2.5e5f; m.viscosity = 50;
  return m;
}
inline Material ice() {
  Material m; m.density = 917; m.bulk = 6e5f; m.shear = 3e5f; m.tensile = 2.5e4f; m.friction = 0.35f; m.grip = 0.08f;
  m.heatCapacity = 2100; m.conductivity = 2.2f; m.melting = 273; m.meltingHeat = 3.34e5f; m.viscosity = 0.001f;
  return m;
}
}  // namespace substances
