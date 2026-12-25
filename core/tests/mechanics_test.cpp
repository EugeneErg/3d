// Laws that hold for any substance.
#include "harness.hpp"
#include "substances.hpp"
using namespace matter;
using namespace test;

TEST(freeFall, "free fall") {
  auto w = vessel({0.5f, 1.2f, 0.5f}, 0.04f);
  earth(*w);
  int ball = w->addBall(w->addMaterial(substances::stone()), {0.25f, 1.0f, 0.25f}, 0.1f, {});
  float y0 = diagnostics::centre(*w, ball).y;
  run(*w, 0.3);
  near("fallen distance, m", y0 - diagnostics::centre(*w, ball).y, 9.81 * 0.09 / 2, 0.01);
}

TEST(conservation, "collision in empty space keeps momentum") {
  auto w = vessel({1.2f, 1.2f, 1.2f}, 0.04f);
  w->vessel.closed = false;
  int m = w->addMaterial(substances::rubber());
  w->addBall(m, {0.4f, 0.55f, 0.6f}, 0.12f, {.velocity = {2, 0, 0}});
  w->addBall(m, {0.8f, 0.65f, 0.6f}, 0.12f, {.velocity = {-1, 0, 0}});
  Vec3 p0 = diagnostics::momentum(*w), l0 = diagnostics::angularMomentum(*w);
  double e0 = diagnostics::kineticEnergy(*w);
  run(*w, 0.25);
  Vec3 p1 = diagnostics::momentum(*w), l1 = diagnostics::angularMomentum(*w);
  near("momentum along the flight, kg m/s", p1.x, p0.x, 0.001);
  near("angular momentum, kg m2/s", l1.z, l0.z, 0.01);
  holds("energy did not grow, share left", diagnostics::kineticEnergy(*w) <= e0, diagnostics::kineticEnergy(*w) / e0);
}

TEST(gravityOfMasses, "two masses: gravity has no built-in down") {
  auto w = vessel({1.2f, 0.4f, 0.4f}, 0.04f);
  w->vessel.closed = false;
  w->gravity.add({-1, 0.32f, 0.32f}, 4);
  w->gravity.add({3, 0.32f, 0.32f}, 1);
  Vec3 g = w->gravity.at({1, 0.32f, 0.32f});
  near("pull between two masses, m/s2", g.x, -4.0 / 4 + 1.0 / 4, 1e-4);
}
