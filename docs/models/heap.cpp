// Малая модель сыпучего, плоская. Частицы (APIC) и сетка, как в ядре: давление только сжимает, сдвиг не больше трения на давление, |s| <= mu p (Друкер и Прагер).
// Сверка – обвал столба стеклянных шариков (Rousseau и др., 2022, arXiv 2211.04865). Собрать: g++ -O3 -o heap heap.cpp; запуск: ./heap ключ=число ...
#include <cstdio>
#include <cmath>
#include <vector>
#include <random>
#include <algorithm>
#include <cstdlib>
#include <cstring>
using namespace std; typedef double D; typedef vector<D> V;
const int X4[4] = {-1, 1, 0, 0}, Y4[4] = {0, 0, -1, 1};
struct Heap {
  int nx, ny, ps, ss, outer, order; D h, dt, mu, muw, g = 9.81; double slackOn = 0;
  struct P { D x, y, u, v, c[4]; }; vector<P> p;
  V u, v, mu_, mv_, pr, q, t, phi, lev, us, vs; vector<char> liq; // q – нормальный сдвиг в клетке, t – касательный в узле; в единицах скорости: напряжение · dt / (rho h)
  int U(int i, int j) const { return i + (nx + 1) * j; } int W(int i, int j) const { return i + nx * j; } int N(int i, int j) const { return i + (nx + 1) * j; }
  void init() { u.assign((nx + 1) * ny, 0); v.assign(nx * (ny + 1), 0); pr.assign(nx * ny, 0); q = pr; t.assign((nx + 1) * (ny + 1), 0); }
  template <class F> void sp(D x, D y, D ox, D oy, int mx, int my, F f) {
    D a = min(max(x / h - ox, 0.), mx - 1.0001), b = min(max(y / h - oy, 0.), my - 1.0001); int i = a, j = b; a -= i; b -= j;
    for (int k = 0; k < 4; k++) { int di = k & 1, dj = k >> 1; f(i + di, j + dj, (di ? a : 1 - a) * (dj ? b : 1 - b), (di - a) * h, (dj - b) * h); }
  }
  bool L(int i, int j) { return i >= 0 && j >= 0 && i < nx && j < ny && liq[W(i, j)]; }
  D theta(D a, D b) { return min(max((a - .5) / max(a - b, 1e-4), .05), 1.); }
  void smooth(V& a) { V b = a; for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { D s = 0, n = 0; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { int I = i + x, J = j + y; if (I < 0 || J < 0 || I >= nx || J >= ny) continue; D w = (2 - abs(x)) * (2 - abs(y)); s += w * a[W(I, J)]; n += w; } b[W(i, j)] = s / n; } a = b; }
  D ease(int i, int j, int I, int J) { bool a = L(i, j), b = L(I, J); if (a && b) return 1; if (!a && !b) return 0; D x = lev[W(i, j)], y = lev[W(I, J)]; return 1 / (a ? theta(x, y) : theta(y, x)); }
  D eu(int i, int j) { return i == 0 || i == nx ? 0 : ease(i - 1, j, i, j); } D ev(int i, int j) { return j == 0 || j == ny ? 0 : ease(i, j - 1, i, j); }
  bool fu(int i, int j) { return i > 0 && i < nx && j >= 0 && j < ny && (L(i - 1, j) || L(i, j)); } bool fv(int i, int j) { return j > 0 && j < ny && i >= 0 && i < nx && (L(i, j - 1) || L(i, j)); }
  D pc(int i, int j) { return L(i, j) ? pr[W(i, j)] : 0; } D qc(int i, int j) { return L(i, j) ? q[W(i, j)] : 0; }
  void apply() {
    for (int j = 0; j < ny; j++) for (int i = 1; i < nx; i++) if (fu(i, j)) u[U(i, j)] = us[U(i, j)] - eu(i, j) * (pc(i, j) - pc(i - 1, j)) + qc(i, j) - qc(i - 1, j) + t[N(i, j + 1)] - t[N(i, j)];
    for (int j = 1; j < ny; j++) for (int i = 0; i < nx; i++) if (fv(i, j)) v[W(i, j)] = vs[W(i, j)] - ev(i, j) * (pc(i, j) - pc(i, j - 1)) - qc(i, j) + qc(i, j - 1) + t[N(i + 1, j)] - t[N(i, j)];
  }
  void pres() { for (int c = 0; c < 2; c++) for (int j = 0; j < ny; j++) for (int i = (j + c) & 1; i < nx; i += 2) { if (!L(i, j)) continue;
    D a = eu(i, j), b = eu(i + 1, j), d = ev(i, j), e = ev(i, j + 1), s = a + b + d + e; if (s <= 0) continue;
    D div = u[U(i + 1, j)] - u[U(i, j)] + v[W(i, j + 1)] - v[W(i, j)] + slackOn * max(0., .9 - phi[W(i, j)]) * h / dt, old = pr[W(i, j)], n = max(old - 1.6 * div / s, 0.), dp = n - old; pr[W(i, j)] = n;
    u[U(i, j)] -= a * dp; u[U(i + 1, j)] += b * dp; v[W(i, j)] -= d * dp; v[W(i, j + 1)] += e * dp; } }
  D pn(int i, int j) { D s = 0; int n = 0; for (int k = 0; k < 4; k++) { int a = i - (k & 1), b = j - (k >> 1); if (a < 0 || b < 0 || a >= nx || b >= ny) continue; s += pc(a, b); n++; } return s / n; }
  void shear() {
    for (int c = 0; c < 2; c++) for (int j = 0; j < ny; j++) for (int i = (j + c) & 1; i < nx; i += 2) { if (!L(i, j)) continue;
      D e = u[U(i + 1, j)] - u[U(i, j)] - v[W(i, j + 1)] + v[W(i, j)], s = (i > 0) + (i < nx - 1) + (j > 0) + (j < ny - 1), old = q[W(i, j)], n = old + 1.3 * e / s;
      D tt = .25 * (t[N(i, j)] + t[N(i + 1, j)] + t[N(i, j + 1)] + t[N(i + 1, j + 1)]), m = hypot(n, tt), mx = mu * pr[W(i, j)]; if (m > mx) n *= mx / m; D d = n - old; q[W(i, j)] = n;
      if (i > 0) u[U(i, j)] += d; if (i < nx - 1) u[U(i + 1, j)] -= d; if (j > 0) v[W(i, j)] -= d; if (j < ny - 1) v[W(i, j + 1)] += d; }
    for (int c = 0; c < 4; c++) for (int j = c >> 1; j <= ny; j += 2) for (int i = c & 1; i <= nx; i += 2) { int k = N(i, j); D P = pn(i, j); bool wall = i == 0 || j == 0 || i == nx || j == ny;
      bool a = fu(i, j), b = fu(i, j - 1), r = fv(i, j), l = fv(i - 1, j); D s = a + b + r + l; if (s == 0) { t[k] = 0; continue; }
      D e = (a ? u[U(i, j)] : 0) - (b ? u[U(i, j - 1)] : 0) + (r ? v[W(i, j)] : 0) - (l ? v[W(i - 1, j)] : 0), old = t[k], n = old + 1.3 * e / s, Q = 0; int m = 0;
      if (!wall) { if (!(a && b && r && l)) { // у поверхности грань без вещества не тянет
          e = (a && b ? u[U(i, j)] - u[U(i, j - 1)] : 0) + (r && l ? v[W(i, j)] - v[W(i - 1, j)] : 0); n = old + 1.3 * e / s; } for (int z = 0; z < 4; z++) Q += .25 * qc(i - (z & 1), j - (z >> 1)); }
      D mx = (wall ? muw : mu) * P, mm = hypot(n, Q); if (mm > mx) n *= mx / mm; D d = n - old; t[k] = n;
      if (a) u[U(i, j)] -= d; if (b) u[U(i, j - 1)] += d; if (r) v[W(i, j)] -= d; if (l) v[W(i - 1, j)] += d; }
  }
  // То же разом, без очереди: из скоростей – поправка к напряжению, срез по конусу, из напряжений – скорости. Так удобно видеокарте.
  void together() {
    V Q = q, T_ = t; for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { if (!L(i, j)) continue; D n = q[W(i, j)] + haste * .25 * (u[U(i + 1, j)] - u[U(i, j)] - v[W(i, j + 1)] + v[W(i, j)]); D tt = .25 * (t[N(i, j)] + t[N(i + 1, j)] + t[N(i, j + 1)] + t[N(i + 1, j + 1)]), m = hypot(n, tt), mx = mu * pr[W(i, j)]; Q[W(i, j)] = m > mx ? n * mx / m : n; }
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { int k = N(i, j); D P = pn(i, j); bool wall = i == 0 || j == 0 || i == nx || j == ny, a = fu(i, j), b = fu(i, j - 1), r = fv(i, j), l = fv(i - 1, j);
      D e = wall ? (a ? u[U(i, j)] : 0) - (b ? u[U(i, j - 1)] : 0) + (r ? v[W(i, j)] : 0) - (l ? v[W(i - 1, j)] : 0) : (a && b ? u[U(i, j)] - u[U(i, j - 1)] : 0) + (r && l ? v[W(i, j)] - v[W(i - 1, j)] : 0);
      D n = t[k] + haste * .25 * e, A = 0; if (!wall) for (int z = 0; z < 4; z++) A += .25 * qc(i - (z & 1), j - (z >> 1)); D mx = (wall ? muw : mu) * (P + (j == 0 && P > 0 ? foot * g * dt / 2 : 0)), m = hypot(n, A); T_[k] = m > mx ? n * mx / m : n; }
    q = Q; t = T_; apply();
  }
  double haste = 1, foot = 0, bare = 0; int jac = 0;
  void spreadOut() { V a = u, b = v;
    for (int j = 0; j < ny; j++) for (int i = 1; i < nx; i++) if (!fu(i, j)) { D s = 0; int n = 0; for (int k = 0; k < 4; k++) if (fu(i + X4[k], j + Y4[k])) { s += u[U(i + X4[k], j + Y4[k])]; n++; } if (n) a[U(i, j)] = s / n; }
    for (int j = 1; j < ny; j++) for (int i = 0; i < nx; i++) if (!fv(i, j)) { D s = 0; int n = 0; for (int k = 0; k < 4; k++) if (fv(i + X4[k], j + Y4[k])) { s += v[W(i + X4[k], j + Y4[k])]; n++; } if (n) b[W(i, j)] = s / n; } u = a; v = b; }
  void fullness() { phi.assign(nx * ny, 0); for (auto& a : p) sp(a.x, a.y, .5, .5, nx, ny, [&](int i, int j, D w, D, D) { phi[W(i, j)] += w / 4; }); }
  void keep(P& a) { a.x = min(max(a.x, .01 * h), (nx - .01) * h); a.y = min(max(a.y, .01 * h), (ny - .01) * h); }
  void step() {
    fill(u.begin(), u.end(), 0); fill(v.begin(), v.end(), 0); mu_.assign(u.size(), 0); mv_.assign(v.size(), 0); fullness();
    for (auto& a : p) { sp(a.x, a.y, 0, .5, nx + 1, ny, [&](int i, int j, D w, D X, D Y) { u[U(i, j)] += w * (a.u + a.c[0] * X + a.c[1] * Y); mu_[U(i, j)] += w; }); sp(a.x, a.y, .5, 0, nx, ny + 1, [&](int i, int j, D w, D X, D Y) { v[W(i, j)] += w * (a.v + a.c[2] * X + a.c[3] * Y); mv_[W(i, j)] += w; }); }
    for (size_t i = 0; i < u.size(); i++) if (mu_[i] > 0) u[i] /= mu_[i]; for (size_t i = 0; i < v.size(); i++) v[i] = mv_[i] > 0 ? v[i] / mv_[i] - g * dt : 0;
    for (int j = 0; j < ny; j++) u[U(0, j)] = u[U(nx, j)] = 0; for (int i = 0; i < nx; i++) v[W(i, 0)] = v[W(i, ny)] = 0;
    lev = phi; smooth(lev); smooth(lev); liq.assign(nx * ny, 0); for (int k = 0; k < nx * ny; k++) { liq[k] = lev[k] > .5; if (!liq[k]) pr[k] = q[k] = 0; }
    us = u; vs = v; apply(); for (int o = 0; o < outer; o++) { if (order) for (int k = 0; k < ps; k++) pres(); for (int k = 0; k < ss; k++) jac ? together() : shear(); if (!order) for (int k = 0; k < ps; k++) pres(); } spreadOut();
    for (auto& a : p) {
      { D A = min(max(a.x / h, 0.), nx + 1 - 1.0001), B = min(max(a.y / h - .5, 0.), ny - 1.0001); int i = A, j = B; A -= i; B -= j; D z0 = u[U(i, j)], z1 = u[U(i + 1, j)], z2 = u[U(i, j + 1)], z3 = u[U(i + 1, j + 1)]; a.u = (z0 * (1 - A) + z1 * A) * (1 - B) + (z2 * (1 - A) + z3 * A) * B; a.c[0] = ((z1 - z0) * (1 - B) + (z3 - z2) * B) / h; a.c[1] = ((z2 - z0) * (1 - A) + (z3 - z1) * A) / h; }
      { D A = min(max(a.x / h - .5, 0.), nx - 1.0001), B = min(max(a.y / h, 0.), ny + 1 - 1.0001); int i = A, j = B; A -= i; B -= j; D z0 = v[W(i, j)], z1 = v[W(i + 1, j)], z2 = v[W(i, j + 1)], z3 = v[W(i + 1, j + 1)]; a.v = (z0 * (1 - A) + z1 * A) * (1 - B) + (z2 * (1 - A) + z3 * A) * B; a.c[2] = ((z1 - z0) * (1 - B) + (z3 - z2) * B) / h; a.c[3] = ((z2 - z0) * (1 - A) + (z3 - z1) * A) / h; }
      D n = bare && a.y < h * .6 && !L(int(a.x / h), int(a.y / h)) ? muw * g * dt : 0; a.u = a.u > n ? a.u - n : a.u < -n ? a.u + n : 0; // одинокое зерно на голом дне
      a.x += a.u * dt; a.y += a.v * dt; keep(a); }
    fullness(); V r = phi, s_(nx * ny, 0); smooth(r); auto G = [&](int i, int j) { return L(i, j) ? s_[W(i, j)] : 0.; }; // теснота: частицы раздвигаются
    for (int k = 0; k < 30; k++) for (int c = 0; c < 2; c++) for (int j = 0; j < ny; j++) for (int i = (j + c) & 1; i < nx; i += 2) { if (!L(i, j)) continue; D o = max(r[W(i, j)] - 1.02, 0.), s = 0; int b = 0; o = .25 * o * o / (o + .03); for (int z = 0; z < 4; z++) { int x = i + X4[z], y = j + Y4[z]; if (x < 0 || y < 0 || x >= nx || y >= ny) continue; b++; s += G(x, y); } s_[W(i, j)] += 1.5 * ((s + o) / b - s_[W(i, j)]); }
    for (auto& a : p) { D X = 0, Y = 0; sp(a.x, a.y, 0, .5, nx + 1, ny, [&](int i, int j, D w, D, D) { if (i > 0 && i < nx) X -= w * (G(i, j) - G(i - 1, j)); }); sp(a.x, a.y, .5, 0, nx, ny + 1, [&](int i, int j, D w, D, D) { if (j > 0 && j < ny) Y -= w * (G(i, j) - G(i, j - 1)); }); a.x += X * h; a.y += Y * h; keep(a); }
  }
  V tops() { V c(nx, 0); for (auto& a : p) { D x = a.x / h - .5; int i = floor(x); D w = x - i; if (i >= 0) c[i] += (1 - w) * h / 4; if (i + 1 < nx) c[i + 1] += w * h / 4; } return c; }
};
int main(int n, char** a) {
  auto A = [&](const char* k, D d) { int l = strlen(k); for (int i = 1; i < n; i++) if (!strncmp(a[i], k, l) && a[i][l] == '=') return atof(a[i] + l + 1); return d; };
  Heap s; s.h = A("h", .01); s.dt = A("dt", 1 / 240.); s.mu = A("mu", .44); s.muw = A("muw", .44); s.ps = A("ps", 40); s.ss = A("ss", 20); s.outer = A("outer", 1); s.order = A("order", 0); s.slackOn = A("slack", 0); s.jac = A("jac", 0); s.haste = A("haste", 1); s.foot = A("foot", 0); s.bare = A("bare", 0);
  D H = A("H", .11), L0 = A("L", .22), bed = A("bed", .02), T = A("T", 3), wide = A("w", .8), pile = A("pile", 0); s.nx = round(wide / s.h); s.ny = round((H + bed + .06) / s.h); s.init();
  mt19937 R(1); uniform_real_distribution<D> r(-.25, .25);
  for (int j = 0; j < s.ny * 2; j++) for (int i = 0; i < s.nx * 2; i++) { D x = (i + .5 + r(R)) * s.h / 2, y = (j + .5 + r(R)) * s.h / 2; if (pile > 0 ? y > bed + max(0., H - fabs(x - wide / 2) * tan(pile * M_PI / 180)) : !(y < bed || (x < L0 && y < H + bed))) continue; s.p.push_back({x, y, 0, 0, {0, 0, 0, 0}}); }
  int st = round(T / s.dt), ten = round(.1 / s.dt);
  for (int f = 1; f <= st; f++) { s.step(); if (f % ten == 0 && (f < 13 * ten || f % (5 * ten) == 0)) { D k = 0, e = 0; for (auto& q : s.p) { k += q.u * q.u + q.v * q.v; e += q.y; } V c = s.tops(); int z = s.nx - 1; while (z > 0 && c[z] < bed + .3 * s.h) z--; printf("%.2f с: скорость %.1f мм/с, край %.3f, верх %.3f, центр масс %.4f\n", f * s.dt, sqrt(k / s.p.size()) * 1e3, (z + 1) * s.h - L0, *max_element(c.begin(), c.end()), e / s.p.size()); } }
  V c = s.tops(); printf("профиль, мм:"); for (int i = 0; i < s.nx; i += 3) printf(" %.0f", c[i] * 1e3); puts("");
}
