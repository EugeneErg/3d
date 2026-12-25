// Moves matter: MLS-MPM (Hu et al., 2018) with APIC transfers (Jiang et al., 2015).
// Knows nothing about particular substances: it only asks a law for stress.
#pragma once
#include "gravity.hpp"
#include "grid.hpp"
#include "laws/registry.hpp"
#include "particles.hpp"
#include "vessel.hpp"

namespace matter {

template <class Particles, class Grid, class Gravity, class Laws = AllLaws>
class Solver {
 public:
  Solver(Particles& p, Grid& g, const Gravity& gravity, const Vessel& vessel, const Material* materials)
      : particles(p), grid(g), gravity(gravity), vessel(vessel), materials(materials) {}

  // Largest step at which neither sound nor matter crosses too much of a cell.
  real stableStep() const {
    real sound = 0, speed2 = 0;
    for (int b = 0; b < particles.bodyCount; b++)
      sound = max(sound, soundSpeed(materials[particles.body[b].material]));
    for (int i = 0; i < particles.count; i++) speed2 = max(speed2, dot(particles.velocity[i], particles.velocity[i]));
    return courant * grid.spacing / (sound + sqrt(speed2) + real(1e-6));
  }

  // Advances by exactly `time`, or by as much as `maxSteps` allow. Returns the time actually passed.
  real advance(real time, int maxSteps) {
    real done = 0;
    for (steps = 0; steps < maxSteps && time - done > real(1e-7); steps++) {
      real dt = min(stableStep(), time - done);
      step(dt);
      done += dt;
    }
    return done;
  }

  void step(real dt) {
    grid.clear();
    for (int b = 0; b < particles.bodyCount; b++) {
      const Body& body = particles.body[b];
      Laws::visit(materials[body.material].law, [&](auto law) { scatter<decltype(law)>(body, dt); });
    }
    moveNodes(dt);
    gather(dt);
  }

  int steps = 0;
  real courant = real(0.6);

 private:
  // Matter -> grid: momentum and internal forces.
  template <class Law>
  void scatter(const Body& body, real dt) {
    const Material& m = materials[body.material];
    const real inv = 1 / grid.spacing, k = -4 * inv * inv * dt;
    for (int p = body.begin; p < body.end; p++) {
      Sym3 stress = Law::stress(m, particles.state[p], particles.gradient[p], dt);
      Mat3 affine = particles.gradient[p] * particles.mass[p] + (stress * (k * particles.volume[p])).full();
      Stencil s(particles.position[p], inv);
      Vec3 momentum = particles.velocity[p] * particles.mass[p] - affine * (s.offset * grid.spacing);
      Float4 origin = {momentum.x, momentum.y, momentum.z, particles.mass[p]}, along[3];
      for (int a = 0; a < 3; a++) {
        Vec3 c = affine.column[a] * grid.spacing;
        along[a] = Float4{c.x, c.y, c.z, 0};
      }
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
          Float4* node = grid.reach(s.base[0] + i, s.base[1] + j) + s.base[2];
          Float4 row = origin + along[0] * real(i) + along[1] * real(j);
          real w = s.weight[0][i] * s.weight[1][j];
          node[0] += row * (w * s.weight[2][0]);
          node[1] += (row + along[2]) * (w * s.weight[2][1]);
          node[2] += (row + along[2] * real(2)) * (w * s.weight[2][2]);
        }
      if (m.grip > 0 && vessel.touches(s.base, grid.size)) scatterGrip(s, particles.mass[p] * m.grip);
    }
  }

  void scatterGrip(const Stencil& s, real grip) {
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++)
        for (int k = 0; k < 3; k++)
          grid.grip[grid.index(s.base[0] + i, s.base[1] + j, s.base[2] + k)] +=
              grip * s.weight[0][i] * s.weight[1][j] * s.weight[2][k];
  }

  // Momentum -> velocity, gravity, walls.
  void moveNodes(real dt) {
    int at[3];
    for (int l = 0; l < grid.lineCount; l++) {
      at[0] = grid.line[l] / grid.size[1];
      at[1] = grid.line[l] % grid.size[1];
      for (at[2] = 0; at[2] < grid.size[2]; at[2]++) {
        int index = grid.index(at[0], at[1], at[2]);
        Float4& n = grid.node[index];
        if (n[3] <= 0) continue;
        Vec3 v = Vec3{n[0], n[1], n[2]} * (1 / n[3]);
        v += gravity.at(Vec3{real(at[0]), real(at[1]), real(at[2])} * grid.spacing) * dt;
        v = vessel.constrain(v, at, grid.size, grid.grip[index] / n[3]);
        n = Float4{v.x, v.y, v.z, n[3]};
      }
    }
  }

  // Grid -> matter: new velocity, its gradient, new place.
  void gather(real dt) {
    const real inv = 1 / grid.spacing, cell = grid.spacing * grid.spacing * grid.spacing;
    for (int p = 0; p < particles.count; p++) {
      Stencil s(particles.position[p], inv);
      Float4 velocity{}, dx{}, dy{}, dz{};
      real mass = 0;
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
          const Float4* node = grid.node + grid.index(s.base[0] + i, s.base[1] + j, s.base[2]);
          real w = s.weight[0][i] * s.weight[1][j];
          Float4 a = node[0] * (w * s.weight[2][0]), b = node[1] * (w * s.weight[2][1]), c = node[2] * (w * s.weight[2][2]);
          Float4 sum = a + b + c;
          mass += w * (node[0][3] * s.weight[2][0] + node[1][3] * s.weight[2][1] + node[2][3] * s.weight[2][2]);
          velocity += sum;
          dx += sum * (real(i) - s.offset.x);
          dy += sum * (real(j) - s.offset.y);
          dz += a * (0 - s.offset.z) + b * (1 - s.offset.z) + c * (2 - s.offset.z);
        }
      Vec3 v = {velocity[0], velocity[1], velocity[2]};
      particles.velocity[p] = v;
      // room for the piece = its own density when undisturbed / density of matter around it
      particles.state[p].room = particles.mass[p] / particles.volume[p] * cell * spaceInside(s) / mass;
      particles.gradient[p] = Mat3{{{dx[0], dx[1], dx[2]}, {dy[0], dy[1], dy[2]}, {dz[0], dz[1], dz[2]}}} * (4 * inv);
      Vec3 x = particles.position[p] + v * dt;
      for (int a = 0; a < 3; a++) x[a] = clamp(x[a], 2 * grid.spacing, (real(grid.size[a]) - 3) * grid.spacing);
      particles.position[p] = x;
    }
  }

  real spaceInside(const Stencil& s) const {
    real share = 1;
    for (int a = 0; a < 3; a++) {
      real sum = 0;
      for (int i = 0; i < 3; i++) sum += s.weight[a][i] * vessel.inside(s.base[a] + i, grid.size[a]);
      share *= sum;
    }
    return share;
  }

  Particles& particles;
  Grid& grid;
  const Gravity& gravity;
  const Vessel& vessel;
  const Material* materials;
};

}  // namespace matter
