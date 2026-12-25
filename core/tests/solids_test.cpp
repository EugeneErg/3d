#include "harness.hpp"
#include "substances.hpp"
using namespace matter;
using namespace test;

TEST(rodVibration, "rubber rod rings at its own pitch") {
  auto w = vessel({1.4f, 0.4f, 0.4f}, 0.025f);
  w->vessel.closed = false;
  Material m = substances::rubber();
  const float length = 1.0f;
  int rod = w->addBox(w->addMaterial(m), {0.7f, 0.2f, 0.2f}, {length / 2, 0.075f, 0.075f}, {});
  const Body& b = w->particles.body[rod];
  float middle = w->origin().x + 0.7f;
  for (int i = b.begin; i < b.end; i++)
    w->particles.velocity[i].x = 0.05f * std::sin(3.14159f * (w->particles.position[i].x - middle) / length);
  // projection on the first mode crosses zero every half period
  double young = 9.0 * m.bulk * m.shear / (3 * m.bulk + m.shear), speed = std::sqrt(young / m.density);
  double crossing[3] = {}, previous = 1, t = 0;
  int found = 0;
  while (found < 3 && t < 2) {
    run(*w, 1e-3); t += 1e-3;
    double a = 0;
    for (int i = b.begin; i < b.end; i++)
      a += w->particles.velocity[i].x * std::sin(3.14159 * (w->particles.position[i].x - middle) / length);
    if (a * previous < 0) crossing[found++] = t;
    previous = a;
  }
  near("period of vibration, s", crossing[2] - crossing[0], 2 * length / speed, 0.05);
}

static double heightAfterPress(Material m) {
  auto w = vessel({0.6f, 1.2f, 0.6f}, 0.03f);
  earth(*w);
  int body = w->addBox(w->addMaterial(m), {0.3f, 0.12f, 0.3f}, {0.06f, 0.12f, 0.06f}, {});
  Material heavy = substances::stone();
  heavy.density = 20000; heavy.tensile = 1e9f; heavy.bulk = 8e6f; heavy.shear = 5e6f;
  w->addBox(w->addMaterial(heavy), {0.3f, 0.36f, 0.3f}, {0.12f, 0.09f, 0.12f}, {.velocity = {0, -1.5f, 0}});
  run(*w, 0.35);
  w->particles.removeLastBody();  // the load is taken away
  run(*w, 0.35);
  const Body& b = w->particles.body[body];
  float lo = 1e9f, hi = -1e9f;
  for (int i = b.begin; i < b.end; i++) { lo = std::min(lo, w->particles.position[i].y); hi = std::max(hi, w->particles.position[i].y); }
  return (hi - lo + 0.015) / 0.24;
}
TEST(memoryOfShape, "rubber springs back, metal stays dented") {
  Material soft = substances::steel();
  soft.density = 2700; soft.bulk = 1.5e6f; soft.shear = 6e5f; soft.yield = 6e3f; soft.thermalYield = 0;
  double rubber = heightAfterPress(substances::rubber()), metal = heightAfterPress(soft);
  holds("rubber height after press, share", rubber > 0.93, rubber);
  holds("metal height after press, share", metal < 0.9, metal);
}

static double brokenAfterDrop(float height) {
  auto w = vessel({0.9f, 1.8f, 0.9f}, 0.03f);
  earth(*w);
  int body = w->addBox(w->addMaterial(substances::stone()), {0.45f, 0.12f + height, 0.45f}, {0.18f, 0.09f, 0.18f}, {});
  run(*w, std::sqrt(2 * height / 9.81) + 0.15);
  return diagnostics::brokenShare(*w, body);
}
TEST(fracture, "stone breaks only when hit hard enough") {
  // An impact at speed v loads stone up to density * sound * v, so it breaks near v = strength / (density * sound).
  Material m = substances::stone();
  double critical = m.tensile * 0.8 / (m.density * soundSpeed(m)), safe = critical * critical / (2 * 9.81);
  double low = brokenAfterDrop(float(safe / 2)), high = brokenAfterDrop(1.5f);
  holds("broken share, dropped from half the safe height", low < 0.02, low);
  holds("broken share, dropped from 1.5 m", high > 0.05, high);
}
