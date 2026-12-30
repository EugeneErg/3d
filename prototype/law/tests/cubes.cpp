// Четыре куба 10 см, один шар сверху: что с каждым стало, сошлась ли энергия.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../body.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const D speed = argc > 1 ? atof(argv[1]) : 20, grain = argc > 2 ? atof(argv[2]) : .025; const char* only = argc > 3 ? argv[3] : "gicr";
  struct { char key; const char* name; Matter m; } set[] = {{'g', "гранит", granite}, {'i', "железо 20 °C", iron}, {'c', "железо 1000 °C", at(iron, 1273)}, {'r', "резина", rubber}};
  setbuf(stdout, nullptr);
  for (auto& s : set) {
    bool on = false; for (const char* c = only; *c; c++) on |= *c == s.key;
    if (!on) continue;
    auto b = std::make_unique<Body>();
    b->open(s.m, {.05f, .05f, .05f}, grain, 77123);
    b->ball.radius = .05; b->ball.mass = 4.08; b->ball.x = {0, .1501, 0}; b->ball.v = {0, -speed, 0};
    const D was = b->energy(); D worst = 0, low = 1; long n = 0;
    const auto t = std::chrono::steady_clock::now();
    while (b->time < .04 && b->calm < .0005) { b->step(); n++; low = std::min(low, b->ball.x.y); if (n % 64 == 0) worst = std::max(worst, std::fabs(b->energy() - was)); if (!(b->ball.x.y < 9)) break; }
    D share; const int parts = b->pieces(share); D flowed = 0;
    for (int k = 0; k < b->blocks; k++) { flowed = std::max(flowed, b->block[k].in.flowed); }
    printf("%-15s блоков %d, точек %d+%d, шаг %.2f мкс, шагов %ld, %.1f с | %.1f мс: шар опускался на %.1f мм, отскок %.1f м/с; кусков %d, большой %.0f %%; утекло до %.2f; тепло %.0f, трещины %.1f, трение %.1f Дж из %.0f; энергия ушла на %.1f %%\n", s.name, b->blocks, b->spots, b->skins, b->dt * 1e6, n, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(), b->time * 1e3, (.15 - low) * 1e3, b->ball.v.y, parts, share * 100, flowed, b->heat, b->cracks, b->rubbed, was, 100 * worst / was);
  }
}
