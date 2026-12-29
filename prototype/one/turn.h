// Поворот и разложения 3×3. Ничего о веществе.
#pragma once
#include "../trials/math.h"
struct Q { D w = 1; V v; };
inline Q operator*(Q a, Q b) { return {a.w * b.w - dot(a.v, b.v), b.v * a.w + a.v * b.w + cross(a.v, b.v)}; }
inline Q unit(Q q) { D l = 1 / std::sqrt(q.w * q.w + dot(q.v, q.v)); return {q.w * l, q.v * l}; }
inline Q turnBy(V r) { D a = len(r); if (a < 1e-12) return unit({1, r * 0.5}); return {std::cos(a / 2), r * (std::sin(a / 2) / a)}; }
inline V turnOf(Q q) { if (q.w < 0) q = {-q.w, q.v * -1}; D s = len(q.v); return s < 1e-12 ? q.v * 2 : q.v * (2 * std::atan2(s, q.w) / s); }
inline Q back(Q q) { return {q.w, q.v * -1}; }
inline M matrix(Q q) { V a = q.v; D w = q.w; M m; m.a[0][0] = 1 - 2 * (a.y * a.y + a.z * a.z); m.a[0][1] = 2 * (a.x * a.y - w * a.z); m.a[0][2] = 2 * (a.x * a.z + w * a.y); m.a[1][0] = 2 * (a.x * a.y + w * a.z); m.a[1][1] = 1 - 2 * (a.x * a.x + a.z * a.z); m.a[1][2] = 2 * (a.y * a.z - w * a.x); m.a[2][0] = 2 * (a.x * a.z - w * a.y); m.a[2][1] = 2 * (a.y * a.z + w * a.x); m.a[2][2] = 1 - 2 * (a.x * a.x + a.y * a.y); return m; }
inline D& at(V& v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; }
inline D at(const V& v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; }
inline M operator+(M a, const M& b) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) a.a[i][j] += b.a[i][j]; return a; }
inline M outer(V a, V b) { M m; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m.a[i][j] = at(a, i) * at(b, j); return m; }
// Оси и числа симметричной матрицы, вращениями Якоби.
inline void axes(M s, D e[3], M& v) {
  v = one();
  for (int turn = 0; turn < 12; turn++) {
    D off = std::fabs(s.a[0][1]) + std::fabs(s.a[0][2]) + std::fabs(s.a[1][2]); if (off < 1e-15 * (std::fabs(s.a[0][0]) + std::fabs(s.a[1][1]) + std::fabs(s.a[2][2]))) break;
    for (int p = 0; p < 2; p++) for (int q = p + 1; q < 3; q++) {
      if (s.a[p][q] == 0) continue; D t = (s.a[q][q] - s.a[p][p]) / (2 * s.a[p][q]); t = (t < 0 ? -1 : 1) / (std::fabs(t) + std::sqrt(t * t + 1)); D c = 1 / std::sqrt(t * t + 1), n = t * c; M r = one(); r.a[p][p] = r.a[q][q] = c; r.a[p][q] = n; r.a[q][p] = -n;
      s = mul(turned(r), mul(s, r)); v = mul(v, r);
    }
  }
  for (int k = 0; k < 3; k++) e[k] = s.a[k][k];
}
// F = U·diag(s)·Vᵀ, U и V – чистые повороты; у вывернутого последнее число отрицательное.
inline void split(const M& F, M& U, D s[3], M& W) {
  D e[3]; axes(mul(turned(F), F), e, W); int o[3] = {0, 1, 2}; std::sort(o, o + 3, [&](int a, int b) { return e[a] > e[b]; }); W = columns(column(W, o[0]), column(W, o[1]), column(W, o[2])); if (det(W) < 0) W = columns(column(W, 0), column(W, 1), column(W, 2) * -1);
  V a = mul(F, column(W, 0)), b = mul(F, column(W, 1)); a = a * (1 / len(a)); b = b - a * dot(a, b); b = b * (1 / len(b)); V c = cross(a, b); U = columns(a, b, c); for (int k = 0; k < 3; k++) s[k] = dot(column(U, k), mul(F, column(W, k)));
}
