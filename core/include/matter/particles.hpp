// Storage of matter: pieces of bodies laid out for fast traversal.
#pragma once
#include "laws/thermal.hpp"

namespace matter {

struct Body {
  int begin = 0, end = 0;
  int material = 0;
  real hottest = 293;  // K, for the speed of sound in gases
};

template <int Capacity, int MaxBodies = 256>
struct Particles {
  static constexpr int capacity = Capacity;
  int count = 0, bodyCount = 0;
  Vec3 position[Capacity], velocity[Capacity];
  Mat3 gradient[Capacity];  // how velocity changes around the piece (APIC)
  State state[Capacity];
  real mass[Capacity], volume[Capacity];
  Body body[MaxBodies];

  bool add(Vec3 x, Vec3 v, real m, real vol, const State& s) {
    if (count >= Capacity) return false;
    position[count] = x;
    velocity[count] = v;
    gradient[count] = Mat3{};
    state[count] = s;
    mass[count] = m;
    volume[count++] = vol;
    return true;
  }
  void removeLastBody() { if (bodyCount) count = body[--bodyCount].begin; }
  void clear() { count = bodyCount = 0; }
};

}  // namespace matter
