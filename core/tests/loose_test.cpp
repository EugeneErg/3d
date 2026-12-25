#include "harness.hpp"
#include "substances.hpp"
using namespace matter;
using namespace test;

static double tallest(TestWorld& w, int body) {
  const Body& b = w.particles.body[body];
  std::vector<float> y;
  for (int i = b.begin; i < b.end; i++) y.push_back(w.particles.position[i].y - w.origin().y);
  std::sort(y.begin(), y.end());
  return y[size_t(0.98 * double(y.size()))];
}

TEST(sandPile, "sand slides, but keeps a slope") {
  auto w = vessel({1.2f, 0.5f, 0.2f}, 0.025f);
  earth(*w);
  int body = w->addBox(w->addMaterial(substances::sand()), {0.15f, 0.15f, 0.1f}, {0.15f, 0.15f, 0.1f}, {.broken = true});
  run(*w, 2);
  double peak = tallest(*w, body);
  holds("height of the pile, m (was 0.3, level is 0.075)", peak > 0.12 && peak < 0.29, peak);
}

TEST(boyle, "gas fills the vessel, pressure times volume is constant") {
  auto w = vessel({0.8f, 0.4f, 0.4f}, 0.04f);
  Material m = substances::air();
  int body = w->addBox(w->addMaterial(m), {0.2f, 0.2f, 0.2f}, {0.2f, 0.2f, 0.2f}, {});
  run(*w, 3);
  const Body& b = w->particles.body[body];
  double inverse = 0;
  for (int i = b.begin; i < b.end; i++) inverse += 1 / w->particles.state[i].volume;
  near("centre of gas, m", diagnostics::centre(*w, body).x, 0.4, 0.05);
  near("pressure after doubling the volume, share", inverse / (b.end - b.begin), 0.5, 0.1);
}
