// Walls of a rectangular vessel. Matter may press on a wall and rub against it, but never pull it.
#pragma once
#include "math.hpp"

namespace matter {

struct Vessel {
  static constexpr int margin = 3;  // nodes outside the wall, so that the kernel never leaves the grid
  bool closed = true;

  static bool atWall(int at, int size) { return at <= margin || at >= size - 1 - margin; }
  bool touches(const int base[3], const int size[3]) const {
    if (!closed) return false;
    for (int a = 0; a < 3; a++)
      if (atWall(base[a], size[a]) || atWall(base[a] + 2, size[a])) return true;
    return false;
  }

  // Share of the cell around a node that lies inside the vessel along one axis.
  real inside(int at, int size) const {
    if (!closed) return 1;
    int low = at - margin, high = size - 1 - margin - at;
    return low < 0 || high < 0 ? real(0) : low == 0 || high == 0 ? real(0.5) : real(1);
  }

  // What the wall leaves of the velocity of a node standing at index `at`.
  Vec3 constrain(Vec3 v, const int at[3], const int size[3], real friction) const {
    if (!closed) return v;
    for (int a = 0; a < 3; a++) {
      if (!atWall(at[a], size[a])) continue;
      real normal = at[a] <= margin ? v[a] : -v[a];
      if (normal >= 0) continue;
      Vec3 tangent = v;
      tangent[a] = 0;
      real speed = length(tangent), lost = friction * -normal;
      v = speed > lost ? tangent * (1 - lost / speed) : Vec3{};
    }
    return v;
  }
};

}  // namespace matter
