// Запись удара: от броска до покоя, всё в одном расчёте. ./film вещество шаг скорость сколько_секунд имя [высота удара, доля]
// имя.film: число точек, граней, кадров; времена; куски граней; грани; шар по кадрам; точки по кадрам (четверти миллиметра, int16).
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <map>
#include <string>
#include "../pace.h"
int main(int n, char** a) {
  if (n < 6) return puts("./film granite .054 11 1.2 имя [.55]"), 1;
  const Matter& m = matter(a[1]); const D h = atof(a[2]), speed = atof(a[3]), time = atof(a[4]), R = .1, height = n > 6 ? atof(a[6]) : .55; const V size{.216, .648, .216}; const std::string name = a[5];
  World w; w.stand(matter("granite"), brickHull({15, .1, 15}), {0, -.1, 0}, {}, true); w.stand(matter("steel"), {}, {0, height * size.y, -size.z / 2 - R - 1e-6}, {}, false, R); const int ball = (int)w.u.size() - 1; w.u[ball].speed = {0, 0, speed};
  Mesh mesh = carve(size, h, false, 5); Body body(w, m, mesh, {0, size.y / 2 + 1e-6, 0}, {}, 5); Pace pace(1 / 240., m, h, size.y); pace.wake();
  std::vector<std::vector<V>> film; std::vector<V> balls; std::vector<float> when; D t = 0, next = 0; int steps = 0; bool calm = false; clock_t began = clock();
  auto shoot = [&] { std::vector<V> f; for (int e = 0; e < (int)body.cells.size(); e++) for (V p : body.drawn(e).corners) f.push_back(p); film.push_back(f); balls.push_back(w.u[ball].at); when.push_back((float)t); };
  while (t < time) {
    if (t >= next) { shoot(); next = t < .004 ? t + .0002 : t + 1 / 30.; }
    D dt = pace.step(); w.effort = {}; w.step(dt, pace.fine(), 1e-2); t += dt; bool runs = body.tear(dt); pace.went(w, runs); steps++; if (!pace.fine() && !calm) { calm = true; if (body.broken()) body.whole(); }
    if (steps % 50 == 0) { auto l = w.count(dt, pace.fine()); D fast = 0; for (auto& u : w.u) if (!u.held) fast = std::max(fast, len(u.speed)); fprintf(stderr, "%.4f с, шаг %.1e, ход %.0f Дж, быстрее всех %.1f, касаний %zu, поисков %d, %.0f с счёта\n", t, dt, l.moving, fast, w.contacts.all.size(), w.effort.looks, (clock() - began) / (D)CLOCKS_PER_SEC); }
  }
  shoot(); auto piece = body.pieces(); std::map<std::array<int, 2>, int> known; std::vector<int> from; auto point = [&](int e, int k) { auto [i, fresh] = known.insert({{piece[e], mesh.cells[e][k]}, (int)from.size()}); if (fresh) from.push_back(4 * e + k); return i->second; };
  std::map<std::array<int, 4>, std::array<int, 3>> skin; for (int e = 0; e < (int)piece.size(); e++) for (auto& f : tetHull().faces) { std::array<int, 3> s{point(e, f[0]), point(e, f[1]), point(e, f[2])}; std::array<int, 4> key{piece[e], s[0], s[1], s[2]}; std::sort(key.begin() + 1, key.end()); if (!skin.erase(key)) skin[key] = s; }
  FILE* f = fopen((name + ".film").c_str(), "wb"); uint32_t head[3] = {(uint32_t)from.size(), (uint32_t)skin.size(), (uint32_t)film.size()}; fwrite(head, 4, 3, f); fwrite(when.data(), 4, when.size(), f); auto put = [&](uint16_t v) { fwrite(&v, 2, 1, f); }; auto place = [&](V p) { for (D v : {p.x, p.y, p.z}) put((uint16_t)(int16_t)std::lround(std::clamp(v * 4000, -32000., 32000.))); };
  for (auto& s : skin) put((uint16_t)s.first[0]); for (auto& s : skin) for (int k : s.second) put((uint16_t)k); for (V b : balls) place(b); for (auto& frame : film) for (int k : from) place(frame[k]); fclose(f);
  printf("%s: точек %u, граней %u, кадров %u, шагов %d, %.0f с счёта\n", a[1], head[0], head[1], head[2], steps, (clock() - began) / (D)CLOCKS_PER_SEC);
}
