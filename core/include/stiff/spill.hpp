// What a heap loses where nothing bears it: through a hole, or over the edge of what it lies on. A hole with sand all over it lets out one stream, straight down. Over an edge sand goes only
// where it has come to it, so there are many small streams side by side, and each keeps the speed across that it came with.
#pragma once
#include "fall.hpp"

namespace stiff {

class Spill {
 public:
  void live(Heap& h, int which, Fall& fall, real dt, real g) {
    int many = 0; h.drain(dt, g, [&](int e, real v, real fast) { lost[many++] = {e, v, fast}; }); if (!many) return;
    for (int e = 0; e < h.n[0] * h.n[1]; e++) if (h.wide[e] > 0) whole[h.mouth[e]] = full[h.mouth[e]] = 0;
    for (int e = 0; e < h.n[0] * h.n[1]; e++) if (h.wide[e] > 0) whole[h.mouth[e]]++; for (int k = 0; k < many; k++) full[h.mouth[lost[k].e]]++;
    int heaps = 0; for (int k = 0; k < many; k++) {
      const int e = lost[k].e, i = e % h.n[0], j = e / h.n[0], gap = h.mouth[e]; const bool hole = full[gap] * 2 > whole[gap]; const int name = ((hole ? gap : i / side + j / side * h.n[0]) * 2 + hole) * 4 + which;
      int s = 0; while (s < heaps && sum[s].name != name) s++; if (s == heaps) { if (heaps == Fall::streams) s = heaps - 1; else sum[heaps++] = {name}; }
      Sum& q = sum[s]; const real v = lost[k].v; q.v += v; q.x += v * (i + real(0.5)) * h.d; q.z += v * (j + real(0.5)) * h.d; q.y += v * h.floor[e]; if (hole) q.fast = lost[k].fast; else q.u += v * h.enters(e, 0), q.w += v * h.enters(e, 1);
    }
    for (int s = 0; s < heaps; s++) { const Sum& q = sum[s]; const real one = 1 / q.v, fast = q.fast > 0 ? q.fast : sqrt(2 * g * h.d);  // over an edge: as from a column's height
      if (!fall.leave(q.name, q.x * one, q.y * one, q.z * one, fast, q.v, dt, h.lie, 0, q.u * one, q.w * one)) h.sow(q.x * one, q.z * one, 0, q.v); }
  }

 private:
  static constexpr int side = 3;  // columns: streams closer than this go together
  struct Lost { int e; real v, fast; } lost[Heap::maxColumns];
  struct Sum { int name = 0; real v = 0, x = 0, y = 0, z = 0, u = 0, w = 0, fast = 0; } sum[Fall::streams];
  int whole[Heap::maxColumns], full[Heap::maxColumns];
};

}  // namespace stiff
