// Куча: сверка с опытами. Обвал в лотке (Rousseau и др., 2022), обвал круглого столба (Lube и др., 2004), слой на наклоне, угол струйки, глубина ямы от шара (Uehara и др., 2003).
#include <initializer_list>
#include "../../../core/include/stiff/world.hpp"
#include <cmath>
#include <cstdio>
using namespace stiff;
static World w;
static const float g = 9.81f;
static Dune& bed(Vec3 size, float heaps, float slides, float d = .005f) { w.dune.open(0, size, heaps, 1600 / Dune::packed, d); w.dune.smooth = slides; return w.dune; }
static int calm(Dune& q, Vec3 pull = {0, -g, 0}) { q.restless = true; int f = 0; while (q.restless && f < 600) q.slide(1 / 60.f, pull), f++; return f; }
static float far(const Dune& q, float over) { int i = q.n[0] - 1; while (i > 0 && q.high[i + q.n[0] * (q.n[1] / 2)] < over) i--; return (i + 1) * q.d; }
static void slump(const char* name, float heaps, float slides) {
  Dune& q = bed({.9f, 1, .06f}, heaps, slides); q.pile({0, 0, 0}, {.9f, .02f, .06f}); q.pile({0, .02f, 0}, {.22f, .13f, .06f});
  const double was = q.volume(); const int f = calm(q); printf("обвал %s: доехал %.1f см, встал за %.2f с, сыпучего %.1e\n", name, (far(q, .0225f) - .22f) * 100, f / 60., fabs(q.volume() / was - 1));
}
static void column(const char* name, float a) {  // радиус 9 см
  const float r = .09f, wide = .9f; Dune& q = bed({wide, 1, wide}, .6f, .6f);
  for (int j = 0; j < q.n[1]; j++) for (int i = 0; i < q.n[0]; i++) { const float x = (i + .5f) * q.d - wide / 2, z = (j + .5f) * q.d - wide / 2; if (x * x + z * z < r * r) q.high[i + q.n[0] * j] = a * r; }
  calm(q); float top = 0; for (int e = 0; e < q.n[0] * q.n[1]; e++) top = std::fmax(top, q.high[e]); printf("столб %s: край %.2f, верх %.2f от радиуса\n", name, (far(q, .001f) - wide / 2) / r, top / r);
}
static void slab(const char* name, float heaps, float slides, float hold, float go) {  // слой 5 см на наклонённом полу: стоит на hold°, на go° едет, как брусок
  auto run = [&](float deg) {
    const float a = deg * 3.14159f / 180; Dune& q = bed({1.4f, 1, .2f}, heaps, slides); for (int e = 0; e < q.n[0] * q.n[1]; e++) q.floor[e] = (q.n[0] - e % q.n[0]) * q.d * std::tan(a); q.pile({.4f, 0, 0}, {.9f, .05f / std::cos(a), .2f});
    auto mid = [&] { double m = 0, s = 0; for (int e = 0; e < q.n[0] * q.n[1]; e++) m += q.high[e], s += q.high[e] * (e % q.n[0] + .5) * q.d; return s / m; }; const double was = mid();
    for (int f = 0; f < 24; f++) { q.restless = true; q.slide(1 / 60.f, {0, -g, 0}); } return (mid() - was) * 1e3; };
  const float a = go * 3.14159f / 180, mu = std::fmin(heaps, slides); const double stands = run(hold), runs = run(go); printf("слой %s: на %.0f° сполз на %.1f мм; на %.0f° за 0,4 с уехал на доли ожидаемого: %.2f\n", name, hold, stands, go, runs / (.08 * g * std::cos(a) * (std::sin(a) - mu * std::cos(a)) * 1e3));
}
static void pour() {
  Dune& q = bed({.5f, 1, .5f}, .7f, .3f); for (int f = 0; f < 600; f++) q.sow(.25f, .25f, .015f, 3.5e-4f / 60), q.slide(1 / 60.f, {0, -g, 0});
  const int m = q.n[0] / 2, s = int(.08f / q.d); const float along = q.high[m + 4 + q.n[0] * m] - q.high[m + 4 + s + q.n[0] * m]; printf("струйка: склон %.1f°\n", std::atan(along / (s * q.d)) * 57.2958);
}
static double ball(float across, float rho, float drop) {  // глубина к измеренной
  w.open({.4f, 2, .4f}); w.gravity.clear(); w.gravity.add({.2f, -6.371e6f, .2f}, g * 6.371e6f * 6.371e6f); Stuff p; p.friction = .5f; w.pane = w.addStuff(p); Stuff s; s.density = 1600; s.friction = .7f; const int k = w.addStuff(s);
  w.dune.open(k, w.size, .7f, 1600 / Dune::packed, .005f); w.dune.flies = false; w.dune.pile({0, 0, 0}, {.4f, .2f, .4f}); const double was = w.dune.volume();
  Stuff b; b.density = rho; b.friction = .4f; b.bounce = .3f; const int id = w.addBall(w.addStuff(b), {.2013f, .2f + across / 2 + .001f, .1987f}, across / 2, {0, -std::sqrt(2 * g * drop), 0});
  for (int f = 0; f < 360; f++) w.step(1 / 240.f);
  const double deep = .2 - (w.body[id].x.y - across / 2), known = .14 / .7 * std::sqrt(rho / 1600) * std::pow(across, 2 / 3.) * std::pow(drop + deep, 1 / 3.);
  printf("шар %.1f см, %4.0f кг/м³, с %.0f см: яма %.1f мм, по опытам %.1f; сыпучего %.1e; катится %.1e\n", across * 100, rho, drop * 100, deep * 1e3, known * 1e3, fabs(w.dune.volume() / was - 1), length(w.body[id].v)); return deep / known;
}
// Три шара в куче и струйка поверх: всё должно замереть по-настоящему, и песок никуда не деться.
static void crowd() {
  w.open({.9f, 2, .9f}); w.gravity.clear(); w.gravity.add({.45f, -6.371e6f, .45f}, g * 6.371e6f * 6.371e6f); Stuff p; p.friction = .5f; w.pane = w.addStuff(p); Stuff s; s.density = 1600; s.friction = .7f; const int k = w.addStuff(s);
  w.dune.open(k, w.size, .7f, 1600 / Dune::packed, .0075f); w.dune.smooth = .3f; w.dune.flies = false; w.dune.pile({.32f, 0, .32f}, {.58f, .24f, .58f}); auto live = [](int n) { int last = 0; for (int f = 0; f < n; f++) { w.step(1 / 60.f); if (w.dune.restless) last = f + 1; } return last / 60.; };
  live(150); const double was = w.dune.volume(); Stuff b; b.density = 7870; b.friction = .4f; b.bounce = .3f; const int steel = w.addStuff(b); b.density = 570; const int pine = w.addStuff(b);
  w.addBall(steel, {.55f, .45f, .45f}, .025f, {0, -3, 0}); live(60); w.addBall(steel, {.35f, .45f, .55f}, .04f, {0, -3, 0}); live(60); w.addBall(pine, {.5f, .45f, .62f}, .04f, {0, -3, 0}); live(60);
  for (int f = 0; f < 150; f++) w.dune.sow(.5f, .62f, .015f, 5.9e-6f), w.step(1 / 60.f);
  printf("шары и струйка: замерло через %.1f с, сыпучего %.1e\n", live(600), fabs(w.dune.volume() / (was + 150 * 5.9e-6) - 1));
}
// Узкий лоток закидали шарами: сыпучему негде встать рядом с ними, но выше, чем его поднимет удар, оно не бывает.
static void pelt() {
  w.open({.8f, 1, .06f}); w.gravity.clear(); w.gravity.add({.4f, -6.371e6f, .03f}, g * 6.371e6f * 6.371e6f); Stuff p; p.friction = .5f; w.pane = w.addStuff(p); Stuff s; s.density = 1600; s.friction = .7f; const int k = w.addStuff(s);
  w.dune.open(k, w.size, .7f, 1600 / Dune::packed, .005f); w.dune.smooth = .3f; w.dune.flies = false; w.dune.pile({0, 0, 0}, {.8f, .02f, .06f}); w.dune.pile({0, .02f, 0}, {.22f, .13f, .06f}); for (int f = 0; f < 60; f++) w.step(1 / 60.f);
  const double was = w.dune.volume(); Stuff b; b.density = 7870; b.friction = .4f; b.bounce = .3f; const int steel = w.addStuff(b); float top = 0;
  for (int n = 0; n < 40; n++) { w.addBall(steel, {.03f + .19f * ((n * 7) % 10) / 10, .5f, .025f + .01f * (n % 2)}, .02f, {0, -2, 0}); for (int f = 0; f < 15; f++) { w.step(1 / 60.f); for (int e = 0; e < w.dune.n[0] * w.dune.n[1]; e++) top = std::fmax(top, w.dune.surface(e)); } }
  int last = 0; for (int f = 0; f < 600; f++) { w.step(1 / 60.f); if (w.dune.restless) last = f + 1; } float ball = 0; for (int i = 0; i < w.bodies; i++) if (w.body[i].alive) ball = std::fmax(ball, w.body[i].x.y);
  printf("сорок шаров в лоток: выше всего сыпучее %.2f м, шары %.2f м, замерло через %.1f с, сыпучего %.1e\n", top, ball, last / 60., fabs(w.dune.volume() / was - 1));
}
// Ящик с песком повернули: тяга идёт под углом, потом вверх. Куча должна встать так же, как если бы повернули саму сцену, и ничего не потерять.
static void turned() {
  auto box = [&](Vec3 pull) { const float l = length(pull), far = 6.371e6f; w.gravity.clear(); w.gravity.add(Vec3{.25f, .2f, .25f} + pull * (far / l), l * far * far); };
  for (float deg : {45.f, 90.f, 135.f, 180.f}) {
    w.open({.5f, .4f, .5f}); box({0, -g, 0}); Stuff s; s.density = 1600; s.friction = .7f; w.sand(w.addStuff(s), .7f, .3f, 1600, .0075f, .0015f); w.dune.pile({.15f, 0, .15f}, {.35f, .12f, .35f}); for (int f = 0; f < 90; f++) w.step(1 / 60.f);
    auto all = [&] { double v = 0; w.heaps([&](Heap& h) { v += h.volume(); }); return v; }; const double was = all(); const float a = deg * 3.14159f / 180; const Vec3 down = {std::sin(a), -std::cos(a), 0}; box(down * g);
    int last = 0, land = 0; for (int f = 0; f < 600; f++) { w.step(1 / 60.f); bool on = false, air = false; w.heaps([&](Heap& h) { on |= h.restless || h.flying; air |= h.flying; }); if (on) last = f + 1; if (air) land = f + 1; }
    Vec3 mid = {0, 0, 0}; double m = 0; float steep = 0; w.heaps([&](Heap& h) { for (int e = 0; e < h.n[0] * h.n[1]; e++) if (!h.none[e] && h.high[e] > 0) { mid += h.lie.out({(e % h.n[0] + .5f) * h.d, h.floor[e] + h.high[e] / 2, (e / h.n[0] + .5f) * h.d}) * h.high[e]; m += h.high[e]; if (e % h.n[0] + 1 < h.n[0] && !h.none[e + 1] && h.high[e] > .01f && h.high[e + 1] > .01f) steep = std::fmax(steep, std::fabs(h.level(e + 1) - h.level(e)) / h.d); } });
    mid = mid * float(1 / m); printf("повернули на %3.0f°: упало за %.2f с, замерло через %.1f с, середина (%.2f, %.2f, %.2f), круче всего %.2f, песка %.1e\n", deg, land / 60., last / 60., mid.x, mid.y, mid.z, steep, fabs(all() / was - 1));
  }
}
// Полка с окошком 5 × 5 см, сверху песок: расход не зависит от высоты, снизу растёт куча, сверху остаётся воронка под углом трения.
static void glass(const char* name, float heaps, float coarse) {
  const float wide = .25f, base = .26f; w.open({wide, 1, wide}); w.gravity.clear(); w.gravity.add({.125f, -6.371e6f, .125f}, g * 6.371e6f * 6.371e6f); Stuff s; s.density = 1600; s.friction = heaps; const int k = w.addStuff(s);
  const float a = .1f, c = .15f; w.ground.add({0, base - .01f, 0}, {wide, base, a}); w.ground.add({0, base - .01f, c}, {wide, base, wide}); w.ground.add({0, base - .01f, a}, {a, base, c}); w.ground.add({c, base - .01f, a}, {wide, base, c});
  w.sand(k, heaps, .3f, 1600, .005f, coarse); Heap& up = w.shelf[0]; up.pile({0, 0, 0}, {wide, .16f, wide}); const double all = up.volume(); double was = all; float top = 0; printf("часы, %s, л/с по полсекунды:", name);
  for (int f = 1; f <= 1200; f++) { w.step(1 / 60.f); top = std::fmax(top, w.dune.high[25 + 50 * 25]); if (f % 30 == 0 && f <= 330) { const double v = up.volume(); printf(" %.2f", (was - v) * 2e3); was = v; } }
  const float lip = up.high[6 + 50 * 25], in = up.high[16 + 50 * 25]; printf("; осталось наверху %.0f %%, склон воронки %.0f°, внизу склон %.0f°, песка %.1e, едет %d\n", up.volume() / all * 100, std::atan((lip - in) / .05f) * 57.3, std::atan((w.dune.high[25 + 50 * 25] - w.dune.high[45 + 50 * 25]) / .1f) * 57.3, fabs((up.volume() + w.dune.volume() + w.fall.volume()) / all - 1), up.restless || w.dune.restless);
}
// Часы перевернули, когда половина уже внизу: всё сыплется обратно сквозь то же окошко.
static void upended() {
  const float wide = .25f, far = 6.371e6f; w.open({wide, .45f, wide}); auto pull = [&](float s) { w.gravity.clear(); w.gravity.add({.125f, .225f + s * far, .125f}, g * far * far); }; pull(-1); Stuff s; s.density = 1600; s.friction = .7f;
  const float a = .1f, c = .15f, y = .22f, t = .23f; w.ground.add({0, y, 0}, {wide, t, a}); w.ground.add({0, y, c}, {wide, t, wide}); w.ground.add({0, y, a}, {a, t, c}); w.ground.add({c, y, a}, {wide, t, c});
  w.sand(w.addStuff(s), .7f, .3f, 1600, .005f, .0015f); w.shelf[0].pile({0, 0, 0}, {wide, .1f, wide}); auto all = [&] { double v = w.fall.volume(); w.heaps([&](Heap& h) { v += h.volume(); }); return v; }; const double was = all(); for (int f = 0; f < 150; f++) w.step(1 / 60.f);
  const double down = w.dune.volume() / was; pull(1); for (int f = 0; f < 60; f++) w.step(1 / 60.f); const double one = w.shelf[0].volume(); for (int f = 0; f < 60; f++) w.step(1 / 60.f); const double two = w.shelf[0].volume(); for (int f = 0; f < 1200; f++) w.step(1 / 60.f); bool on = false; w.heaps([&](Heap& h) { on |= h.restless || h.flying; });
  printf("часы перевернули: было внизу %.0f %%, сыплется обратно %.2f л/с, осталось на полке %.0f %%, песка %.1e, едет %d\n", down * 100, (one - two) * 1e3, w.shelf[0].volume() / was * 100, fabs(all() / was - 1), on);
}
// Тяга к точке посреди ящика: песок собирается вокруг неё. По всем сторонам он на одном расстоянии (в пределах угла покоя), сама точка – в его середине.
static void gathered(const char* name, Vec3 room, Vec3 low, Vec3 high, int many) {
  w.open(room); w.gravity.clear(); w.gravity.add({room.x / 2, -6.371e6f, room.z / 2}, g * 6.371e6f * 6.371e6f); Stuff s; s.density = 1600; s.friction = .7f; w.sand(w.addStuff(s), .7f, .3f, 1600, .0075f, .0015f); w.dune.pile(low, high); for (int f = 0; f < 60; f++) w.step(1 / 60.f);
  const double was = w.dune.volume(), one = was / many; const float r = std::cbrt(3 * one / 12.566); w.gravity.clear(); for (int k = 0; k < many; k++) w.gravity.add({room.x * (many == 1 ? .5f : .25f + .5f * k), room.y / 2, room.z / 2}, g * r * r, r);
  int last = 0; for (int f = 0; f < 900; f++) { w.step(1 / 60.f); bool on = w.flight[0].on || w.flight[1].on; for (Orb& o : w.orb) on |= o.on && o.restless; if (on) last = f + 1; }
  double all = 0; for (Orb& o : w.orb) if (o.on) { all += o.volume(); Vec3 mid; double m = 0; float lo = 9, hi = 0; for (int e = 0; e < Orb::cells; e++) { const double v = o.room(e, o.bed[e], o.high[e]); mid += Orb::net.way[e] * float(v * .75 * o.high[e]); m += v; if (o.roof[e] > 1.5f * r) lo = std::fmin(lo, o.high[e]), hi = std::fmax(hi, o.high[e]); }
    printf("к точке, %s: шар был бы %.3f м, вышло от %.3f до %.3f, середина сбоку на %.4f м\n", name, r, lo, hi, length(mid * float(1 / m))); }
  printf("к точке, %s: замерло через %.1f с, песка %.1e\n", name, last / 60., fabs(all / was - 1));
  Stuff b; b.density = 7870; b.friction = .4f; b.bounce = .3f; const Vec3 c = w.orb[0].middle; const int id = w.addBall(w.addStuff(b), c + Vec3{0, room.y * .4f, 0}, .02f, {0, -2, 0}); for (int f = 0; f < 600; f++) w.step(1 / 60.f); printf("  шар бросили: лежит в %.3f м от точки, катится %.1e, песка %.1e\n", length(w.body[id].x - c), length(w.body[id].v), fabs((w.orb[0].volume() + w.orb[1].volume()) / was - 1));
}
// Тягу переключили на точку: песок летит, а не перескакивает. Держать его в воздухе нечему, кроме самой тяги, – значит, середина всего песка не меняет скорость быстрее, чем тянет самая сильная тяга.
static void flown() {
  const Vec3 room = {.8f, .3f, .06f}, mid = room * .5f; w.open(room); w.gravity.clear(); w.gravity.add({mid.x, -6.371e6f, mid.z}, g * 6.371e6f * 6.371e6f); Stuff s; s.density = 1600; s.friction = .44f; w.sand(w.addStuff(s), .44f, .23f, 1600, .0075f, .003f);
  w.dune.pile({0, 0, 0}, {.8f, .03f, .06f}); w.dune.pile({0, .03f, 0}, {.13f, .15f, .06f}); for (int f = 0; f < 120; f++) w.step(1 / 60.f); const float r = std::cbrt(3 * float(w.dune.volume()) / 12.566f); w.gravity.clear(); w.gravity.add(mid, g * r * r, r);
  double was[3] = {}, step[3] = {}, worst = 0; int when = 0; for (int f = 0; f < 120; f++) {
    w.step(1 / 60.f); double c[3] = {}, m = 0; auto q = [&](Vec3 x, float v) { for (int a = 0; a < 3; a++) c[a] += double(x[a]) * v; m += v; }; w.flight[0].each(q); World::scatter(w.orb[0], q); double jerk = 0; for (int a = 0; a < 3; a++) { c[a] /= m; const double now = c[a] - was[a]; if (f > 2) jerk += (now - step[a]) * (now - step[a]); step[a] = now; was[a] = c[a]; }
    jerk = std::sqrt(jerk) * 3600 / g; if (jerk > worst) worst = jerk, when = f; }
  printf("летит к точке: середина разгоняется не быстрее тяги, раз: %.2f (кадр %d)\n", worst, when);
}
// Часы при тяге к точке под полкой: верхний песок ложится на полку, из-за неё не уходит и сквозь неё не висит.
static void shelved() {
  const float wide = .25f; w.open({wide, .47f, wide}); w.gravity.clear(); w.gravity.add({.125f, -6.371e6f, .125f}, g * 6.371e6f * 6.371e6f); Stuff s; s.density = 1600; s.friction = .7f;
  const float a = .11f, c = .14f, y = .25f, t = .26f; w.ground.add({0, y, 0}, {wide, t, a}); w.ground.add({0, y, c}, {wide, t, wide}); w.ground.add({0, y, a}, {a, t, c}); w.ground.add({c, y, a}, {wide, t, c});
  w.sand(w.addStuff(s), .7f, .3f, 1600, .005f, .0015f); w.shelf[0].pile({0, 0, 0}, {wide, .16f, wide}); w.step(1 / 60.f); const double was = w.shelf[0].volume() + w.dune.volume() + w.fall.volume(); const float r = std::cbrt(3 * was / 12.566);
  w.gravity.clear(); w.gravity.add({.125f, .235f, .125f}, g * r * r, r); int last = 0; for (int f = 0; f < 900; f++) { w.step(1 / 60.f); if (w.orb[0].restless || w.flight[0].on) last = f + 1; }
  const Orb& o = w.orb[0]; double up = 0, gap = 0; for (int e = 0; e < Orb::cells; e++) { const float high = Orb::net.way[e].y; if (high <= 0) continue; const double v = o.room(e, o.bed[e], o.high[e]); if (o.middle.y + high * o.high[e] > t) up += v; if (v > 0 && o.bed[e] > 0) gap = std::fmax(gap, fabs(o.middle.y + high * o.bed[e] - t)); }
  printf("часы к точке: над полкой %.0f %% песка, от полки до песка %.4f м, замерло через %.1f с, песка %.1e\n", up / was * 100, gap, last / 60., fabs((o.volume() + w.fall.volume()) / was - 1));
}
// Сыплем на середину платформы. Пока куча на ней не дошла до края, вниз не падает ничего; потом – всё, что сыплется. Куча на ней – пирамида под углом откоса, а вниз песок падает у края, не под платформой и не в её середине.
static void tower() {
  const float wide = .6f, far = 6.371e6f, half = .0825f, y = .27f, c = wide / 2; w.open({wide, .5f, wide}); w.gravity.clear(); w.gravity.add({c, -far, c}, g * far * far); Stuff s; s.density = 1600; s.friction = .7f;
  w.ground.add({c - half, y, c - half}, {c + half, y + .01f, c + half}); w.sand(w.addStuff(s), .7f, .3f, 1600, .0075f, .0015f); const float flow = 3.5e-4f; double poured = 0, before = 0, late = 0; float first = 0, out = 0;
  for (int f = 0; f < 1200; f++) { const bool on = f < 900; if (on) w.fall.leave(-1, c, .44f, c, .5f, flow / 60, 1 / 60.f, w.dune.lie), poured += flow / 60; w.step(1 / 60.f); const double down = w.dune.volume(); if (!first && down > 1e-6) first = f / 60.f; if (f == 600) before = down; if (f == 840) late = down;
    for (const Fall::Stream& q : w.fall.stream) if (q.source > 0) for (int k = 0; k < q.many; k++) { const Fall::Portion& p = Fall::at(q, k); out = std::fmax(out, std::fmax(0.f, half - std::fmax(fabs(p.x - c), fabs(p.z - c)))); } }
  const Heap& up = w.shelf[0]; const int i = int(c / up.d), in = i - int(half * .25f / up.d), to = i - int(half * .8f / up.d); float ring = 0, most = 0; for (int k = 0; k < w.dune.n[0]; k++) { const float h = w.dune.high[k + w.dune.n[0] * i]; if (h > most) most = h, ring = fabs((k + .5f) * w.dune.d - c); }
  printf("платформа: перелилось с %.1f с, на ней %.2f от пирамиды, склон %.0f°, вниз %.3f от струи, глубже края %.3f м, гребень внизу в %.3f м от середины, песка %.1e, едет %d\n", first, up.volume() / (4. / 3 * half * half * half * .7), std::atan((up.high[in + up.n[0] * i] - up.high[to + up.n[0] * i]) / ((in - to) * up.d)) * 57.3, (late - before) / (flow * 4), out, ring, fabs((up.volume() + w.dune.volume() + w.fall.volume()) / poured - 1), up.restless || w.dune.restless);
}
int main(int many, char**) {
  tower();
  gathered("куча", {.9f, .42f, .9f}, {.32f, 0, .32f}, {.58f, .18f, .58f}, 1); gathered("две точки", {.9f, .42f, .9f}, {.32f, 0, .32f}, {.58f, .18f, .58f}, 2); gathered("лоток", {.8f, .3f, .06f}, {0, 0, 0}, {.3f, .13f, .06f}, 1); shelved(); flown(); if (many > 1) return 0;
  upended();
  turned();
  pelt();
  glass("песок", .7f, .0015f); glass("шарики", .44f, .003f);
  crowd();
  slump("шариков", .44f, .23f); slump("щебня", .84f, .3f); column("0,9", .9f); column("2,2", 2.2f);
  slab("на стекле", .7f, .3f, 13, 25); slab("на шершавом", .7f, .7f, 30, 42); pour();
  double low = 9, high = 0; for (float d : {.025f, .05f}) for (float rho : {700.f, 2500.f, 7870.f}) for (float h : {.05f, .2f, .8f}) { const double q = ball(d, rho, h); low = std::fmin(low, q); high = std::fmax(high, q); }
  printf("ямы к измеренным: от %.2f до %.2f\n", low, high);
}
