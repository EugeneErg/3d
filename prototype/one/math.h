// Векторы и матрицы. Ничего о веществе.
#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
using D = double;
struct V { D x = 0, y = 0, z = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, D s) { return {a.x * s, a.y * s, a.z * s}; }
inline V& operator+=(V& a, V b) { return a = a + b; }
inline D dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline D len(V a) { return std::sqrt(dot(a, a)); }
struct M { D a[3][3] = {}; };
inline M one(D s = 1) { M m; for (int i = 0; i < 3; i++) m.a[i][i] = s; return m; }
inline M mul(const M& A, const M& B) { M C; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) C.a[i][j] = A.a[i][0] * B.a[0][j] + A.a[i][1] * B.a[1][j] + A.a[i][2] * B.a[2][j]; return C; }
inline V mul(const M& A, V v) { return {A.a[0][0] * v.x + A.a[0][1] * v.y + A.a[0][2] * v.z, A.a[1][0] * v.x + A.a[1][1] * v.y + A.a[1][2] * v.z, A.a[2][0] * v.x + A.a[2][1] * v.y + A.a[2][2] * v.z}; }
inline M scaled(M A, D s) { for (auto& r : A.a) for (D& v : r) v *= s; return A; }
inline M turned(const M& A) { M C; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) C.a[i][j] = A.a[j][i]; return C; }
inline D det(const M& m) { auto& a = m.a; return a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]); }
inline M inverse(const M& m) { M C; auto& a = m.a; D d = 1 / det(m); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { int p = (j + 1) % 3, q = (j + 2) % 3, r = (i + 1) % 3, s = (i + 2) % 3; C.a[i][j] = (a[p][r] * a[q][s] - a[p][s] * a[q][r]) * d; } return C; }
inline M columns(V a, V b, V c) { M m; m.a[0][0] = a.x; m.a[1][0] = a.y; m.a[2][0] = a.z; m.a[0][1] = b.x; m.a[1][1] = b.y; m.a[2][1] = b.z; m.a[0][2] = c.x; m.a[1][2] = c.y; m.a[2][2] = c.z; return m; }
inline V column(const M& m, int j) { return {m.a[0][j], m.a[1][j], m.a[2][j]}; }
