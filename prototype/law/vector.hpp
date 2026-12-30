// Векторы и таблицы 3×3: четыре числа обычной точности за раз. Четвёртое – ноль.
// Точности хватает, потому что блок помнит сдвиг от покоя, а не место в мире: мелкая деформация не тонет в большом числе.
#pragma once
namespace law {
using D = float;
typedef float Four __attribute__((vector_size(16)));
struct V {
  union { Four q; struct { D x, y, z, w; }; };
  V() : q{} {}
  explicit V(Four f) : q(f) {}
  V(D a, D b, D c) : q{a, b, c, 0} {}
};
inline Four all(D s) { return Four{s, s, s, s}; }
inline V operator+(V a, V b) { return V(a.q + b.q); }
inline V operator-(V a, V b) { return V(a.q - b.q); }
inline V operator*(V a, D s) { return V(a.q * all(s)); }
inline V& operator+=(V& a, V b) { a.q += b.q; return a; }
inline V& operator-=(V& a, V b) { a.q -= b.q; return a; }
inline D dot(V a, V b) { const Four p = a.q * b.q; return p[0] + p[1] + p[2]; }
#ifdef __clang__
#define MIX(a, i, j, k) __builtin_shufflevector(a, a, i, j, k, 3)
#else
typedef int Pick __attribute__((vector_size(16)));
#define MIX(a, i, j, k) __builtin_shuffle(a, Pick{i, j, k, 3})
#endif
inline V cross(V a, V b) { const Four c = a.q * MIX(b.q, 1, 2, 0) - MIX(a.q, 1, 2, 0) * b.q; return V(MIX(c, 1, 2, 0)); }
inline D root(D x) { return __builtin_sqrtf(x); }
inline D len(V a) { return root(dot(a, a)); }
inline D most(D a, D b) { return a > b ? a : b; }
inline D least(D a, D b) { return a < b ? a : b; }

struct M3 {
  union { D a[3][4]; Four row[3]; };
  M3() : row{} {}
};
inline M3 one() { M3 m; m.a[0][0] = m.a[1][1] = m.a[2][2] = 1; return m; }
inline M3 operator*(const M3& x, const M3& y) { M3 z; for (int i = 0; i < 3; i++) z.row[i] = all(x.a[i][0]) * y.row[0] + all(x.a[i][1]) * y.row[1] + all(x.a[i][2]) * y.row[2]; return z; }
inline M3 operator*(M3 x, D by) { for (Four& r : x.row) r *= all(by); return x; }
inline M3 operator+(M3 x, const M3& y) { for (int i = 0; i < 3; i++) x.row[i] += y.row[i]; return x; }
inline M3 operator-(M3 x, const M3& y) { for (int i = 0; i < 3; i++) x.row[i] -= y.row[i]; return x; }
inline M3 flip(const M3& x) { M3 z; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) z.a[i][j] = x.a[j][i]; return z; }
inline V operator*(const M3& m, V v) { return {dot(V(m.row[0]), v), dot(V(m.row[1]), v), dot(V(m.row[2]), v)}; }
inline D dot(const M3& x, const M3& y) { const Four p = x.row[0] * y.row[0] + x.row[1] * y.row[1] + x.row[2] * y.row[2]; return p[0] + p[1] + p[2]; }
inline void add(M3& into, V a, V b, D by) { const V s = a * by; into.row[0] += all(s.x) * b.q; into.row[1] += all(s.y) * b.q; into.row[2] += all(s.z) * b.q; }  // += a⊗b · by
inline D det(const M3& m) { return dot(V(m.row[0]), cross(V(m.row[1]), V(m.row[2]))); }
// Обратная, перевёрнутая: ею поворачиваются нормали.
inline M3 upturned(const M3& m) {
  const V a = cross(V(m.row[1]), V(m.row[2])), b = cross(V(m.row[2]), V(m.row[0])), c = cross(V(m.row[0]), V(m.row[1]));
  const D by = 1 / dot(V(m.row[0]), a);
  M3 r; r.row[0] = a.q * all(by); r.row[1] = b.q * all(by); r.row[2] = c.q * all(by); return r;
}
inline M3 inverse(const M3& m) { return flip(upturned(m)); }
}
