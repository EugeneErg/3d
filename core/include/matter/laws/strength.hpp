// How strong matter is at a given temperature and speed of deformation.
#pragma once
#include "../material.hpp"

namespace matter::strength {

// Thermally activated flow (Zerilli and Armstrong, 1987, body-centred metals):
//   yield = C0 + C1 exp(-C3 T + C4 T ln(rate)),
// times the softening towards the melting point (Johnson and Cook, 1983): 1 - ((T - Tr) / (Tm - Tr))^m, m = 1.
inline void refresh(const Material& m, State& s) {
  constexpr real room = 293;
  real softening = s.temperature <= room ? real(1) : clamp(1 - (s.temperature - room) / (m.melting - room), 0, 1);
  s.thermalYield = m.thermalYield * exp(-m.yieldCooling * s.temperature) * softening;
  s.yield = m.yield * softening + s.thermalYield;
}

inline real atRate(const Material& m, const State& s, real rate) {
  if (rate <= 1 || s.thermalYield <= 0) return s.yield;
  // heat cannot help more than it does at absolute zero, hence the bound
  real exponent = m.yieldCooling * s.temperature * min(1, m.yieldHurry * log(rate));
  return s.yield + s.thermalYield * (exp(exponent) - 1);
}

}  // namespace matter::strength
