// Substances for tests. Stiffness is lowered so that sound is slower than in nature, see docs/decisions.md.
#pragma once
#include "matter/world.hpp"

namespace substances {
using namespace matter;
inline Material rubber() { Material m; m.law = Rubber::id; m.density = 1100; m.bulk = 2e5f; m.shear = 4e4f; m.grip = 0.8f; return m; }
inline Material metal() { Material m; m.law = Metal::id; m.density = 7800; m.bulk = 4e6f; m.shear = 1.5e6f; m.strength = 3e4f; m.grip = 0.3f; return m; }
inline Material stone() { Material m; m.law = Brittle::id; m.density = 2600; m.bulk = 1.5e6f; m.shear = 1e6f; m.strength = 6e4f; m.friction = 0.8f; m.grip = 0.6f; return m; }
inline Material sand() { Material m; m.law = Sand::id; m.density = 1600; m.bulk = 4e5f; m.shear = 2.5e5f; m.friction = 0.8f; m.grip = 0.6f; return m; }
inline Material air() { Material m; m.law = Gas::id; m.density = 100; m.bulk = 1e4f; return m; }
}  // namespace substances
