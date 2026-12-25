// Heat stored in matter, and what it does to it: temperature, melting, freezing.
#pragma once
#include "strength.hpp"

namespace matter::thermal {

inline real heatAt(const Material& m, real temperature) {
  return m.heatCapacity * temperature + (temperature > m.melting ? m.meltingHeat : real(0));
}

// While matter melts it takes heat without getting hotter (enthalpy method, Voller et al., 1987).
inline real temperatureAt(const Material& m, real heat) {
  real start = m.heatCapacity * m.melting;
  if (heat <= start) return heat / m.heatCapacity;
  if (heat <= start + m.meltingHeat) return m.melting;
  return (heat - m.meltingHeat) / m.heatCapacity;
}

// Solid until all the melting heat is in, liquid until all of it is out (Stomakhin et al., 2014).
inline void refresh(const Material& m, State& s) {
  s.temperature = temperatureAt(m, s.heat);
  if (s.phase != Phase::gas) {
    real start = m.heatCapacity * m.melting;
    Phase next = s.heat >= start + m.meltingHeat ? Phase::liquid : s.heat <= start ? Phase::solid : s.phase;
    if (next != s.phase) {
      s.phase = next;
      s.stretch = Sym3::identity();  // a liquid has no shape to remember, and freezes in the shape it has
      s.broken = false;              // cracks heal by melting
    }
  }
  strength::refresh(m, s);
}

inline void begin(const Material& m, State& s, real temperature, bool broken) {
  s.heat = heatAt(m, temperature);
  s.phase = temperature > m.boiling ? Phase::gas : temperature > m.melting ? Phase::liquid : Phase::solid;
  s.broken = broken;
  s.temperature = temperature;
  strength::refresh(m, s);
}

}  // namespace matter::thermal
