// Стальной шарик в стеклянную плитку: опыт ORNL/TM-2011/259. Шарик 12,7 мм, плитка 10,2 × 10,2 × 1,9 см лежит на полу.
// Сталь шарика – подшипниковая 52100, твёрдость около 7,5 ГПа, по памяти.
// Измерено: до 16 м/с цела, с 17 – первая трещина конусом, на 28 – конус насквозь; плитка не разваливается. ./tile скорость шаг имя
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../body.h"
int main(int n, char** a) {
  if (n < 4) return puts("./tile 17 .00475 имя"), 1; const D speed = atof(a[1]), h = atof(a[2]), R = .00635; const V size{.102, .019, .102}; const Matter& glass = matter("glass");
  World w; w.stand(matter("granite"), brickHull({.2, .1, .2}), {0, -.1, 0}, {}, true); Matter bearing = matter("steel"); bearing.dents = 7.5e9; w.stand(bearing, {}, {0, size.y + R + 2e-6, 0}, {}, false, R); w.u.back().speed = {0, -speed, 0}; Body body(w, glass, carve(size, h, false, 5), {0, size.y / 2 + 1e-6, 0}, {}, 5);
  const D dt = h / glass.sound(); D strongest = 0; for (D t = 0; t < 1e-4; t += dt) { w.step(dt, true, 1e-2); D f = 0; for (auto& c : w.contacts.all) if (c.one.who[0] == 1 && c.one.stiff) f += c.press; strongest = std::max(strongest, f); body.tear(dt); }
  D deep = 0, wide = 0, area = 0; int open = 0; for (auto& b : body.borders) if (b.seam || b.gone) open++, area += b.area, deep = std::max(deep, size.y / 2 - b.mid.y), wide = std::max(wide, std::hypot(b.mid.x, b.mid.z));
  auto piece = body.pieces(); std::vector<D> own(piece.size()); D all = 0; for (size_t e = 0; e < piece.size(); e++) own[piece[e]] += body.cells[e].volume, all += body.cells[e].volume; std::sort(own.rbegin(), own.rend());
  printf("%g м/с, частей %zu: сила до %.1f кН, порвано граней %d (%.1f см²), вглубь до %.0f %% толщины, вбок до %.0f мм; самый большой кусок %.0f %%, шарик после %.1f м/с\n", speed, piece.size(), strongest / 1e3, open, area * 1e4, 100 * deep / size.y, wide * 1e3, 100 * own[0] / all, w.u[1].speed.y);
}
