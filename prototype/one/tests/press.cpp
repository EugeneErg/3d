// Растянуть или сжать образец: сила против удлинения. ./press pull|squeeze вещество шаг ширина высота докуда имя [зерно]
// докуда – удлинение в конце; нагрузка растёт две секунды, как в медленной пробе. Рядом с именем – .csv (удлинение, напряжение в МПа на исходную площадь) и .off (форма).
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../pace.h"
int main(int n, char** a) {
  if (n < 8) return puts("./press squeeze granite .008 .04 .08 .008 имя"), 1;
  const bool pull = std::string(a[1]) == "pull"; const Matter& m = matter(a[2]); const D h = atof(a[3]), wide = atof(a[4]), high = atof(a[5]), end = atof(a[6]); const std::string name = a[7]; const int seed = n > 8 ? atoi(a[8]) : 5;
  World w; w.fall = {}; Matter plate = matter("steel"); plate.rubs = .2; const D speed = end * high / TESTED; int top = 0; // полированные плиты: трение по памяти
  if (!pull) { w.stand(plate, brickHull({wide, .01, wide}), {0, -.01, 0}, {}, true); top = (int)w.u.size(); w.stand(plate, brickHull({wide, .01, wide}), {0, high + .01, 0}, {}, true); w.u[top].speed = {0, -speed, 0}; }
  const int first = (int)w.u.size(); Mesh mesh = carve({wide, high, wide}, h, false, seed); Body body(w, m, mesh, {0, high / 2, 0}, {}, seed); std::vector<int> grip; if (pull) for (int i = first; i < (int)w.u.size(); i++) { D y = w.u[i].at.y; if (y < 1e-9 || y > high - 1e-9) { w.u[i].held = true; if (y > high / 2) w.u[i].speed = {0, speed, 0}, grip.push_back(i); } }
  Pace pace(TESTED / 200, m, h, high); D gone = 0, peak = 0, at_peak = 0, sum = 0, span = 0, left = 0; int steps = 0; long rounds = 0; FILE* f = fopen((name + ".csv").c_str(), "w"); clock_t began = clock(); D worst = 0;
  while (gone < TESTED && (clock() - began) / CLOCKS_PER_SEC < 900) {
    const D dt = pace.step(); const bool fine = pace.fine(); w.effort = {}; w.step(dt, fine, 1e-3); D force = 0; if (pull) for (int i : grip) force -= w.load(i).y; else force = w.load(top).y; left = std::max(left, w.effort.left); rounds += w.effort.rounds; worst = std::max(worst, (D)w.effort.looks);
    bool torn = body.tear(dt); gone += dt; steps++; sum += force * dt; span += dt; pace.went(w, torn);
    if (span >= TESTED / 400 || (fine && span > 1e-3)) { D s = sum / span / (wide * wide); fprintf(f, "%g %g\n", speed * gone / high, s / 1e6), fflush(f); if (s > peak) peak = s, at_peak = speed * gone / high; sum = span = 0; if (peak > 0 && s < .6 * peak && gone > .02 * TESTED && !m.flows()) break; }
  }
  fclose(f); auto piece = body.pieces(); std::vector<D> own(piece.size()); D all = 0, crumbs = 0, flowed = 0; for (size_t e = 0; e < piece.size(); e++) own[piece[e]] += body.cells[e].volume, all += body.cells[e].volume; for (auto& c : body.cells) if (c.part) flowed = std::max(flowed, c.part->past.flowed); auto big = own; std::sort(big.rbegin(), big.rend()); for (D s : big) if (s < .005 * all) crumbs += s;
  printf("%s %s, части %.1f мм (%zu): пик %.3g МПа при %.3g %%, остановлено на %.3g %%; куски, %%:", a[1], a[2], h * 1000, piece.size(), peak / 1e6, at_peak * 100, speed * gone / high * 100); for (int i = 0; i < 6 && big[i] >= .005 * all; i++) printf(" %.0f", 100 * big[i] / all); printf("; мелочь %.0f %%; утекло до %.2f; шагов %d, кругов на шаг %.0f, поисков до %.0f, осталось %.0e; %.0f с\n", 100 * crumbs / all, flowed, steps, rounds / (D)steps, worst, left, (clock() - began) / (D)CLOCKS_PER_SEC);
  f = fopen((name + ".off").c_str(), "w"); fprintf(f, "%zu %zu\n", 4 * piece.size(), piece.size()); for (size_t e = 0; e < piece.size(); e++) for (V q : body.drawn((int)e).corners) fprintf(f, "%g %g %g\n", q.x, q.y, q.z); for (size_t e = 0; e < piece.size(); e++) fprintf(f, "%zu %zu %zu %zu %d %g %g\n", 4 * e, 4 * e + 1, 4 * e + 2, 4 * e + 3, piece[e], own[piece[e]] / all, body.cells[e].part ? body.cells[e].part->past.flowed : 0); fclose(f);
}
