// Удар: счёт энергии и на что развалилось. ./blow вещество шаг ширина высота глубина скорость время имя [опыт высота]
// опыт: ball – стальной шар 33 кг в брус на полу, height – куда, доля высоты; drop – шар из вещества падает на гранитный пол.
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../body.h"
int main(int n, char** a) {
  if (n < 9) return puts("./blow granite .054 .216 .648 .216 11 .0015 имя [ball .55 | drop]"), 1;
  const Matter& m = matter(a[1]); const D h = atof(a[2]), speed = atof(a[6]), time = atof(a[7]), R = .1; const V size{atof(a[3]), atof(a[4]), atof(a[5])}; const std::string name = a[8]; const bool drop = n > 9 && std::string(a[9]) == "drop"; const D height = n > 10 ? atof(a[10]) : .55;
  World w; w.stand(matter("granite"), brickHull({2, .1, 2}), {0, -.1, 0}, {}, true); if (!drop) { w.stand(matter("steel"), {}, {0, height * size.y, -size.z / 2 - R - 1e-6}, {}, false, R); w.u.back().speed = {0, 0, speed}; }
  Body body(w, m, carve(size, h, drop, 5), {0, size.y / 2 + 1e-6, 0}, drop ? V{0, -speed, 0} : V{}, 5);
  const D dt = h / m.sound(), whole = w.count(dt, true).all(); D was = whole, worst = 0, looks = 0, rounds = 0, left = 0; int steps = 0; // звук за шаг проходит одну часть
  for (D t = 0; t < time; t += dt, steps++) { w.effort = {}; w.step(dt, true, 1e-2); looks += w.effort.looks; rounds += w.effort.rounds; left = std::max(left, w.effort.left); body.tear(dt); D now = w.count(dt, true).all() + body.spent() + body.lost + body.heat(); worst = std::max(worst, now - was); was = now; }
  auto l = w.count(dt, true); printf("%s %g м/с, части %.0f мм (%zu), шагов %d, за шаг поисков %.1f и кругов %.1f, осталось %.1e\n  Дж: ход %.1f, упругое %.1f, трение и смятие %.1f, трещины %.1f, зёрна забрали %.1f, течение %.1f; всего %.1f из %.1f, больше всего прибавилось за шаг %.3f\n", a[1], speed, h * 1000, body.cells.size(), steps, looks / steps, rounds / steps, left, l.moving, l.bent, l.rubbed, body.spent(), body.lost, body.heat(), was, whole, worst);
  auto piece = body.pieces(); std::vector<D> own(piece.size()); D all = 0, crumbs = 0, fast = 0; for (size_t e = 0; e < piece.size(); e++) own[piece[e]] += body.cells[e].volume, all += body.cells[e].volume, fast = std::max(fast, len(body.speed((int)e))); auto big = own; std::sort(big.rbegin(), big.rend()); for (D s : big) if (s < .005 * all) crumbs += s;
  printf("  куски, %%:"); for (int i = 0; i < 8 && big[i] >= .005 * all; i++) printf(" %.0f", 100 * big[i] / all); printf("; мелочь %.0f %%; быстрее всех %.1f м/с%s", 100 * crumbs / all, fast, drop ? "\n" : ""); if (!drop) printf("; шар %.1f м/с\n", w.u[w.shapes[1].who.who[0]].speed.z);
  FILE* f = fopen((name + ".off").c_str(), "w"); fprintf(f, "%zu %zu\n", 4 * piece.size(), piece.size()); for (size_t e = 0; e < piece.size(); e++) for (V q : body.drawn((int)e).corners) fprintf(f, "%g %g %g\n", q.x, q.y, q.z);
  for (size_t e = 0; e < piece.size(); e++) fprintf(f, "%zu %zu %zu %zu %d %g 0\n", 4 * e, 4 * e + 1, 4 * e + 2, 4 * e + 3, piece[e], own[piece[e]] / all); fclose(f);
}
