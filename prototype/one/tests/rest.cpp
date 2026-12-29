// Покой: столб, склон, тяжёлое на лёгком, груды. Печатает рядом то, что должно быть. ./rest [сколько груд]
#include <cstdio>
#include <cstdlib>
#include "../world.h"
const D STEP = 1 / 240.;
bool fine = true; void say(const char* what, D got, D want, D off) { bool ok = std::fabs(got - want) <= off; fine &= ok; printf("%s %s: %.4g, должно %.4g ± %.2g\n", ok ? "  " : "НЕТ", what, got, want, off); }
void run(World& w, D time) { for (int i = (int)std::lround(time / STEP); i--;) w.step(STEP); }
D fastest(const World& w) { D f = 0; for (auto& k : w.u) f = std::max(f, len(k.speed)); return f; }
int main(int n, char** a) {
  const Matter &stone = matter("granite"), &steel = matter("steel");
  { World w; w.stand(stone, brickHull({1, .1, 1}), {0, -.1, 0}, {}, true); for (int i = 0; i < 10; i++) w.stand(stone, brickHull({.05, .05, .05}), {.002 * (i % 3), .05 + .1 * i, 0}); run(w, 4); say("столб из десяти: просел, мм", (.95 - w.u.back().at.y) * 1000, 0, .2); say("столб: скорость, мм/с", 1000 * fastest(w), 0, 5); }
  for (D slope : {.6, 1.}) { World w; Q t = turnBy({0, 0, std::atan(slope)}); M r = matrix(t); w.stand(stone, brickHull({20, .1, 1}), mul(r, V{0, -.1, 0}), t, true); w.stand(stone, brickHull({.05, .05, .05}), mul(r, V{0, .05, 0}), t); run(w, 1); D a = std::max(0., slope - stone.rubs) * std::cos(std::atan(slope)) * 9.81; say(slope < stone.rubs ? "пологий склон: сполз, м" : "крутой склон: съехал, м", len(w.u[1].at - mul(r, V{0, .05, 0})), a / 2, 1e-4 + a / 2 * .01); }
  { World w; w.stand(stone, brickHull({20, .1, 1}), {0, -.1, 0}, {}, true); w.stand(steel, {}, {0, .1, 0}, {}, false, .1); w.u[1].speed = {3, 0, 0}; run(w, 3); say("шар пустили юзом: катится, м/с", w.u[1].speed.x, 15 / 7., .01); say("шар катится: утонул, мм", (.1 - w.u[1].at.y) * 1000, 0, .05); }
  for (D half : {.05, .5}) { World w; w.stand(stone, brickHull({2, .1, 2}), {0, -.1, 0}, {}, true); for (V p : {V{-.04, .02, 0}, V{.04, .02, .03}, V{.04, .02, -.03}}) w.stand(stone, brickHull({.02, .02, .02}), p); w.stand(steel, brickHull({half, half, half}), {0, .04 + half, 0}); run(w, 2); say("груз на трёх кубиках по 170 г: просел, мм", (.04 + half - w.u[4].at.y) * 1000, 0, .1); }
  for (int pile = 0; pile < (n > 1 ? atoi(a[1]) : 8); pile++) { // те же груды, что в engine/tests/fall.ts
    World w; auto wall = [&](V h, V c) { w.stand(stone, brickHull(h), c, {}, true); }; wall({.6, .1, .6}, {0, -.1, 0}); wall({.05, .5, .5}, {.4, .5, 0}); wall({.05, .5, .5}, {-.4, .5, 0}); wall({.5, .5, .05}, {0, .5, .4}); wall({.5, .5, .05}, {0, .5, -.4});
    auto s = [&](int k, int n) { return std::fmod((k + pile * 40) * 0.754877666 * n, 1) * 2 - 1; }; for (int k = 0; k < 40; k++) w.stand(stone, brickHull({.03 + .03 * std::fabs(s(k, 1)), .03, .05}), {.2 * s(k, 1), .3 + .08 * k, .2 * s(k, 2)});
    D whole = w.count(STEP).all(), was = whole, grew = 0; std::vector<V> mid; for (int i = 0; i < 2880; i++) { w.step(STEP); D now = w.count(STEP).all(); grew += std::max(0., now - was); was = now; if (i == 2400) for (auto& k : w.u) mid.push_back(k.at); }
    D moved = 0; int out = 0; for (size_t i = 5; i < w.u.size(); i++) { V p = w.u[i].at; moved = std::max(moved, len(p - mid[i])); out += std::fabs(p.x) > .4 || std::fabs(p.z) > .4 || p.y < 0; }
    printf("груда %d\n", pile); say("  скорость, мм/с", 1000 * fastest(w), 0, 5); say("  сдвиг за 2 с, мм", 1000 * moved, 0, 1); say("  вылетело", out, 0, 0); say("  энергии из ничего, доля", grew / whole, 0, 1e-3);
  }
  puts(fine ? "всё сошлось" : "есть расхождения"); return !fine;
}
