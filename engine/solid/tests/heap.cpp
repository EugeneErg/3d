// Гранит бросают снова и снова: не прибывает ли энергии у обломков и песка, цела ли масса, сколько чего осталось.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../yard.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const D speed = argc > 1 ? atof(argv[1]) : 10; const int rounds = argc > 2 ? atoi(argv[2]) : 4;
  static stiff::World world; static Yard yard(world);
  world.open({.96f, .6f, .7f}); world.gravity.add({.48f, -6.371e6f, .35f}, 3.982e14f);
  stiff::Stuff s; s.density = granite.density; s.friction = granite.rubs; s.bounce = .3f; world.addStuff(s); s.bounce = .1f; s.rolling = .3f; world.addStuff(s);
  for (int k = 0; k < 2; k++) yard.add(granite, 0, 1, {.12f, .04f, .04f}, {{k ? -.12f : .12f, .04f, 0}, .022f, .035f}, 77123 + 911 * k, k);
  auto energy = [&] { double e = 0; for (int i = 0; i < world.bodies; i++) if (const stiff::Body& b = world.body[i]; b.alive && !b.fixed) { const double m = 1 / b.inverseMass; e += m * (stiff::dot(b.v, b.v) / 2 + 9.81 * b.x.y); if (b.ball) e += .2 * m * b.radius * b.radius * stiff::dot(b.w, b.w); } return e; };
  for (int r = 0; r < rounds; r++) {
    for (int k = 0; k < 2; k++) { Place p; p.at = V{k ? .75f : .21f, k ? .33f : .31f, .35f} - V{k ? -.12f : .12f, .04f, 0}; yard.put(k, p, {k ? -speed : speed, 0, 0}); }
    const double start = energy(); double was = start, more = 0, fast = 0, low = 0;
    for (int f = 0; f < 120; f++) {
      const double until = yard.clock + 1 / 60.; const bool law_ = yard.busy;
      while (yard.clock < until) { int steps = 1 << 30; yard.go(until, steps); }
      const double now = energy(); if (!law_ && f > 0) more = std::max(more, now - was); was = now;
      for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && !world.body[i].fixed) fast = std::max(fast, double(stiff::length(world.body[i].v))), low = std::min(low, double(world.body[i].x.y));
    }
    int big = 0, balls = 0; for (int k = 0; k < yard.things; k++) big += yard.thing[k].alive; for (int i = 0; i < world.bodies; i++) balls += world.body[i].alive && world.body[i].ball;
    double top = 0; for (int i = 0; i < world.bodies; i++) if (world.body[i].alive && !world.body[i].fixed) top = std::max(top, double(stiff::length(world.body[i].v)));
    printf("бросок %d: Дж в начале %.0f, наибольшая прибавка за кадр %.1f, в конце %.1f; быстрее всех %.1f м/с, под полом %.0f мм, через 2 с ещё %.2f м/с; крупных %d, обломков %d, песчинок %d\n", r + 1, start, more, was, fast, low * 1e3, top, big, yard.parts(0) + yard.parts(1) - big, balls);
  }
}
