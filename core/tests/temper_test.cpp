// One steel, no word "brittle" anywhere: what happens to it depends only on temperature and speed.
#include "harness.hpp"
#include "substances.hpp"
using namespace matter;
using namespace test;

TEST(functions, "exp and log without libm") {
  double worst = 0;
  for (double x = -20; x < 20; x += 0.013) worst = std::max(worst, std::fabs(matter::exp(float(x)) / std::exp(x) - 1));
  for (double x = 0.01; x < 1e5; x *= 1.07) worst = std::max(worst, std::fabs(matter::log(float(x)) - std::log(x)));
  holds("largest error", worst < 2e-4, worst);
}

// Pulls one piece of steel to 40 % longer as a testing machine does: the sides are free, so they carry no stress.
struct Pulled { double stress; bool torn; };
static Pulled pull(float temperature, float rate) {
  Material m = substances::steel();
  State s;
  thermal::begin(m, s, temperature, false);
  double top = 0;
  float dt = 1e-4f / rate, side = -rate / 2;
  for (int i = 0; i < 3400 && !s.broken; i++) {
    Sym3 t = AnyMatter::stress(m, s, Mat3{{{rate, 0, 0}, {0, side, 0}, {0, 0, side}}}, dt);
    if (s.broken) break;
    if (i > 500) top = std::max<double>(top, t.xx / s.volume);
    side = -rate / 2 - 0.2f * t.yy / (m.bulk * dt);
  }
  return {top, s.broken};
}
TEST(tension, "steel under tension follows Zerilli and Armstrong") {
  const double scale = 1.0 / 1650;
  near("flow stress at 293 K, slow, Pa", pull(293, 1).stress, (65e6 + 1033e6 * std::exp(-0.00698 * 293)) * scale, 0.02);
  near("flow stress at 293 K, 100 per second, Pa", pull(293, 100).stress,
       (65e6 + 1033e6 * std::exp(-0.00698 * 293 + 0.000415 * 293 * std::log(100.0))) * scale, 0.02);
  holds("warm steel flows (torn = 1)", !pull(293, 30).torn, pull(293, 30).torn);
  holds("frozen steel tears (torn = 1)", pull(77, 30).torn, pull(77, 30).torn);
}

// Charpy's test: a bar on two supports is struck in the middle.
struct Struck { double broken, sag; };
static Struck strike(float temperature) {
  auto w = vessel({1.2f, 1.0f, 0.4f}, 0.03f);
  earth(*w);
  Material m = substances::steel(), hard = substances::steel();
  hard.yield = hard.tensile = hard.melting = never;
  hard.conductivity = m.conductivity = 0;
  int support = w->addMaterial(hard);
  w->addBox(support, {0.21f, 0.15f, 0.2f}, {0.06f, 0.15f, 0.12f}, {.temperature = temperature});
  w->addBox(support, {0.99f, 0.15f, 0.2f}, {0.06f, 0.15f, 0.12f}, {.temperature = temperature});
  int bar = w->addBox(w->addMaterial(m), {0.6f, 0.36f, 0.2f}, {0.51f, 0.06f, 0.09f}, {.temperature = temperature});
  w->addBall(support, {0.6f, 0.53f, 0.2f}, 0.09f, {.velocity = {0, -4, 0}, .temperature = temperature});
  run(*w, 0.2);
  const Body& b = w->particles.body[bar];
  double middle = 0; int n = 0;
  for (int i = b.begin; i < b.end; i++)
    if (std::fabs(w->particles.position[i].x - w->origin().x - 0.6f) < 0.03f) middle += w->particles.position[i].y - w->origin().y, n++;
  return {diagnostics::brokenShare(*w, bar), 0.36 - middle / std::max(n, 1)};
}
TEST(charpy, "the same blow to the same steel: frost breaks it, warmth lets it bend, a furnace makes it run") {
  Struck frost = strike(77), warm = strike(293), furnace = strike(1900);
  holds("broken share at 77 K", frost.broken > 0.03, frost.broken);
  holds("broken share at 293 K", warm.broken < 0.005, warm.broken);
  holds("sag of the middle at 293 K, m", warm.sag > 0.01 && warm.sag < 0.25, warm.sag);
  holds("sag of the middle at 1900 K, m", furnace.sag > 0.28, furnace.sag);
}
