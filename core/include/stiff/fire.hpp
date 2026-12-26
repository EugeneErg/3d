// Fire. Nothing here is a flame by itself: a warm skin of matter gives off gas, gas that is hot and has oxygen burns in the stream
// of air, its soot glows and cools, and what glows sends warmth back to the skin. Solid things live by the scene's hastened time
// of heat, air by ordinary time, so gas is given off as slowly as in life.
#pragma once
#include "air.hpp"

namespace stiff {

class Fire {
 public:
  static constexpr real sigma = 5.67e-8f, perOxygen = 1.31e7f;  // J per kg of oxygen, almost the same for all fuels (Huggett 1980)
  static constexpr int maxLamps = 160;
  struct Lamp { Vec3 x; real watts; } lamp[maxLamps];  // glowing gas, gathered in blocks of cells
  int lamps = 0;
  real power = 0, burnt = 0;  // W now; kg of gas burnt in all
  real boiled = 0;            // kg of water driven out of pores
  Vec3 heart;                 // the middle of the light
  struct Torch { bool on = false; Vec3 at, along = {0, -1, 0}; } torch;  // a gas burner in the hand

  void close() { turn = 2; for (int& f : flaming) f = 0; lamps = embers = 0; power = burnt = boiled = 0; torch.on = false; }

  // One step of air: called between placing bodies on its grid and moving it.
  void step(World& w, Water& water, Air& air, real h, real pace) {
    if (torch.on) light(air, h);
    burn(air, h);
    if (lamps) shine(water, air, h, pace);
    bool any = false;
    embers = 0;
    for (int i = 0; i < w.bodies && embers < 16; i++) if (w.body[i].alive && w.body[i].lump < 0 && w.body[i].temperature > 650 && w.body[i].radius > real(0.015) && w.stuff[w.body[i].stuff].burns <= 0) ember[embers++] = i;
    for (int i = 0; i < w.bodies; i++) if (w.body[i].alive && w.body[i].sheet < 0) any |= expose(w, air, i, h, pace);
    if (any) { quench(w, water); crumble(w); }
  }
  // Is there anything that will not go out by itself?
  bool alive(const World& w) const {
    if (torch.on || power > 5) return true;
    for (int i = 0; i < w.bodies; i++) if (w.body[i].alive && w.stuff[w.body[i].stuff].burns > 0) for (int p = w.body[i].piece; p >= 0; p = w.piece[p].next) if (w.piece[p].skin > 450) return true;
    return false;
  }

  int ember[16], embers = 0;  // bodies hot enough to set others on fire

 private:
  int flaming[Air::maxCells], turn = 2;  // when a flame was last in a cell
  // The burner mixes its gas with air beforehand, so what leaves it has burnt already: a jet of 2100 K, as wide as a cell, that
  // brings about 1 kW. A jet crosses its few cells in less than one step, so they are filled with it.
  void light(Air& air, real) {
    int last = -1;
    for (int k = 0; k <= 8; k++) {
      const Vec3 x = torch.at + torch.along * (real(0.05) * k / 8);
      const int e = air.cellOf(x);
      if (e == last || air.blocked(e)) continue;
      last = e;
      const real gas = Air::dense / 2100 / 17, spent = gas * real(4.6e7) / perOxygen;  // one part of propane to sixteen of air
      air.become(e, 2100);
      flaming[e] = turn + 1;  // a flame like any other: it lights gas beside it and touches what stands in it
      air.q[e][Air::Fuel] = 0;
      air.q[e][Air::Spent] = spent; air.q[e][Air::Vapour] = gas * real(1.6);
      const int c[3] = {e % air.n[0], e / air.n[0] % air.n[1], e / air.n[0] / air.n[1]};
      for (int a = 0; a < 3; a++) air.push(a, c[0], c[1], c[2], torch.along[a] * 6);
    }
  }
  // Gas burns where it is hot and there is oxygen: as fast as they mix, in about a twentieth of a second.
  void burn(Air& air, real h) {
    const real v = air.cell * air.cell * air.cell, mixes = 1 - exp(-h * 20);
    lamps = 0;
    power = 0;
    heart = {};
    turn += 1;
    const int go[3] = {1, air.n[0], air.n[0] * air.n[1]};
    constexpr int side = 3;
    static int block[40 * 40 * 60];
    const int b0 = air.n[0] / side + 1, b1 = air.n[1] / side + 1, b2 = air.n[2] / side + 1;
    if (b0 * b1 * b2 > 96000) return;
    for (int e = 0; e < b0 * b1 * b2; e++) block[e] = -1;
    for (int k = 0; k < air.n[2]; k++) for (int j = 0; j < air.n[1]; j++) for (int i = 0; i < air.n[0]; i++) {
      const int e = air.at(i, j, k);
      if (air.blocked(e)) continue;
      Air::Load& q = air.q[e];
      real gas = 0, room = 0;  // vapours that burn, and the share of space that vapours of all liquids take from air
      if (air.strange) for (int l = 1; l <= Air::others; l++) if (air.liquid[l].molar > 0) {
        const real c = air.vapour(e, l) + air.mist(e, l);
        if (air.liquid[l].flares > 0) gas += c;
        room += air.vapour(e, l) * real(8.314) * q[Air::Heat] / (101325 * air.liquid[l].molar);
      }
      if (q[Air::Fuel] + q[Air::Tar] + gas < real(1e-6) && q[Air::Soot] < real(1e-7)) { air.flame[e] = 0; continue; }
      const real t = q[Air::Heat], oxygen = max(real(0.232) * Air::dense / t * max(1 - room, 0) - q[Air::Spent], 0);
      real heats = 0, inside = 0, shines = 0;  // J of burning; share of the cell in flame; J of it that leave as light
      // It takes fire by itself above 650 K or from a flame in the next cell (flame runs through gas at a metre a second or so), and
      // only if there is enough oxygen for a flame to reach 1700 K (as in FDS); in stale air it goes out.
      bool lit = t > 650;
      bool near_ = false;
      if ((!lit && q[Air::Fuel] > real(2e-3)) || gas > real(1e-4)) {
        const int c[3] = {i, j, k};
        for (int a = 0; a < 3 && !near_; a++) near_ = (c[a] && flaming[e - go[a]] >= turn - 1) || (c[a] + 1 < air.n[a] && flaming[e + go[a]] >= turn - 1);
        near_ |= flaming[e] >= turn - 1;
        lit |= near_ && q[Air::Fuel] > real(2e-3);
      }
      lit = lit && (t > 1100 || t + oxygen * t / Air::dense * real(1.05e4) > 1700);
      if (lit && q[Air::Fuel] > 0) {
        const real gone = min(q[Air::Fuel], oxygen * perOxygen / gasHeat) * mixes;
        q[Air::Fuel] -= gone;
        q[Air::Spent] += gone * gasHeat / perOxygen;
        q[Air::Vapour] += gone * real(0.5);
        q[Air::Soot] += gone * real(0.05);  // most of it burns further up
        heats = gone * gasHeat * v;
        shines = heats * real(0.33);
        burnt += gone * v;
        if (gone * gasHeat / h > real(5e4)) flaming[e] = turn;  // W/m3: a flame, not a trace
        // Flames give about 1.2 MW from each cubic metre (Orloff and de Ris 1982): so much of the cell is flame, of 1600 K.
        inside = min(gone * gasHeat / h / real(1.2e6), 1);
      } else if (t < 480 && q[Air::Fuel] > 0) {  // unburnt gas of wood turns into droplets of tar as it cools: white smoke
        const real falls = q[Air::Fuel] * (1 - exp(-h * 3));
        q[Air::Fuel] -= falls;
        q[Air::Tar] += falls * real(0.15);
      }
      // Vapour of any liquid that burns goes by the same rule: hot enough or lit from beside, and the mixture must be able to warm itself
      // to 1600 K. So too little vapour does not burn, nor too much of it; no limits have to be told.
      // Right above its liquid vapour is as thick as it gets there, though the cell knows only its mean: that is where a flash point comes from.
      if (gas > real(1e-5)) for (int l = 1; l <= Air::others; l++) {
        const Water::Liquid& own = air.liquid[l];
        real &c = air.vapour(e, l), &drops = air.mist(e, l);
        if (own.flares <= 0 || c + drops <= real(1e-6)) continue;
        const real left = max(real(0.232) * Air::dense / t * max(1 - room, 0) - q[Air::Spent], 0), could = min((c + drops) * own.flares, left * perOxygen);
        const int under = e - air.n[0];
        const real skin = j && air.wet(under) && air.kindOf(under) == l ? min(air.skinOf(under), own.boiling) : real(0);
        const real best = skin > 0 ? max(could, min(air.bears(l, skin) * own.flares, left * perOxygen)) : could;
        if ((t < own.ignites && !near_) || (t < 1100 && t + best * t / (Air::dense * real(1100)) < 1600)) continue;
        const real gone = could / own.flares * mixes, from = gone / (c + drops);
        c -= c * from; drops -= drops * from;
        q[Air::Spent] += gone * own.flares / perOxygen;
        q[Air::Vapour] += gone;
        q[Air::Soot] += gone * own.soots;
        heats += gone * own.flares * v;
        shines += gone * own.flares * v * (real(0.18) + real(1.6) * own.soots);  // a clean flame gives a fifth as light, a sooty one a third (Koseki 1989)
        burnt += gone * v;
        if (gone * own.flares / h > real(5e4)) flaming[e] = turn;
        inside = min(inside + gone * own.flares / h / real(1.2e6), 1);
      }
      if (t > 600 && q[Air::Tar] > 0) { q[Air::Fuel] += q[Air::Tar]; q[Air::Tar] = 0; }
      if (oxygen > real(0.01)) q[Air::Soot] *= exp(-h * 9 * (t > 1050 ? real(1) : inside));
      if (heats > 0) air.warm(e, heats);
      // Soot and hot gas glow (Planck mean absorption of soot 1186 fv T, Buckius and Tien 1977; of the gases about 2 per metre):
      // 4 k sigma T^4 from a unit of volume, solved without a step too long.
      air.flame[e] += (inside - air.flame[e]) * real(0.5);
      const real now = q[Air::Heat], stops = (q[Air::Soot] * real(0.66) + q[Air::Spent] * real(0.02)) * now;
      if ((now < 600 || stops < real(1e-2)) && heats <= 0) continue;
      const real a = 4 * stops * sigma * now / (Air::dense * Air::heatCapacity), cooled = now * exp(-log(1 + 3 * a * now * now * now * h) / 3);
      // The flame itself is hotter than the mean of its cell: about a third of what burns leaves as light and warmth (as in FDS).
      const real watts = max((now - cooled) * Air::dense / now * Air::heatCapacity * v, shines) / h;
      air.warm(e, -watts * h);
      int& to = block[i / side + b0 * (j / side + b1 * (k / side))];
      if (to < 0) { if (lamps == maxLamps) continue; to = lamps++; lamp[to] = {{}, 0}; }
      lamp[to].x += air.middle(i, j, k) * watts; lamp[to].watts += watts;
      power += watts;
      heart += air.middle(i, j, k) * watts;
    }
    for (int l = 0; l < lamps; l++) lamp[l].x = lamp[l].x * (1 / max(lamp[l].watts, real(1e-6)));
    heart = heart * (1 / max(power, real(1e-6)));
  }
  static constexpr real gasHeat = 1.35e7f;  // J/kg of the gases of wood

  // Liquids take warmth from fire by their surface, as bodies do; that is what keeps a burning pool boiling.
  void shine(Water& water, Air& air, real h, real pace) const {
    const real area = air.cell * air.cell;
    for (int k = 0; k < air.n[2]; k++) for (int j = 0; j + 1 < air.n[1]; j++) for (int i = 0; i < air.n[0]; i++) {
      const int e = air.at(i, j, k);
      if (!air.wet(e) || air.blocked(e + air.n[0])) continue;
      const Vec3 x = air.middle(i, j, k);
      bool open;
      // Vapour that rises from the surface stands between it and the flame: it takes light away, about 6 m2 for each kilogram, and
      // pushes the hot gas off (half of its touch, as over burning pools).
      real thick = 0, light = 0;
      for (int up = 1; up <= 12 && j + up < air.n[1] && !air.blocked(e + up * air.n[0]); up++) for (int l = 1; air.strange && l <= Air::others; l++) if (air.liquid[l].molar > 0) thick += air.vapour(e + up * air.n[0], l) * air.cell;
      const real t = air.skinOf(e), all = falls(air, x, {0, 1, 0}, t, open, &light), got = light * exp(-6 * thick) + max(all - light, 0) / 2 - 10 * (air.around - t);  // still air of the room is reckoned by the liquid itself
      if (got <= 0) continue;
      water.bask(x, got * area * h * pace);
      // The uppermost millimetres come to the boil at once, though the depth is cold: what they do not pass down turns into vapour.
      const int what = air.kindOf(e);
      const Water::Liquid& own = water.liquid[what];
      const real boil = own.boiling, down = (what ? max(own.leads, real(0.1)) : real(0.6)) / real(0.003) * max(boil - t, 0);
      if (got <= down || (what && own.molar <= 0)) continue;
      const real kg = (got - down) * area * h / (own.steam + own.heat * max(boil - t, 0));
      water.lose(x, kg * pace, what);
      if (what) air.strange = true, air.vapourInto(e + air.n[0], kg, what); else air.steam(air.middle(i, j + 1, k), kg);
    }
  }

  // What falls on a bit of surface looking along n: warm gas that touches it and the glow of flames.
  real falls(const Air& air, Vec3 x, Vec3 n, real skin, bool& open, real* light = nullptr) const {
    const Vec3 y = x + n * (air.cell * real(0.9));
    open = false;
    for (int a = 0; a < 3; a++) if (y[a] < 0 || (a != 1 && y[a] > air.n[a] * air.cell)) return 0;
    if (y.y > air.n[1] * air.cell) { open = true; return 8 * (air.around - skin); }
    const int e = air.cellOf(y);
    if (air.blocked(e)) return 0;
    open = true;
    // Where gas burns, the flame is a thin sheet of about 1500 K close to the surface; the cell knows only its mean.
    const real gas = flaming[e] >= turn - 1 ? max(air.q[e][Air::Heat], 1500) : air.q[e][Air::Heat];
    const real touch = (10 + real(3.9) * sqrt(air.fast(e) / real(0.03))) * (gas - skin);  // a flow along a plate, its length 3 cm
    real sum = 0;
    for (int l = 0; l < lamps; l++) {
      const Vec3 d = lamp[l].x - x;
      const real r2 = dot(d, d) + air.cell * air.cell, c = dot(d, n);
      if (c > 0) sum += lamp[l].watts * c / (real(12.566) * r2 * sqrt(r2));
    }
    if (light) *light = sum;
    return sum + touch;
  }

  // Every body takes warmth from fire; one that can burn also gives off gas. True if the body can burn and is hot.
  bool expose(World& w, Air& air, int i, real h, real pace) {
    Body& b = w.body[i];
    const Stuff& s = w.stuff[b.stuff];
    const real solid = h * pace;  // seconds of heat in the solid
    bool open;
    if (b.ball) {
      if (b.radius < real(0.01) || lamps == 0) return false;
      real sum = 0;
      for (int k = 0; k < 6; k++) { Vec3 n; n[k / 2] = k & 1 ? real(1) : real(-1); const Vec3 x = b.x + n * b.radius; const real got = max(falls(air, x, n, w.inner.at(w, i, x), open), 0); sum += got; w.inner.heat(w, i, x, got * real(2.0944) * b.radius * b.radius * solid); }
      b.temperature += max(sum, 0) / 6 * 3 / b.radius * solid / (s.density * s.heatCapacity);
      return false;
    }
    if (lamps == 0 && s.burns <= 0) return false;
    if (b.lump >= 0) {
      const Lump& l = w.frozen.lump[b.lump];
      const Mat3 r = b.q.matrix();
      const int step = l.knobs / 24 + 1;
      const real area = real(6) * b.radius * b.radius / max(real(l.knobs / step), 1);
      for (int k = 0; k < l.knobs && w.strucks < World::maxStrucks; k += step) {
        const Frozen::Knob& o = w.frozen.knob[l.knob + k];
        const real got = falls(air, b.x + r * o.at, r * o.normal, s.melting + w.frozen.chill(b.lump), open);
        if (got > 50) w.struck[w.strucks++] = {o.at, got * area * solid, i};
      }
      return false;
    }
    const Mat3 r = b.q.matrix();
    if (s.burns <= 0) {
      real joules = 0;
      for (int p = b.piece; p >= 0; p = w.piece[p].next) for (int f = 0; f < w.piece[p].shape.faces; f++) {
        const Face& a = w.piece[p].shape.face[f];
        if (a.neighbour >= 0) continue;
        real area;
        const Vec3 c = w.piece[p].shape.middle(a, area);
        const Vec3 x = b.x + r * c;
        const real got = max(falls(air, x, r * a.normal, w.inner.at(w, i, x), open), 0) * area * solid;
        joules += got;
        w.inner.heat(w, i, x, got);
      }
      b.temperature += joules / (s.density * w.volumeOf(i) * s.heatCapacity);
      return false;
    }
    // Matter that burns. A large piece near something hot is first cut into smaller ones, so that fire can spread along it.
    if (lamps || torch.on || embers) for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      if (w.piece[p].radius < real(0.06)) continue;
      const Vec3 c = b.x + r * w.piece[p].centre;
      bool near = torch.on && length(torch.at + torch.along * real(0.05) - c) < w.piece[p].radius + real(0.05);
      for (int l = 0; l < lamps && !near; l++) near = length(lamp[l].x - c) < w.piece[p].radius + real(0.08) && lamp[l].watts > 10;
      for (int l = 0; l < embers && !near; l++) near = length(w.body[ember[l]].x - c) < w.piece[p].radius + w.body[ember[l]].radius + real(0.03);
      if (near && w.dice(p)) break;  // one at a time
    }
    bool hot = false;
    const real layer = real(0.0015) * s.density * s.heatCapacity, v = air.cell * air.cell * air.cell;  // J/(m2 K) of the skin
    const real holds = s.density * b.left * w.volumeOf(i) * s.heatCapacity, gives = 1 - s.ash;
    for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      Piece& o = w.piece[p];
      const real mass = o.volume / o.shrunk * s.density;  // before the fire
      o.skin = 0;
      for (int f = 0; f < o.shape.faces; f++) {
        Face& a = o.shape.face[f];
        if (a.neighbour >= 0 && !o.carved) continue;
        real area;
        const Vec3 c = o.shape.middle(a, area), x = b.x + r * c, n = r * a.normal;
        const real gets = falls(air, x, n, a.skin, open);
        const Vec3 beyond = x + n * (air.cell * real(0.9));
        int e = air.within(beyond) ? air.cellOf(beyond) : -1;
        const int other = open || e < 0 ? -1 : air.whose(e);
        if (!open && (other < 0 || other == i)) {  // pressed against the floor or itself: it only shares warmth with its own heart
          a.skin += (b.temperature - a.skin) * min(solid / 60, 1);
          o.skin = max(o.skin, a.skin);
          continue;
        }
        if (e < 0) e = air.cellOf(beyond);
        real in = gets, sees = 0;
        if (other >= 0) {  // another body lies close: it gives light and, through the thin gap, warmth
          const real t = air.skinOf(e);
          sees = t * t * t * t;
          in = 10 * (t - a.skin);
          // gases creep out sideways
          const int go[3] = {1, air.n[0], air.n[0] * air.n[1]}, at[3] = {e % air.n[0], e / air.n[0] % air.n[1], e / air.n[0] / air.n[1]};
          for (int m = 0; m < 6; m++) if ((m & 1 ? at[m / 2] + 1 < air.n[m / 2] : at[m / 2] > 0) && !air.blocked(e + (m & 1 ? go[m / 2] : -go[m / 2]))) { e += m & 1 ? go[m / 2] : -go[m / 2]; break; }
        } else sees = air.sees(x, n);
        const bool breathes = !air.blocked(e);
        Air::Load& q = air.q[e];
        in += real(0.9) * sigma * (sees - real(a.skin) * a.skin * a.skin * a.skin);
        if (other >= 0 && !w.body[other].fixed && w.body[other].lump < 0 && w.stuff[w.body[other].stuff].burns <= 0) w.body[other].temperature -= in * area * solid * w.body[other].inverseMass / w.stuff[w.body[other].stuff].heatCapacity;
        // Coal burns as fast as the stream brings oxygen to it (mass goes as warmth does), so it glows brighter when blown upon.
        const real black = min(a.coal / real(0.5), 1);
        if (breathes && a.skin > 650 && black > 0) {
          const real full = real(0.232) * Air::dense / q[Air::Heat], oxygen = clamp(1 - q[Air::Spent] / full, 0, 1);
          real eats = (10 + real(3.9) * sqrt(air.fast(e) / real(0.03))) / Air::heatCapacity * real(0.17) * oxygen * black * min((a.skin - 650) / 100, 1);  // kg/(m2 s)
          eats = min(eats, oxygen * full * v / (area * h * real(3)));  // no more than there is oxygen in the cell
          in += eats * real(2.0e7);  // the other 1.28e7 of its 3.28e7 J/kg leaves as carbon monoxide
          q[Air::Fuel] += eats * area * h * real(1.28e7) / gasHeat / v;
          q[Air::Spent] += eats * area * h * real(1.69) / v;
          o.burnt += eats * area * solid / mass;
        }
        // Heat goes into the depth. While there is water in the pores, all that is above the boil is spent on it, and steam comes out.
        real inward = s.conductivity * (a.skin - b.temperature) / real(0.008);
        if (o.damp > 0 && a.skin > 373) {
          const real front = s.conductivity * (a.skin - 373) / real(0.008), gone = min(front * area * solid / Water::steamHeat, o.damp * mass);
          o.damp = max(o.damp - gone / mass, 0);
          boiled += gone;
          in -= gone * Water::steamHeat / (area * solid);
          inward = min(inward, s.conductivity * max(373 - b.temperature, 0) / real(0.008));
          if (breathes) air.vapourInto(e, gone / pace, 0);
        }
        b.temperature += inward * area * solid / holds;
        in -= inward;
        // Gas comes off when the skin has reached the heat at which matter breaks up; what warmth is left over goes into that. Coal
        // over it grows hotter and lets less and less through.
        const real veil = 1 / (1 + a.coal * real(0.6)), bound = s.breaks + 280 * min(a.coal / 3, 1), left = max(gives - o.burnt, 0) * mass;
        real next = a.skin + in * solid / layer;
        // Wet matter stays at the boil until its water has gone.
        if (next > 373 && b.dew > 0) {
          const real gone = min((next - 373) * layer * area / Water::steamHeat, b.dew * min(area / max(b.skinArea, area), 1));
          next -= gone * Water::steamHeat / (layer * area);
          b.dew -= gone;
          if (breathes) air.vapourInto(e, gone / pace, 0);
        }
        if (next > bound && left > 0) {
          const real gas = min((next - bound) * layer * area * veil / real(1.8e6), left);
          next = bound + (next - bound) * (1 - veil);
          o.burnt += gas / mass;
          a.coal += gas / area;
          if (breathes) {
            const real adds = gas * s.burns / gasHeat / pace / v, own = max(a.skin, q[Air::Heat]);
            q[Air::Fuel] += adds;
            air.join(e, adds * own / Air::dense, own);
          }
        }
        a.skin = clamp(next, 200, 1500);
        o.skin = max(o.skin, a.skin);
      }
      hot |= o.skin > 450;
    }
    bool less = false;
    if (hot) for (int p = b.piece; p >= 0; p = w.piece[p].next) less |= w.shrivel(i, p);
    if (less) w.weigh(i);
    // What has gone as gas weighs no more.
    if (hot && !less && !b.fixed) {
      real kg = 0;
      for (int p = b.piece; p >= 0; p = w.piece[p].next) kg += w.piece[p].volume * s.density * w.remains(p, b.stuff);
      if (kg * b.inverseMass < real(0.97)) w.weigh(i);
    }
    return hot;
  }
  // Water on a hot skin turns to steam and takes its heat.
  void quench(World& w, Water& water) {
    const real one = water.volumeOfDrop() * Water::density;
    for (int i = 0; i < water.count; i++) {
      Water::Drop& d = water.drop[i];
      if (d.what) continue;
      int b = -1;
      const int p = water.beside(d.x, b);
      if (b < 0 || !w.body[b].alive || w.stuff[w.body[b].stuff].burns <= 0) continue;
      int q = -1;
      real nearest = 1e30f;
      const Vec3 y = back(w.body[b].q.matrix(), d.x - w.body[b].x);
      for (int k = w.body[b].piece; k >= 0; k = w.piece[k].next) { const real far = length(w.piece[k].centre - y); if (k == p) { q = k; break; } if (far < nearest) nearest = far, q = k; }
      if (q < 0 || w.piece[q].skin <= 373) continue;
      const Stuff& s = w.stuff[w.body[b].stuff];
      Face* o = nullptr;
      real high = -1e30f, area;
      for (int f = 0; f < w.piece[q].shape.faces; f++) { Face& a = w.piece[q].shape.face[f]; const real far = dot(a.normal, y) - a.distance; if (a.neighbour < 0 && far > high) high = far, o = &a; }
      if (!o || o->skin <= 373) continue;
      w.piece[q].shape.middle(*o, area);
      const real holds = real(0.0015) * s.density * s.heatCapacity * area, need = holds * (o->skin - 373) / Water::steamHeat;
      const real kg = min(need, d.share * one * real(0.5));
      o->skin -= kg * Water::steamHeat / holds;
      d.share = max(d.share - kg / one, real(0.002));
      water.vapoured += kg / one;
      water.puffed(d.x, kg);
    }
  }
  // Burnt out: only ash is left, and what hung on this piece hangs no more.
  void crumble(World& w) {
    for (int i = 0; i < w.bodies; i++) {
      if (!w.body[i].alive || w.stuff[w.body[i].stuff].burns <= 0) continue;
      for (int p = w.body[i].piece; p >= 0; p = w.piece[p].next) if (w.piece[p].burnt > real(0.985)) { w.ashes(p); break; }
    }
  }
};

}  // namespace stiff
