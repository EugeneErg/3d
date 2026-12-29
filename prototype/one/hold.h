// За что держится касание: место на части (доли её углов) или на жёсткой форме (плечо в её осях).
#pragma once
#include "unknown.h"
struct Hold { int many = 0; int who[4]; D share[4]; V arm; bool stiff = false; // место на том, кто касается: доли углов части или плечо жёсткой формы (в её осях)
  V at(const std::vector<Unknown>& u) const { if (stiff) return u[who[0]].at + mul(matrix(u[who[0]].turn), arm); V p; for (int k = 0; k < many; k++) p += u[who[k]].at * share[k]; return p; }
  V now(const std::vector<Unknown>& u) const { return stiff ? mul(matrix(u[who[0]].turn), arm) : V{}; }
  V go(const std::vector<Six>& d, V r) const { if (stiff) return d[who[0]].go + cross(d[who[0]].spin, r); V p; for (int k = 0; k < many; k++) p += d[who[k]].go * share[k]; return p; }
  void push(std::vector<Six>& f, V r, V by) const { if (stiff) { f[who[0]].go += by; f[who[0]].spin += cross(r, by); } else for (int k = 0; k < many; k++) f[who[k]].go += by * share[k]; }
  void block(std::vector<Block>& b, V r, const M& k) const { if (!stiff) { for (int i = 0; i < many; i++) b[who[i]].gg = b[who[i]].gg + scaled(k, share[i] * share[i]); return; } M x; x.a[0][1] = r.z; x.a[0][2] = -r.y; x.a[1][0] = -r.z; x.a[1][2] = r.x; x.a[2][0] = r.y; x.a[2][1] = -r.x; auto& o = b[who[0]]; M kx = mul(k, x); o.gg = o.gg + k; o.gs = o.gs + kx; o.ss = o.ss + mul(turned(x), kx); }
};
