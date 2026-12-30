// Счёт на этапе сборки: чтобы в описании вещества стояло измеренное, а не готовый ответ. В самом расчёте не участвует.
#pragma once
namespace law::exact {
constexpr double exp(double x) { if (x < 0) return 1 / exp(-x); if (x > 1) { const double h = exp(x / 2); return h * h; } double s = 1, t = 1; for (int k = 1; k < 20; k++) t *= x / k, s += t; return s; }
constexpr double root(double x) { double r = x > 1 ? x : 1; for (int k = 0; k < 60; k++) r = (r + x / r) / 2; return r; }
constexpr double ln(double x) { double y = 0; for (int k = 0; k < 60; k++) { const double e = exp(y); y += 2 * (x - e) / (x + e); } return y; }
constexpr double power(double x, double y) { return exp(y * ln(x)); }
}
