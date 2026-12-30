// Обратная матрица, которую не пересчитывают, а поправляют: изменилась одна связь – меняется поправка ранга 6 (Sherman, Morrison и Woodbury; для рвущихся сеток – Nukala и Simunovic, 2003).
// О связях и блоках не знает: только числа.
#pragma once
#include "vector.hpp"
namespace strike {
struct Six {  // 6 × 6
  D a[36] = {};
  D& at(int i, int j) { return a[i * 6 + j]; }
  D at(int i, int j) const { return a[i * 6 + j]; }
};
inline Six operator*(const Six& x, const Six& y) { Six z; for (int i = 0; i < 6; i++) for (int k = 0; k < 6; k++) for (int j = 0; j < 6; j++) z.at(i, j) += x.at(i, k) * y.at(k, j); return z; }
inline Six operator-(const Six& x, const Six& y) { Six z; for (int i = 0; i < 36; i++) z.a[i] = x.a[i] - y.a[i]; return z; }
inline Six operator+(const Six& x, const Six& y) { Six z; for (int i = 0; i < 36; i++) z.a[i] = x.a[i] + y.a[i]; return z; }
// x · m⁻¹, Gauss с выбором ведущего. Ложь – не обращается.
inline bool divide(Six& x, Six m) {
  for (int c = 0; c < 6; c++) {
    int best = c;
    for (int k = c + 1; k < 6; k++) if (__builtin_fabs(m.at(c, k)) > __builtin_fabs(m.at(c, best))) best = k;
    if (!(__builtin_fabs(m.at(c, best)) > 1e-14)) return false;
    if (best != c) for (int i = 0; i < 6; i++) { D t = m.at(i, c); m.at(i, c) = m.at(i, best); m.at(i, best) = t; t = x.at(i, c); x.at(i, c) = x.at(i, best); x.at(i, best) = t; }
    const D one = 1 / m.at(c, c);
    for (int i = 0; i < 6; i++) m.at(i, c) *= one, x.at(i, c) *= one;
    for (int k = 0; k < 6; k++) if (k != c) { const D s = m.at(c, k); if (s != 0) for (int i = 0; i < 6; i++) m.at(i, k) -= s * m.at(i, c), x.at(i, k) -= s * x.at(i, c); }
  }
  return true;
}

template <int N>
class Reverse {
 public:
  int n = 0;
  D a[N * N];  // строка за строкой, симметрична
  D* row(int i) { return a + i * n; }
  const D* row(int i) const { return a + i * n; }
  // На входе в a сама матрица, на выходе обратная. Положительно определённая, поэтому без выбора ведущего (Gauss и Jordan).
  void turn() {
    for (int c = 0; c < n; c++) {
      D* p = row(c);
      const D one = 1 / p[c];
      p[c] = 1;
      for (int j = 0; j < n; j++) p[j] *= one;
      for (int i = 0; i < n; i++) if (i != c) {
        D* r = row(i);
        const D s = r[c];
        if (s == 0) continue;
        r[c] = 0;
        for (int j = 0; j < n; j++) r[j] -= s * p[j];
      }
    }
  }
  void times(const D* x, D* y) const {
    for (int i = 0; i < n; i++) y[i] = 0;
    for (int i = 0; i < n; i++) { const D s = x[i]; const D* r = row(i); for (int j = 0; j < n; j++) y[j] += s * r[j]; }
  }
  // a -= w m wᵀ, w – шесть строк длиной n
  void lower(const D (*w)[N], const Six& m) {
    for (int i = 0; i < n; i++) {
      D s[6] = {};
      for (int p = 0; p < 6; p++) for (int q = 0; q < 6; q++) s[q] += w[p][i] * m.at(p, q);
      D* r = row(i);
      for (int j = 0; j < n; j++) r[j] -= s[0] * w[0][j] + s[1] * w[1][j] + s[2] * w[2][j] + s[3] * w[3][j] + s[4] * w[4][j] + s[5] * w[5][j];
    }
  }
};
}
