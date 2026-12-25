// Moves heat through matter and across touching bodies: conduction on the same grid that moves momentum.
// Knows nothing about forces. Works at its own, much longer step.
#pragma once
#include "grid.hpp"
#include "laws/thermal.hpp"
#include "particles.hpp"

namespace matter {

template <int MaxNodes>
struct HeatGrid {
  real capacity[MaxNodes], content[MaxNodes], gain[MaxNodes];
};

template <class Particles, class Grid, class Nodes>
class HeatSolver {
 public:
  HeatSolver(Particles& p, Grid& g, Nodes& nodes, const Material* materials, real pace)
      : particles(p), grid(g), nodes(nodes), materials(materials), pace(pace) {}

  // Explicit conduction is stable while heat crosses less than a cell per step.
  real stableStep() const {
    real fastest = 0;
    for (int b = 0; b < particles.bodyCount; b++) {
      const Material& m = materials[particles.body[b].material];
      fastest = max(fastest, m.conductivity / (m.density * m.heatCapacity));
    }
    return fastest > 0 ? grid.spacing * grid.spacing / (12 * fastest * pace) : real(never);
  }

  void advance(real time) {
    int n = 1 + static_cast<int>(min(time / stableStep(), 1000));
    for (int i = 0; i < n; i++) step(time / real(n) * pace);
  }

 private:
  void step(real dt) {
    const int total = grid.size[0] * grid.size[1] * grid.size[2];
    for (int i = 0; i < total; i++) nodes.capacity[i] = nodes.content[i] = 0;
    const real inv = 1 / grid.spacing;
    each([&](const Material& m, int p) {
      Stencil s(particles.position[p], inv);
      real c = particles.mass[p] * m.heatCapacity, q = c * particles.state[p].temperature;
      nodesOf(s, [&](int node, real w, Vec3) { nodes.capacity[node] += c * w; nodes.content[node] += q * w; });
    });
    for (int i = 0; i < total; i++) nodes.gain[i] = 0;
    // Fourier's law; the weights sum to one, so what leaves one node enters another.
    each([&](const Material& m, int p) {
      Stencil s(particles.position[p], inv);
      real c = particles.mass[p] * m.heatCapacity, around = 0;
      Vec3 slope;
      nodesOf(s, [&](int node, real w, Vec3 d) {
        real t = nodes.content[node] / nodes.capacity[node];
        around += t * w;
        slope += d * (t * w);
      });
      real flow = particles.volume[p] * m.conductivity * dt * 16 * inv * inv;  // (4/h^2)^2 * h^2: d is in cells
      // Differences finer than a cell are invisible to the grid, so the piece trades them with its nodes.
      State& state = particles.state[p];
      real share = min(1, 12 * m.conductivity * dt * inv * inv / (m.density * m.heatCapacity));
      real extra = share * c * (state.temperature - around);
      state.heat -= extra / particles.mass[p];
      nodesOf(s, [&](int node, real w, Vec3 d) { nodes.gain[node] += w * (extra - flow * dot(slope, d)); });
    });
    each([&](const Material& m, int p) {
      Stencil s(particles.position[p], inv);
      real rise = 0;
      nodesOf(s, [&](int node, real w, Vec3) { rise += w * nodes.gain[node] / nodes.capacity[node]; });
      State& state = particles.state[p];
      state.heat += rise * m.heatCapacity;
      thermal::refresh(m, state);
    });
  }

  template <class F>
  void each(F&& f) {
    for (int b = 0; b < particles.bodyCount; b++) {
      const Body& body = particles.body[b];
      for (int p = body.begin; p < body.end; p++) f(materials[body.material], p);
    }
  }
  template <class F>
  void nodesOf(const Stencil& s, F&& f) {
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) {
        int first = grid.index(s.base[0] + i, s.base[1] + j, s.base[2]);
        real w = s.weight[0][i] * s.weight[1][j];
        for (int k = 0; k < 3; k++)
          f(first + k, w * s.weight[2][k], Vec3{real(i) - s.offset.x, real(j) - s.offset.y, real(k) - s.offset.z});
      }
  }

  Particles& particles;
  Grid& grid;
  Nodes& nodes;
  const Material* materials;
  real pace;
};

}  // namespace matter
