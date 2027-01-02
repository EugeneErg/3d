// Малая модель едущего слоя: куча – высоты, едет она по закону Савиджа и Хуттера (1989): толкает склон, держит сухое трение. Сверка – обвал столбов (Rousseau и др., 2022; Lube и др., 2004).
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <cstring>
using namespace std; typedef double D; typedef vector<D> V;
int main(int n, char** a) {
  auto A = [&](const char* k, D d) { int l = strlen(k); for (int i = 1; i < n; i++) if (!strncmp(a[i], k, l) && a[i][l] == '=') return atof(a[i] + l + 1); return d; };
  const D d = A("d", .01), g = 9.81, mu = A("mu", .44), muw = A("muw", .44), bed = A("bed", .02), H = A("H", .11), L = A("L", .22), T = A("T", 3), steepness = A("cos", 1); const bool round_ = A("round", 0) > 0;
  const int nx = ::round(A("w", .9) / d), nz = round_ ? nx : 3; auto C = [&](int i, int j) { return i + nx * j; }; V h(nx * nz, bed), u((nx + 1) * nz, 0), w(nx * (nz + 1), 0); auto U = [&](int i, int j) { return i + (nx + 1) * j; };
  for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { D x = (i + .5) * d, z = (j + .5) * d; if (round_ ? hypot(x - nx * d / 2, z - nz * d / 2) < L : x < L) h[C(i, j)] += H; }
  if (A("pile", 0) > 0) for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) h[C(i, j)] = bed + max(0., H - tan(A("pile", 0) * M_PI / 180) * hypot((i + .5) * d - nx * d / 2, round_ ? (j + .5) * d - nz * d / 2 : 0));
  D V0 = 0; for (D x : h) V0 += x; D t = 0, stopped = 0;
  while (t < T) {
    D top = 0, fast = 0; for (D x : h) top = max(top, x); for (D x : u) fast = max(fast, fabs(x)); for (D x : w) fast = max(fast, fabs(x)); const D dt = min(.3 * d / (sqrt(g * top) + fast), 1 / 240.); t += dt;
    V uu = u, ww = w; auto at = [&](int i, int j) { return h[C(min(max(i, 0), nx - 1), min(max(j, 0), nz - 1))]; };
    auto Uo = [&](int i, int j) { return j < 0 || j >= nz || i < 0 || i > nx ? 0. : u[U(i, j)]; }; auto Wo = [&](int i, int j) { return i < 0 || i >= nx || j < 0 || j > nz ? 0. : w[C(i, j)]; };
    auto push = [&](D v, D v2, D sx, D sz, D deep, D lower) { // v – своя скорость, v2 – поперечная
      const D s2 = sx * sx + sz * sz, lean = 1 / pow(1 + s2, steepness), ax = -g * sx * lean, az = -g * sz * lean, hold = (lower > 1e-4 || bed > 0 ? mu : muw) * g * lean; const D m = lower < d * .5 ? min(mu, muw) : mu; (void)hold;
      const D vx = v + ax * dt, vz = v2 + az * dt, q = hypot(vx, vz), f = m * g * lean * dt; return q > f ? vx * (1 - f / q) : 0.; };
    for (int j = 0; j < nz; j++) for (int i = 1; i < nx; i++) { D l = h[C(i - 1, j)], r = h[C(i, j)], deep = max(l, r); if (deep < 1e-5) { uu[U(i, j)] = 0; continue; }
      D v = u[U(i, j)], conv = 0; // перенос движения: сохраняет импульс (Stelling и Duinmeijer, 2003)
      { D mid = .5 * (l + r), qr = .5 * (u[U(i, j)] * (u[U(i, j)] > 0 ? l : r) + Uo(i + 1, j) * (Uo(i + 1, j) > 0 ? r : at(i + 1, j))), ql = .5 * (Uo(i - 1, j) * (Uo(i - 1, j) > 0 ? at(i - 2, j) : l) + u[U(i, j)] * (u[U(i, j)] > 0 ? l : r)); D vr = qr > 0 ? v : Uo(i + 1, j), vl = ql > 0 ? Uo(i - 1, j) : v; if (mid > 1e-4) conv = ((qr * vr - ql * vl) - v * (qr - ql)) / (mid * d);
        D wz = .25 * (Wo(i - 1, j) + Wo(i, j) + Wo(i - 1, j + 1) + Wo(i, j + 1)); conv += wz > 0 ? wz * (v - (j ? u[U(i, j - 1)] : v)) / d : wz * ((j + 1 < nz ? u[U(i, j + 1)] : v) - v) / d; }
      D wz = .25 * (Wo(i - 1, j) + Wo(i, j) + Wo(i - 1, j + 1) + Wo(i, j + 1)), sz = .25 * (at(i - 1, j + 1) + at(i, j + 1) - at(i - 1, j - 1) - at(i, j - 1)) / d; uu[U(i, j)] = push(v - conv * dt, wz, (r - l) / d, sz, deep, min(l, r)); }
    if (nz > 3) for (int j = 1; j < nz; j++) for (int i = 0; i < nx; i++) { D l = h[C(i, j - 1)], r = h[C(i, j)], deep = max(l, r); if (deep < 1e-5) { ww[C(i, j)] = 0; continue; }
      D v = w[C(i, j)], conv = 0; { D mid = .5 * (l + r), qr = .5 * (v * (v > 0 ? l : r) + Wo(i, j + 1) * (Wo(i, j + 1) > 0 ? r : at(i, j + 1))), ql = .5 * (Wo(i, j - 1) * (Wo(i, j - 1) > 0 ? at(i, j - 2) : l) + v * (v > 0 ? l : r)); D vr = qr > 0 ? v : Wo(i, j + 1), vl = ql > 0 ? Wo(i, j - 1) : v; if (mid > 1e-4) conv = ((qr * vr - ql * vl) - v * (qr - ql)) / (mid * d);
        D ux = .25 * (Uo(i, j - 1) + Uo(i, j) + Uo(i + 1, j - 1) + Uo(i + 1, j)); conv += ux > 0 ? ux * (v - (i ? w[C(i - 1, j)] : v)) / d : ux * ((i + 1 < nx ? w[C(i + 1, j)] : v) - v) / d; }
      D ux = .25 * (Uo(i, j - 1) + Uo(i, j) + Uo(i + 1, j - 1) + Uo(i + 1, j)), sx = .25 * (at(i + 1, j - 1) + at(i + 1, j) - at(i - 1, j - 1) - at(i - 1, j)) / d; ww[C(i, j)] = push(v - conv * dt, ux, (r - l) / d, sx, deep, min(l, r)); }
    u = uu; w = ww; V out(nx * nz, 0); auto F = [&](D v, int l, int r) { return v * (v > 0 ? h[l] : h[r]) * dt / d; };
    for (int j = 0; j < nz; j++) for (int i = 1; i < nx; i++) { D f = F(u[U(i, j)], C(i - 1, j), C(i, j)); out[f > 0 ? C(i - 1, j) : C(i, j)] += fabs(f); } if (nz > 3) for (int j = 1; j < nz; j++) for (int i = 0; i < nx; i++) { D f = F(w[C(i, j)], C(i, j - 1), C(i, j)); out[f > 0 ? C(i, j - 1) : C(i, j)] += fabs(f); }
    V k(nx * nz, 1); for (int c = 0; c < nx * nz; c++) if (out[c] > h[c]) k[c] = h[c] / out[c]; V s = h;
    for (int j = 0; j < nz; j++) for (int i = 1; i < nx; i++) { D f = F(u[U(i, j)], C(i - 1, j), C(i, j)); f *= k[f > 0 ? C(i - 1, j) : C(i, j)]; s[C(i - 1, j)] -= f; s[C(i, j)] += f; } if (nz > 3) for (int j = 1; j < nz; j++) for (int i = 0; i < nx; i++) { D f = F(w[C(i, j)], C(i, j - 1), C(i, j)); f *= k[f > 0 ? C(i, j - 1) : C(i, j)]; s[C(i, j - 1)] -= f; s[C(i, j)] += f; }
    h = s; fast = 0; for (D x : u) fast = max(fast, fabs(x)); for (D x : w) fast = max(fast, fabs(x)); if (fast > 1e-3) stopped = t;
  }
  const int j = nz / 2, mid = round_ ? nx / 2 : 0; int e = nx - 1; while (e > mid && h[C(e, j)] < bed + .002) e--; D V1 = 0; for (D x : h) V1 += x;
  printf("край %.3f  верх %.3f  встала за %.2f с  масса %+.1e | ", (e + 1 - (round_ ? nx / 2. : 0)) * d - (round_ ? 0 : L), *max_element(h.begin(), h.end()) - bed, stopped, V1 / V0 - 1); for (int i = mid; i < nx; i += round_ ? 2 : 4) printf("%.0f ", (h[C(i, j)] - bed) * 1e3); puts("");
}
