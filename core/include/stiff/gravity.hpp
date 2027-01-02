// Gravity comes only from masses: there is no global "down".
#pragma once
#include "math.hpp"

namespace stiff {

template <int Capacity = 8>
struct Gravity {
  struct Mass { Vec3 position; real gm, core; };  // gm = G * mass; core: radius of the ball the mass fills evenly, so inside it the pull falls off to its middle
  Mass mass[Capacity];
  int count = 0;

  bool add(Vec3 position, real gm, real core = 0) {
    if (count >= Capacity) return false;
    mass[count++] = {position, gm, core};
    return true;
  }
  void clear() { count = 0; }
  Vec3 at(Vec3 x) const {
    Vec3 g;
    for (int i = 0; i < count; i++) {
      Vec3 d = mass[i].position - x;
      real r = length(d);
      const real w = max(r, mass[i].core); if (r > 0) g += d * (mass[i].gm / w / w / w);
    }
    return g;
  }
};

}  // namespace stiff
