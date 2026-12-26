// Water on the skin of bodies. It is never made here: it settles out of damp air or stays behind when drops have touched the body,
// and it leaves as vapour or as a drop. What is kept is its mass, since a film a tenth of a millimetre thick would take millions
// of particles.
#pragma once
#include "air.hpp"

namespace stiff {

class Dew {
 public:
  static constexpr real bears = real(0.1), frosts = real(0.6);  // kg/m2 that hold on a body before they drip; as hoarfrost
  static constexpr int kinds = Water::maxLiquids;
  real owed = 0;     // kg waiting to become a drop
  real wants[kinds] = {};  // the same of the other liquids
  real strayed = 0;  // kg that dripped where the scene has no place for drops

  void close() { wait = owed = strayed = 0; turn = 0; chill = 290; last = {}; for (int k = 0; k < kinds; k++) wants[k] = 0, from[k] = {}; }
  // How much of a liquid is on a body; water has a place of its own.
  static real& on(Body& b, int what) { return what ? b.coat[what - 1] : b.dew; }
  real kgOf(const World& w, int what) const { real m = wants[what]; for (int i = 0; i < w.bodies; i++) if (w.body[i].alive) m += w.body[i].coat[what - 1]; return m; }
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
      bool coated = false;
      for (real c : b.coat) coated |= c > 0;
      if (b.dew <= 0 && !coated && !air.awake && b.temperature >= cold && b.lump < 0) continue;
      breathe(w, water, air, i, h, pace);
      for (int k = 1; k < water.liquids && k < kinds; k++) if (b.coat[k - 1] > 0 || (air.awake && air.strange && air.liquid[k].molar > 0)) coat(w, water, air, i, k, h, pace);
    }
    const real one = water.volumeOfDrop() * Water::density;
    for (int k = 1; k < water.liquids && k < kinds; k++) {
      const real own = one * water.liquid[k].weight;
      if (wants[k] > own * real(0.1) && water.add(from[k], {}, max(chill, water.liquid[k].freezing + 1), min(wants[k] / own, 1), k)) wants[k] -= min(wants[k], own);
    }
    if (!water.n[0]) strayed += owed, owed = 0;
    else if (owed > one * real(0.1) && water.add(last, {}, chill, min(owed / one, 1))) owed -= min(owed, one);
  }

  // Share of the skin of a lump that air can reach: ice frozen to the glass, or to another body, has none there.
  static real bare(const World& w, const Air& air, int i) {
    if (w.body[i].lump < 0) return 1;
    const Body& b = w.body[i];
    const Lump& l = w.frozen.lump[b.lump];
    if (!l.knobs) return 1;
    const Mat3 r = b.q.matrix();
    const int step = l.knobs / 60 + 1;
    int all = 0, open = 0;
    for (int k = 0; k < l.knobs; k += step) {
      const Frozen::Knob& o = w.frozen.knob[l.knob + k];
      const Vec3 x = b.x + r * (o.at + o.normal * (l.h * real(1.5)));
      all++;
      bool in = true;
      for (int a = 0; a < 3; a++) in &= x[a] > 0 && (x[a] < w.size[a] || a == 1);
      open += in && !(air.awake && air.within(x) && air.whose(air.cellOf(x)) >= 0 && air.whose(air.cellOf(x)) != i);
    }
    return max(real(open) / real(all), real(0.02));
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
  Vec3 last, from[kinds];
  real covered[World::maxBodies];  // m2 that drops lie against

  // A body that drops touch keeps a part of them on its skin.
  void wet(World& w, Water& water) {
    for (int i = 0; i < w.bodies; i++) covered[i] = 0;
    if (!water.n[0]) return;
    const real spot = water.cell * water.cell / 4;
    for (int k = 0; k < water.count; k++) {
      Water::Drop& d = water.drop[k];
      int b;
      water.beside(d.x, b);
      if (b < 0 || b >= w.bodies) continue;
      Body& o = w.body[b];
      if (!o.alive || o.lump >= 0 || o.radius < real(0.012) || w.inner.at(w, b, d.x) > water.liquid[d.what].boiling) continue;
      const real one = water.volumeOfDrop() * Water::density * water.liquid[d.what].weight, bears_ = water.liquid[d.what].clings();
      covered[b] += spot;
      if (o.skinArea <= 0) o.skinArea = area(w, b);
      const real takes = min(spot * bears_ * real(0.6), max(d.share - real(0.1), 0) * one);
      real& film = on(o, d.what);
      if (film < o.skinArea * bears_ * real(0.6)) { film += takes; d.share -= takes / one; if (!d.what) w.inner.wet(w, b, d.x, takes); }
    }
  }

  // Other liquids by the same laws as water below; they are not drawn into pores.
  void coat(World& w, Water& water, Air& air, int i, int what, real h, real pace) {
    Body& b = w.body[i];
    const Water::Liquid& own = water.liquid[what];
    real& film = b.coat[what - 1];
    if (own.molar <= 0) return;
    const real mass = 1 / max(b.inverseMass, real(1e-6)), c = w.stuff[b.stuff].heatCapacity, dry = max(b.skinArea - covered[i], 0);
    const real skin = b.lump >= 0 ? w.stuff[b.stuff].melting + w.frozen.chill(b.lump) : b.temperature;
    if (skin > own.boiling && film > 0) {
      const real gone = b.fixed ? film : min(film, (skin - own.boiling) * mass * c / own.steam);
      film -= gone;
      if (!b.fixed) b.temperature -= gone * own.steam / (mass * c);
      water.puffed(b.x, gone, what);
      return;
    }
    real gains = 0;
    const real part = dry / 6, volume = air.cell * air.cell * air.cell;
    for (int k = 0; k < 6; k++) {
      real gas = air.around, vapour = 0, mist = 0;
      int e = -1;
      if (air.awake) {
        Vec3 x = b.x;
        x[k / 2] += (k & 1 ? 1 : -1) * (b.radius + air.cell);
        if (x[k / 2] < 0 || x[k / 2] > w.size[k / 2]) continue;
        e = air.cellOf(x);
        if (air.blocked(e)) continue;
        gas = air.q[e][Air::Heat]; vapour = air.vapour(e, what); mist = air.mist(e, what);
      }
      const real passes = real(1.4) * exp(log(abs(skin - gas) + 1) / 3) / (Air::dense / gas * Air::heatCapacity);
      real got = (vapour - own.bears(skin)) * passes * part * h;
      if (e >= 0) got = min(got, vapour * volume * real(0.3));
      got = max(got, -film / (6 * pace));
      const real falls = min(mist * passes * part * h, mist * volume * real(0.3));  // mist that drifts by settles too, and has no heat left to give
      if (e >= 0) air.vapour(e, what) -= got / volume, air.mist(e, what) -= falls / volume;
      gains += got * pace; settled_ += falls * pace;
    }
    film = max(film + gains + settled_, 0);
    settled_ = 0;
    if (b.lump >= 0) {
      if (w.strucks < World::maxStrucks && gains > 0) {
        const Lump& l = w.frozen.lump[b.lump];
        if (l.knobs) w.struck[w.strucks++] = {w.frozen.knob[l.knob + turn++ % l.knobs].at, gains * own.steam, i};
      }
    } else if (!b.fixed) b.temperature += gains * own.steam / (mass * c);
    const real most = own.clings() * (skin < own.freezing ? 6 : 1) * b.skinArea;
    if (film > most) { wants[what] += film - most; film = most; from[what] = b.x - Vec3{0, (b.ball || b.lump >= 0 ? b.radius : real(0.02)) + water.cell * real(0.3), 0}; chill = max(skin, 200); }
  }
  real settled_ = 0;

  void breathe(World& w, Water& water, Air& air, int i, real h, real pace) {
    Body& b = w.body[i];
    b.skinArea = area(w, i) * bare(w, air, i);
    const real mass = 1 / max(b.inverseMass, real(1e-6)), c = w.stuff[b.stuff].heatCapacity;
    const real dry = max(b.skinArea - covered[i], 0);
    // The same law as on glass and on water, felt by six places around the body, or by every place of its skin if warmth within it is
    // uneven. Hot matter boils its film off.
    Inner::Field* own_ = b.inner >= 0 ? &w.inner.field[b.inner] : nullptr;
    const int places = own_ ? Inner::cells : 6;
    const Mat3 turned = b.q.matrix();
    if (own_) {  // whatever has touched the body as a whole is spread as its film lies
      real lies = 0;
      for (real f : own_->film) lies += f;
      for (int k = 0; k < places; k++) own_->film[k] = lies > real(1e-9) ? own_->film[k] * (b.dew / lies) : b.dew * own_->area[k] / b.skinArea;
    }
    const real even = b.lump >= 0 ? w.stuff[b.stuff].melting + w.frozen.chill(b.lump) : b.temperature, volume = air.cell * air.cell * air.cell, share = dry / b.skinArea;
    real gains = 0, boils = 0, drips = 0;
    for (int k = 0; k < places; k++) {
      Vec3 n, x;
      if (own_) { if (own_->area[k] <= 0) continue; n = turned * own_->out[k]; x = b.x + turned * own_->skin[k]; }
      else { n[k / 2] = k & 1 ? real(1) : real(-1); x = b.x + n * b.radius; }
      const real part = own_ ? own_->area[k] * share : dry / 6, skin = own_ ? w.inner.at(w, i, x) : even;
      real film = own_ ? own_->film[k] : b.dew / 6;
      if (skin > 373) {
        const real gone = b.fixed ? film : min(film, (skin - 373) * mass * c * (own_ ? own_->area[k] / b.skinArea : real(1) / 6) / Air::latent);
        boils += gone;
        if (own_) { own_->film[k] -= gone; if (!b.fixed) w.inner.heat(w, i, x, -gone * Air::latent); }
        continue;
      }
      real gas = air.around, vapour = air.damp;
      int e = -1;
      if (air.awake) {
        x += n * air.cell;
        bool in = true;
        for (int a = 0; a < 3; a++) in &= x[a] >= 0 && x[a] <= w.size[a];
        if (!in) continue;
        e = air.cellOf(x);
        if (air.blocked(e)) continue;
        gas = air.q[e][Air::Heat]; vapour = air.q[e][Air::Vapour];
      }
      const real passes = real(1.4) * exp(log(abs(skin - gas) + 1) / 3) / (Air::dense / gas * Air::heatCapacity);
      real got = (vapour - Air::holds(clamp(skin, 200, 373))) * passes * part * h;  // kg in the time of air
      if (e >= 0) got = min(got, vapour * volume * real(0.3));
      got = max(got, -film / pace);
      if (e >= 0) air.q[e][Air::Vapour] -= got / volume;
      gains += got * pace;
      if (own_) {
        film = max(film + got * pace, 0);
        const real over = film - (skin < 272 ? frosts : bears) * own_->area[k];
        if (over > 0) drips += over, film -= over;
        own_->film[k] = film;
        if (!b.fixed) w.inner.heat(w, i, x - n * air.cell * real(air.awake), got * pace * Air::latent);
      }
    }
    if (boils > 0) {
      b.dew = max(b.dew - boils, 0);
      if (!b.fixed) b.temperature -= boils * Air::latent / (mass * c);
      if (water.n[0]) water.puffed(b.x, boils); else strayed += boils;
    }
    if (drips > 0) { owed += drips; b.dew -= drips; last = b.x - Vec3{0, b.ball ? b.radius : real(0.02), 0}; chill = max(even, 274); }
    const real skin = even;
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
