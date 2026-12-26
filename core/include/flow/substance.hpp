// What matter is made of. The laws know only these numbers, never a name.
#pragma once
#include "../stiff/math.hpp"

namespace flow {

using stiff::real; using stiff::Vec3; using stiff::Mat3; using stiff::Sym3;
using stiff::sqrt; using stiff::abs; using stiff::min; using stiff::max; using stiff::clamp; using stiff::exp; using stiff::log;
using stiff::dot; using stiff::cross; using stiff::length;

struct Substance {
  real liquid = 1000, solid = 917;        // density at the end of melting and when solid, kg/m3
  real swells = 0;                        // of the liquid, share of volume for each kelvin
  real viscosity = 1e-3f;                 // of the liquid, Pa s
  real tension = 0;                       // its part in the tension of a border: between a and b it is the sum of their parts, N/m
  real heatLiquid = 4200, heatSolid = 2100;  // J/(kg K)
  real leads = 0.6f;                      // conductivity, W/(m K)
  real sets = 273.15f, melts = 273.65f;   // wholly solid below the first, wholly liquid above the second, K
  real latent = 3.34e5f;                  // J/kg between the two
  real boils = 0, steams = 2.26e6f, molar = 0.018f;  // K at the pressure of the room, 0 if it never does; J/kg; kg/mol of the vapour
  real burns = 0, fires = 600, soots = 0;  // of its vapour: J/kg, 0 if it does not burn; K at which it takes fire by itself; share that becomes soot
  real friction = 0.4f, bounce = 0.2f;    // of the solid: Coulomb's number, and the share of speed left after a blow

  // Heat content is counted from matter that has just set.
  real latentAll() const { return latent + (melts - sets) * (heatLiquid + heatSolid) / 2; }
  real heatAt(real t) const {
    if (t <= sets) return (t - sets) * heatSolid;
    if (t >= melts) return latentAll() + (t - melts) * heatLiquid;
    return latentAll() * (t - sets) / (melts - sets);
  }
  real warmth(real heat) const {
    if (heat <= 0) return sets + heat / heatSolid;
    if (heat >= latentAll()) return melts + (heat - latentAll()) / heatLiquid;
    return sets + (melts - sets) * heat / latentAll();
  }
  // J/(kg K), melting included.
  real holds(real heat) const { return heat <= 0 ? heatSolid : heat >= latentAll() ? heatLiquid : latentAll() / (melts - sets); }
  // The same without what melting takes: the weight of its warmth among neighbours.
  real plain(real heat) const { const real f = solidShare(heat); return f * heatSolid + (1 - f) * heatLiquid; }
  real solidShare(real heat) const { return clamp(1 - heat / latentAll(), 0, 1); }
  real density(real heat) const {
    const real f = solidShare(heat), l = liquid / (1 + swells * max(warmth(heat) - melts, 0));
    return 1 / (f / solid + (1 - f) / l);
  }
  // Crystals in a melt hinder it more and more, and when they touch each other it is a liquid no longer (Krieger and Dougherty 1959).
  // Its vapour as a gas of molecules as great as those of the liquid (Chapman and Enskog; Bird, Stewart and Lightfoot): Pa s, W/(m K).
  real vapourThick(real t) const { const real cm3 = molar / liquid * 1e6f, d = real(1.166) * exp(log(cm3) / 3); return real(2.67e-6) * sqrt(molar * 1000 * t) / (d * d * real(1.5)); }
  real vapourLeads(real t) const { return vapourThick(t) * (1900 + real(1.25) * real(8.314) / molar); }
  real gives = 0.9f;                      // of the solid and of the liquid: how much it glows against a black body
  static constexpr real packed = 0.6f;
  bool rigid(real heat) const { return solidShare(heat) >= packed; }
  real thickness(real heat) const {
    const real f = min(solidShare(heat) / packed, real(0.99));
    return viscosity * exp(-real(2.5) * packed * log(1 - f));
  }
};

}  // namespace flow
