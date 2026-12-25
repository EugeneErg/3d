// A world: matter, masses and a vessel. The public face of the core.
#pragma once
#include "solver.hpp"

namespace matter {

template <int MaxParticles, int MaxNodes, int MaxMaterials = 32>
class World {
 public:
  using ParticleStore = Particles<MaxParticles>;
  using GridStore = Grid<MaxNodes>;

  ParticleStore particles;
  GridStore grid;
  Gravity<> gravity;
  Vessel vessel;
  Material material[MaxMaterials];
  int materialCount = 0;

  // Interior of the vessel, metres; `spacing` is the size of a cell. Returns false if it does not fit.
  bool open(Vec3 interior, real spacing) {
    particles.clear();
    gravity.clear();
    materialCount = 0;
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

  // Fills the region where inside(p) is true, p measured from `centre`. Eight pieces per cell.
  template <class Shape>
  int addBody(int materialId, Vec3 centre, Vec3 half, Vec3 velocity, Shape&& inside) {
    if (particles.bodyCount >= 256) return -1;
    const Material& m = material[materialId];
    real s = grid.spacing / 2, volume = s * s * s;
    int begin = particles.count, n[3];
    for (int a = 0; a < 3; a++) n[a] = static_cast<int>(2 * half[a] / s + real(0.5));
    for (int i = 0; i < n[0]; i++)
      for (int j = 0; j < n[1]; j++)
        for (int k = 0; k < n[2]; k++) {
          Vec3 p = {(real(i) + real(0.5)) * s - real(n[0]) * s / 2, (real(j) + real(0.5)) * s - real(n[1]) * s / 2,
                    (real(k) + real(0.5)) * s - real(n[2]) * s / 2};
          if (inside(p) && !particles.add(origin() + centre + p, velocity, m.density * volume, volume, real(0.8) + real(0.4) * uniform())) {
            particles.count = begin;
            return -1;
          }
        }
    particles.body[particles.bodyCount] = {begin, particles.count, materialId};
    return particles.bodyCount++;
  }
  int addBox(int materialId, Vec3 centre, Vec3 half, Vec3 velocity) {
    return addBody(materialId, centre, half, velocity, [](Vec3) { return true; });
  }
  int addBall(int materialId, Vec3 centre, real radius, Vec3 velocity) {
    return addBody(materialId, centre, {radius, radius, radius}, velocity,
                   [radius](Vec3 p) { return dot(p, p) <= radius * radius; });
  }

  real advance(real time, int maxSteps) {
    Solver solver(particles, grid, gravity, vessel, material);
    real done = solver.advance(time, maxSteps);
    lastSteps = solver.steps;
    return done;
  }
  int lastSteps = 0;

 private:
  unsigned random = 77123;
  real uniform() {
    random ^= random << 13; random ^= random >> 17; random ^= random << 5;
    return static_cast<real>(random & 0xffffff) / 16777216;
  }
};

}  // namespace matter
