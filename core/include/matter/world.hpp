// A world: matter, masses and a vessel. The public face of the core.
#pragma once
#include "heat.hpp"
#include "internal_friction.hpp"
#include "solver.hpp"

namespace matter {

template <int MaxParticles, int MaxNodes, int MaxMaterials = 32>
class World {
 public:
  using ParticleStore = Particles<MaxParticles>;
  using GridStore = Grid<MaxNodes>;

  ParticleStore particles;
  GridStore grid;
  HeatGrid<MaxNodes> heat;
  Gravity<> gravity;
  Vessel vessel;
  Material material[MaxMaterials];
  int materialCount = 0;
  real heatPace = 1;  // how many times faster than in nature heat spreads: a block of ice melts for hours

  // Interior of the vessel, metres; `spacing` is the size of a cell. Returns false if it does not fit.
  bool open(Vec3 interior, real spacing) {
    particles.clear();
    gravity.clear();
    materialCount = 0;
    heatPace = 1;
    heatDebt = quiet = 0;
    asleep = false;
    random = 77123;
    int n[3];
    for (int a = 0; a < 3; a++) n[a] = static_cast<int>(interior[a] / spacing + real(0.5)) + 1 + 2 * Vessel::margin;
    return grid.resize(n[0], n[1], n[2], spacing);
  }
  Vec3 origin() const { return Vec3{1, 1, 1} * (Vessel::margin * grid.spacing); }

  int addMaterial(const Material& m) {
    if (materialCount >= MaxMaterials) return -1;
    material[materialCount] = m;
    return materialCount++;
  }

  // How a new body begins its life.
  struct Beginning {
    Vec3 velocity;
    real temperature = 293;
    bool broken = false;  // a heap of grains rather than one piece
  };

  // Fills the region where inside(p) is true, p measured from `centre`. Eight pieces per cell.
  template <class Shape>
  int addBody(int materialId, Vec3 centre, Vec3 half, Beginning start, Shape&& inside) {
    if (particles.bodyCount >= 256) return -1;
    const Material& m = material[materialId];
    real s = grid.spacing / 2, volume = s * s * s;
    int begin = particles.count, n[3];
    State state;
    thermal::begin(m, state, start.temperature, start.broken);
    for (int a = 0; a < 3; a++) n[a] = static_cast<int>(2 * half[a] / s + real(0.5));
    for (int i = 0; i < n[0]; i++)
      for (int j = 0; j < n[1]; j++)
        for (int k = 0; k < n[2]; k++) {
          Vec3 p = {(real(i) + real(0.5)) * s - real(n[0]) * s / 2, (real(j) + real(0.5)) * s - real(n[1]) * s / 2,
                    (real(k) + real(0.5)) * s - real(n[2]) * s / 2};
          if (!inside(p)) continue;
          state.flaw = real(0.8) + real(0.4) * uniform();
          if (!particles.add(origin() + centre + p, start.velocity, m.density * volume, volume, state)) {
            particles.count = begin;
            return -1;
          }
        }
    particles.body[particles.bodyCount] = {begin, particles.count, materialId, start.temperature};
    return particles.bodyCount++;
  }
  int addBox(int materialId, Vec3 centre, Vec3 half, Beginning start) {
    return addBody(materialId, centre, half, start, [](Vec3) { return true; });
  }
  int addBall(int materialId, Vec3 centre, real radius, Beginning start) {
    return addBody(materialId, centre, {radius, radius, radius}, start,
                   [radius](Vec3 p) { return dot(p, p) <= radius * radius; });
  }

  // Heat is slow, so it moves once per many steps of motion.
  real advance(real time, int maxSteps) {
    if (asleep && particles.bodyCount == sleepers) return time;  // rest is a finished answer until something new appears
    asleep = false;
    Solver solver(particles, grid, gravity, vessel, material);
    real done = 0;
    lastSteps = 0;
    while (time - done > real(1e-7) && lastSteps < maxSteps) {
      if (asleep) return time;
      real part = solver.advance(min(time - done, heatEvery - heatDebt), maxSteps - lastSteps);
      lastSteps += solver.steps;
      done += part;
      heatDebt += part;
      if (heatDebt < heatEvery - real(1e-6)) continue;
      calmVibrations(particles, material, heatDebt);
      rest(heatDebt);
      HeatSolver(particles, grid, heat, material, heatPace).advance(heatDebt);
      heatDebt = 0;
      measureHeat();
    }
    return done;
  }
  int lastSteps = 0;
  bool asleep = false;

 private:
  static constexpr real heatEvery = real(1.0 / 30);
  real heatDebt = 0, quiet = 0;
  int sleepers = 0;
  // Slow bodies are slowed more and more, then stop for good. Only for matter that has internal friction.
  void rest(real dt) {
    real sum = 0, mass = 0;
    for (int b = 0; b < particles.bodyCount; b++) if (material[particles.body[b].material].loss <= 0) return;
    for (int i = 0; i < particles.count; i++) sum += particles.mass[i] * dot(particles.velocity[i], particles.velocity[i]), mass += particles.mass[i];
    const real speed2 = mass > 0 ? sum / mass : real(0);
    quiet = speed2 < real(0.2 * 0.2) ? quiet + dt : max(0, quiet - 3 * dt);
    if (quiet <= 0) return;
    const real keep = exp(-dt * 10 * min(quiet, 1));
    for (int i = 0; i < particles.count; i++) particles.velocity[i] = particles.velocity[i] * keep, particles.gradient[i] = particles.gradient[i] * keep;
    if (quiet < 1 || speed2 > real(0.012 * 0.012)) return;
    asleep = true;
    sleepers = particles.bodyCount;
    for (int i = 0; i < particles.count; i++) particles.velocity[i] = {}, particles.gradient[i] = {};
  }
  void measureHeat() {
    for (int b = 0; b < particles.bodyCount; b++) {
      Body& body = particles.body[b];
      body.hottest = 0;
      for (int i = body.begin; i < body.end; i++) body.hottest = max(body.hottest, particles.state[i].temperature);
    }
  }
  unsigned random = 77123;
  real uniform() {
    random ^= random << 13; random ^= random >> 17; random ^= random << 5;
    return static_cast<real>(random & 0xffffff) / 16777216;
  }
};

}  // namespace matter
