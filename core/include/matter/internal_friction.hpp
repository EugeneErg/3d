// Vibrations die out inside any real body. Each piece is drawn to the motion the body would have if it were rigid,
// so the body's momentum and spin stay exactly as they were.
#pragma once
#include "particles.hpp"

namespace matter {

template <class Particles>
void calmVibrations(Particles& p, const Material* materials, real time) {
  for (int b = 0; b < p.bodyCount; b++) {
    const Body& body = p.body[b];
    real loss = materials[body.material].loss;
    if (loss <= 0) continue;
    bool whole = true;  // parts that flew apart are no longer one body
    for (int i = body.begin; i < body.end && whole; i++) whole = p.state[i].phase == Phase::solid && !p.state[i].broken;
    if (!whole) continue;
    real mass = 0;
    Vec3 centre, drift, spin;
    for (int i = body.begin; i < body.end; i++) mass += p.mass[i], centre += p.position[i] * p.mass[i], drift += p.velocity[i] * p.mass[i];
    if (mass <= 0) continue;
    centre = centre * (1 / mass);
    drift = drift * (1 / mass);
    Sym3 inertia;
    for (int i = body.begin; i < body.end; i++) {
      Vec3 r = p.position[i] - centre;
      real m = p.mass[i], r2 = dot(r, r);
      spin += cross(r, p.velocity[i] - drift) * m;
      inertia = inertia + Sym3{r2 - r.x * r.x, r2 - r.y * r.y, r2 - r.z * r.z, -r.x * r.y, -r.x * r.z, -r.y * r.z} * m;
    }
    Vec3 w = solve(inertia, spin);
    real keep = exp(-loss * time);
    Mat3 turning = {{{0, w.z, -w.y}, {-w.z, 0, w.x}, {w.y, -w.x, 0}}};
    for (int i = body.begin; i < body.end; i++) {
      Vec3 rigid = drift + cross(w, p.position[i] - centre);
      p.velocity[i] = rigid + (p.velocity[i] - rigid) * keep;
      p.gradient[i] = turning * (1 - keep) + p.gradient[i] * keep;
    }
  }
}

}  // namespace matter
