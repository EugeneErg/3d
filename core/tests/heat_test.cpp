#include "harness.hpp"
#include "substances.hpp"
using namespace matter;
using namespace test;

static double temperatureNear(TestWorld& w, int body, float x) {
  const Body& b = w.particles.body[body];
  double sum = 0; int n = 0;
  for (int i = b.begin; i < b.end; i++)
    if (std::fabs(w.particles.position[i].x - w.origin().x - x) < w.grid.spacing / 2) sum += w.particles.state[i].temperature, n++;
  return sum / n;
}
static void onlyHeat(TestWorld& w, double seconds) {
  HeatSolver(w.particles, w.grid, w.heat, w.material, 1).advance(float(seconds));
}

TEST(conduction, "a wave of temperature fades at the rate of Fourier's law") {
  auto w = vessel({1.2f, 0.3f, 0.3f}, 0.025f);
  Material m = substances::steel();
  int rod = w->addBox(w->addMaterial(m), {0.6f, 0.15f, 0.15f}, {0.5f, 0.1f, 0.1f}, {});
  const Body& b = w->particles.body[rod];
  auto wave = [&](int i) { return std::cos(3.14159 * (w->particles.position[i].x - w->origin().x - 0.1)); };
  for (int i = b.begin; i < b.end; i++) {
    State& s = w->particles.state[i];
    s.heat = m.heatCapacity * float(500 + 100 * wave(i));
    thermal::refresh(m, s);
  }
  double before = diagnostics::heatContent(*w), t = 5000;
  onlyHeat(*w, t);
  double a = 0;
  for (int i = b.begin; i < b.end; i++) a += (w->particles.state[i].temperature - 500) * wave(i) * 2 / (b.end - b.begin);
  double spread = m.conductivity / (m.density * m.heatCapacity);
  near("amplitude left of 100 K", a, 100 * std::exp(-spread * 9.8696 * t), 0.05);
  near("heat kept", diagnostics::heatContent(*w), before, 1e-4);
}

TEST(touching, "touching bodies share heat, none is lost") {
  auto w = vessel({1.2f, 0.3f, 0.3f}, 0.025f);
  Material hot = substances::steel(), cold = substances::steel();
  cold.heatCapacity = 920;
  int a = w->addBox(w->addMaterial(hot), {0.35f, 0.15f, 0.15f}, {0.25f, 0.1f, 0.1f}, {.temperature = 900});
  int b = w->addBox(w->addMaterial(cold), {0.85f, 0.15f, 0.15f}, {0.25f, 0.1f, 0.1f}, {.temperature = 300});
  double before = diagnostics::heatContent(*w);
  onlyHeat(*w, 60000);
  near("temperature of the hot one at the end, K", temperatureNear(*w, a, 0.35f), 500, 0.02);
  near("temperature of the cold one at the end, K", temperatureNear(*w, b, 0.85f), 500, 0.02);
  near("heat kept", diagnostics::heatContent(*w), before, 1e-4);
}

TEST(melting, "ice melts by as much as the heat allows, and freezes back") {
  auto w = vessel({0.8f, 0.3f, 0.3f}, 0.025f);
  Material ice = substances::ice(), plate = substances::steel();
  ice.conductivity = 50;  // only to make the test short
  int i = w->addBox(w->addMaterial(ice), {0.3f, 0.15f, 0.15f}, {0.1f, 0.1f, 0.1f}, {.temperature = 273});
  w->addBox(w->addMaterial(plate), {0.5f, 0.15f, 0.15f}, {0.1f, 0.1f, 0.1f}, {.temperature = 333});
  onlyHeat(*w, 40000);
  double stored = 0, all = 0;
  const Body& b = w->particles.body[i];
  for (int k = b.begin; k < b.end; k++)
    stored += (w->particles.state[k].heat - 273 * ice.heatCapacity) / ice.meltingHeat, all++;
  near("melting heat taken, share", stored / all, 7800.0 * 460 * 60 / (917 * 3.34e5), 0.05);
  for (int k = b.begin; k < b.end; k++) { State& s = w->particles.state[k]; s.heat = 260 * ice.heatCapacity; thermal::refresh(ice, s); }
  holds("melted share after cooling to 260 K", diagnostics::meltedShare(*w, i) == 0, diagnostics::meltedShare(*w, i));
}

TEST(hotGas, "hot gas pushes the cold one until pressures are equal") {
  auto w = vessel({0.8f, 0.2f, 0.2f}, 0.04f);
  int air = w->addMaterial(substances::air());
  int hot = w->addBox(air, {0.2f, 0.1f, 0.1f}, {0.2f, 0.1f, 0.1f}, {.temperature = 600});
  int cold = w->addBox(air, {0.6f, 0.1f, 0.1f}, {0.2f, 0.1f, 0.1f}, {.temperature = 300});
  // The border swings around its place until the gases mix, so the average over the first swings is compared.
  double share[2] = {};
  for (int k = 0; k < 120; k++) {
    run(*w, 0.005);
    for (int body : {hot, cold}) {
      const Body& b = w->particles.body[body];
      for (int i = b.begin; i < b.end; i++) share[body] += w->particles.state[i].volume;
    }
  }
  near("volume of hot gas / volume of cold gas", share[hot] / share[cold], 2, 0.1);
}
