// The heap on the floor of the room, and its picture for the old page: triangles cut along the floor.
#pragma once
#include "heap.hpp"

namespace stiff {

class Dune : public Heap {
 public:
  static constexpr int maxCorners = maxColumns * 7;
  struct Corner { Vec3 at, normal; } corner[maxCorners];
  int corners = 0, drawnNumber = -1;
  void draw() {
    if (drawnNumber == number) return;
    drawnNumber = number;
    corners = 0;
    if (!here()) return;
    auto h = [&](int i, int j) { return high[(i < 0 ? 0 : i >= n[0] ? n[0] - 1 : i) + n[0] * (j < 0 ? 0 : j >= n[1] ? n[1] - 1 : j)]; };
    auto point = [&](int i, int j) {
      const real a = h(i - 1, j - 1), b = h(i, j - 1), c = h(i - 1, j), e = h(i, j);
      // the longer the normal, the wetter the sand: it is darker then
      const real damp = soaked((i > 0 ? i - 1 : 0) + n[0] * (j > 0 ? j - 1 : 0));
      return Corner{{real(i) * d, (a + b + c + e) / 4 - real(0.001), real(j) * d}, upright(Vec3{(a + c - b - e) / (2 * d), 1, (a + b - c - e) / (2 * d)}) * (1 + clamp(damp * 3, 0, 1))};
    };
    for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const Corner c[4] = {point(i, j), point(i + 1, j), point(i, j + 1), point(i + 1, j + 1)};
      if (c[0].at.y <= 0 && c[1].at.y <= 0 && c[2].at.y <= 0 && c[3].at.y <= 0) continue;
      static constexpr int order[6] = {0, 2, 1, 1, 2, 3};
      for (int t = 0; t < 6 && corners + 6 <= maxCorners; t += 3) {
        const Corner q[3] = {c[order[t]], c[order[t + 1]], c[order[t + 2]]};
        if (q[0].at.y >= 0 && q[1].at.y >= 0 && q[2].at.y >= 0) { for (const Corner& o : q) corner[corners++] = o; continue; }
        // where the layer runs out it is cut along the floor, or its edge would go in steps
        Corner cut[4];
        int left = 0;
        for (int m = 0; m < 3; m++) {
          const Corner &a = q[m], &b = q[(m + 1) % 3];
          if (a.at.y >= 0) cut[left++] = a;
          if ((a.at.y >= 0) != (b.at.y >= 0)) { const real f = a.at.y / (a.at.y - b.at.y); cut[left++] = {a.at + (b.at - a.at) * f, a.normal + (b.normal - a.normal) * f}; }
        }
        for (int m = 1; m + 1 < left; m++) corner[corners++] = cut[0], corner[corners++] = cut[m], corner[corners++] = cut[m + 1];
      }
    }
  }
};

}  // namespace stiff
