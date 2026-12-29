// ./s опыт вещество шаг ширина высота глубина скорость время имя [зерно]. Опыт – только то, чем тело трогают снаружи.
#include <cstdio>
#include <cstdlib>
#include <array>
#include <string>
#include <array>
#include "body.h"
using namespace std;
struct Mesh { vector<V> corners; vector<vector<int>> cells; };
Mesh brick(const D L[3], D h, bool ball, int seed) {
  int n[3]; for (int k = 0; k < 3; k++) n[k] = max(2, (int)lround(L[k] / h)); mt19937 dice(seed); uniform_real_distribution<D> u(-0.18, 0.18); Mesh m; vector<V> all; D R = L[1] / 2; auto id = [&](int i, int j, int k) { return (k * (n[1] + 1) + j) * (n[0] + 1) + i; };
  for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) { auto put = [&](int q, int a) { return L[a] / n[a] * (q + (q && q < n[a] ? u(dice) : 0)); }; V p{put(i, 0) - L[0] / 2, put(j, 1), put(k, 2) - L[2] / 2}; if (ball) { V q = p - V{0, R, 0}; D l = len(q); if (fabs(l - R) < 0.18 * h) p = q * (R / l) + V{0, R, 0}; } all.push_back(p); }
  static const int A[2][5][4] = {{{0, 1, 2, 4}, {3, 2, 1, 7}, {5, 4, 7, 1}, {6, 7, 4, 2}, {1, 2, 4, 7}}, {{1, 3, 0, 5}, {2, 0, 3, 6}, {4, 5, 6, 0}, {7, 6, 5, 3}, {0, 3, 5, 6}}}; vector<int> name(all.size(), -1);
  for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) for (auto& s : A[(i + j + k) & 1]) {
    vector<int> c; V mid; for (int b : s) { c.push_back(id(i + (b & 1), j + (b >> 1 & 1), k + (b >> 2))); mid += all[c.back()] * 0.25; }
    if (ball) { V a = all[c[1]] - all[c[0]], b = all[c[2]] - all[c[0]], d = all[c[3]] - all[c[0]]; if (len(mid - V{0, R, 0}) > R || fabs(dot(a, cross(b, d))) < 0.12 * h * h * h) continue; }
    for (int& q : c) { if (name[q] < 0) { name[q] = (int)m.corners.size(); m.corners.push_back(all[q]); } q = name[q]; } m.cells.push_back(c);
  }
  return m;
}
int main(int n, char** a) {
  string trial = a[1], out = a[9]; const Matter& m = matter(a[2]); D h = atof(a[3]), L[3] = {atof(a[4]), atof(a[5]), atof(a[6])}, speed = atof(a[7]), time = atof(a[8]); int seed = n > 10 ? atoi(a[10]) : 5;
  Mesh mesh = brick(L, h, trial == "sphere", seed); Body body(m, mesh.corners, mesh.cells, seed); bool slow = trial == "pull" || trial == "squeeze"; if (trial == "sphere") for (auto& p : body.points) p.speed.y = -speed;
  const Matter& steel = matter("steel"); auto plane = [](const Matter& q) { return q.young / (1 - q.poisson * q.poisson); }; const D R = 0.1, heavy = 33, both = 1 / (1 / plane(m) + 1 / plane(steel)); V ball{0, 0.55 * L[1], -L[2] / 2 - R}, flies{0, 0, speed}; D top = L[1], now = 0, dt = 0, peak = 0, sum = 0, since = 0, calm = slow ? 0.02 * m.sound() / L[1] : 0, moved = 0; FILE* f = fopen((out + ".csv").c_str(), "w"); int steps = 0;
  auto rub = [](V& v, D push, D mu) { D s = hypot(v.x, v.z), k = s > 0 ? 1 - min(s, mu * push) / s : 1; v.x *= k; v.z *= k; };
  for (; now < time; now += dt, steps++) {
    if (steps % 20 == 0) dt = body.stride(); D ease = min(1., now / (0.1 * time)), wall = speed * ease * (trial == "pull" ? 1 : -1), push = 0; V kick; if (slow) top += wall * dt, moved += fabs(wall) * dt;
    body.step(dt, [&](int k, Point& p, V& force) {
      p.speed = p.speed * (1 - calm * dt); V next = p.at + p.speed * dt; D home = body.rest[body.origin(k)].y;
      if (trial == "pull") { if (home == 0) p.speed = {}; if (home == L[1]) { push -= force.y; p.speed = {0, wall, 0}; } }
      if (trial == "squeeze") for (int up = 0; up < 2; up++) if (up ? next.y > top : next.y < 0) { D to = ((up ? top : 0) - p.at.y) / dt, j = fabs(p.speed.y - to); if (up) push += p.mass * j / dt; p.speed.y = to; rub(p.speed, j, 0.3); }
      if (trial == "sphere" && next.y < 0) { D to = -p.at.y / dt, j = fabs(p.speed.y - to); push += p.mass * j / dt; p.speed.y = to; rub(p.speed, j, 0.5); }
      // Шар тоже упругий: место под ним сжимается, и давление не больше твёрдости того, кто мягче. Жёсткий шар давал бы удар, которого нет.
      if (trial == "hit") { V q = next - ball - flies * dt; D l = len(q); if (l < R && l > 0) { D own = cbrt(p.mass / m.density), f = min(both * own * (R - l), min(m.dents, steel.dents) * own * own); V d = q * (f * dt / p.mass / l); p.speed += d; kick += d * p.mass; push += f; } }
    });
    ball += flies * dt; flies += kick * (-1 / heavy); sum += push * dt; since += dt; if (since > time / 200) { fprintf(f, "%g %g %g\n", now, (top - L[1]) / L[1], sum / since / (L[0] * L[2])); peak = max(peak, sum / since); sum = since = 0; }
  }
  fclose(f); auto piece = body.pieces(); vector<D> size(piece.size()); D all = 0, flowed = 0; for (size_t e = 0; e < piece.size(); e++) size[piece[e]] += body.parts[e].volume, all += body.parts[e].volume, flowed = max(flowed, body.parts[e].own.flowed);
  vector<D> big = size; sort(big.rbegin(), big.rend()); int many = 0; D crumbs = 0; for (D s : big) { many += s > 0.005 * all; if (s <= 0.005 * all) crumbs += s; }
  printf("%s %s %g м/с, части %.1f мм: частей %zu, шагов %d; пик %.1f МПа; кусков крупнее 0,5 %%: %d –", a[1], a[2], speed, h * 1000, piece.size(), steps, peak / (L[0] * L[2]) / 1e6, many); for (int i = 0; i < 6 && i < many; i++) printf(" %.0f", 100 * big[i] / all); printf("; мелочи %.0f %%; на трещины %.2f Дж", 100 * crumbs / all, body.paid()); if (trial == "hit") printf("; шар после %.1f м/с", flies.z); { D j = 0, big = 0; auto& P = body.parts; for (size_t e = 0; e < P.size(); e++) for (int k : P[e].at) { D q = m.density * P[e].volume / 8 * dot(body.points[k].speed, body.points[k].speed); (size[piece[e]] > 0.005 * all ? big : j) += q; } printf("; Дж: шар %.0f, крупные %.0f, крошка %.0f", heavy * dot(flies, flies) / 2, big, j); } if (flowed > 0) printf("; утекло до %.2f", flowed); puts("");
  f = fopen((out + ".off").c_str(), "w"); fprintf(f, "%zu %zu\n", body.points.size(), piece.size()); for (auto& p : body.points) fprintf(f, "%g %g %g\n", p.at.x, p.at.y, p.at.z); for (size_t e = 0; e < piece.size(); e++) { auto& p = body.parts[e]; fprintf(f, "%d %d %d %d %d %g %g\n", p.at[0], p.at[1], p.at[2], p.at[3], piece[e], size[piece[e]] / all, p.own.flowed); } fclose(f);
}
