// Gravity comes only from masses: there is no global "down".
#pragma once
#include "math.hpp"

namespace matter {

template <int Capacity = 8>
struct Gravity {
  struct Mass { Vec3 position; real gm; };  // gm = G * mass
  Mass mass[Capacity];
  int count = 0;

  bool add(Vec3 position, real gm) {
    if (count >= Capacity) return false;
    mass[count++] = {position, gm};
    return true;
  }
  void clear() { count = 0; }
  Vec3 at(Vec3 x) const {
    Vec3 g;
    for (int i = 0; i < count; i++) {
      Vec3 d = mass[i].position - x;
      real r = length(d);
      if (r > 0) g += d * (mass[i].gm / r / r / r);
    }
    return g;
  }
};

}  // namespace matter
