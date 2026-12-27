// What matter is made of. The laws know only these numbers, never a name.
#pragma once
#include "../stiff/math.hpp"
#ifdef __wasm__
namespace std { template <class T> class initializer_list { const T* a; unsigned long n; public: constexpr initializer_list() : a(nullptr), n(0) {} constexpr const T* begin() const { return a; } constexpr const T* end() const { return a + n; } constexpr unsigned long size() const { return n; } }; }
#else
#include <initializer_list>
#endif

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

  // It breaks up of heat: so much a second as the exponent says (Arrhenius), into a solid that stays and a gas that goes.
  int into = -1, gas = -1;                // which substances those are, -1: none
  real left = 0, breaks = 0, needs = 0, takes = 0;  // share of mass that stays; 1/s; K, energy over the gas constant; J/kg
  // Its skin burns in air: J/kg, and what the skin can do at best, kg/(m2 s), K. What `into` is it leaves.
  real glows = 0, bites = 0, stirs = 0, dust = 0;  // `dust`: share of what stays of it from the first
  int kin = -1;                           // drawn as one body with that substance

  // How much of it has turned, by the share of its mass that is already the other.
  real charred(real part) const { return breaks > 0 ? min(part / max(left + (1 - left) * part, real(1e-6)), 1) : real(0); }

  // Numbers of a mixture are between those of its parts: by mass, and densities by volume.
  static Substance blend(const Substance& a, const Substance& b, real part) {
    Substance s = a;
    auto mix = [&](real Substance::* x) { s.*x = a.*x + (b.*x - a.*x) * part; };
    for (auto x : {&Substance::swells, &Substance::heatLiquid, &Substance::heatSolid, &Substance::sets, &Substance::melts, &Substance::latent, &Substance::friction, &Substance::bounce, &Substance::gives, &Substance::tension}) mix(x);
    s.liquid = 1 / ((1 - part) / a.liquid + part / b.liquid); s.solid = 1 / ((1 - part) / a.solid + part / b.solid);
    const real va = (1 - part) * s.solid / a.solid;
    s.leads = exp(log(a.leads) * va + log(b.leads) * (1 - va)); s.viscosity = exp(log(a.viscosity) * va + log(b.viscosity) * (1 - va));
    return s;
  }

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
