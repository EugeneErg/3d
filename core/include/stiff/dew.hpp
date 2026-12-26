// Water on the skin of bodies. It is never made here: it settles out of damp air or stays behind when drops have touched the body,
// and it leaves as vapour or as a drop. What is kept is its mass, since a film a tenth of a millimetre thick would take millions
// of particles.
#pragma once
#include "air.hpp"

namespace stiff {

class Dew {
 public:
  static constexpr real bears = real(0.1), frosts = real(0.6);  // kg/m2 that hold on a body before they drip; as hoarfrost
  real owed = 0;     // kg waiting to become a drop
  real strayed = 0;  // kg that dripped where the scene has no place for drops

  void close() { wait = owed = strayed = 0; turn = 0; chill = 290; last = {}; }
  real kg(const World& w) const { real m = owed; for (int i = 0; i < w.bodies; i++) if (w.body[i].alive) m += w.body[i].dew; return m; }

  void step(World& w, Water& water, Air& air, real dt, real pace) {
    wait += dt;
    if (wait < real(0.1) || !air.n[0] || pace <= 0) return;
    const real h = min(wait, real(0.3));
    wait = 0;
    wet(w, water);
    const real cold = air.dewPoint();
    for (int i = 0; i < w.bodies; i++) {
      Body& b = w.body[i];
      if (!b.alive || b.radius < real(0.012) || b.mantle >= 0) continue;
      if (b.dew <= 0 && !air.awake && b.temperature >= cold && b.lump < 0) continue;
      breathe(w, water, air, i, h, pace);
    }
    const real one = water.volumeOfDrop() * Water::density;
    if (!water.n[0]) strayed += owed, owed = 0;
    else if (owed > one * real(0.1) && water.add(last, {}, chill, min(owed / one, 1))) owed -= min(owed, one);
  }

  static real area(const World& w, int i) {
    const Body& b = w.body[i];
    if (b.ball) return 4 * real(3.14159) * b.radius * b.radius;
    if (b.lump >= 0) return real(5.2) * exp(log(max(w.volumeOf(i), real(1e-9))) * real(0.6667));
    real sum = 0, a;
    for (int p = b.piece; p >= 0; p = w.piece[p].next) for (int f = 0; f < w.piece[p].shape.faces; f++) if (w.piece[p].shape.face[f].neighbour < 0) { w.piece[p].shape.middle(w.piece[p].shape.face[f], a); sum += a; }
    return max(sum, real(1e-6));
  }

 private:
  real wait = 0, chill = 290;
  Vec3 last;
  real covered[World::maxBodies];  // m2 that drops lie against

  // A body that drops touch keeps a part of them on its skin.
  void wet(World& w, Water& water) {
    for (int i = 0; i < w.bodies; i++) covered[i] = 0;
    if (!water.n[0]) return;
    const real spot = water.cell * water.cell / 4, one = water.volumeOfDrop() * Water::density;
    for (int k = 0; k < water.count; k++) {
      Water::Drop& d = water.drop[k];
      if (d.what) continue;
      int b;
      water.beside(d.x, b);
      if (b < 0 || b >= w.bodies) continue;
      Body& o = w.body[b];
      if (!o.alive || o.lump >= 0 || o.radius < real(0.012) || o.temperature > 373) continue;
      covered[b] += spot;
      if (o.skinArea <= 0) o.skinArea = area(w, b);
      const real takes = min(spot * bears * real(0.6), max(d.share - real(0.1), 0) * one);
      if (o.dew < o.skinArea * bears * real(0.6)) { o.dew += takes; d.share -= takes / one; }
    }
  }

  void breathe(World& w, Water& water, Air& air, int i, real h, real pace) {
    Body& b = w.body[i];
    b.skinArea = area(w, i);
    const real mass = 1 / max(b.inverseMass, real(1e-6)), c = w.stuff[b.stuff].heatCapacity;
    const real dry = max(b.skinArea - covered[i], 0);
    const real skin = b.lump >= 0 ? w.stuff[b.stuff].melting + w.frozen.chill(b.lump) : b.temperature;
    // hot matter boils its film off
    if (skin > 373 && b.dew > 0) {
      const real gone = b.fixed ? b.dew : min(b.dew, (skin - 373) * mass * c / Air::latent);
      b.dew -= gone;
      if (!b.fixed) b.temperature -= gone * Air::latent / (mass * c);
      if (water.n[0]) water.puffed(b.x, gone); else strayed += gone;
      return;
    }
    // the same law as on glass and on water, felt by six places around the body
    real gains = 0;
    const real part = dry / 6, volume = air.cell * air.cell * air.cell;
    for (int k = 0; k < 6; k++) {
      real gas = air.around, vapour = air.damp;
      int e = -1;
      if (air.awake) {
        Vec3 x = b.x;
        x[k / 2] += (k & 1 ? 1 : -1) * (b.radius + air.cell);
        if (x[k / 2] < 0 || x[k / 2] > w.size[k / 2]) continue;
        e = air.cellOf(x);
        if (air.blocked(e)) continue;
        gas = air.q[e][Air::Heat]; vapour = air.q[e][Air::Vapour];
      }
      const real passes = real(1.4) * exp(log(abs(skin - gas) + 1) / 3) / (Air::dense / gas * Air::heatCapacity);
      real got = (vapour - Air::holds(clamp(skin, 200, 373))) * passes * part * h;  // kg in the time of air
      if (e >= 0) got = min(got, vapour * volume * real(0.3));
      got = max(got, -b.dew / (6 * pace));
      if (e >= 0) air.q[e][Air::Vapour] -= got / volume;
      gains += got * pace;
    }
    if (gains == 0 && b.dew <= 0) return;
    b.dew = max(b.dew + gains, 0);
    // Pores draw the film in, the slower the fuller they are: about 0.4 kg/m2 in the first hour across the grain.
    const real room = w.stuff[b.stuff].soaks;
    if (room > 0 && b.dew > 0 && b.piece >= 0) {
      const real own = w.stuff[b.stuff].density * w.volumeOf(i), full = w.piece[b.piece].damp / room;
      const real takes = min(b.dew, real(1.1e-4) * b.skinArea * max(1 - full, 0) * h * pace);
      for (int p = b.piece; p >= 0; p = w.piece[p].next) w.piece[p].damp += takes / own;
      b.dew -= takes;
      if (!b.fixed && (b.soaked += takes / own) > real(0.02)) b.soaked = 0, w.weigh(i);
    }
    if (b.lump >= 0) {
      if (w.strucks < World::maxStrucks && gains > 0) {
        const Lump& l = w.frozen.lump[b.lump];
        if (l.knobs) w.struck[w.strucks++] = {w.frozen.knob[l.knob + turn++ % l.knobs].at, gains * Air::latent, i};
      }
    } else if (!b.fixed) b.temperature += gains * Air::latent / (mass * c);
    const real most = (skin < 272 ? frosts : bears) * b.skinArea;
    if (b.dew > most) {
      owed += b.dew - most; b.dew = most;
      last = b.x - Vec3{0, b.ball || b.lump >= 0 ? b.radius : real(0.02), 0}; chill = max(skin, 274);
    }
  }
  int turn = 0;
};

}  // namespace stiff
