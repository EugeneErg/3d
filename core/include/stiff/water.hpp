// Water that cannot be compressed. Pieces of water carry motion, a grid makes sure that as much flows in as out.
// Zhu and Bridson 2005 (FLIP), Jiang et al. 2015 (APIC); pressure to the end by multigrid (McAdams et al. 2010);
// volume is kept by a second solve of the same kind, for density (Kugelstadt et al. 2019). Stiff bodies enter the same pressure equation
// with their own mass and volume, so water carries, pushes and holds them (Archimedes is not written anywhere).
#pragma once
#include "poisson.hpp"
#include "world.hpp"
#include "whole.hpp"

struct Anew {};  // builds an object again where it stands
inline void* operator new(decltype(sizeof(0)), void* where, Anew) noexcept { return where; }

namespace stiff {

class Water {
 public:
  static constexpr int maxPatches = 4000;
  static constexpr int maxDrops = 90000, maxCells = 130000, perCell = 8;
  static constexpr real density = 1000, heatCapacity = 4186, boiling = 373.15f, steamHeat = 2.26e6f;
  real freezing = 273.15f, iceHeat = 3.34e5f;  // K, J/kg: always those of the solid this liquid turns into

  // What a drop is made of. The first is water; others come from substances that can be liquid (`Stuff::liquid`).
  struct Liquid {
    real density = 1000, heat = 4186, freezing = real(273.15), melt = real(3.34e5), boiling = real(373.15), steam = real(2.26e6);
    real pulls = 0;  // tension at its border, N/m
    real swells = 0, runs = real(1e-6);  // share of volume for each kelvin; kinematic viscosity, m2/s
    real cold = 2100;  // J/(kg K) when solid
    real leads = 0;  // conductivity, W/(m K); of water, that stirs itself, see `stirred`
    int stuff = -1;
    real weight = 1, firm = 1, holds = 1;  // density, and heat in a cubic metre, against water
    real molar = 0;    // of its vapour, kg/mol
    bool clear = true;
    real flares = 0, ignites = 650, soots = 0;
    // Vapour that a cubic metre of space holds beside it, kg: pressure by Clausius and Clapeyron from the point of boiling, and
    // the law of ideal gas.
    real bears(real t) const {
      if (molar <= 0) return 0;
      const real c = clamp(t, 150, boiling), r = real(8.314);
      return 101325 * exp(steam * molar / r * (1 / boiling - 1 / c)) * molar / (r * max(t, 150));  // above the boil only its own pressure of one atmosphere is left
    }
    // A film on something upright: droplets grow until weight overcomes tension, water bears 0.1 kg/m2.
    real clings() const { return stuff < 0 || pulls <= 0 ? real(0.1) : real(0.1) * sqrt(min(pulls / real(0.072), 1) * weight); }
  };
  static constexpr int maxLiquids = 5;
  Liquid liquid[maxLiquids];
  int liquids = 1;
  bool mixed = false;  // are there drops of anything but water
  // Which liquid a substance turns into; -1 if it does not melt.
  int liquidOf(const World& w, int stuff) {
    const Stuff& m = w.stuff[stuff];
    if (stuff == ice || (ice < 0 && m.liquid <= 0)) return 0;
    if (m.liquid <= 0) return -1;
    for (int k = 1; k < liquids; k++) if (liquid[k].stuff == stuff) return k;
    if (liquids >= maxLiquids) return -1;
    Liquid& o = liquid[liquids];
    o.density = m.liquid; o.heat = m.liquidHeat; o.freezing = m.melting; o.melt = m.meltingHeat; o.boiling = m.boils; o.steam = m.steams;
    o.swells = m.swells; o.runs = m.runs; o.pulls = m.pulls; o.leads = m.conductivity; o.cold = m.heatCapacity; o.stuff = stuff; o.molar = m.molar; o.clear = m.clear > 0; o.flares = m.flares; o.ignites = m.ignites; o.soots = m.soots;
    o.firm = m.density / density; o.weight = o.density / density; o.holds = o.density * o.heat / (density * heatCapacity);
    return liquids++;
  }
  struct Drop { Vec3 x, v; Vec3 slope[3]; real temperature, hidden, share, lies; Vec3 rest; int piece; int what; };  // hidden: J/kg on the way to steam (+) or to ice (-)
  // share: size of a drop against a whole one, eight of which fill a cell. Alone in the air a drop falls to fine ones, deep in
  // water fine ones join again: detail is computed where it is seen (adaptive sampling, Adams et al. 2007).
  static constexpr real finest = real(1) / 32;
  // Set drops of other liquids stay drops and move together as rigid pieces (whole.hpp), instead of being cast into lumps and balls.
  bool whole = false;
  Whole solid;
  int rounds = 0;  // the last solve took so many
  int count = 0;
  Drop drop[maxDrops];
  real cell = 0.02f, per = 50;  // size of a cell and one over it
  int n[3] = {0, 0, 0};
  real boiled = 0, frozen = 0, drained = 0;  // in whole drops
  struct Jet { bool on = false; Vec3 at, velocity; real radius = 0.02f, temperature = 290; int what = 0; } jet;
  // Air around: its temperature and how well it passes heat, W/(m2 K). Still air 10, a hot fan about 60.
  real airTemperature = 293, airTouch = 10;
  int ice = -1;  // the substance that water turns into
  bool glass = true;  // the vessel passes heat; off only where a check goes by depth alone
  bool radiates = true;  // off only where a check has to follow all heat
  bool drain = false;  // the floor is a grate
  int most = maxDrops;  // the jet stops when the vessel holds so many
  bool asleep = false;  // still water is a finished answer: nothing to compute until something touches it

  bool open(Vec3 size, real h) {
    // Nothing of the scene before may live on: a list of what to reset is sure to miss something, so all of it is made anew.
    char* byte = reinterpret_cast<char*>(this);
    for (decltype(sizeof(0)) i = 0; i < sizeof(Water); i++) byte[i] = 0;
    new (static_cast<void*>(this), Anew{}) Water;
    count = boiled = frozen = drained = 0;
    vapoured = 0; puffs = 0;
    for (real& d : dry_) d = 0;
    for (real& d : join_) d = 0;
    for (real& d : parch_) d = 0;
    for (real& d : blend_) d = 0;
    jet = Jet{};
    airTemperature = 293; airTouch = 10;
    drain = false;
    poured = idle = quiet = unheated = 0;
    turn = 0;
    asleep = drawn = false;
    drawnKey[1] = -1;
    most = maxDrops;
    cell = h;
    per = 1 / h;
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / h + real(0.5));
    rowY = n[0] + 1;
    rowZ = rowY * (n[1] + 1);
    if ((n[0] + 1) * (n[1] + 1) * (n[2] + 1) > maxCells) { n[0] = n[1] = n[2] = 0; return false; }
    if (Poisson::needed(n) > Poisson::maxCells) { n[0] = n[1] = n[2] = 0; return false; }
    balance.open(n);
    for (int i = 0; i < maxCells; i++) pressure[i] = excess[i] = sheetOf[i] = 0;
    return true;
  }
  real shines(real t) const { return glow_(t); }  // W/(m2 K) that a skin radiates
  real volumeOfDrop() const { return cell * cell * cell / perCell; }  // of a whole one
  real wholes(int what = 0) const { real sum = 0; for (int i = 0; i < count; i++) if (drop[i].what == what) sum += drop[i].share; return sum; }
  real allWholes() const { real sum = 0; for (int i = 0; i < count; i++) sum += drop[i].share; return sum; }
  real volume() const { return wholes() * volumeOfDrop(); }
  // How heavy a drop is against water of the same volume: warm liquid is lighter, and rises.
  real heavy(const Drop& d) const { const Liquid& o = liquid[d.what]; if (d.piece) return o.firm; return o.weight * (1 - o.swells * (d.temperature - o.freezing)); }
  real radiusOf(real share) const { return cell * real(0.31) * exp(log(share) / 3); }
  bool add(Vec3 x, Vec3 v, real temperature, real share = 1, int what = 0) {
    if (count >= maxDrops || !n[0]) return false;
    Drop& d = drop[count++];
    d = Drop{};
    for (int a = 0; a < 3; a++) x[a] = clamp(x[a], edge(), n[a] * cell - edge());
    d.x = x; d.v = v;
    d.temperature = temperature;
    d.share = share;
    d.what = what;
    if (what) mixed = true;
    return true;
  }
  void fill(Vec3 lo, Vec3 hi, real temperature, int what = 0) {
    real s = cell / 2;
    for (real z = lo.z + s / 2; z < hi.z; z += s)
      for (real y = lo.y + s / 2; y < hi.y; y += s)
        for (real x = lo.x + s / 2; x < hi.x; x += s)
          add(Vec3{x, y, z} + Vec3{chance() - real(0.5), chance() - real(0.5), chance() - real(0.5)} * (s * real(0.5)), {}, temperature, 1, what);
  }

  // Steam for the air: where it has come up and how much, kg.
  struct Puff { Vec3 x; real kg; int what; } puff[256];
  int puffs = 0;
  void puffed(Vec3 x, real kg, int what = 0) {
    if (puffs < 256) { puff[puffs++] = {x, kg, what}; return; }
    for (int k = puffs - 1; k >= 0; k--) if (puff[k].what == what) { puff[k].kg += kg; return; }
    vented += kg;
  }
  real vented = 0;  // kg for which there was no place in the list
  // Is this place under water, and how warm is it there?
  // How full the cell around a place is, 1 for water at rest.
  real crowdAt(Vec3 x) const { return crowd[cellOf(x)] / perCell; }
  // Is what stands here some other liquid than water, for the greater part?
  int kindAt(Vec3 x) const { const int e = cellOf(x); return mixed && foreign[e] > real(0.5) ? other_[e] : 0; }
  bool fills(Vec3 x, real& t) const {
    if (!n[0] || !count) return false;
    const int e = cellOf(x);
    if (crowd[e] < real(0.45) * perCell || amount[e] <= 0) return false;
    t = warmth[e];
    return true;
  }
  // The body, and maybe the piece, that a drop at this place touches; -1 if none is near.
  int beside(Vec3 x, int& b) const {
    b = none;
    if (!n[0]) return none;
    const int e = cellOf(x);
    if (distance[e] < cell * real(1.2)) b = nearBody[e];
    return b == none ? none : ownPiece[e];
  }
  // Warmth of a fire that falls on the surface, J.
  void bask(Vec3 x, real joules) {
    int e = cellOf(x);
    if (amount[e] <= 0 && e >= rowY && amount[e - rowY] > 0) e -= rowY;
    sun_[e] += joules;
    basked = true;
  }
  bool basked = false;
  // Vapour taken from the surface: it leaves as mass and takes its heat along.
  void lose(Vec3 x, real kg, int what = 0) { (what ? parch_ : dry_)[cellOf(x)] += kg; if (kg > 0) asked_[what] += kg; }
  // Water comes back as it is, with no heat of condensation: that was given where it settled.
  void join(Vec3 x, real kg, int what = 0) { (what ? blend_ : join_)[cellOf(x)] += kg; }
  // What could not be taken where it was asked for, since few drops were there, is taken from all drops of that liquid a step later.
  real unpaid[maxLiquids] = {}, asked_[maxLiquids] = {};
  void dry() {
    real gone_[maxLiquids] = {}, part_of[maxLiquids];
    for (int k = 0; k < liquids; k++) { const real all = unpaid[k] > 0 ? wholes(k) * volumeOfDrop() * density * liquid[k].weight : real(0); part_of[k] = all > 0 ? min(unpaid[k] / all, real(0.2)) : real(0); }
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      const int e = cellOf(d.x);
      const Liquid& own = liquid[d.what];
      const real one = volumeOfDrop() * density * own.weight, *in = d.what ? blend_ : join_, *out = d.what ? parch_ : dry_;
      if (part_of[d.what] > 0) {
        const real part = part_of[d.what] * d.share;
        d.temperature -= part_of[d.what] * own.steam / own.heat; d.share -= part; (d.what ? flown : vapoured) += part; unpaid[d.what] -= part * one;
      }
      if ((d.what && d.what != other_[e]) || amount[e] <= 0 || (in[e] <= 0 && out[e] == 0)) continue;
      const real of_ = d.share * own.holds / (amount[e] * (d.what ? foreign[e] : 1 - foreign[e]));  // its part of what is like it here
      if (in[e] > 0) {
        const real adds = in[e] * of_, takes = min(adds, max(real(1.25) - d.share, 0) * one);
        d.share += takes / one; spill[d.what] += adds - takes;
      }
      if (out[e] == 0) continue;
      // what settles makes drops larger, up to a quarter; the rest waits to become a drop of its own
      const real asked = out[e] * of_, most_ = min(d.share - real(1.25), 0) * one;
      if (asked < most_) spill[d.what] += most_ - asked;
      const real gone = asked < 0 ? max(asked, most_) : min(asked, max(d.share - real(0.004), 0) * one * real(0.2));
      d.temperature -= gone * own.steam / (d.share * one * own.heat);
      d.share -= gone / one; (d.what ? flown : vapoured) += gone / one;
      if (gone > 0) gone_[d.what] += gone;
    }
    for (int k = 0; k < liquids; k++) unpaid[k] += asked_[k] - gone_[k], asked_[k] = 0;
    for (int e = 0; e < maxCells; e++) dry_[e] = join_[e] = 0;
    if (mixed) for (int e = 0; e < maxCells; e++) parch_[e] = blend_[e] = 0;
  }
  real spill[maxLiquids] = {};  // kg
  real vapoured = 0;  // in whole drops: gone without boiling
  void step(World& w, real dt, real heatPace) {
    if (!n[0]) return;
    // Without water only heat is left to follow, and it is slow.
    idle += dt;
    if (!count && !jet.on && idle < real(0.066)) return;
    const real waited = idle;
    idle = 0;
    if (asleep) visit(w, dt);
    if (asleep && !disturbed(w)) {
      if (waited < real(0.05)) { idle = waited; return; }  // only heat goes on, seldom
      drawBodies(w);
      dry();
      heat(w, (waited + unheated) * heatPace);
      unheated = 0;
      return;
    }
    pour(dt);
    // Drops far apart ask only who is near them, and the exact shape is looked at when they touch it: an old map will do.
    if (!lone || jet.on || turn % 4 == 0) drawBodies(w);
    if (count) {
      soak(w, dt);
      move(w, dt);
      if (++turn % 8 == 0) sort(), join();
      if (turn % 4 == 1) part();
      if (turn % 2) evenOut(w, dt);  // drops crowd slowly: every second step is enough
      gather();
      if (scattered()) slide(w, dt);
      else { project(w, dt); scatter(w, dt); }
      rest(w, dt);
      if (whole) solid.hold(*this);
    }
    unheated += waited;
    // Heat is slower than motion: through a cell of ice it goes for minutes, so a quarter of a second at once is exact enough.
    if ((turn % 3 && count) || unheated * heatPace < real(0.25)) return;
    dry();
    heat(w, unheated * heatPace);
    unheated = 0;
  }

  // Still water that a single drop falls into makes a ripple finer than a cell. To wake all of it for that would shake it for a second
  // each time, so the drop falls by itself, and what it falls into takes its mass and heat.
  int guests = 0;
  void visit(const World& w, real dt) {
    guests = 0;
    if (jet.on || w.wind.on || count <= sleepers || count - sleepers > 12) return;
    drawn = false;
    for (int i = sleepers; i < count;) {
      Drop& d = drop[i];
      d.v += w.gravity.at(d.x) * dt;
      d.x += d.v * dt;
      for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a], edge(), n[a] * cell - edge());
      const int e = cellOf(d.x);
      if (crowd[e] > real(0.4) * perCell) {
        real all = 0, best = 1e30f;
        int own = -1;
        for (int k = 0; k < sleepers; k++) if (drop[k].what == d.what && drop[k].share < real(1.2)) { const real far = dot(drop[k].x - d.x, drop[k].x - d.x); if (far < best) best = far, own = k; }
        if (own < 0 || best > cell * cell) return;
        Drop& o = drop[own];
        all = o.share + d.share;
        const real a = o.share / all, b = d.share / all;
        o.temperature = o.temperature * a + d.temperature * b; o.hidden = o.hidden * a + d.hidden * b; o.share = all;
        d = drop[--count];
        continue;
      }
      if (d.x.y <= cell * real(0.1)) return;  // it has met the floor: that is for all to reckon with
      if (nearBody[e] != none && distance[e] < cell * real(0.5)) {  // it runs down the side of what it has met
        Vec3 off = d.x - w.body[nearBody[e]].x;
        off.y = 0;
        d.x += off * (cell * real(0.25) / (length(off) + real(1e-6)));
        d.v = d.v * real(0.7);
      }
      i++;
    }
    guests = count - sleepers;
  }

  // A few drops far from each other do not press on one another: there is no pressure to look for, and surface tension keeps them
  // beads. That is so where no cell is a quarter full and all water, spread over the floor, would make a film of 0.15 mm.
  bool scattered() {
    lone = false;
    if (allWholes() * volumeOfDrop() > w0_() * real(0.00015)) return false;
    for (int i = 0; i < count; i++) if (crowd[cellOf(drop[i].x)] > perCell * real(0.25)) return false;
    for (int e = at(n[0], n[1], n[2]); e >= 0; e--) sheetOf[e] = 0;
    return lone = true;
  }
  real w0_() const { return real(n[0]) * cell * real(n[2]) * cell; }
  bool lone = false;
  Vec3 ground_;  // outward direction of what the last drop touched
  // A bead is held by what it lies on: water at the bottom stands, and inner friction takes speed away at a rate 3 nu / h^2,
  // about five times a second for a layer near a millimetre.
  void slide(const World& w, real dt) {
    const real keep = exp(-5 * dt);
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      for (Vec3& s : d.slope) s = {};
      if (!d.lies) continue;
      const int e = cellOf(d.x), b = icy[e] != none ? icy[e] : distance[e] < cell ? nearBody[e] : none;
      const Vec3 under = b != none && w.body[b].alive ? w.body[b].at(d.x - w.body[b].x) : Vec3{};
      d.v = under + (d.v - under) * keep;
    }
  }

  // --- the surface, for drawing ------------------------------------------------------------------------------------
  // Water at a wall is counted as if it went on behind it, and matter in water as if it were not there, so the surface reaches
  // walls, corners and bodies exactly.
  static constexpr int maxFine = 900000, maxLoose = 60000, maxCorners = 360000;
  struct Corner { Vec3 at, normal; } corner[maxCorners];
  int corners = 0, pictured = 0;  // pictured: number of the picture, changes only when the water does
  struct Loose { Vec3 at; real radius; } loose[maxLoose];  // drops too small to be seen in the field
  int looses = 0;

  // Skins of all liquids but water, each with its substance and warmth: they are not clear, and are drawn as solids are.
  struct Hot { Vec3 at, normal; real stuff, warmth; };
  static constexpr int maxHots = 150000, maxBeads = 6000;
  Hot hot[maxHots];
  int hots = 0;
  struct Bead { Vec3 at; real radius, stuff, warmth; } bead[maxBeads];
  int beads = 0;
  void draw(const World& w) {
    if (!n[0]) { corners = looses = hots = beads = 0; return; }
    if (asleep && drawn) return;
    drawn = asleep;
    pictured++;
    corners = looses = hots = beads = 0;
    if (!count) return;
    if (mixed) for (int k = 1; k < liquids; k++) {
      bool any = false;
      for (int i = 0; i < count && !any; i++) any = drop[i].what == k;
      if (!any || liquid[k].clear) continue;
      outline(w, k);
      const real skinless = liquid[k].freezing, stuff = real(liquid[k].stuff);
      auto put = [&](const Corner& q) {
        const real t = strangeHeat(q.at);
        if (hots < maxHots) hot[hots++] = {q.at, q.normal, stuff, t > 0 ? t : skinless};
      };
      for (int c = 0; c + 2 < corners && hots + 6 <= maxHots; c += 3) {
        const Corner* q = corner + c;
        if (q[0].at.y >= 0 && q[1].at.y >= 0 && q[2].at.y >= 0) { for (int m = 0; m < 3; m++) put(q[m]); continue; }
        // The edge of a puddle goes under the floor: that part is cut off, or it would show as teeth.
        Corner cut[4];
        int left = 0;
        for (int m = 0; m < 3; m++) {
          const Corner &a = q[m], &b = q[(m + 1) % 3];
          if (a.at.y >= 0) cut[left++] = a;
          if ((a.at.y >= 0) != (b.at.y >= 0)) { const real f = a.at.y / (a.at.y - b.at.y); cut[left++] = {a.at + (b.at - a.at) * f, a.normal + (b.normal - a.normal) * f}; }
        }
        for (int m = 1; m + 1 < left; m++) put(cut[0]), put(cut[m]), put(cut[m + 1]);
      }
      weave([&](Vec3 at_, Vec3 normal) { put({at_, normal}); });
      for (int l = 0; l < looses && beads < maxBeads; l++) { const real t = strangeHeat(loose[l].at); bead[beads++] = {loose[l].at, loose[l].radius, stuff, t > 0 ? t : skinless}; }
      corners = looses = 0;
    }
    outline(w, 0);
    weave([&](Vec3 at_, Vec3 normal) { if (corners < maxCorners) corner[corners++] = {at_, normal}; });
  }
  // How warm other liquids are at a place, evenly from cell to cell; 0 if there are none.
  real strangeHeat(Vec3 x) const {
    real t[3]; int c[3];
    for (int b = 0; b < 3; b++) { const real q = clamp(x[b] * per - real(0.5), 0, real(n[b]) - real(1.0005)); c[b] = int(q); t[b] = q - real(c[b]); }
    real sum = 0, all = 0;
    for (int m = 0; m < 8; m++) {
      const int e = at(c[0] + (m & 1), c[1] + (m >> 1 & 1), c[2] + (m >> 2));
      const real part = ((m & 1 ? t[0] : 1 - t[0]) + real(0.01)) * ((m & 2 ? t[1] : 1 - t[1]) + real(0.01)) * ((m & 4 ? t[2] : 1 - t[2]) + real(0.01)) * part_[1][e];
      sum += part * mean_[1][e]; all += part;
    }
    return all > 0 ? sum / all : real(0);
  }
  // Drops too fine for the field above, a jet in the air first of all, get a skin on a lattice four times finer, laid only where they
  // are. A drop among others is taken for an egg stretched the way its neighbours lie, and is drawn towards their middle, so a jet is
  // smooth along itself and a lone drop stays a ball (anisotropic kernels, Yu and Turk 2013).
  static constexpr int B = 8, maxBlocks = 1500, slots = 4096;
  struct Block { int key[3]; real v[B * B * B]; } block[maxBlocks];
  short slot[slots];
  int blocks = 0;
  static int hashed(int i, int j, int k) { return int((unsigned(i) * 73856093u ^ unsigned(j) * 19349663u ^ unsigned(k) * 83492791u) % unsigned(slots)); }
  int blockAt(int i, int j, int k, bool make) {
    int h = hashed(i, j, k);
    for (; slot[h] >= 0; h = (h + 1) % slots) { const int* q = block[slot[h]].key; if (q[0] == i && q[1] == j && q[2] == k) return slot[h]; }
    if (!make || blocks >= maxBlocks) return -1;
    slot[h] = short(blocks);
    Block& b = block[blocks];
    b.key[0] = i; b.key[1] = j; b.key[2] = k;
    for (real& v : b.v) v = 0;
    return blocks++;
  }
  // axis: the ways of the egg, each over its half-length, so that a point is inside while the sum of squares is under one.
  static constexpr int maxEggs = 9000, buckets = 8192;
  struct Egg { Vec3 at, axis[3], reach; } egg[maxEggs];
  int head[buckets], follow[maxEggs];
  void lay(real step) {
    real most = 0;
    for (int l = 0; l < looses; l++) most = max(most, loose[l].radius);
    const real wide = max(most, step) * 4, over = 1 / wide;
    auto key = [&](Vec3 x, int i, int j, int k) { return int((unsigned(int(x.x * over + 100) + i) * 73856093u ^ unsigned(int(x.y * over + 100) + j) * 19349663u ^ unsigned(int(x.z * over + 100) + k) * 83492791u) % unsigned(buckets)); };
    for (int& h : head) h = -1;
    for (int l = 0; l < looses; l++) { const int h = key(loose[l].at, 0, 0, 0); follow[l] = head[h]; head[h] = l; }
    for (int l = 0; l < looses; l++) {
      const Vec3 x = loose[l].at;
      const real reach_ = wide * max(loose[l].radius / most, real(0.5));
      Vec3 mean;
      real all = 0, m[3][3] = {};
      int many = 0;
      auto near_ = [&](auto&& f) {
        int seen[27], kinds = 0;
        for (int k = -1; k < 2; k++) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) {
          const int h = key(x, i, j, k);
          bool was = false;
          for (int q = 0; q < kinds; q++) was |= seen[q] == h;
          if (was) continue;
          seen[kinds++] = h;
          for (int o = head[h]; o >= 0; o = follow[o]) { const real d = length(loose[o].at - x) / reach_; if (d < 1) f(o, (1 - d * d * d) * loose[o].radius * loose[o].radius * loose[o].radius); }
        }
      };
      near_([&](int o, real w_) { mean += loose[o].at * w_; all += w_; many++; });
      mean = mean * (1 / all);
      Vec3 way[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
      real size[3] = {1, 1, 1};
      if (many > 6) {
        near_([&](int o, real w_) { const Vec3 d = loose[o].at - mean; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) m[a][b] += d[a] * d[b] * w_ / all; });
        // principal ways of the neighbours by turns that clear one pair at a time (Jacobi)
        for (int turn_ = 0; turn_ < 9; turn_++) {
          const int a = turn_ % 3 == 2 ? 1 : 0, b = turn_ % 3 == 0 ? 1 : 2, c = 3 - a - b;
          if (abs(m[a][b]) < real(1e-14)) continue;
          const real half_ = (m[b][b] - m[a][a]) / (2 * m[a][b]), t = (half_ >= 0 ? 1 : -1) / (abs(half_) + sqrt(half_ * half_ + 1)), cs = 1 / sqrt(t * t + 1), sn = t * cs;
          const real aa = m[a][a] - t * m[a][b], bb = m[b][b] + t * m[a][b], ac = cs * m[a][c] - sn * m[b][c], bc = sn * m[a][c] + cs * m[b][c];
          m[a][a] = aa; m[b][b] = bb; m[a][b] = m[b][a] = 0; m[a][c] = m[c][a] = ac; m[b][c] = m[c][b] = bc;
          const Vec3 u = way[a] * cs - way[b] * sn, v_ = way[a] * sn + way[b] * cs;
          way[a] = u; way[b] = v_;
        }
        real longest = 0;
        for (int a = 0; a < 3; a++) size[a] = sqrt(max(m[a][a], 0)), longest = max(longest, size[a]);
        for (real& q : size) q = max(q, longest * real(0.3));
        const real even_ = exp(log(size[0] * size[1] * size[2]) / 3);  // the egg holds as much as the ball did
        for (real& q : size) q /= even_;
      }
      const real pulled = min(real(many) / 12, 1) * real(0.85);
      Egg& g = egg[l];
      g.at = x * (1 - pulled) + mean * pulled;
      const real r_ = max(loose[l].radius, step) * (many > 6 ? real(2.7) : real(2.45));
      g.reach = {};
      for (int a = 0; a < 3; a++) {
        const real half_ = max(size[a] * r_, step * real(1.6));
        for (int b = 0; b < 3; b++) g.reach[b] += way[a][b] * way[a][b] * half_ * half_;
        g.axis[a] = way[a] * (1 / half_);
      }
      for (int b = 0; b < 3; b++) g.reach[b] = sqrt(g.reach[b]);
    }
  }
  template <class F>
  void weave(F&& corner_) {
    if (!looses) return;
    const real step = cell / 8, one = 1 / step;
    blocks = 0;
    for (short& k : slot) k = -1;
    if (looses > maxEggs) return;
    lay(step);
    int left = 0;
    for (int l = 0; l < looses; l++) {
      bool room_ = true;
      const Egg& g = egg[l];
      const Vec3 x = g.at * one, r = g.reach * one;
      const int lo[3] = {int(x.x - r.x + 1000) - 999, int(x.y - r.y + 1000) - 999, int(x.z - r.z + 1000) - 999}, hi[3] = {int(x.x + r.x + 1000) - 1000, int(x.y + r.y + 1000) - 1000, int(x.z + r.z + 1000) - 1000};
      for (int k = lo[2]; k <= hi[2]; k++) for (int j = lo[1]; j <= hi[1]; j++) for (int i = lo[0]; i <= hi[0]; i++) {
        const Vec3 d = (Vec3{real(i), real(j), real(k)} - x) * step;
        const real a = dot(d, g.axis[0]), b_ = dot(d, g.axis[1]), c = dot(d, g.axis[2]), far = 1 - a * a - b_ * b_ - c * c;
        if (far <= 0) continue;
        const int b = blockAt((i + 800) / B, (j + 800) / B, (k + 800) / B, true);
        if (b < 0) { room_ = false; continue; }
        block[b].v[(i + 800) % B + B * ((j + 800) % B + B * ((k + 800) % B))] += far * far * real(0.72);
      }
      if (!room_) loose[left++] = loose[l];
    }
    looses = left;  // those for which there was no room are drawn as balls
    constexpr int N = B + 2;
    static real v[N * N * N];
    static Corner mid[(B + 1) * (B + 1) * (B + 1)];
    for (int b = 0; b < blocks; b++) {
      int near_[27];
      for (int m = 0; m < 27; m++) near_[m] = blockAt(block[b].key[0] + m % 3 - 1, block[b].key[1] + m / 3 % 3 - 1, block[b].key[2] + m / 9 - 1, false);
      bool some = false;
      for (int k = -1; k <= B; k++) for (int j = -1; j <= B; j++) for (int i = -1; i <= B; i++) {
        const int m = (i < 0 ? 0 : i < B ? 1 : 2) + 3 * (j < 0 ? 0 : j < B ? 1 : 2) + 9 * (k < 0 ? 0 : k < B ? 1 : 2);
        const real q = near_[m] < 0 ? real(0) : block[near_[m]].v[(i + B) % B + B * ((j + B) % B + B * ((k + B) % B))];
        v[i + 1 + N * (j + 1 + N * (k + 1))] = q;
        some |= q > real(0.5);
      }
      if (!some) continue;
      const Vec3 zero = Vec3{real(block[b].key[0] * B - 800), real(block[b].key[1] * B - 800), real(block[b].key[2] * B - 800)};
      const int go[3] = {1, N, N * N}, turn[3] = {1, B + 1, (B + 1) * (B + 1)};
      for (int k = 0; k <= B; k++) for (int j = 0; j <= B; j++) for (int i = 0; i <= B; i++) {  // cubes from the point before the block
        const real* f = v + i + N * (j + N * k);
        int in = 0;
        for (int m = 0; m < 8; m++) in += f[(m & 1) + N * (m >> 1 & 1) + N * N * (m >> 2)] > real(0.5);
        if (!in || in == 8) continue;
        Vec3 sum, slope;
        int cuts = 0;
        for (int a = 0; a < 3; a++) for (int m = 0; m < 4; m++) {
          const int p = (a + 1) % 3, q = (a + 2) % 3, base = go[p] * (m & 1) + go[q] * (m >> 1);
          const real one_ = f[base], two = f[base + go[a]];
          slope[a] += one_ - two;
          if ((one_ > real(0.5)) == (two > real(0.5))) continue;
          Vec3 x;
          x[p] = real(m & 1); x[q] = real(m >> 1); x[a] = (real(0.5) - one_) / (two - one_);
          sum += x; cuts++;
        }
        mid[i + turn[1] * j + turn[2] * k] = {(zero + Vec3{real(i - 1), real(j - 1), real(k - 1)} + sum * (real(1) / cuts)) * step, slope * (1 / (length(slope) + real(1e-9)))};
      }
      for (int k = 0; k < B; k++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) {
        const int e = i + 1 + N * (j + 1 + N * (k + 1)), c = i + 1 + turn[1] * (j + 1) + turn[2] * (k + 1);
        for (int a = 0; a < 3; a++) {
          const bool first = v[e] > real(0.5);
          if (first == (v[e + go[a]] > real(0.5))) continue;
          const int p = turn[(a + 1) % 3], q = turn[(a + 2) % 3];
          const Corner s4[4] = {mid[c - p - q], mid[c - q], mid[c], mid[c - p]};
          static constexpr int order[2][6] = {{0, 2, 1, 0, 3, 2}, {0, 1, 2, 0, 2, 3}};
          for (int m : order[first]) corner_(s4[m].at, s4[m].normal);
        }
      }
    }
  }
  // The skin of one liquid.
  // Those that are clear are drawn with water.
  int looks(const Drop& d) const { return liquid[d.what].clear ? 0 : d.what; }
  void outline(const World& w, int what) {
    if (lone) { for (int i = 0; i < count && looses < maxLoose; i++) if (looks(drop[i]) == what) loose[looses++] = {drop[i].x, radiusOf(drop[i].share)}; return; }
    const real perHalf = 2 * per;
    for (int a = 0; a < 3; a++) fine[a] = 2 * n[a];
    const int X = 1, Y = fine[0], Z = fine[0] * fine[1], total = Z * fine[2];
    if (total > maxFine) return;
    for (int i = 0; i < total; i++) thick[i] = 0;
    auto locate = [&](Vec3 x, real* t) {
      int c[3];
      for (int a = 0; a < 3; a++) { const real q = clamp(x[a] * perHalf - real(0.5), 0, real(fine[a]) - real(1.0005)); c[a] = int(q); t[a] = q - real(c[a]); }
      return c[0] + c[1] * Y + c[2] * Z;
    };
    const bool puddles = abs(w.gravity.at(w.size * real(0.5)).y) > 1 && fine[0] * fine[2] <= maxColumns;
    auto inPuddle = [&](const Drop& d) {
      if (!puddles || (what ? !low_[cellOf(d.x)] : sheetOf[cellOf(d.x)] <= 0)) return false;
      return d.x.y < cell || (w.dune.here() && d.x.y < w.dune.at(d.x.x, d.x.z) + cell && nearBody[cellOf(d.x)] == w.dune.body);
    };
    if (puddles) for (int i = 0; i < fine[0] * fine[2]; i++) puddle[i] = 0;
    for (int i = 0; i < count; i++) {
      real t[3];
      if (looks(drop[i]) != what) continue;
      if (inPuddle(drop[i])) {
        locate(drop[i].x, t);
        const int a = int(clamp(drop[i].x.x * perHalf - real(0.5), 0, real(fine[0]) - real(1.0005))), b = int(clamp(drop[i].x.z * perHalf - real(0.5), 0, real(fine[2]) - real(1.0005))), e = a + fine[0] * b;
        const real v = drop[i].share / perCell * 8 * cell / 2;  // height it adds to a half-cell
        puddle[e] += v * (1 - t[0]) * (1 - t[2]); puddle[e + 1] += v * t[0] * (1 - t[2]); puddle[e + fine[0]] += v * (1 - t[0]) * t[2]; puddle[e + fine[0] + 1] += v * t[0] * t[2];
        continue;
      }
      real* f = thick + locate(drop[i].x, t);
      const Four part = Four{(1 - t[1]) * (1 - t[2]), t[1] * (1 - t[2]), (1 - t[1]) * t[2], t[1] * t[2]} * drop[i].share, far = part * t[0], near = part - far;
      f[0] += near[0]; f[X] += far[0]; f[Y] += near[1]; f[Y + X] += far[1]; f[Z] += near[2]; f[Z + X] += far[2]; f[Y + Z] += near[3]; f[Y + Z + X] += far[3];
    }
    // What only a border holds together is rounder than eight drops to a cell can tell.
    for (int pass = 0; pass < (what ? 6 : 3); pass++) blur(thick, Y, Z);
    if (mixed && !what) {  // another liquid within water is no hole in it
      for (int i = 0; i < total; i++) room[i] = 0;
      for (int i = 0; i < count; i++) if (looks(drop[i])) {
        real t[3];
        real* f = room + locate(drop[i].x, t);
        const Four part = Four{(1 - t[1]) * (1 - t[2]), t[1] * (1 - t[2]), (1 - t[1]) * t[2], t[1] * t[2]} * drop[i].share, far = part * t[0], near = part - far;
        f[0] += near[0]; f[X] += far[0]; f[Y] += near[1]; f[Y + X] += far[1]; f[Z] += near[2]; f[Z + X] += far[2]; f[Y + Z] += near[3]; f[Y + Z + X] += far[3];
      }
      for (int pass = 0; pass < 3; pass++) blur(room, Y, Z);
      for (int e = 0; e < total; e++) thick[e] /= max(1 - room[e], real(0.12));
    }
    if (anyBody) {
      for (int k = 0, e = 0; k < fine[2]; k++) for (int j = 0; j < fine[1]; j++) for (int i = 0; i < fine[0]; i++, e++) room[e] = distance[at(i >> 1, j >> 1, k >> 1)] > cell * 2 ? real(1) : clamp(real(0.5) + gap(i, j, k) * perHalf, 0, 1);
      for (int pass = 0; pass < 3; pass++) blur(room, Y, Z);
      for (int e = 0; e < total; e++) thick[e] /= max(room[e], real(0.12));
    }
    if (!what) flatten(w);
    const real half = cell / 2;
    skin.wrap(fine, true, [&](int i, int j, int k) { return thick[i + j * Y + k * Z]; }, [&](Vec3 at, Vec3 normal) { if (corners < maxCorners) corner[corners++] = {at * half, normal}; });
    corners -= corners % 3;
    if (puddles) spread(w);
    for (int i = 0; i < count && looses < maxLoose; i++) {
      real t[3];
      if (looks(drop[i]) != what) continue;
      const int e = locate(drop[i].x, t);
      if (inPuddle(drop[i]) && puddle[int(clamp(drop[i].x.x * perHalf, 0, real(fine[0]) - real(0.5))) + fine[0] * int(clamp(drop[i].x.z * perHalf, 0, real(fine[2]) - real(0.5)))] > rim) continue;
      real near_ = max(thick[e], thick[e + X + Y + Z]);
      const int steps[3] = {X, Y, Z};
      if (what) for (int step : steps) for (int far = -3; far <= 3; far++) if (e + step * far >= 0 && e + step * far < total) near_ = max(near_, thick[e + step * far]);
      if (near_ < (what ? real(0.5) : real(0.3))) loose[looses++] = {drop[i].x, radiusOf(drop[i].share)};
    }
  }

 private:
  friend class Whole;
  int fine[3] = {0, 0, 0};
  Skin<24000> skin;
  bool drawn = false;
  // Distance to the nearest body at the middle of an eighth of a cell.
  real gap(int i, int j, int k) const {
    const int c[3] = {i, j, k};
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) { const int own = c[a] >> 1, other = c[a] & 1 ? own + 1 : own - 1; lo[a] = own; hi[a] = other < 0 ? 0 : other >= n[a] ? n[a] - 1 : other; }
    real sum = 0;
    for (int m = 0; m < 8; m++)
      sum += min(distance[at(m & 1 ? hi[0] : lo[0], m & 2 ? hi[1] : lo[1], m & 4 ? hi[2] : lo[2])], cell * 2) * ((m & 1 ? real(0.25) : real(0.75)) * (m & 2 ? real(0.25) : real(0.75)) * (m & 4 ? real(0.25) : real(0.75)));
    return sum;
  }
  // Eight drops to a cell place the surface with an error of a few millimetres, and such bumps are not waves: gravity would
  // have levelled them long ago, only the grid cannot see them. Heights of neighbouring columns are evened, the more the longer
  // water has been calm; steps and slopes steeper than the error are left alone.
  void flatten(const World& w) {
    const Vec3 g = w.gravity.at(w.size * real(0.5));
    const int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, p = up == 0 ? 1 : 0, q = up == 2 ? 1 : 2;
    if (length(g) < 1 || abs(g[up]) < real(0.99) * length(g) || fine[p] * fine[q] > maxColumns) return;
    const int step[3] = {1, fine[0], fine[0] * fine[1]}, tall = fine[up], sign = g[up] < 0 ? 1 : -1;
    auto value = [&](int c, int j) -> real& { return thick[c + (sign > 0 ? j : tall - 1 - j) * step[up]]; };
    const int wide = fine[p], deep = fine[q];
    for (int b = 0, e = 0; b < deep; b++) for (int a = 0; a < wide; a++, e++) {
      const int c = a * step[p] + b * step[q];
      high[e] = -1;
      for (int j = tall - 2; j >= 0; j--) if (value(c, j) >= real(0.5)) { if (value(c, j + 1) < real(0.5)) high[e] = real(j) + (value(c, j) - real(0.5)) / (value(c, j) - value(c, j + 1)); break; }
      even[e] = high[e];
    }
    const int rounds_ = 6 + int(200 * clamp(quiet / real(1.6), 0, 1));
    for (int k = 0; k < rounds_; k++) {
      for (int b = 0, e = 0; b < deep; b++) for (int a = 0; a < wide; a++, e++) {
        real sum = 0;
        if (even[e] >= 0) {
          const int o[4] = {a ? e - 1 : e, a + 1 < wide ? e + 1 : e, b ? e - wide : e, b + 1 < deep ? e + wide : e};
          for (int m : o) if (even[m] >= 0) sum += clamp(even[m] - even[e], real(-0.7), real(0.7)) * (abs(high[m] - high[e]) < real(0.9) ? real(0.2) : real(0));
        }
        bend[e] = sum;
      }
      for (int e = 0; e < wide * deep; e++) even[e] += bend[e];
    }
    for (int b = 0, e = 0; b < deep; b++) for (int a = 0; a < wide; a++, e++) {
      if (high[e] < 0) continue;
      const real by = clamp(even[e] - high[e], real(-1.5), real(1.5));
      const int c = a * step[p] + b * step[q], from = int(high[e]) - 4 < 0 ? 0 : int(high[e]) - 4, to = int(high[e]) + 5 >= tall ? tall - 1 : int(high[e]) + 5;
      real was[12];
      for (int j = from; j <= to; j++) was[j - from] = value(c, j);
      for (int j = from; j <= to; j++) {  // fades out below the surface
        const real shift = by * clamp((real(j) - high[e] + 4) / 2, 0, 1), x = clamp(real(j) - shift, real(from), real(to) - real(0.001));
        const int i = int(x);
        value(c, j) = was[i - from] + (was[i + 1 - from] - was[i - from]) * (x - real(i));
      }
    }
  }
  // Puddles: too thin for the lattice of the skin, so their upper side is laid out as heights over the floor. It ends where the
  // height falls below what a rim of water would keep.
  static constexpr real rim = real(0.0005);
  void spread(const World& w) {
    const int wide = fine[0], deep = fine[2];
    for (int pass = 0; pass < 2; pass++) {
      for (int b = 0; b < deep; b++) { real last = puddle[b * wide]; for (int a = 0; a < wide; a++) { real& own = puddle[a + b * wide]; const real was = own, next = a + 1 < wide ? puddle[a + 1 + b * wide] : was; own = was / 2 + (last + next) / 4; last = was; } }
      for (int a = 0; a < wide; a++) { real last = puddle[a]; for (int b = 0; b < deep; b++) { real& own = puddle[a + b * wide]; const real was = own, next = b + 1 < deep ? puddle[a + (b + 1) * wide] : was; own = was / 2 + (last + next) / 4; last = was; } }
    }
    const real half = cell / 2;
    auto value = [&](int a, int b) { return puddle[(a < 0 ? 0 : a >= wide ? wide - 1 : a) + wide * (b < 0 ? 0 : b >= deep ? deep - 1 : b)]; };
    auto at_ = [&](int a, int b) {  // a corner of half-cells: mean of the four around
      const real n0 = value(a - 1, b - 1), n1 = value(a, b - 1), n2 = value(a - 1, b), n3 = value(a, b);
      Corner c;
      c.at = {real(a) * half, (n0 + n1 + n2 + n3) / 4 - rim, real(b) * half};
      Vec3 lean = {(n0 + n2 - n1 - n3) / (2 * half), 1, (n0 + n1 - n2 - n3) / (2 * half)};
      if (w.dune.here()) { const Vec3 s = w.dune.normal(c.at.x, c.at.z); lean += Vec3{s.x / s.y, 0, s.z / s.y}; c.at.y = c.at.y > 0 ? c.at.y + w.dune.at(c.at.x, c.at.z) : real(-1); }
      c.normal = Polyhedron::unit(lean);
      return c;
    };
    for (int b = 0; b < deep; b++) for (int a = 0; a < wide && corners + 6 <= maxCorners; a++) {
      const Corner c[4] = {at_(a, b), at_(a + 1, b), at_(a, b + 1), at_(a + 1, b + 1)};
      if (c[0].at.y <= 0 && c[1].at.y <= 0 && c[2].at.y <= 0 && c[3].at.y <= 0) continue;
      const int order[6] = {0, 2, 1, 1, 2, 3};
      for (int k : order) corner[corners++] = c[k];
    }
  }
  static constexpr int maxColumns = 40000;
  real puddle[maxColumns];
  real high[maxColumns], even[maxColumns], bend[maxColumns];
  // Each value becomes a quarter, a half and a quarter of itself and its neighbours, along all three axes.
  void blur(real* f, int Y, int Z) {
    for (int k = 0; k < fine[2]; k++) for (int j = 0; j < fine[1]; j++) {
      real* r = f + j * Y + k * Z;
      real last = r[0];
      for (int i = 0; i < Y; i++) { const real own = r[i], next = i + 1 < Y ? r[i + 1] : own; r[i] = own * real(0.5) + (last + next) * real(0.25); last = own; }
    }
    for (int k = 0; k < fine[2]; k++) across(f + k * Z, Y, fine[1], Y);
    across(f, Z, fine[2], Z);
  }
  // Rows of `width` numbers that follow each other at `stride`.
  void across(real* f, int stride, int rows, int width) {
    for (int i = 0; i < width; i++) line[i] = f[i];
    for (int j = 0; j < rows; j++) {
      real* __restrict r = f + j * stride;
      real* __restrict line = this->line;
      if (j + 1 == rows) { for (int i = 0; i < width; i++) r[i] = r[i] * real(0.75) + line[i] * real(0.25); break; }
      const real* __restrict next = r + stride;
      for (int i = 0; i < width; i++) { const real own = r[i]; r[i] = own * real(0.5) + (line[i] + next[i]) * real(0.25); line[i] = own; }
    }
  }
  bool disturbed(World& w) {
    bool wake = jet.on || w.wind.on || count != sleepers + guests || boiled + frozen != changes;
    for (int b = 0; b < w.bodies && !wake; b++) {
      const Body& body = w.body[b];
      // ice that grew or thawed a little is looked at again by the solver of contacts, and if it lies still, that is not a disturbance
      wake = body.alive && !body.fixed && !body.asleep() && (body.calm < Body::sleepAfter - 10 || length(body.v) + length(body.w) * body.radius > real(0.03));
    }
    if (!wake) return false;
    asleep = false;
    // Ice that slowly melts or grows is no reason for waves.
    real fastest = jet.on || w.wind.on ? real(1) : real(0);
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed) fastest = max(fastest, length(w.body[b].v));
    quiet = fastest < real(0.12) ? real(1.2) : real(0);
    return true;
  }
  // Slow water is slowed more and more, and then stops for good. Real water does the same, only by friction in films thinner than a cell.
  void rest(World& w, real dt) {
    real sum = 0, fastest = 0;
    real whole = 0;
    for (int i = 0; i < count; i++) sum += dot(drop[i].v, drop[i].v) * drop[i].share, whole += drop[i].share;
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed && !w.body[b].asleep()) fastest = max(fastest, length(w.body[b].v) + length(w.body[b].w) * w.body[b].radius);
    const bool slow = !unsettled && !jet.on && !w.wind.on && sum < whole * real(0.06 * 0.06) && fastest < real(0.12);
    quiet = slow ? quiet + dt : max(0, quiet - 3 * dt);
    if (quiet <= 0) return;
    const real keep = exp(-dt * 6 * min(quiet, 2));
    for (int i = 0; i < count; i++) drop[i].v = drop[i].v * keep;
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].ball) w.body[b].v = w.body[b].v * keep, w.body[b].w = w.body[b].w * keep;
    if (quiet < real(1.6)) return;
    asleep = true;
    sleepers = count;
    changes = boiled + frozen;
    for (int i = 0; i < count; i++) drop[i].v = {}, drop[i].slope[0] = drop[i].slope[1] = drop[i].slope[2] = {};
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && !w.body[b].fixed) w.body[b].calm = Body::sleepAfter, w.body[b].v = w.body[b].w = w.body[b].push = w.body[b].twist = {};
  }

  static constexpr int none = -1;
  real edge() const { return cell * real(0.02); }
  int at(int i, int j, int k) const { return i + rowY * j + rowZ * k; }
  int stride(int a) const { return a == 0 ? 1 : a == 1 ? rowY : rowZ; }
  int cellOf(Vec3 x) const { return at(along(x.x, 0), along(x.y, 1), along(x.z, 2)); }
  int along(real x, int a) const { return int(clamp(x * per, 0, real(n[a]) - real(0.001))); }
  real chance() { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return static_cast<real>(random & 0xffffff) / 16777216; }

  // --- bodies on the grid ---------------------------------------------------------------------------------------
  // Which body stands in each cell, and which share of every face between cells it covers.
  void drawBodies(World& w) {
    // Nothing has moved or changed its shape since the last time: the picture still holds.
    real key[4] = {real(w.frozen.number + w.dune.number), real(w.bodies), 0, 0};
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (!body.alive || (body.ball && body.radius < cell)) continue;
      key[2] += (body.x.x * 3 + body.x.y * 5 + body.x.z * 7) * real(b + 1) + real(b);
      key[3] += (body.q.x * 3 + body.q.y * 5 + body.q.z * 7) * real(b + 1);
    }
    bool same = drawnKey[1] >= 0;
    for (int c = 0; c < 4; c++) same &= key[c] == drawnKey[c], drawnKey[c] = key[c];
    if (same) return;
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) owner[i] = icy[i] = plain[i] = none, distance[i] = 1e30f;
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) cover[a][i] = 0;
    anyBody = false;
    drawDune(w);
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (b == w.dune.body) continue;
      if (!body.alive || (body.ball && body.radius < cell)) continue;
      anyBody = true;
      if (body.lump >= 0) { drawIce(w, b); continue; }
      if (body.ball) { drawShape(b, body.x, body.radius, none, [&](Vec3 x) { return length(x - body.x) - body.radius; }); continue; }
      Mat3 r = body.q.matrix();
      for (int p = body.piece; p >= 0; p = w.piece[p].next) {
        const Piece& s = w.piece[p];
        drawShape(b, body.x + r * s.centre, s.radius, p, [&](Vec3 x) {
          Vec3 q = back(r, x - body.x);
          real most = -1e30f;
          for (int f = 0; f < s.shape.faces; f++) most = max(most, dot(s.shape.face[f].normal, q) - s.shape.face[f].distance);
          return most;
        });
        // A piece thinner than a cell may miss every centre, but it is still there.
        int e = cellOf(body.x + r * s.centre);
        if (owner[e] == none) owner[e] = nearBody[e] = b, ownPiece[e] = p, distance[e] = 0;
      }
    }
  }
  // A heap: everything below its height.
  void drawDune(const World& w) {
    if (!w.dune.here() || w.dune.body < 0) return;
    anyBody = true;
    const int b = w.dune.body;
    for (int k = 0; k <= n[2]; k++) for (int i = 0; i <= n[0]; i++) {
      const real h = cell / 2, x = i * cell, z = k * cell;
      const real mid = w.dune.at(x + h, z + h), side = w.dune.at(x, z + h), front = w.dune.at(x + h, z);
      const real lean = w.dune.normal(x + h, z + h).y;
      for (int j = 0; j <= n[1]; j++) {
        const int e = at(i, j, k);
        const real y = j * cell, d = (y + h - mid) * lean;
        if (d > cell * 2) break;
        if (d < distance[e]) distance[e] = d, nearBody[e] = b, ownPiece[e] = none;
        if (d < cell * real(1.5)) plain[e] = b;
        if (d < 0) owner[e] = b;
        const real c[3] = {clamp((side - y) * per, 0, 1), clamp(real(0.5) + (mid - y) * per, 0, 1), clamp((front - y) * per, 0, 1)};
        for (int a = 0; a < 3; a++) if (c[a] > cover[a][e]) cover[a][e] = c[a], coverBy[a][e] = b;
      }
    }
  }
  // The layer of water that touches sand sinks into it, all of a drop or a part.
  bool drunk(World& w, Drop& d, real dt) {
    Dune& s = w.dune;
    const int e = s.column(d.x.x, d.x.z);
    if (s.high[e] < real(0.001) || (d.what && liquid[d.what].freezing > 400)) return false;  // metal closes the pores as it sets
    const real volume_ = d.share * volumeOfDrop();
    // Pores drink at the speed water passes through coarse sand, a few millimetres a second, and dry ones also suck: the less
    // water has gone in, the stronger, K (1 + psi pores / F) (Green and Ampt 1911; suction of coarse sand taken as 3 cm).
    const real room = (Dune::pores * s.high[e] - s.wet[e]) * s.d * s.d, r = radiusOf(d.share);
    const real suck = 1 + real(0.03) * Dune::pores * (1 - s.soaked(e)) / max(s.wet[e], real(0.001));
    if (chance() < real(0.006) * suck * dt * 3 * r * r / volume_ && room > volume_ * real(0.3)) {
      real left = volume_;
      for (int ring = 0; ring < 5 && left > 0; ring++) for (int q = -ring; q <= ring && left > 0; q++) for (int p = -ring; p <= ring && left > 0; p++) {
        if ((p < 0 ? -p : p) != ring && (q < 0 ? -q : q) != ring) continue;
        const int i = e % s.n[0] + p, k = e / s.n[0] + q;
        if (i < 0 || k < 0 || i >= s.n[0] || k >= s.n[1]) continue;
        real& m = s.wet[i + s.n[0] * k];
        const real put = clamp(Dune::pores * s.high[i + s.n[0] * k] - m, 0, min(left / (s.d * s.d), real(0.003)));
        m += put; left -= put * s.d * s.d;
      }
      if (left > volume_ * real(0.02)) { d.share = left / volumeOfDrop(); return false; }
      owe[d.what] += left;
      s.number++; s.restless = true;
      return true;
    }
    return false;
  }
  // A drop on sand: it is stopped, throws some sand aside if it is fast, drags some along if it runs, and sinks in.
  bool onDune(World& w, Drop& d, real dt) {
    Dune& s = w.dune;
    const real top = s.at(d.x.x, d.x.z);
    if (d.x.y > top + edge()) return d.x.y < top + radiusOf(d.share) && drunk(w, d, dt);
    const int e = s.column(d.x.x, d.x.z);
    if (s.high[e] < real(0.001)) return false;
    const Vec3 out = s.normal(d.x.x, d.x.z);
    d.x.y = max(top, edge());
    d.lies = 1;
    const real into = dot(d.v, out), volume_ = d.share * volumeOfDrop();
    if (into < 0) d.v = d.v - out * into;
    const real run = length(d.v), hit = -into;
    // Splash by a hard stroke, and the load that running water carries, both as shares of the water itself.
    const real dig = min(volume_ * (hit > 1 ? real(0.05) * (hit - 1) : real(0)) + volume_ * real(0.25) * max(run - real(0.15), 0) * dt * 6, s.high[e] * s.d * s.d * real(0.2));
    if (dig > 0) {
      const real a = chance() * real(6.2831853);
      const Vec3 way = run > real(0.3) ? d.v * (real(0.03) / run) : Vec3{cosine(a), 0, cosine(a - real(1.5708))} * real(0.035);
      const real damp = s.wet[e] * dig / (s.high[e] * s.d * s.d);
      s.high[e] -= dig / (s.d * s.d); s.wet[e] -= damp;
      const real x = clamp(d.x.x + way.x, 0, w.size.x), z = clamp(d.x.z + way.z, 0, w.size.z);
      s.add(x, z, dig);
      s.wet[s.column(x, z)] += damp;
    }
    return drunk(w, d, dt);
  }
  // Ice of small cells: the share of a water cell, and of the space around each of its faces, that it fills (Batty et al. 2007).
  void drawIce(const World& w, int b) {
    const Body& body = w.body[b];
    const Lump& l = w.frozen.lump[body.lump];
    const Mat3 r = body.q.matrix();
    const Vec3 dx = r * Vec3{l.h, 0, 0} * per, dy = r * Vec3{0, l.h, 0} * per, dz = r * Vec3{0, 0, l.h} * per, x0 = (body.x + r * l.middle(0, 0, 0)) * per;
    const real part = l.h * per * l.h * per * l.h * per * real(1.08);  // cells at a slant fall unevenly: a full cell must count as full
    int lo[3] = {n[0], n[1], n[2]}, hi[3] = {-1, -1, -1};
    const int step[3] = {1, rowY, rowZ};
    for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) {
      Vec3 x = x0 + dy * real(j) + dz * real(k);
      const real* f = w.frozen.fill + l.at(0, j, k);
      for (int i = 0; i < l.n[0]; i++, x += dx) {
        if (f[i] <= 0) continue;
        int c[3], half[3];
        for (int a = 0; a < 3; a++) {
          const real q = clamp(x[a], 0, real(n[a]) - real(0.001));
          c[a] = int(q); half[a] = int(q + real(0.5));
          if (c[a] < lo[a]) lo[a] = c[a];
          if (c[a] > hi[a]) hi[a] = c[a];
        }
        const int e = at(c[0], c[1], c[2]);
        const real own = f[i] * part;
        iceShare[e] += own;
        for (int a = 0; a < 3; a++) iceCover[a][e + (half[a] - c[a]) * step[a]] += own;
      }
    }
    for (int k = lo[2]; k <= (hi[2] < 0 ? -1 : hi[2] + 1); k++) for (int j = lo[1]; j <= hi[1] + 1; j++) for (int i = lo[0]; i <= hi[0] + 1; i++) {
      const int e = at(i, j, k);
      const real share = min(iceShare[e], 1);
      iceShare[e] = 0;
      for (int a = 0; a < 3; a++) {
        const real c = min(iceCover[a][e], 1);
        iceCover[a][e] = 0;
        if (c > cover[a][e]) cover[a][e] = c, coverBy[a][e] = b;
      }
      if (share <= real(0.01) || i >= n[0] || j >= n[1] || k >= n[2]) continue;
      const real d = (real(0.5) - share) * real(1.7) * cell;
      if (d < distance[e]) distance[e] = d, nearBody[e] = b, ownPiece[e] = none;
      if (share > real(0.5)) owner[e] = b;
      for (int q = -1; q <= 1; q++) for (int p = -1; p <= 1; p++) for (int o = -1; o <= 1; o++)  // ice is felt a cell away
        if (i + o >= 0 && j + p >= 0 && k + q >= 0 && i + o < n[0] && j + p < n[1] && k + q < n[2]) icy[at(i + o, j + p, k + q)] = b;
    }
  }

  template <class F>
  void drawShape(int b, Vec3 centre, real radius, int p, F&& far) {
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) {
      lo[a] = int(clamp((centre[a] - radius) / cell - 1, 0, n[a]));
      hi[a] = int(clamp((centre[a] + radius) / cell + 1, 0, n[a]));
    }
    for (int k = lo[2]; k <= hi[2]; k++)
      for (int j = lo[1]; j <= hi[1]; j++)
        for (int i = lo[0]; i <= hi[0]; i++) {
          int e = at(i, j, k);
          Vec3 x = Vec3{real(i), real(j), real(k)} * cell;
          real h = cell / 2, d = far(x + Vec3{h, h, h});
          if (d < distance[e]) distance[e] = d, ownPiece[e] = p, nearBody[e] = b;
          if (d < cell * real(1.5)) plain[e] = b;
          if (d < 0) owner[e] = b;
          Vec3 middle[3] = {{0, h, h}, {h, 0, h}, {h, h, 0}};
          for (int a = 0; a < 3; a++) {
            real c = clamp(real(0.5) - far(x + middle[a]) / cell, 0, 1);
            if (c > cover[a][e]) cover[a][e] = c, coverBy[a][e] = b;
          }
        }
  }

  // Bodies smaller than a cell are not seen by the pressure equation: water lifts and drags them by Archimedes and by drag.
  void soak(World& w, real dt) {
    for (int i = 0; i < w.bodies; i++) {
      Body& b = w.body[i];
      if (!b.alive || !b.ball || b.radius >= cell || b.inverseMass <= 0) continue;
      const int e = cellOf(b.x);
      const real wet_ = min(crowd[e] / perCell, 1);
      if (wet_ < real(0.2) || sheetOf[e] > 0) continue;
      const real light = density / w.stuff[b.stuff].density * wet_;
      Vec3 flow;
      for (int a = 0; a < 3; a++) flow[a] = (speed[a][e] + speed[a][e + stride(a)]) / 2;
      const Vec3 u = flow - b.v;
      const real rub = real(0.375) * real(0.47) * light / b.radius * length(u) * dt;
      if (b.asleep() && light < 1 && length(u) < real(0.3)) continue;
      b.calm = 0;
      b.push += w.gravity.at(b.x) * (-light * dt) + u * (rub / (1 + rub));
    }
  }
  void pour(real dt) {
    if (jet.on && allWholes() < most && count < maxDrops - 200) {
      real speed = length(jet.velocity);
      // A stream is made of drops finer than itself.
      const real thin = jet.radius * real(0.35) / radiusOf(1), share = clamp(thin * thin * thin, finest, 1);
      poured += real(3.1416) * jet.radius * jet.radius * speed * dt / (volumeOfDrop() * share);
      Vec3 f = jet.velocity * (1 / speed), a = Polyhedron::unit(cross(f, abs(f.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), b = cross(f, a);
      for (; poured >= 1; poured--) {
        real x, y;
        do x = chance() * 2 - 1, y = chance() * 2 - 1; while (x * x + y * y > 1);
        add(jet.at + (a * x + b * y) * jet.radius + jet.velocity * (chance() * dt), jet.velocity, jet.temperature, share, jet.what);
      }
    }
    if (drain)
      for (int i = 0; i < count;) {
        if (drop[i].x.y < cell && chance() < dt * 6) drained += drop[i].share, drop[i] = drop[--count];
        else i++;
      }
  }

  // Drops of one cell lie side by side in memory, so the grid is not read at random.
  void sort() {
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i <= total; i++) list[i] = 0;
    for (int i = 0; i < count; i++) list[cellOf(drop[i].x)]++;
    for (int i = 0, sum = 0; i < total; i++) { int m = list[i]; list[i] = sum; sum += m; }
    for (int i = 0; i < count; i++) sorted[list[cellOf(drop[i].x)]++] = drop[i];
    for (int i = 0; i < count; i++) drop[i] = sorted[i];
  }

  // Eight fine drops for one that flies alone. Together they carry the same mass, motion, spin and heat.
  void part() {
    const int many = count;
    for (int i = 0; i < many && count < maxDrops * 3 / 4; i++) {
      const int e = cellOf(drop[i].x);
      if (drop[i].piece || drop[i].share < finest * 8 || full(e) > real(0.3) || (sheetOf[e] > 0 && drop[i].share < real(0.3))) continue;
      Drop d = drop[i];
      d.share /= 8;
      const real apart = radiusOf(drop[i].share) * real(0.55);
      const Drop was = drop[i];
      for (int m = 0; m < 8; m++) {
        const Vec3 by = Vec3{m & 1 ? apart : -apart, m & 2 ? apart : -apart, m & 4 ? apart : -apart};
        d.x = was.x + by;
        for (int a = 0; a < 3; a++) d.v[a] = was.v[a] + dot(was.slope[a], by) * per, d.x[a] = clamp(d.x[a], edge(), n[a] * cell - edge());
        if (m) drop[count++] = d; else drop[i] = d;
      }
    }
  }
  // Fine drops deep in water join into larger ones, each with its nearest: those in the same eighth of a cell. Called when
  // drops of a cell lie side by side.
  void join() {
    int kept = 0;
    for (int first = 0, end; first < count; first = end) {
      const int e = cellOf(drop[first].x);
      for (end = first + 1; end < count && cellOf(drop[end].x) == e; end++) {}
      const bool sheet_ = sheetOf[e] > 0, deep = sheet_ || (full(e) > real(0.75) && end - first > 2);
      const real largest = sheet_ ? real(0.25) : real(1);  // a sheet needs more of them to be even
      int open[8] = {none, none, none, none, none, none, none, none};
      for (int i = first; i < end; i++) {
        const Drop d = drop[i];
        if (!deep || d.piece || d.share >= largest) { drop[kept++] = d; continue; }
        int eighth = 0;
        for (int a = 0; a < 3; a++) { const real q = d.x[a] * per; eighth |= int(q - int(q) >= real(0.5)) << a; }
        const int o_ = open[eighth];
        if (o_ == none || drop[o_].what != d.what || drop[o_].share + d.share > largest * real(1.001)) { open[eighth] = kept; drop[kept++] = d; continue; }
        Drop& o = drop[o_];
        const real sum = o.share + d.share, a = o.share / sum, b = d.share / sum;
        o.x = o.x * a + d.x * b; o.v = o.v * a + d.v * b;
        for (int c = 0; c < 3; c++) o.slope[c] = o.slope[c] * a + d.slope[c] * b;
        o.temperature = o.temperature * a + d.temperature * b; o.hidden = o.hidden * a + d.hidden * b;
        o.share = sum;
      }
    }
    count = kept;
  }

  // --- drops -----------------------------------------------------------------------------------------------------
  // Has all its latent heat been taken? Such drops wait to become a body.
  bool set_(const Drop& d) const { return d.hidden <= -liquid[d.what].melt && (d.what || ice >= 0); }
  // Heat it has given beyond that, J/kg.
  real beyond(const Drop& d) const { const Liquid& o = liquid[d.what]; return -d.hidden - o.melt + max(o.freezing - d.temperature, 0) * o.cold; }
  // A drop of one liquid inside another rises or sinks through it, and the grid, that gives a cell one speed, cannot see that. Its
  // steady speed (drift flux, Ishii and Zuber 1979): Stokes for a fine or thick one, drag of a bluff body for a large one.
  Vec3 slip(const World& w, const Drop& d) const {
    const int e = cellOf(d.x);
    if (foreign[e] <= real(0.001) || foreign[e] >= real(0.999) || much_[e] <= 0) return {};
    const Vec3 g = w.gravity.at(d.x);
    const real pull = length(g), rest_ = mass_[e] / much_[e], lack = rest_ - heavy(d), thin = d.what ? 1 - foreign[e] : foreign[e];
    Vec3 sum = d.piece ? Vec3{} : gathers(d, e, thin);
    if (pull < real(0.01) || abs(lack) < real(1e-4) * rest_) return sum;
    const Vec3 way = g * ((lack > 0 ? real(-1) : real(1)) / pull);
    const int o = cellOf(d.x + way * cell);
    const real lone_ = o == e ? real(0) : d.what ? 1 - foreign[o] : foreign[o], r = radiusOf(d.share), force = abs(lack) / rest_ * pull;
    const real thickness = max(liquid[d.what].runs, liquid[0].runs);
    return sum + way * (min(sqrt(force * r * real(5.3)), force * r * r * real(0.22) / thickness) * thin * lone_);  // drag coefficient of a half
  }
  // Drops of one liquid that touch inside another run together: tension closes a gap of size d in about sqrt(rho d^3 / sigma), so they
  // draw near at sqrt(sigma / (rho d)), towards where there is more of their own. The grid cannot see gaps finer than a cell.
  Vec3 gathers(const Drop& d, int e, real thin) const {
    const int kind_ = d.what ? d.what : other_[e];
    if (liquid[kind_].pulls <= 0) return {};
    const int s[3] = {stride(0), stride(1), stride(2)}, c[3] = {e % s[1], e / s[1] % (n[1] + 1), e / s[2]};
    Vec3 lean;
    for (int a = 0; a < 3; a++) for (int reach = 1; reach <= 2; reach++) {
      const int f = c[a] + reach < n[a] ? e + reach * s[a] : -1, b = c[a] >= reach ? e - reach * s[a] : -1;
      lean[a] += (f < 0 ? real(0) : much_[f] > 0 ? foreign[f] : foreign[e]) - (b < 0 ? real(0) : much_[b] > 0 ? foreign[b] : foreign[e]);
    }
    const real l = length(lean);
    if (l < real(0.02)) return {};
    const Vec3 way = lean * ((d.what ? real(1) : real(-1)) / l);
    // It goes only where there is room: other liquid has to leave first.
    const real there = max(crowdAt(d.x + way * (cell / 2)), crowdAt(d.x));
    return way * (min(l * 2, 1) * clamp(5 - 4 * there, 0, 1) * thin * sqrt(liquid[kind_].pulls * per / density));
  }
  void move(World& w, real dt) {
    const bool windy = w.wind.on || w.stream.on;
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      const Vec3 from = d.x;
      if (!whole && set_(d) && d.lies > 0) {  // metal that has set where it lay holds on to what is under it
        const int e = cellOf(d.x), b = distance[e] < cell ? nearBody[e] : none;
        const bool floor_ = d.x.y < cell * real(0.6);
        if (floor_ || (b != none && w.body[b].alive)) {
          d.v = floor_ ? Vec3{} : w.body[b].at(d.x - w.body[b].x);
          d.x += d.v * dt;
          for (Vec3& s : d.slope) s = {};
          continue;
        }
      }
      d.lies = 0;
      d.x += d.v * dt;
      if (mixed) d.x += slip(w, d) * dt;
      for (int a = 0; a < 3; a++) {
        real lo = edge(), hi = n[a] * cell - edge();
        if (d.x[a] <= lo) d.x[a] = lo, d.v[a] = max(d.v[a], 0), d.lies = 1, ground_ = {}, ground_[a] = 1;
        if (d.x[a] >= hi) d.x[a] = hi, d.v[a] = min(d.v[a], 0);
      }
      int e = cellOf(d.x);
      if (icy[e] != none) leaveIce(w, d, icy[e], from);
      else if (nearBody[e] != none && distance[e] < cell && nearBody[e] != w.dune.body) leave(w, d, nearBody[e], ownPiece[e]);
      if (w.dune.here() && onDune(w, d, dt)) { drop[i--] = drop[--count]; continue; }
      Vec3 pull = w.gravity.at(d.x) * dt;
      if (lone && d.lies > 0) pull = pull - ground_ * min(dot(pull, ground_), 0);  // what a bead lies on holds it up
      d.v += pull;
      if (windy && crowd[cellOf(d.x)] < real(0.9) * perCell) {  // the pressure of wind acts on water that has air on the windward side
        const Vec3 air_ = w.breath(d.x);
        const real blows = length(air_);
        if (blows <= 1) continue;
        const Vec3 u = air_ - d.v, back_ = d.x - air_ * (cell / blows);
        const real fast = length(u);
        if (fast > 1 && crowd[cellOf(back_)] < real(0.3) * perCell) d.v += u * (real(0.5) * World::Wind::air * fast / (density * cell) * dt);
      }
    }
  }
  // Stops a drop at ice it would enter on its way from `from`: a sheet thinner than its step keeps it on its own side too.
  void leaveIce(const World& w, Drop& d, int b, Vec3 from) {
    const Body& body = w.body[b];
    if (!body.alive || body.lump < 0) return;
    const Lump& l = w.frozen.lump[body.lump];
    const Mat3 r = body.q.matrix();
    const Vec3 end = back(r, d.x - body.x), start = back(r, from - body.x), way = end - start;
    Vec3 y = end, out;
    bool met = w.frozen.full(l, y) >= real(0.5);
    if (w.frozen.full(l, start) < real(0.5)) {
      const int steps = 1 + int(length(way) / l.h * real(1.5));
      real clear_ = 0;
      met = false;
      for (int k = 1; k <= steps && !met; k++) { const real t = real(k) / steps; if (w.frozen.full(l, start + way * t) >= real(0.5)) met = true; else clear_ = t; }
      if (!met) return;
      real in = min(clear_ + real(1) / steps, 1);
      for (int k = 0; k < 4; k++) { const real t = (clear_ + in) / 2; (w.frozen.full(l, start + way * t) >= real(0.5) ? in : clear_) = t; }
      y = start + way * clear_;
      out = r * w.frozen.outward(l, y);
      d.x = body.x + r * y;
    } else {
      if (!met) return;
      const real deep = -w.frozen.gap(l, y, out);
      out = r * out;
      d.x += out * min(deep, cell * real(0.5));
    }
    const real into = dot(d.v - body.at(d.x - body.x), out);
    d.lies = 1; ground_ = out;
    if (into < 0) d.v = d.v - out * into;
    for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a], edge(), n[a] * cell - edge());
  }
  // A drop that got inside a body goes out by the shortest way.
  void leave(World& w, Drop& d, int b, int nearest) {
    const Body& body = w.body[b];
    Vec3 out;
    real deep;
    if (body.ball) {
      out = d.x - body.x;
      real l = length(out) + real(1e-6);
      out = out * (1 / l);
      deep = body.radius - l;
    } else {
      Mat3 r = body.q.matrix();
      Vec3 q = back(r, d.x - body.x);
      deep = -1;
      int f;
      if (nearest < 0 || w.piece[nearest].body != b) return;
      real s = World::depth(w.piece[nearest], q, f, 1e29f);
      if (s < real(1e28)) {
        deep = -s, out = r * w.piece[nearest].shape.face[f].normal;
      } else if (s >= real(1e29f)) {  // deep inside a body of many pieces: against its own motion
        d.v = d.v * real(-0.2);
        d.x += d.v * real(0.016);
        return;
      }
    }
    if (deep <= -edge()) return;
    d.x += out * clamp(deep, 0, cell * real(0.5));
    real into = dot(d.v - body.at(d.x - body.x), out);
    d.lies = 1; ground_ = out;
    if (into < 0) d.v = d.v - out * into;
    for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a], edge(), n[a] * cell - edge());
  }

  typedef real Four __attribute__((vector_size(16)));
  struct Weights { int first; real t[3]; };
  Weights faceWeights(int a, Vec3 x) const {
    Weights w;
    int c[3];
    for (int b = 0; b < 3; b++) {
      real q = x[b] * per - (b == a ? real(0) : real(0.5));
      q = clamp(q, 0, real(n[b]) - (b == a ? real(0.0005) : real(1.0005)));
      c[b] = int(q);
      w.t[b] = q - real(c[b]);
    }
    w.first = at(c[0], c[1], c[2]);
    return w;
  }

  void gather() {
    int total = at(n[0], n[1], n[2]) + 1;
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) speed[a][i] = weight[a][i] = 0;
    for (int i = 0; i < total; i++) crowd[i] = 0, kind[i] = 0;
    if (mixed) for (int i = 0; i < total; i++) mass_[i] = much_[i] = 0;
    const int X = 1, Y = stride(1), Z = stride(2);
    for (int i = 0; i < count; i++) {
      const Drop& d = drop[i];
      const real weigh_ = mixed ? heavy(d) : real(1);
      kind[cellOf(d.x)] = 1;
      if (mixed) mass_[cellOf(d.x)] += weigh_ * d.share, much_[cellOf(d.x)] += d.share;
      for (int a = 0; a < 3; a++) {
        Weights w = faceWeights(a, d.x);
        const real x = w.t[0], y = w.t[1], z = w.t[2];
        const real base = d.v[a] - (d.slope[a].x * x + d.slope[a].y * y + d.slope[a].z * z);
        const Four part = Four{(1 - y) * (1 - z), y * (1 - z), (1 - y) * z, y * z} * (d.share * weigh_);
        const Four value = Four{0, d.slope[a].y, d.slope[a].z, d.slope[a].y + d.slope[a].z} + base;
        const Four near = part * (1 - x), far = part * x, first = near * value, second = far * (value + d.slope[a].x);
        real *u = speed[a] + w.first, *m = weight[a] + w.first;
        const int at[4] = {0, Y, Z, Y + Z};
        for (int q = 0; q < 4; q++) u[at[q]] += first[q], u[at[q] + X] += second[q], m[at[q]] += near[q], m[at[q] + X] += far[q];
      }
      count_(d.x, d.share);
    }
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) if (weight[a][i] > 0) speed[a][i] /= weight[a][i];
  }

  // --- pressure ----------------------------------------------------------------------------------------------------
  // Loose places with liquid all round are not open to the air above. If they held no pressure, all that stands over them would fall
  // into them as into a vacuum; so they are kept like the liquid around: what is in them cannot be squeezed out.
  void seal(int up, bool falls) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    int held = 0;
    auto open_ = [&](int e) { if (!aired[e] && !kind[e] && owner[e] == none) aired[e] = true, wait_[held++] = e; };
    const int total = at(n[0], n[1], n[2]) + 1, p = up == 0 ? 1 : 0, q = up == 2 ? 1 : 2;
    for (int i = 0; i < total; i++) aired[i] = false;
    for (int b = 0; b < n[q]; b++) for (int a = 0; a < n[p]; a++) { int c[3]; c[p] = a; c[q] = b; c[up] = falls ? n[up] - 1 : 0; open_(at(c[0], c[1], c[2])); }
    while (held) {
      const int e = wait_[--held], c[3] = {e % s[1], e / s[1] % (n[1] + 1), e / s[2]};
      for (int a = 0; a < 3; a++) { if (c[a] > 0) open_(e - s[a]); if (c[a] + 1 < n[a]) open_(e + s[a]); }
    }
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) { const int e = at(i, j, k); if (!aired[e] && !kind[e] && owner[e] == none) kind[e] = 1, sheetOf[e] = 0; else aired[e] = true; }
  }
  // How high the ground stands inside a cell. A sheet flows from a higher level to a lower one, and its level is ground and
  // water together: without the ground the edge of a pool was pushed up a slope and ran back for ever.
  real bed(const World& w, int i, int j, int k) const {
    if (!w.dune.here()) return 0;
    return clamp(w.dune.at((i + real(0.5)) * cell, (k + real(0.5)) * cell) - j * cell, 0, cell);
  }
  // The level beside a sheet where there is none: the ground, or what lies a cell lower.
  real dry(const World& w, int i, int j, int k, int e, int down) const {
    const real b = bed(w, i, j, k);
    if (b > 0 || j == 0 || !down || owner[e + down] != none) return b;
    return (sheetOf[e + down] > 0 ? min(topOf[e + down], cell) : kind[e + down] ? min(full(e + down), 1) * cell : bed(w, i, j - 1, k)) - cell;
  }
  // A border between liquids is pulled tight, so what floats in another gathers into balls and what has parted closes: a force
  // sigma kappa grad c on the border (Brackbill, Kothe and Zemach 1992), where c is the share of this liquid, made smooth first.
  // Glass is wetted by water and not by oils, wax or metals: for them there is nothing of their own beyond the wall, and they round off from it.
  void gatherUp(int k, real dt) {
    const int s[3] = {stride(0), stride(1), stride(2)}, total = at(n[0], n[1], n[2]) + 1;
    real *c = blend[0], *way = blend[1];
    for (int i = 0; i < total; i++) c[i] = 0;
    bool any = false;
    for (int i = 0; i < count; i++) if (drop[i].what == k) c[cellOf(drop[i].x)] += drop[i].share / perCell, any = true;
    if (!any) return;
    for (int pass = 0; pass < 2; pass++) for (int a = 0; a < 3; a++) {
      for (int z = 0; z < n[2]; z++) for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) {
        const int e = at(x, y, z), q[3] = {x, y, z};
        way[e] = c[e] / 2 + ((q[a] ? c[e - s[a]] : real(0)) + (q[a] + 1 < n[a] ? c[e + s[a]] : real(0))) / 4;
      }
      real* t = c; c = way; way = t;
    }
    auto lean = [&](int e, const int* q) { Vec3 g; for (int a = 0; a < 3; a++) g[a] = ((q[a] + 1 < n[a] ? c[e + s[a]] : real(0)) - (q[a] ? c[e - s[a]] : real(0))) / 2; return g; };
    auto bent = [&](int x, int y, int z) {  // - div of the unit slope, times the cell
      real sum = 0;
      for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
        int q[3] = {x, y, z};
        q[a] += d;
        if (q[a] < 0 || q[a] >= n[a]) continue;
        const Vec3 g = lean(at(q[0], q[1], q[2]), q);
        const real l = length(g);
        if (l > real(0.02)) sum -= d * g[a] / l / 2;
      }
      return sum;
    };
    const real strong = liquid[k].pulls * dt * per * per * per / density;  // sigma dt / (rho cell^2), and one more cell for the slope, taken back below
    for (int a = 0; a < 3; a++) for (int z = a == 2; z < n[2]; z++) for (int y = a == 1; y < n[1]; y++) for (int x = a == 0; x < n[0]; x++) {
      const int e = at(x, y, z), o = e - s[a];
      const real step = c[e] - c[o];
      if (abs(step) < real(0.02) || weight[a][e] <= 0) continue;
      const real bends = (bent(x, y, z) + bent(x - (a == 0), y - (a == 1), z - (a == 2))) / 2;
      const real m = mass_[e] + mass_[o], v = much_[e] + much_[o];
      speed[a][e] += clamp(strong * cell * clamp(bends, -1, 1) * step * (m > 0 ? v / m : real(1)), real(-0.3), real(0.3));
    }
  }
  void project(World& w, real dt) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    if (mixed) for (int k = 1; k < liquids; k++) if (liquid[k].pulls > 0) gatherUp(k, dt);
    // Where each body is about to go by itself: it falls, unless something holds it.
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      if (!body.alive || body.inverseMass <= 0 || body.asleep()) { coming[b] = {}; continue; }
      coming[b] = w.gravity.at(body.x) * dt + (body.calm > 2 ? body.support : Vec3{});
    }
    // Water next to a body shares the face with it: the heavier the body, the harder it is to move.
    for (int a = 0; a < 3; a++)
      for (int k = 0; k <= n[2]; k++)
        for (int j = 0; j <= n[1]; j++)
          for (int i = 0; i <= n[0]; i++) {
            int e = at(i, j, k), c[3] = {i, j, k};
            before[a][e] = speed[a][e];
            ease[a][e] = gape[a][e] = 1;
            moved_[a][e] = gives[a][e] = 0;
            if (c[a] == 0 || c[a] == n[a]) { ease[a][e] = speed[a][e] = 0; continue; }
            real f = cover[a][e];
            if (f <= real(1e-3)) continue;
            const Body& body = w.body[coverBy[a][e]];
            Vec3 x = Vec3{real(i), real(j), real(k)} * cell;
            for (int b = 0; b < 3; b++) if (b != a) x[b] += cell / 2;
            real u = (body.at(x - body.x) + coming[coverBy[a][e]])[a];
            if (body.inverseMass <= 0) {  // immovable
              // Water keeps its own speed, only its way is narrower (Batty et al. 2007). To slow it by the covered share instead
              // took a part of its weight away at every step, and then pressure beside a slope could never balance.
              gape[a][e] = f > real(0.95) ? 0 : 1 - f;
              if (gape[a][e] <= 0 || weight[a][e] <= 0) speed[a][e] = u;
              moved_[a][e] = u * (1 - gape[a][e]);
              continue;
            }
            // The same beside a body that can move, only its part of the face moves with it: water does not stick to it, and the
            // lighter the body, the more its part gives way to pressure.
            gape[a][e] = f > real(0.95) ? 0 : 1 - f;
            if (gape[a][e] <= 0 || weight[a][e] <= 0) speed[a][e] = u;
            moved_[a][e] = u * (1 - gape[a][e]);
            gives[a][e] = (1 - gape[a][e]) * min(density / (w.stuff[body.stuff].density * body.left), 8);
          }
    bool roofs = false;
    // A cell whose centre is above the surface holds no pressure: its drops fly freely. Films on something solid are kept.
    for (int i = 0; i < total; i++) thin_[i] = sheetOf[i] > 0, sheetOf[i] = 0, low_[i] = false;
    Vec3 g = w.gravity.at(w.size * real(0.5));
    int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, down = g[up] < 0 ? -s[up] : s[up];
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      int e = at(i, j, k), c[3] = {i, j, k};
      if (!kind[e] && owner[e] == none && !roofs && (g[up] < 0 ? c[up] < n[up] - 1 : c[up] > 0)) roofs = kind[e - down] == 1 && full(e - down) >= real(0.5);  // empty, and liquid over it
      if (kind[e] != 1) continue;
      const bool lies = (g[up] < 0 ? c[up] == 0 : c[up] == n[up] - 1) || owner[e + down] != none, open_ = g[up] < 0 ? c[up] < n[up] - 1 : c[up] > 0;
      // drops are counted between centres of cells, so a part of a layer may be booked above it or in the ground
      const real tall = (crowd[e] + (open_ ? crowd[e - down] : real(0)) + (c[up] > 0 && c[up] < n[up] - 1 && owner[e + down] != none ? crowd[e + down] : real(0))) / perCell;
      if (lies && owner[e] == none && tall < (thin_[e] ? real(1.7) : real(1.1))) { low_[e] = true; sheetOf[e] = tall * cell; topOf[e] = bed(w, i, j, k) + sheetOf[e]; kind[e] = 0; roofs = roofs || (open_ && full(e - down) >= real(0.5)); continue; }
      if (full(e) < real(0.5) && owner[e] == none) {
        kind[e] = 0;
        if (open_ && full(e - down) >= real(0.5) && kind[e - down]) roofs = true;
      }
    }
    // Shallow water that joins a pool belongs to the pool: it is held by the pressure beside it. Only a puddle apart is a sheet.
    int waits = 0;
    auto join_ = [&](int e) {
      const int c[3] = {e % s[1], e / s[1] % (n[1] + 1), e / s[2]};
      for (int a = 0; a < 3; a++) {
        if (a == up) continue;
        for (int side = 0; side < 2; side++) {
          if (side ? c[a] >= n[a] - 1 : c[a] <= 0) continue;
          for (int step = -1; step < 2; step++) {
            if (c[up] + step < 0 || c[up] + step >= n[up]) continue;
            const int o = e + (side ? s[a] : -s[a]) + step * s[up];
            if (sheetOf[o] > 0) sheetOf[o] = 0, kind[o] = full(o) < real(0.5) ? 0 : 1, wait_[waits++] = o;
          }
        }
      }
    };
    for (int i = 0; i < total; i++) if (kind[i] == 1 && owner[i] == none) join_(i);
    while (waits) join_(wait_[--waits]);
    if (roofs) seal(up, g[up] < 0);
    // A sheet of water thinner than a cell is not squeezed by the grid: a cell that is mostly air resists nothing, and to
    // take it for full turned the weight of the sheet into sideways motion at every step, energy out of nowhere. It flows as
    // shallow water does, from where it stands higher to where it stands lower.
    const real steep = length(g) * dt / cell;
    for (int a = 0; a < 3; a++) {
      if (a == up) continue;
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        const int e = at(i, j, k), o = e - s[a];
        if ((sheetOf[e] <= 0 && sheetOf[o] <= 0) || kind[e] == 1 || kind[o] == 1 || owner[e] != none || owner[o] != none) continue;
        const real here = sheetOf[e] > 0 ? topOf[e] : dry(w, i, j, k, e, up == 1 ? down : 0);
        const real there = sheetOf[o] > 0 ? topOf[o] : dry(w, i - (a == 0), j - (a == 1), k - (a == 2), o, up == 1 ? down : 0);
        // dry ground that stands higher is a bank: it does not push
        if ((sheetOf[e] <= 0 && here > there) || (sheetOf[o] <= 0 && there > here)) continue;
        speed[a][e] -= steep * clamp(here - there, -cell, cell);
      }
    }
    if (anyBody)
      for (int i = 0; i < total; i++) {
        if (kind[i] == 1 || owner[i] == none) continue;
        for (int a = 0; a < 3; a++) if ((i >= s[a] && kind[i - s[a]] == 1) || (i + s[a] < total && kind[i + s[a]] == 1)) kind[i] = 2;
      }
    if (anyBody) floodBodies(w, total);
    // The surface lies where density falls through one half, not on the border of a cell (ghost fluid, Gibou et al. 2002):
    // the nearer it is to the centre, the shorter the way from pressure to none.
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (!kind[e] == !kind[o]) continue;
        int in = kind[e] ? e : o, out = in == e ? o : e;
        if (kind[in] != 1 || (sheetOf[out] > 0 && topOf[out] > cell / 2)) continue;
        real deep = full(in) - real(0.5), high = real(0.5) - full(out);
        ease[a][e] /= deep <= 0 ? real(0.1) : clamp(deep / (deep + max(high, 0)), real(0.1), 1);
      }
    // A light liquid gives way to pressure sooner than a heavy one: each face goes by the mean density of the two cells beside it.
    if (mixed) for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) {
      const int o = i - s[a];
      const real m = mass_[i] + (o >= 0 ? mass_[o] : real(0)), v = much_[i] + (o >= 0 ? much_[o] : real(0));
      light_[a][i] = v > 0 ? clamp(v / m, real(0.05), 8) : real(1);
    }
    // Heavy liquid over light may stand still for a while, but it is not at rest.
    unsettled = false;
    if (mixed) for (int i = 0; i < total && !unsettled; i++) {
      const int o = i + down;
      if (o < 0 || o >= total || much_[i] < perCell * real(0.4) || much_[o] < perCell * real(0.4)) continue;
      unsettled = mass_[i] * much_[o] > mass_[o] * much_[i] * real(1.004);
    }
    auto light = [&](int a, int e) { return mixed ? light_[a][e] : real(1); };
    auto through_ = [&](int a, int e) { return speed[a][e] * gape[a][e] + moved_[a][e]; };
    for (int a = 0; a < 3; a++) for (int i = 0; i < total; i++) ease[a][i] *= gape[a][i] * light(a, i) + gives[a][i];
    solve(pressure, (unsettled ? real(0.0003) : real(0.002)) * sqrt(length(w.gravity.at(w.size * real(0.5))) * cell), [&](int e) {
      const real fills = roofs && !aired[e] ? real(0.1) * clamp(1 - full(e), 0, 1) * cell / dt : real(0);  // a hollow is filled from all sides, but not at once
      return -fills - (through_(0, e + s[0]) - through_(0, e) + through_(1, e + s[1]) - through_(1, e) + through_(2, e + s[2]) - through_(2, e));
    }, steep);
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (!kind[e] && !kind[o]) continue;
        real push = pressure[e] - pressure[o];
        const real part = gape[a][e] * light(a, e) + gives[a][e];
        if (part > 0) speed[a][e] -= ease[a][e] / part * push * (gape[a][e] > 0 ? light(a, e) : gives[a][e]);
        real f = cover[a][e];
        if (f <= real(1e-3)) continue;
        Body& body = w.body[coverBy[a][e]];
        if (body.inverseMass <= 0) continue;
        // what the water does to the body: pressure times the volume it covers
        Vec3 x = Vec3{real(i), real(j), real(k)} * cell, p;
        for (int b = 0; b < 3; b++) if (b != a) x[b] += cell / 2;
        p[a] = -push * density * f * cell * cell * cell;
        body.push += p * body.inverseMass;
        body.twist += body.inverseInertia * cross(x - body.x, p);
      }
    // The surface lies inside a cell that counts as air, and the water under it moves with the water a cell lower, that
    // carries it. Without this its weight pulled it down at every step and the counting of drops pushed it up again: still
    // water boiled a little for ever.
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        const int e = at(i, j, k), o = e - s[a], c[3] = {i, j, k}, low = c[up] + (g[up] < 0 ? -1 : 1);
        if (kind[e] || kind[o] || weight[a][e] <= 0 || low < (a == up) || low >= n[up]) continue;
        const int under = e + down, beside_ = under - s[a];
        if ((!kind[under] && !kind[beside_]) || sheetOf[e] > 0 || sheetOf[o] > 0 || cover[a][under] > real(1e-3)) continue;
        const real most_ = length(g) * dt;  // no more than its weight: what falls in from above falls on
        speed[a][e] -= clamp(speed[a][e] - speed[a][under], -most_, most_);
      }
    for (int b = 0; b < w.bodies; b++) {
      Body& body = w.body[b];
      // The wake behind the corners of a turning body is finer than the grid. A box that turns throws water about at its edges:
      // torque of drag ~ rho Cd (w r)^2 S r against its own inertia gives dw/dt = -k w^2, k about half the ratio of densities.
      if (body.alive && body.inverseMass > 0 && !body.ball) {
        const real wet_ = min(length(body.push) / (length(g) * dt + real(1e-9)), 1), turn_ = length(body.w);
        // What floats also sends out waves as it bobs, far lower than a cell: its bobbing and rocking lose about half of their
        // speed in every swing (a damping ratio of about 0.2, a usual one for ships and boards).
        const real waves = (w.stuff[body.stuff].density * body.left) < density ? wet_ : real(0);
        body.w = body.w * (1 / (1 + (real(0.5) * density / (w.stuff[body.stuff].density * body.left) * turn_ * wet_ + 4 * waves) * dt));
        const Vec3 upward = g * (1 / (length(g) + real(1e-9)));
        body.v = body.v - upward * (dot(body.v, upward) * (4 * waves * dt) / (1 + 4 * waves * dt));
      }
      real held = length(body.support), carried = length(body.push);
      if (carried > held && body.calm > World::floatCalm) body.calm = World::floatCalm;
    }
  }
  // Balances flows between live cells (kind) through faces that conduct by `ease`; empty cells hold zero.
  // Sheets of water beside them hold the pressure of their own height.
  template <class F>
  void solve(real* answer, real least, F&& given, real weigh = 0) {
    auto beside = [&](int o) { return weigh > 0 && sheetOf[o] > 0 && topOf[o] > cell / 2 ? weigh * (topOf[o] - cell / 2) : real(0); };
    const int s[3] = {stride(0), stride(1), stride(2)};
    balance.clear();
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      int e = at(i, j, k), b = balance.at(i, j, k);
      balance.answer[b] = 0;
      if (!kind[e]) continue;
      balance.live[b] = 1;
      balance.given[b] = given(e);
      balance.answer[b] = answer[e];
      const int c[3] = {i, j, k};
      for (int a = 0; a < 3; a++) {
        if (c[a] > 0) { if (kind[e - s[a]]) balance.side[a][b] = ease[a][e]; else balance.leak[b] += ease[a][e], balance.given[b] += ease[a][e] * beside(e - s[a]); }
        if (c[a] < n[a] - 1 && !kind[e + s[a]]) balance.leak[b] += ease[a][e + s[a]], balance.given[b] += ease[a][e + s[a]] * beside(e + s[a]);
      }
    }
    balance.solve(least, 24);
    rounds = balance.sweeps;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) { const int e = at(i, j, k); answer[e] = kind[e] ? balance.answer[balance.at(i, j, k)] : beside(e); }
  }

  // Moves drops from where they crowd to where they lack, so the volume of water never changes: the density equation
  // div(shift) = density / wanted density - 1, whose solution is a gradient like that of pressure.
  void evenOut(World& w, real dt) {
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) crowd[i] = 0, kind[i] = 0;
    for (int i = 0; i < count; i++) count_(drop[i].x, drop[i].share), kind[cellOf(drop[i].x)] = 1;
    for (int a = 0; a < 3; a++)
      for (int k = 0; k <= n[2]; k++) for (int j = 0; j <= n[1]; j++) for (int i = 0; i <= n[0]; i++) {
        int e = at(i, j, k), c[3] = {i, j, k};
        ease[a][e] = c[a] == 0 || c[a] == n[a] ? 0 : max(1 - cover[a][e], 0);
        if (ease[a][e] < real(0.05)) ease[a][e] = 0;
      }
    // A cell that is empty for a moment in the midst of liquid is not air: taken for air, it lets everything around rush in at once.
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), c[3] = {i, j, k};
      if (kind[e] || owner[e] != none) continue;
      int shut = 0;
      for (int a = 0; a < 3; a++) {
        shut += c[a] == 0 ? true : kind[e - s[a]] == 1 || owner[e - s[a]] != none;
        shut += c[a] == n[a] - 1 ? a != 1 : kind[e + s[a]] == 1 || owner[e + s[a]] != none;
      }
      if (shut == 6) kind[e] = 3;
    }
    for (int i = 0; i < total; i++) if (kind[i] == 3) kind[i] = 1;
    // What crowds beside a solid may not be let into it: the cells of the solid there are closed vessels, not empty places.
    if (anyBody) for (int i = 0; i < total; i++) if (kind[i] == 1 && owner[i] == none) for (int a = 0; a < 3; a++) {
      if (i >= s[a] && !kind[i - s[a]] && owner[i - s[a]] != none) kind[i - s[a]] = 2;
      if (i + s[a] < total && !kind[i + s[a]] && owner[i + s[a]] != none) kind[i + s[a]] = 2;
    }
    solve(excess, (unsettled ? real(0.002) : real(0.01)) * cell, [&](int e) {
      if (kind[e] == 2) return real(0);
      int i = e % s[1], j = e / s[1] % (n[1] + 1), k = e / s[2];
      real room = anyBody ? clamp(real(0.5) + distance[e] / (cell * real(1.7)), real(0.05), 1) : real(1);
      real extra = crowd[e] / perCell / room - 1;
      if (extra < 0) {  // only where water ought to be on every side: next to the surface a cell may be half empty
        const int c[3] = {i, j, k};
        for (int side = 0; side < 6; side++) {
          int a = side >> 1, o = side & 1 ? (c[a] < n[a] - 1 ? e + s[a] : -1) : (c[a] > 0 ? e - s[a] : -1);
          if (o >= 0 && owner[o] == none && crowd[o] < real(0.55) * perCell) return real(0);
        }
      }
      return clamp(extra, real(-0.5), real(0.5)) * room * cell;
    });
    for (int a = 0; a < 3; a++) {
      for (int i = 0; i < total; i++) speed[a][i] = 0;
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k);
        speed[a][e] = -ease[a][e] * (excess[e] - excess[e - s[a]]);
      }
    }
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      Vec3 by;
      for (int a = 0; a < 3; a++) by[a] = between(speed[a], faceWeights(a, d.x));
      // Drops crowd only because they move, so none is shifted farther than its own motion could have misplaced it. Otherwise the
      // error of counting eight drops to a cell would lift still water again and again, and it would never come to rest.
      const real far = length(d.v) * dt + cell * (unsettled ? real(0.02) : real(0.0005)), long_ = length(by);
      if (long_ > far) by = by * (far / long_);
      const Vec3 from = d.x;
      for (int a = 0; a < 3; a++) d.x[a] = clamp(d.x[a] + clamp(by[a], -cell / 2, cell / 2), edge(), n[a] * cell - edge());
      int e = cellOf(d.x);
      if (icy[e] != none) leaveIce(w, d, icy[e], from);
      else if (nearBody[e] != none && distance[e] < cell && nearBody[e] != w.dune.body) leave(w, d, nearBody[e], ownPiece[e]);
      if (w.dune.here()) d.x.y = max(d.x.y, w.dune.at(d.x.x, d.x.z));
    }
  }
  real between(const real* f, const Weights& q) const {
    const int X = 1, Y = stride(1), Z = stride(2);
    f += q.first;
    const Four near = {f[0], f[Y], f[Z], f[Y + Z]}, far = {f[X], f[Y + X], f[Z + X], f[Y + Z + X]}, c = near + (far - near) * q.t[0];
    const real c0 = c[0] + (c[1] - c[0]) * q.t[1], c1 = c[2] + (c[3] - c[2]) * q.t[1];
    return c0 + (c1 - c0) * q.t[2];
  }
  // How crowded it is around the centres of cells.
  void count_(Vec3 x, real share) {
    const int X = 1, Y = stride(1), Z = stride(2);
    real t[3]; int c[3];
    for (int b = 0; b < 3; b++) { real q = clamp(x[b] * per - real(0.5), 0, real(n[b]) - real(1.0005)); c[b] = int(q); t[b] = q - real(c[b]); }
    real* f = crowd + at(c[0], c[1], c[2]);
    const Four part = Four{(1 - t[1]) * (1 - t[2]), t[1] * (1 - t[2]), (1 - t[1]) * t[2], t[1] * t[2]} * share, far = part * t[0], near = part - far;
    f[0] += near[0]; f[X] += far[0]; f[Y] += near[1]; f[Y + X] += far[1]; f[Z] += near[2]; f[Z + X] += far[2]; f[Y + Z] += near[3]; f[Y + Z + X] += far[3];
  }

  // Cells deep inside a wet body belong to the same equation, otherwise its middle would carry no pressure.
  void floodBodies(World& w, int total) {
    static bool wet[World::maxBodies];
    for (int b = 0; b < w.bodies; b++) wet[b] = false;
    for (int i = 0; i < total; i++) if (kind[i] == 2) wet[owner[i]] = true;
    for (int i = 0; i < total; i++) if (!kind[i] && owner[i] != none && wet[owner[i]] && w.body[owner[i]].inverseMass > 0) kind[i] = 2;
  }

  void scatter(World& w, real dt) {
    const int X = 1, Y = stride(1), Z = stride(2);
    real g = length(w.gravity.at(w.size * real(0.5))), pace = sqrt(g * cell);
    const Vec3 down = g > 0 ? w.gravity.at(w.size * real(0.5)) * (1 / g) : Vec3{0, -1, 0};
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      for (int a = 0; a < 3; a++) {
        Weights q = faceWeights(a, d.x);
        const real* f = speed[a] + q.first;
        const real x = q.t[0], y = q.t[1], z = q.t[2];
        const Four near = {f[0], f[Y], f[Z], f[Y + Z]}, far = {f[X], f[Y + X], f[Z + X], f[Y + Z + X]};
        const Four along = far - near, c = near + along * x;
        const real c0 = c[0] + (c[1] - c[0]) * y, c1 = c[2] + (c[3] - c[2]) * y;
        const real a0 = along[0] + (along[1] - along[0]) * y, a1 = along[2] + (along[3] - along[2]) * y;
        d.slope[a] = {a0 + (a1 - a0) * z, (c[1] - c[0]) * (1 - z) + (c[3] - c[2]) * z, c1 - c0};
        d.v[a] = c0 + (c1 - c0) * z;
      }
      // Friction inside water: weak for waves, strong for water that hardly moves, or it would never calm down.
      real s2 = dot(d.v, d.v), slow = clamp(1 - s2 / (pace * pace * real(0.05)), 0, 1);
      d.v = d.v * (1 - dt * (real(0.035) + real(1.2) * slow));
      if (d.what && liquid[d.what].runs > real(1e-5)) for (int a = 0; a < 3; a++) {  // thick liquid evens out its motion over a cell
        const real keeps = 1 / (1 + liquid[d.what].runs * 12 * per * per * dt);
        const Weights q = faceWeights(a, d.x);
        (void)q;
        d.v[a] = d.v[a] * (real(0.3) + real(0.7) * keeps);
        d.slope[a] = d.slope[a] * keeps;
      }
      if (s2 > 400) d.v = d.v * (20 / sqrt(s2));
      const int here = cellOf(d.x);
      if (sheetOf[here] > 0) {
        // A sheet is held by friction on what it lies on, 3 nu / h^2, and by its rim: surface tension pulls the edge back with
        // gamma (1 - cos) along its length, so a puddle stops a few millimetres thick instead of spreading for ever.
        const real h = max(sheetOf[here], real(0.0015));
        const Vec3 along = d.v - down * dot(d.v, down);
        const real fast = length(along), held = (3 * liquid[d.what].runs / (h * h) * fast + real(0.036) / (density * h * cell)) * dt;
        if (fast > 0) d.v = d.v - along * min(held / fast, 1);
        const real sinks = dot(d.v, down);
        if ((d.lies > 0 || d.x.y - real(int(d.x.y * per)) * cell < topOf[here]) && sinks > 0) d.v = d.v - down * sinks;  // it lies already
      }
    }
  }

  // --- heat ----------------------------------------------------------------------------------------------------------
  // Between water and the bodies it washes, between touching bodies, between bodies, water and air; and ice, cell by cell.
  bool icyBody(const World& w, int b) const { return b >= 0 && w.body[b].lump >= 0; }
  // Water colder than its freezing point keeps the cold until it finds ice; that cold spreads like any other.
  real level(const Drop& d) const { return d.temperature; }
  void heat(World& w, real dt) {
    if (ice >= 0) freezing = w.stuff[ice].melting, iceHeat = w.stuff[ice].meltingHeat;
    liquid[0].swells = real(3.5e-4); liquid[0].freezing = freezing; liquid[0].melt = iceHeat; liquid[0].stuff = ice;
    mixed = false;
    for (int i = 0; i < count && !mixed; i++) mixed = drop[i].what != 0;
    constexpr real stirred = 200;  // W/(m K); water mixes heat far better than it conducts
    const int s[3] = {stride(0), stride(1), stride(2)};
    int total = at(n[0], n[1], n[2]) + 1;
    for (int i = 0; i < total; i++) warmth[i] = amount[i] = gain[i] = rush[i] = blend[0][i] = foreign[i] = 0;
    for (int i = 0; i < count; i++) { int e = cellOf(drop[i].x); const real m = drop[i].share * liquid[drop[i].what].holds; if (drop[i].what) foreign[e] += m, other_[e] = (unsigned char)(drop[i].what); warmth[e] += drop[i].temperature * m; rush[e] += length(drop[i].v) * m; amount[e] += m; }
    for (int i = 0; i < total; i++) if (amount[i] > 0) warmth[i] /= amount[i], rush[i] /= amount[i], foreign[i] /= amount[i];
    // How a cell passes heat: other liquids only conduct it, what flows in them is seen by the grid itself.
    if (mixed) for (int i = 0; i < total; i++) blend[1][i] = 0;
    if (mixed) for (int i = 0; i < count; i++) if (drop[i].what) blend[1][cellOf(drop[i].x)] += drop[i].share * liquid[drop[i].what].holds / max(liquid[drop[i].what].leads, real(0.01));
    auto passes = [&](int e) { return 1 / ((1 - foreign[e]) / stirred + (foreign[e] > 0 ? blend[1][e] / amount[e] : real(0))); };
    for (int b = 0; b < w.bodies; b++) {
      const Body& body = w.body[b];
      const real most = max(taken[b], given[b]);
      if (most > 0) passing[b] += (min(taken[b], given[b]) / most - passing[b]) * real(0.1);
      blown[b] = taken[b] = given[b] = 0;
      gust[b] = body.alive ? w.swept(b) : real(0);
      if (!body.alive || body.ball) continue;
      const real k = w.stuff[body.stuff].conductivity;
      for (int p = body.piece; p >= 0; p = w.piece[p].next) {
        const Piece& s = w.piece[p];
        real thin = 1e30f;
        for (int f = 0; f < s.shape.faces; f++) if (s.shape.face[f].neighbour < 0) thin = min(thin, s.shape.face[f].distance - dot(s.shape.face[f].normal, s.centre));
        inside[p] = thin < real(1e29) ? thin / k : real(0);
      }
    }
    real area = cell * cell, piece = density * volumeOfDrop() * heatCapacity;
    for (int a = 0; a < 3; a++)
      for (int k = a == 2; k < n[2]; k++) for (int j = a == 1; j < n[1]; j++) for (int i = a == 0; i < n[0]; i++) {
        int e = at(i, j, k), o = e - s[a];
        if (amount[e] > 0 && amount[o] > 0) {
          real most = min(amount[e], amount[o]) * piece / 8, q = clamp((foreign[e] + foreign[o] > 0 ? 2 / (1 / passes(e) + 1 / passes(o)) : stirred) / cell * area * dt, 0, most) * (warmth[o] - warmth[e]);
          gain[e] += q; gain[o] -= q;
          continue;
        }
        int wet = amount[e] > 0 ? e : amount[o] > 0 ? o : -1, dry = wet == e ? o : e;
        if (wet >= 0) {
          if (owner[dry] == none) {  // open surface: water meets the air, unless ice lies between
            if (crowd[dry] < real(0.5) * perCell && !(icy[wet] != none && roofed(w, wet, dry, a))) gain[wet] += min((airTouch + (warmth[wet] > 400 ? glow_(warmth[wet]) : real(0))) * area * slant(wet, a, 0) * dt, amount[wet] * piece / 6) * (airTemperature - warmth[wet]);
            continue;
          }
          if (icyBody(w, owner[dry])) continue;
          // the faster water runs along a wall, the more heat it passes: from hundreds in still water to ten thousand under a jet
          const Vec3 x = side_(i, j, k, a);
          const real skin = w.inner.at(w, owner[dry], x);
          real q = min(through(w, dry, touchOf(wet, skin)) * area * slant(dry, a, 1) * dt, amount[wet] * piece / 6) * (warmth[wet] - skin);
          gain[wet] -= q;
          warm(w, owner[dry], q, x);
          continue;
        }
        if ((owner[e] == none) != (owner[o] == none)) {
          int body = owner[e] == none ? o : e, air = body == e ? o : e;
          if (!icyBody(w, owner[body]) && distance[air] > 0 && (nearBody[air] == owner[body] || distance[air] > cell)) blown[owner[body]] += through(w, body, airTouch + glow_(w.body[owner[body]].temperature) + gust[owner[body]]) * area * slant(body, a, 1) * dt;
        }
        // Two bodies meet through a gap thinner than a cell: the body nearest to either centre is known.
        int p = nearBody[e], q = nearBody[o];
        if (distance[e] > cell || distance[o] > cell || p == q || icyBody(w, p) || icyBody(w, q)) continue;
        const Vec3 x = side_(i, j, k, a);
        const real flow = 1 / (1 / through(w, e, 4000) + 1 / through(w, o, 4000)) * area * dt * (w.inner.at(w, q, x) - w.inner.at(w, p, x));
        warm(w, p, flow, x);
        warm(w, q, -flow, x);
      }
    // Through the glass of the vessel, 8 mm thick, liquid warms the room or is warmed by it.
    const real pane = glass && airTouch > 0 ? 1 / (1 / airTouch + real(0.008)) : real(0);
    if (w.walls && pane > 0) for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int sides = (i == 0) + (i == n[0] - 1) + (k == 0) + (k == n[2] - 1), e = at(i, j, k);
      if (!sides || amount[e] <= 0) continue;
      gain[e] += min(pane * sides * area * dt * min(amount[e] / perCell, 1), amount[e] * piece / 6) * (airTemperature - warmth[e]);
    }
    // Drops and a thin piece of a body in the same cell.
    for (int e = 0; e < total; e++) {
      if (amount[e] <= 0 || owner[e] == none || icyBody(w, owner[e])) continue;
      const Vec3 x = side_(c_(e, 0), c_(e, 1), c_(e, 2), -1);
      const real skin = w.inner.at(w, owner[e], x);
      real q = min(through(w, e, touchOf(e, skin)) * area * dt, amount[e] * piece / 6) * (warmth[e] - skin);
      gain[e] -= q;
      warm(w, owner[e], q, x);
    }
    // What has set and now lies beside ice gives its cold to it.
    for (int i = 0; i < count; i++) { Drop& d = drop[i]; if (!d.what && d.temperature < freezing && icy[cellOf(d.x)] != none) d.hidden += (d.temperature - freezing) * liquid[0].cold, d.temperature = freezing; }
    if (basked) { for (int i = 0; i < total; i++) { if (amount[i] > 0) gain[i] += sun_[i]; sun_[i] = 0; } basked = false; }
    iceHeat_(w, dt);
    // Drops of a cell share their heat, the finer the sooner. They all tend to one temperature, chosen so that no heat is lost.
    // Water stirs itself, other liquids only conduct: their drops lie half a cell apart.
    real slow_[maxLiquids];
    for (int k = 0; k < liquids; k++) slow_[k] = k ? min(liquid[k].leads * dt * 16 * per * per / (liquid[k].holds * density * heatCapacity), real(0.1)) : real(0.1);
    auto pace = [&](const Drop& d) { return min(slow_[d.what] / d.share, real(0.9)); };
    // In a cell water and what is not water keep a temperature each, and heat passes between them through their border.
    for (int g = 0; g < 1 + mixed; g++) {
      for (int i = 0; i < total; i++) part_[g][i] = mean_[g][i] = blend[0][i] = blend[1][i] = 0;
      for (int i = 0; i < count; i++) { if ((drop[i].what != 0) != g) continue; const int e = cellOf(drop[i].x); const real m = drop[i].share * liquid[drop[i].what].holds; part_[g][e] += m; mean_[g][e] += level(drop[i]) * m; }
      for (int i = 0; i < total; i++) if (part_[g][i] > 0) mean_[g][i] /= part_[g][i];
      for (int i = 0; i < count; i++) { if ((drop[i].what != 0) != g) continue; const int e = cellOf(drop[i].x); const real m = drop[i].share * liquid[drop[i].what].holds * pace(drop[i]); blend[0][e] += (level(drop[i]) - mean_[g][e]) * m; blend[1][e] += m; }
      for (int i = 0; i < total; i++) tends_[g][i] = mean_[g][i] + (blend[1][i] > 0 ? blend[0][i] / blend[1][i] : real(0));
    }
    for (int i = 0; i < total; i++) {
      amount[i] = part_[0][i] + (mixed ? part_[1][i] : real(0));
      over_[i] = 0;
      if (!mixed || part_[0][i] <= 0 || part_[1][i] <= 0) continue;
      const real f = part_[1][i] / amount[i], both = part_[0][i] * part_[1][i] / amount[i] * piece;
      over_[i] = min(passes(i) * 4 * per * area * 4 * f * (1 - f) * dt, both * real(0.5)) * (mean_[0][i] - mean_[1][i]);  // J, from water to the other
    }
    for (int i = 0; i < count;) {
      Drop& d = drop[i];
      int e = cellOf(d.x);
      if (amount[e] <= 0) { i++; continue; }  // has only just thawed
      const int g = d.what != 0;
      real change = gain[e] / (amount[e] * piece) + (tends_[g][e] - level(d)) * pace(d) + (g ? over_[e] : -over_[e]) / (part_[g][e] * piece);
      const Liquid& own = liquid[d.what];
      // melting and boiling points hold the temperature until the hidden heat is paid
      if (set_(d) && (change < 0 || d.temperature < own.freezing)) {  // solid already: it only cools and warms
        d.temperature = max(d.temperature + change * own.heat / own.cold, 1);
        if (d.temperature > own.freezing) d.hidden += (d.temperature - own.freezing) * own.cold, d.temperature = own.freezing;
        i++;
        continue;
      }
      if (d.hidden != 0) {
        real j = d.hidden + change * own.heat;
        if (j * d.hidden > 0) d.hidden = j, change = 0; else d.hidden = 0, change = j / own.heat;
      }
      d.temperature += change;
      if (d.temperature > own.boiling) d.hidden += (d.temperature - own.boiling) * own.heat, d.temperature = own.boiling;
      if (d.temperature < own.freezing) d.hidden += (d.temperature - own.freezing) * (d.hidden <= -own.melt ? own.cold : own.heat), d.temperature = own.freezing;
      if (set_(d)) d.temperature = max(own.freezing + (d.hidden + own.melt) / own.cold, 1), d.hidden = -own.melt;
      if (d.what && d.hidden > own.steam) { puffed(d.x, d.share * volumeOfDrop() * own.density, d.what); flown += d.share; d = drop[--count]; continue; }
      if (!d.what && d.hidden > steamHeat) { puffed(d.x, d.share * volumeOfDrop() * density); boiled += d.share; d = drop[--count]; continue; }
      i++;
    }
    for (int i = 0; i < melts; i++) if (!add(melt_[i].x, melt_[i].v, liquid[melt_[i].what].freezing, real(0.125), melt_[i].what)) owe[melt_[i].what] += volumeOfDrop() / 8;
    melts = 0;
    for (int b = 0; b < w.bodies; b++) if (w.body[b].alive && w.body[b].lump < 0 && (w.body[b].warmed != 0 || blown[b] != 0)) take(w, b);
    // Liquid that sleeps may have been warmed from below, and what is under has become lighter than what is over it.
    if (mixed && asleep) {
      for (int i = 0; i < total; i++) mass_[i] = much_[i] = 0;
      for (int i = 0; i < count; i++) { const int e = cellOf(drop[i].x); mass_[e] += heavy(drop[i]) * drop[i].share; much_[e] += drop[i].share; }
      const Vec3 g = w.gravity.at(w.size * real(0.5));
      const int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, under = g[up] < 0 ? -stride(up) : stride(up);
      for (int i = 0; i < total && asleep; i++) {
        const int o = i + under;
        if (o < 0 || o >= total || much_[i] < perCell * real(0.4) || much_[o] < perCell * real(0.4)) continue;
        if (mass_[i] * much_[o] > mass_[o] * much_[i] * real(1.004)) asleep = false, quiet = 0, unsettled = true;
      }
    }
    liquefy(w);
    scraps_(w);
    if (whole) { solid.knit(*this); if (ice >= 0) setUp(w, 0); }
    else for (int k = ice >= 0 ? 0 : 1; k < liquids; k++) setUp(w, k);
    if (++meltTurn % 3 == 0) reshape(w);
  }

  // Does ice, however thin, lie between the middle of a cell of water and the air beyond?
  bool roofed(const World& w, int wet, int dry, int a) const {
    const Body& body = w.body[icy[wet]];
    if (!body.alive || body.lump < 0) return false;
    const Lump& l = w.frozen.lump[body.lump];
    const Mat3 r = body.q.matrix();
    Vec3 x = Vec3{c_(wet, 0) + real(0.5), c_(wet, 1) + real(0.5), c_(wet, 2) + real(0.5)} * cell, d;
    d[a] = dry > wet ? l.h : -l.h;
    x = back(r, x - body.x - d * real(iceParts));
    d = back(r, d);
    for (int k = 0; k <= iceParts * 3; k++, x += d) if (w.frozen.full(l, x) > real(0.4)) return true;
    return false;
  }
  // How well what stands in a cell passes heat to a wall: water by its own rules, molten metal far better, it conducts itself.
  real touchOf(int e, real wall) const { return foreign[e] > real(0.5) ? real(4000) : boil(wash(rush[e]), wall); }
  static real wash(real speed) { return min(500 + 4000 * speed, 15000); }
  // Water at a wall hotter than boiling: bubbles carry heat off fast, up to about 30 degrees above, but from about 150 the wall
  // wraps itself in steam, and that lets little through (Nukiyama 1934; the numbers are round ones for water).
  real boil(real touch, real wall) const {
    const real over = wall - boiling;
    if (over <= 0) return touch;
    if (over < 30) return touch + 1000 * over;
    const real t = min((over - 30) / 120, 1);
    return exp(log(touch + 30000) * (1 - t) + log(real(250) + glow_(wall)) * t);
  }
  // Heat radiated beyond what a thing at room temperature does, as a transfer coefficient, W/(m2 K); 0.8 of a black body.
  real glow_(real t) const { if (!radiates) return 0; const real a = real(293); return t > a ? real(4.5e-8) * ((t * t + a * a) * (t + a) - 4 * a * a * a) : real(0); }
  // Heat reaches the inside of a body through its own thickness: half of it over the conductivity when heat only passes
  // through, a third of that when the body itself soaks it up (both are exact for a plate).
  // The middle of the side between a cell and the one before it along `a`, or of the cell itself.
  Vec3 side_(int i, int j, int k, int a) const { return Vec3{i + (a == 0 ? real(0) : real(0.5)), j + (a == 1 ? real(0) : real(0.5)), k + (a == 2 ? real(0) : real(0.5))} * cell; }
  real through(const World& w, int e, real touch) const {
    if (touch <= 0) return 0;
    const int p = ownPiece[e], b = nearBody[e];
    if (b >= 0 && w.body[b].alive && w.body[b].inner >= 0) return 1 / (1 / touch + w.inner.depth(w, b));
    if (b >= 0 && w.body[b].alive && w.body[b].ball) return 1 / (1 / touch + w.body[b].radius / (5 * w.stuff[w.body[b].stuff].conductivity));  // from the heart of a ball to its skin
    if (p < 0 || b < 0 || !w.body[b].alive) return touch;
    return 1 / (1 / touch + inside[p] * (real(1) / 3 + passing[b] * real(2) / 3));
  }
  // A slanted surface crosses cells in steps, whose sides together are larger than itself. Counting every step by the
  // cosine of its slope gives back the true area. 0 for how full of water or matter cells are, 1 for distance to bodies.
  real slant(int e, int a, int what) const {
    real q[3], sum = 0;
    for (int b = 0; b < 3; b++) {
      const int c = c_(e, b), lo = c > 0 ? e - stride(b) : e, hi = c < n[b] - 1 ? e + stride(b) : e;
      q[b] = what ? clamp(distance[hi], -cell, cell) - clamp(distance[lo], -cell, cell) : full(hi) - full(lo);
      if (c == 0 || c == n[b] - 1) q[b] *= 2;
      sum += q[b] * q[b];
    }
    return sum > real(1e-12) ? abs(q[a]) / sqrt(sum) : real(1);
  }
  real full(int e) const { return min(crowd[e] / perCell, 1) + 1 - clamp(real(0.5) + distance[e] / cell, 0, 1); }
  int c_(int e, int a) const { return e < 0 ? -1 : a == 0 ? e % stride(1) : a == 1 ? e / stride(1) % (n[1] + 1) : e / stride(2); }
  void warm(World& w, int b, real joules, Vec3 x) { warm(w, b, joules); w.inner.heat(w, b, x, joules); }
  void warm(World& w, int b, real joules) {
    w.body[b].warmed += joules;
    if (joules > 0) taken[b] += joules; else given[b] -= joules;
  }
  // A cooling body follows the air without overtaking it, however small it is.
  void take(World& w, int b) {
    Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    const real capacity = s.density * w.volumeOf(b) * s.heatCapacity;
    if (capacity <= 0) return;
    if (blown[b] > 0) warm(w, b, (airTemperature - body.temperature) * capacity * (1 - exp(-blown[b] / capacity)));
    body.temperature += body.warmed / capacity;
    body.warmed = 0;
  }

  // --- ice, cell by cell ---------------------------------------------------------------------------------------------
  // The heat of blows goes to the cells around the place, the nearest get the most.
  void struck(World& w) {
    owe[0] += w.crumbled / density;
    w.crumbled = 0;
    for (int m = 0; m < w.strucks; m++) {
      const World::Struck& hit = w.struck[m];
      const Body& b = w.body[hit.body];
      if (!b.alive || b.lump < 0) continue;
      const Lump& l = w.frozen.lump[b.lump];
      const Vec3 y = (hit.at - l.corner) * (1 / l.h);
      const int c[3] = {int(y.x), int(y.y), int(y.z)};
      real sum = 0;
      for (int pass = 0; pass < 2; pass++)
        for (int k = c[2] - 2; k <= c[2] + 2; k++) for (int j = c[1] - 2; j <= c[1] + 2; j++) for (int i = c[0] - 2; i <= c[0] + 2; i++) {
          if (!l.holds(i, j, k)) continue;
          const int e = l.at(i, j, k);
          const Vec3 d = Vec3{i + real(0.5), j + real(0.5), k + real(0.5)} - y;
          const real near = 1 / (1 + dot(d, d));
          if (w.frozen.fill[e] <= 0) continue;
          if (!pass) sum += near; else give(w, hit.body, e, hit.joules * near / sum, b.x + b.q.matrix() * hit.at);
        }
    }
    w.strucks = 0;
  }
  // Grains of what thaws: the same balance of heat, over the surface of a ball.
  void splinters(World& w, real dt) {
    if (ice < 0) return;
    const Stuff& s = w.stuff[ice];
    for (int i = 0; i < w.bodies; i++) {
      Body& b = w.body[i];
      if (!b.alive || !b.ball || b.stuff != ice) continue;
      const int e = cellOf(b.x);
      const bool wet_ = crowd[e] > real(0.4) * perCell && amount[e] > 0;
      const real area = real(12.566) * b.radius * b.radius, around = wet_ ? warmth[e] : airTemperature, mass = 1 / max(b.inverseMass, real(1e-9));
      real joules = min((wet_ ? wash(rush[e]) : airTouch) * area * dt, wet_ ? amount[e] * volumeOfDrop() * density * heatCapacity / 6 : real(1e9)) * (around - min(b.temperature, freezing));
      if (wet_) gain[e] -= joules;
      const real warming = min(joules, (freezing - b.temperature) * mass * s.heatCapacity);
      b.temperature += warming / (mass * s.heatCapacity);
      joules -= warming;
      if (joules <= 0) continue;
      const real melt = min(joules / s.meltingHeat, mass), left = (mass - melt) / s.density, radius = left > 0 ? real(0.62035) * exp(log(left) / 3) : real(0);
      owe[0] += (radius < real(0.002) ? mass : melt) / density;
      while (owe[0] >= volumeOfDrop() / 8 && melts < maxMelts) melt_[melts++] = {b.x, b.v, 0}, owe[0] -= volumeOfDrop() / 8;
      if (radius < real(0.002)) w.remove(i); else w.resize(i, radius);
    }
  }
  // Balls finer than a cell are not seen by the grid: each trades heat with the water or air it is in, over its own surface.
  void beads_(World& w, real dt) {
    for (int i = 0; i < w.bodies; i++) {
      Body& b = w.body[i];
      if (!b.alive || !b.ball || b.radius >= cell || b.stuff == ice || b.fixed) continue;
      const int e = cellOf(b.x);
      const bool wet_ = crowd[e] > real(0.4) * perCell && amount[e] > 0;
      const Stuff& s = w.stuff[b.stuff];
      const real there = wet_ ? warmth[e] : airTemperature, apart = there - b.temperature;
      if (abs(apart) < real(0.2)) continue;
      const real area = real(12.566) * b.radius * b.radius, holds_ = s.heatCapacity / max(b.inverseMass, real(1e-9));
      const real touch = 1 / (1 / (wet_ ? touchOf(e, b.temperature) : airTouch + glow_(b.temperature) + gust[i]) + b.radius / (5 * s.conductivity));
      real joules = apart * holds_ * (1 - exp(-min(touch * area * dt / holds_, 50)));
      if (wet_) { const real most = amount[e] * volumeOfDrop() * density * heatCapacity * abs(apart) / 6; joules = clamp(joules, -most, most); gain[e] -= joules; }
      b.temperature += joules / holds_;
    }
  }
  void iceHeat_(World& w, real dt) {
    struck(w);
    splinters(w, dt);
    beads_(w, dt);
    for (int b = 0; b < w.bodies; b++) {
      if (!w.body[b].alive || w.body[b].lump < 0) continue;
      if (liquidOf(w, w.body[b].stuff) < 0) continue;
      conduct(w, b, dt);
      skinHeat(w, b, dt);
      if (w.body[b].stuff != ice) w.body[b].temperature = w.stuff[w.body[b].stuff].melting + w.frozen.chill(w.body[b].lump);
    }
    // drops that have become ice
    for (int i = 0; i < count;) if (drop[i].temperature < 0) frozen += drop[i].what ? real(0) : drop[i].share, drop[i] = drop[--count]; else i++;
  }
  // Fourier's law between neighbouring cells of ice.
  void conduct(World& w, int b, real dt) {
    const Stuff& s = w.stuff[w.body[b].stuff];
    Frozen& f = w.frozen;
    const Lump& l = f.lump[w.body[b].lump];
    const real spread = s.conductivity / (s.density * s.heatCapacity) / (l.h * l.h);
    const int parts = int(dt * spread * real(6.5)) + 1, step[3] = {1, l.n[0], l.n[0] * l.n[1]};
    const real rate = spread * dt / parts;
    for (int part = 0; part < parts; part++) {
      for (int e = l.first; e < l.first + l.total; e++) f_[e - l.first] = 0;
      for (int a = 0; a < 3; a++)
        for (int k = a == 2; k < l.n[2]; k++) for (int j = a == 1; j < l.n[1]; j++) for (int i = a == 0; i < l.n[0]; i++) {
          const int e = l.at(i, j, k), o = e - step[a];
          const real least = min(f.fill[e], f.fill[o]);
          if (least <= real(1e-6)) continue;  // dust in a cell has no temperature worth counting
          const real q = rate * least * (f.warm[o] - f.warm[e]);
          f_[e - l.first] += q; f_[o - l.first] -= q;
        }
      for (int e = l.first; e < l.first + l.total; e++) if (f.fill[e] > real(1e-6)) f.warm[e] = min(f.warm[e] + f_[e - l.first] / f.fill[e], 0);
    }
  }
  // Heat into one cell of ice. What it cannot take without thawing thaws it; the melt gathers into drops.
  void give(World& w, int b, int e, real joules, Vec3 outside) {
    const Stuff& s = w.stuff[w.body[b].stuff];
    Lump& l = w.frozen.lump[w.body[b].lump];
    const int what = liquidOf(w, w.body[b].stuff);
    const real room = l.h * l.h * l.h * s.density, density = liquid[what].density;
    real& owing = owe[what];
    real &fill = w.frozen.fill[e], &cold = w.frozen.warm[e];
    if (fill <= 0) return;
    cold += joules / (room * fill * s.heatCapacity);
    if (cold <= 0) return;
    const real melt = min(cold * fill * s.heatCapacity / s.meltingHeat, fill);
    cold = 0;
    fill -= melt;
    if (fill < real(1e-4)) owing += fill * room / density, fill = 0;
    owing += melt * room / density;
    thawed[b] += melt;
    const real least = volumeOfDrop() / 8;
    while (owing >= least) {
      if (melts >= maxMelts) break;
      melt_[melts++] = {outside, w.body[b].v, what};
      owing -= least;
    }
  }
  // Which drop fills the space at each cell of a lattice: the nearest one, no farther than drops of full water stand apart.
  void wet(const World& w, int b) {
    const Body& body = w.body[b];
    const Lump& l = w.frozen.lump[body.lump];
    const Mat3 r = body.q.matrix();
    for (int e = 0; e < l.total; e++) film_[e] = -1, apart_[e] = 1e30f;
    for (int i = 0; i < count; i++) {
      if (icy[cellOf(drop[i].x)] == none || drop[i].temperature < 0) continue;
      const Vec3 y = (back(r, drop[i].x - body.x) - l.corner) * (1 / l.h) - Vec3{1, 1, 1} * real(0.5);
      // Where water fills the space, it touches ice everywhere; a lone drop touches as much as it covers.
      const int q = cellOf(drop[i].x);
      const bool filled = crowd[q] > real(0.6) * perCell * clamp(real(0.5) + distance[q] / cell, real(0.2), 1);
      real reach = filled ? cell / 2 * real(0.87) / l.h : max(radiusOf(drop[i].share) * real(1.4) / l.h, real(0.75));
      int lo[3], hi[3];
      auto around = [&] {
        bool in = true;
        for (int a = 0; a < 3; a++) { lo[a] = int(max(y[a] - reach + 1, 0)); hi[a] = int(min(y[a] + reach + 1, real(l.n[a])) ) - 1; in &= y[a] + reach >= 0 && lo[a] <= hi[a]; }
        return in;
      };
      if (!around()) continue;
      if (!filled) {
        // Water wets ice and spreads over it. A drop that touches lies as a film, as wide as its volume makes at the thickness
        // water has here, and gives its heat to all of that, not to a spot of its own size.
        bool touches = false;
        for (int k = lo[2]; k <= hi[2]; k++) for (int j = lo[1]; j <= hi[1]; j++) for (int p = lo[0]; p <= hi[0]; p++) {
          const Vec3 d = Vec3{real(p), real(j), real(k)} - y;
          touches |= dot(d, d) < reach * reach && w.frozen.fill[l.at(p, j, k)] > real(0.4);
        }
        if (touches) {
          const real thick = max(crowd[q] / perCell * cell, real(0.001));
          reach = max(reach, min(sqrt(drop[i].share * volumeOfDrop() / (real(3.1416) * thick)), cell * real(0.87)) / l.h);
          around();
        }
      }
      for (int k = lo[2]; k <= hi[2]; k++) for (int j = lo[1]; j <= hi[1]; j++) for (int p = lo[0]; p <= hi[0]; p++) {
        const Vec3 d = Vec3{real(p), real(j), real(k)} - y;
        const real far = dot(d, d);
        const int e = l.at(p, j, k) - l.first;
        if (far < min(apart_[e], reach * reach)) apart_[e] = far, film_[e] = i;
      }
    }
  }
  // Heat through the skin of ice. Every open side of a cell looks at what lies beyond it, water, air or another body, and the
  // same balance holds for all: so much is brought from outside, so much the ice draws into itself. The surface stands at the
  // melting point (Stefan). More brought than drawn thaws the ice; less makes water, if it is there, freeze onto this very place.
  void skinHeat(World& w, int b, real dt) {
    const Body& body = w.body[b];
    const Stuff& s = w.stuff[body.stuff];
    const Lump l = w.frozen.lump[body.lump];
    const Mat3 r = body.q.matrix();
    const int what = liquidOf(w, body.stuff);
    const Liquid& own = liquid[what];
    const real freezing = own.freezing, density = own.density, heatCapacity = own.heat;  // of what this lump turns into
    real& owing = owe[what];
    const real half = l.h / (2 * s.conductivity), area = l.h * l.h, air = airTemperature - freezing, piece = l.h * l.h * l.h * s.density, whole = volumeOfDrop() * density;
    const int step[3] = {1, l.n[0], l.n[0] * l.n[1]};
    real *fill = w.frozen.fill, *cold = w.frozen.warm;
    const real* soft = w.frozen.soft;
    wet(w, b);
    for (int k = 1; k + 1 < l.n[2]; k++) for (int j = 1; j + 1 < l.n[1]; j++) for (int i = 1; i + 1 < l.n[0]; i++) {
      const int e = l.at(i, j, k);
      if (fill[e] < real(0.02)) continue;
      int open = 0;
      for (int a = 0; a < 3; a++) open += (fill[e - step[a]] < real(0.5)) + (fill[e + step[a]] < real(0.5));
      if (!open) continue;
      const Vec3 y = l.middle(i, j, k), g = {soft[e - 1] - soft[e + 1], soft[e - step[1]] - soft[e + step[1]], soft[e - step[2]] - soft[e + step[2]]};
      const real steep = length(g) + real(1e-6);
      for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
        const int o = e + d * step[a];
        // Between two cells of ice the surface belongs to the fuller one, as far as the other leaves it open.
        const real bare = fill[o] >= fill[e] ? real(0) : 1 - fill[o] / fill[e];
        const real part = area * bare * clamp(g[a] * d / steep, 0, 1);
        if (part <= 0 || fill[e] <= 0) continue;
        Vec3 z = y;
        z[a] += d * l.h;
        const Vec3 x = body.x + r * z;
        bool in = true;
        for (int c = 0; c < 3; c++) in &= x[c] > 0 && x[c] < w.size[c];
        if (!in) continue;
        const real most = real(0.7) * fill[e] * piece * s.heatCapacity;  // a nearly empty cell comes to the temperature around it, not beyond
        // Another body comes first: whatever water is between them is squeezed to a film thinner than any drop.
        const int q = cellOf(x), against = nearBody[q] == b || icyBody(w, nearBody[q]) ? plain[q] : nearBody[q];
        if (against >= 0 && gapTo(w, against, x) < l.h) {
          const real t = w.inner.at(w, against, x) - freezing, touch = 1 / (1 / real(2000) + bodyDepth(w, against));
          const real q_ = t > 0 ? t * touch * part * dt : min(part * dt / (1 / touch + half), most) * (t - cold[e]);
          give(w, b, e, q_, x);
          warm(w, against, -q_, x);
          continue;
        }
        const int i_ = film_[o - l.first];
        if (i_ >= 0 && drop[i_].temperature > 0 && drop[i_].what != what) {  // another liquid: it neither freezes here nor is made of this
          Drop& near = drop[i_];
          const Liquid& it = liquid[near.what];
          const real t = near.temperature - freezing, holds_ = volumeOfDrop() * near.share * it.density * it.heat;
          const real touch = near.what ? real(4000) : boil(wash(length(near.v - body.v)), freezing + cold[e]);
          const real q_ = t > 0 ? min(touch * part * dt, holds_ / 2) * t : min(min(part * dt / (1 / touch + half), most), holds_ / 2) * (t - cold[e]);
          give(w, b, e, q_, x);
          gain[cellOf(near.x)] -= q_;
          continue;
        }
        if (i_ >= 0 && drop[i_].temperature > 0) {
          Drop& near = drop[i_];
          const real mass = whole * near.share;
          real brought = min((what ? real(4000) : wash(length(near.v - body.v))) * part * dt, mass * heatCapacity * real(0.5)) * (near.temperature - freezing);
          near.temperature -= brought / (mass * heatCapacity);
          if (near.hidden < 0) brought += near.hidden * mass, near.hidden = 0;  // cold gathered before
          const real drawn_ = min(part * dt / half, most) * -cold[e];
          give(w, b, e, min(brought, drawn_) > 0 ? min(brought, drawn_) : real(0), x);
          if (brought > drawn_) { give(w, b, e, brought - max(drawn_, 0), x); continue; }
          if (fill[e] <= 0) continue;
          cold[e] = min(cold[e] + (drawn_ - max(min(brought, drawn_), 0)) / (fill[e] * piece * s.heatCapacity), 0);
          real more = (drawn_ - brought) / (s.meltingHeat * piece);
          const int into[2] = {e, o};
          for (int c : into) {
            if (c == o && fill[o] <= 0 && !free(w, b, x, l.h * real(0.5))) break;
            const real put = min(1 - fill[c], more);
            if (put <= 0) continue;
            cold[c] *= fill[c] / (fill[c] + put);
            fill[c] += put;
            more -= put;
            thawed[b] += put;
            owing -= put * piece / density;
          }
          near.hidden -= more * piece * s.meltingHeat / mass;  // no room: the cold stays in the drop
          if (owing <= -volumeOfDrop() * near.share) {
            owing += volumeOfDrop() * near.share;
            // it is ice now; the heat it still had stays with the water around
            gain[cellOf(near.x)] += ((near.temperature - freezing) * heatCapacity + near.hidden) * mass;
            near.temperature = -1;
          }
          continue;
        }
        if (crowd[q] < real(0.4) * perCell) {
          const real blows = max(airTouch, real(1e-3)) + (what ? glow_(freezing + cold[e]) : real(0));
          give(w, b, e, air > 0 ? airTouch * air * part * dt : min(part * dt / (1 / blows + half), most) * (air - cold[e]), x);
        }
      }
    }
  }
  real bodyDepth(const World& w, int b) const { if (w.body[b].inner >= 0) return w.inner.depth(w, b); if (w.body[b].ball) return w.body[b].radius / (5 * w.stuff[w.body[b].stuff].conductivity); const int p = w.body[b].piece; return p < 0 ? real(0) : inside[p] * (real(1) / 3 + passing[b] * real(2) / 3); }
  real gapTo(const World& w, int b, Vec3 x) const {
    const Body& body = w.body[b];
    if (body.ball) return length(x - body.x) - body.radius;
    const Vec3 y = back(body.q.matrix(), x - body.x);
    real best = 1e30f;
    for (int p = body.piece; p >= 0; p = w.piece[p].next) { int f; best = min(best, World::depth(w.piece[p], y, f, real(1e-3))); }
    return best;
  }
  bool free(const World& w, int b, Vec3 x, real room) const {
    for (int a = 0; a < 3; a++) if (x[a] < 0 || x[a] > w.size[a]) return false;
    const int q = cellOf(x), other = nearBody[q] == b ? plain[q] : nearBody[q];
    return other < 0 || other == b || icyBody(w, other) || gapTo(w, other, x) > room;
  }

  // Ice has changed: its shape is drawn anew, it is weighed, what no longer hangs together parts, and floes that touch while
  // wet and cold grow together.
  void reshape(World& w) {
    const int bodies = w.bodies;
    for (int b = 0; b < bodies; b++) {
      if (!w.body[b].alive || w.body[b].lump < 0 || thawed[b] == 0) continue;
      thawed[b] = 0;
      Body& body = w.body[b];
      w.frozen.widen(body.lump);
      w.frozen.crop(body.lump);
      w.frozen.lump[body.lump].changed = true;
      const int had = w.bodies;
      const real crumbs = w.parted(b, [](int, int) { return true; });
      const int what = liquidOf(w, body.stuff);
      if (what < 0) continue;
      real& owing = owe[what];
      const real density = liquid[what].density;
      owing += crumbs * (w.stuff[body.stuff].density * body.left) / density;
      for (int o = had; o < w.bodies; o++) if (w.body[o].alive && w.body[o].lump >= 0 && !w.frozen.lump[w.body[o].lump].knobs) thawed[o] = 1;
      if (!body.alive) continue;
      if (w.frozen.volume(body.lump) < volumeOfDrop() * 2) { owing += w.pellet(b) * (w.stuff[body.stuff].density * body.left) / density; continue; }
      if (w.frozen.lump[body.lump].changed) w.weigh(b);
      if (!w.frozen.lump[body.lump].knobs) { owing += w.pellet(b) * (w.stuff[body.stuff].density * body.left) / density; continue; }  // slush without a surface
      if (!body.fixed) body.calm = min(body.calm, Body::sleepAfter - 8);
    }
    for (int k = 0; k < w.contacts; k++) {
      const Contact& c = w.contact[k];
      if (c.b < 0 || c.gap > cell * real(0.1)) continue;
      const Body &a = w.body[c.a], &b = w.body[c.b];
      if (!a.alive || !b.alive || a.stuff != b.stuff || (a.lump < 0 && b.lump < 0) || a.fixed || b.fixed) continue;
      // Two solids of one kind grow together where their own liquid wets both.
      const Vec3 x = a.x + c.ra;
      const int e = cellOf(x), what = liquidOf(w, a.stuff);
      if (what < 0 || crowd[e] < real(0.2) * perCell || (what ? other_[e] != what || foreign[e] < real(0.1) : foreign[e] > real(0.9))) continue;
      if (a.lump < 0 || b.lump < 0) {  // a small ball goes into the lump as a drop would
        const int ball = a.lump < 0 ? c.a : c.b, lump = a.lump < 0 ? c.b : c.a;
        if (!w.body[ball].ball || w.body[ball].radius > cell / 2) continue;
        Drop d{};
        d.x = w.body[ball].x; d.what = what; d.share = w.volumeOf(ball) * w.stuff[a.stuff].density / (volumeOfDrop() * liquid[what].density);
        d.hidden = -liquid[what].melt; d.temperature = min(w.body[ball].temperature, liquid[what].freezing);
        if (stick(w, lump, d)) { w.remove(ball); return; }
        continue;
      }
      const int large = w.frozen.lump[a.lump].total >= w.frozen.lump[b.lump].total ? c.a : c.b;
      if (w.merge(large, large == c.a ? c.b : c.a)) return;  // the list of contacts is out of date now
    }
  }

  // A solid that has come to its melting point. Up to then one temperature was enough for all of it; now some of it is solid and some
  // is not, so it is made of small cells, as ice is. A grain is too small for that and simply shrinks.
  void liquefy(World& w) {
    for (int i = 0, had = w.bodies; i < had; i++) {
      Body& b = w.body[i];
      if (!b.alive || b.lump >= 0 || b.stuff == ice || b.sheet >= 0 || b.rod >= 0 || b.mantle >= 0 || b.temperature < w.stuff[b.stuff].melting) continue;
      const int what = liquidOf(w, b.stuff);
      if (what < 1) continue;
      const Stuff& s = w.stuff[b.stuff];
      const real mass = s.density * b.left * w.volumeOf(i), over = (b.temperature - s.melting) * mass * s.heatCapacity;
      const real h = cell / iceParts;
      if (b.ball && b.radius < h * 2) {
        const real melt = min(over / s.meltingHeat, mass), left = (mass - melt) / s.density, radius = left > 0 ? real(0.62035) * exp(log(left) / 3) : real(0);
        b.temperature = s.melting;
        owe[what] += (radius < real(0.002) ? mass : melt) / liquid[what].density;
        while (owe[what] >= volumeOfDrop() / 8 && melts < maxMelts) melt_[melts++] = {b.x, b.v, what}, owe[what] -= volumeOfDrop() / 8;
        if (radius < real(0.002)) w.remove(i); else w.resize(i, radius);
        continue;
      }
      const int c = w.cast(i, h);
      if (c < 0) { b.temperature = s.melting; continue; }
      if (w.strucks < World::maxStrucks) {  // what was above the melting point goes into its skin
        const Lump& l = w.frozen.lump[w.body[c].lump];
        const int parts = l.knobs < 24 ? l.knobs : 24;
        for (int k = 0; k < parts && w.strucks < World::maxStrucks; k++) w.struck[w.strucks++] = {w.frozen.knob[l.knob + k * l.knobs / parts].at, over / parts, c};
      }
      thawed[c] = 1;
    }
  }
  // A cold drop beside a lump of its own kind sets on it: it fills the cells around the place that have room, the nearest first.
  bool stick(World& w, int b, const Drop& d) {
    const Body& body = w.body[b];
    const Lump& l = w.frozen.lump[body.lump];
    const Vec3 y = (back(body.q.matrix(), d.x - body.x) - l.corner) * (1 / l.h);
    real left = d.share * volumeOfDrop() * liquid[d.what].density / (w.stuff[body.stuff].density * l.h * l.h * l.h), room = 0;
    const int c[3] = {int(y.x), int(y.y), int(y.z)};
    auto each = [&](auto&& f) {
      for (int k = c[2] - 3; k <= c[2] + 3; k++) for (int j = c[1] - 3; j <= c[1] + 3; j++) for (int i = c[0] - 3; i <= c[0] + 3; i++)
        if (l.holds(i, j, k) && i > 0 && j > 0 && k > 0 && i + 1 < l.n[0] && j + 1 < l.n[1] && k + 1 < l.n[2]) f(l.at(i, j, k), length(Vec3{i + real(0.5), j + real(0.5), k + real(0.5)} - y), body.x + body.q.matrix() * l.middle(i, j, k));
    };
    const real given_ = clamp(-beyond(d) / w.stuff[body.stuff].heatCapacity, 1 - liquid[d.what].freezing, 0);  // colder by the heat given beyond the latent
    bool solid_ = false;
    each([&](int e, real far, Vec3) { if (far < 3) room += max(1 - w.frozen.fill[e], 0), solid_ |= w.frozen.fill[e] > real(0.5); });
    if (!solid_ || room < left) return false;
    for (real reach = 1; left > 0 && reach <= 3; reach += real(0.5)) each([&](int e, real far, Vec3 x) {
      if (far > reach || left <= 0 || (w.frozen.fill[e] <= 0 && !free(w, b, x, l.h * real(0.5)))) return;
      real &f = w.frozen.fill[e], &cold = w.frozen.warm[e];
      const real put = clamp(1 - f, 0, left);
      if (put <= 0) return;
      cold = ((f > 0 ? cold * f : real(0)) + given_ * put) / (f + put);
      f += put; left -= put;
    });
    owe[d.what] += max(left, 0) * l.h * l.h * l.h * w.stuff[body.stuff].density / liquid[d.what].density;
    thawed[b] = 1;
    return true;
  }
  // How any liquid sets. Cold gathers in its drops until the latent heat is paid.
  // Beside a solid of its own kind a drop that has paid joins it (`stick`; and the solid itself draws heat out of the liquid it touches,
  // `skinHeat`). With no such solid near, the coldest place starts one: the drops around it put their cold together, and as much of
  // them as it pays for, the nearest first, becomes a body. A layer too thin for the lattice stays where it lies, still made of
  // drops. A drop with nothing of its kind around it, in flight or sinking, becomes a ball.
  static constexpr int seeds = 4;
  void setUp(World& w, int what) {
    const Liquid& o = liquid[what];
    int tried[seeds], tries = 0;
    bool any = false;
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      if (d.what != what || d.hidden >= 0) continue;
      any = true;
      if (set_(d) && iced(w, d) && stick(w, icy[cellOf(d.x)], d)) d.share = 0;
    }
    if (!any) return;
    const Vec3 g = w.gravity.at(w.size * real(0.5));
    const int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, a = up == 0 ? 1 : 0, b = up == 2 ? 1 : 2;
    while (tries < seeds) {
      int first = -1;
      real coldest = -o.melt * real(0.05);
      for (int i = 0; i < count; i++) {
        const Drop& d = drop[i];
        if (d.what != what || d.share <= 0 || d.hidden >= 0) continue;
        const real own = -paid(d);
        if (own >= coldest || iced(w, d)) continue;
        bool near_ = false;
        for (int k = 0; k < tries; k++) near_ |= length(drop[tried[k]].x - d.x) < cell * 2;
        if (!near_) coldest = own, first = i;
      }
      if (first < 0) break;
      tried[tries++] = first;
      if (born(w, first, a, b)) break;  // one at a time: the grid has to learn of it first
    }
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      if (d.what != what || d.share <= 0 || !set_(d)) continue;
      const int e = cellOf(d.x);
      if (d.lies <= 0 && (sheetOf[e] > 0 || (distance[e] < cell * real(0.8) && nearBody[e] != none))) d.lies = 1;  // it has set where it is
      if (d.lies > 0 || d.x.y < cell || !alone(i)) continue;
      const real given_ = paid(d) - o.melt, volume = d.share * volumeOfDrop() * o.density / w.stuff[o.stuff].density;
      const int ball = w.addBall(o.stuff, d.x, real(0.62035) * exp(log(volume) / 3), d.v);
      if (ball < 0) break;
      w.body[ball].temperature = max(o.freezing - given_ / o.cold, 1); w.body[ball].angular = true;
      if (!what) frozen += d.share;
      d.share = 0;
    }
    for (int i = 0; i < count;) if (drop[i].share <= 0) drop[i] = drop[--count]; else i++;
  }
  // Scraps of what has set are set drops where they lie.
  void scraps_(World& w) {
    for (int k = 0; k < w.scraps; k++) {
      const World::Scrap& s = w.scrap[k];
      const int what = liquidOf(w, s.stuff);
      if (what <= 0) { const int g = w.addBall(s.stuff, s.x, real(0.62035) * exp(log(s.volume) / 3), s.v); if (g >= 0) w.body[g].temperature = s.temperature, w.body[g].angular = true; continue; }
      const Liquid& o = liquid[what];
      const real all = s.volume * w.stuff[s.stuff].density / (volumeOfDrop() * o.density);
      const int parts = int(all + real(0.999));
      const real wide = exp(log(max(s.volume, real(1e-12))) / 3) * real(0.6);
      for (int m = 0; m < parts; m++) {
        const Vec3 any = {chance() - real(0.5), (chance() - real(0.5)) * real(0.4), chance() - real(0.5)};
        if (!add(s.x + any * (2 * wide), s.v, min(s.temperature, o.freezing), all / parts, what)) break;
        drop[count - 1].hidden = -o.melt; drop[count - 1].lies = 1;
      }
    }
    w.scraps = 0;
  }
  // Heat a drop has given since it reached the point of setting, J/kg.
  real paid(const Drop& d) const { const Liquid& o = liquid[d.what]; return max(-d.hidden, 0) + max(o.freezing - d.temperature, 0) * o.cold; }
  // Is there little of its own kind within a cell and a half?
  bool alone(int i) const {
    real sum = 0;
    for (int k = 0; k < count; k++) if (k != i && drop[k].what == drop[i].what && length(drop[k].x - drop[i].x) < cell * real(1.2)) { sum += drop[k].share; if (sum > 2) return false; }
    return true;
  }
  bool born(World& w, int first, int a, int b) {
    const Vec3 at_ = drop[first].x;
    const int what = drop[first].what;
    const Liquid& o = liquid[what];
    const real reach = cell * 3;
    // cold drops around, and by rings how much of them there is
    constexpr int rings = 24;
    real all = 0, pays = 0, ring[rings] = {}, soft_ = 0;
    auto ringOf = [&](const Drop& d) { const real l = length(d.x - at_) / reach; return l >= 1 ? -1 : int(l * rings); };
    auto cold_ = [&](const Drop& d) { return d.what == what && d.share > 0 && d.hidden < 0 && !iced(w, d); };
    for (int i = 0; i < count; i++) {
      const Drop& d = drop[i];
      const int r = d.what == what && d.share > 0 ? ringOf(d) : -1;
      if (r < 0) continue;
      if (!cold_(d)) { soft_ += d.share; continue; }
      if (!set_(d)) soft_ += d.share;
      ring[r] += d.share; all += d.share; pays += paid(d) * d.share;
    }
    const real want = min(pays / o.melt, all);
    // While liquid is left around, a body begins with three cells of it; the last of the liquid sets as it is.
    if (want < real(0.8) || (soft_ > real(0.02) * all && want < 3 * perCell)) return false;
    // From the first drop on through those that touch, the nearest rings first: a body is one piece from the start.
    static int near_[maxDrops], ours[maxDrops];
    int many = 0, taken = 0;
    for (int r = 0; r < rings; r++) for (int i = 0; ring[r] > 0 && i < count; i++) if (cold_(drop[i]) && ringOf(drop[i]) == r) near_[many++] = i;
    real got = 0;
    for (int k = 0; k < many; k++) if (near_[k] == first) { ours[taken++] = first; near_[k] = -1; got = drop[first].share; break; }
    for (bool more = true; more && got < want;) {
      more = false;
      for (int k = 0; k < many && got < want; k++) {
        if (near_[k] < 0) continue;
        const Vec3 x = drop[near_[k]].x;
        for (int m = taken - 1; m >= 0; m--) if (length(drop[ours[m]].x - x) < cell * real(0.7)) { ours[taken++] = near_[k]; got += drop[near_[k]].share; near_[k] = -1; more = true; break; }
      }
    }
    if (got < min(want * real(0.5), real(3 * perCell))) return false;
    // Is it thick enough for the lattice? Half-cells of the ground under it tell how wide it lies.
    static unsigned char under[64 * 64];
    for (unsigned char& u : under) u = 0;
    int wide = 0;
    for (int k = 0; k < taken; k++) {
      const Drop& d = drop[ours[k]];
      unsigned char& u = under[(int(d.x[a] * 2 * per) & 63) + 64 * (int(d.x[b] * 2 * per) & 63)];
      if (!u) u = 1, wide++;
    }
    if (got < real(0.6) * real(wide)) return false;
    const int l = sheet(w, what);
    if (l < 0) return false;
    for (int k = 0; k < taken; k++) pourInto(w, l, drop[ours[k]].x, volumeOfDrop() * drop[ours[k]].share), drop[ours[k]].share *= -1;  // taken; its cold is in the common sum
    if (!what) frozen += got;
    // What is left over makes the body colder; what lacks is asked back from the liquid that stays.
    const real over = got < all * real(0.98) ? min(pays - got * o.melt, real(0)) : pays - got * o.melt, chill = max(-max(over, 0) / (got * o.cold), 1 - o.freezing), kept_ = pays - got * o.melt - over;
    const Lump& made = w.frozen.lump[w.body[l].lump];
    for (int z = 0; z < made.n[2]; z++) for (int y = 0; y < made.n[1]; y++) for (int x = 0; x < made.n[0]; x++) w.frozen.warm[made.at(x, y, z)] = chill;
    const real rest_ = all - got;
    for (int i = 0; i < count; i++) {
      Drop& d = drop[i];
      if (d.share < 0) { d.share = 0; continue; }
      if (!cold_(d) || ringOf(d) < 0 || rest_ <= 0) continue;
      d.temperature = o.freezing; d.hidden = -kept_ / rest_;
      if (over < 0) d.temperature += -over / rest_ / o.heat;
    }
    finish(w, l);
    return true;
  }
  bool iced(const World& w, const Drop& d) const { const int e = cellOf(d.x); return icy[e] != none && distance[e] < cell * real(0.8) && w.body[icy[e]].stuff == liquid[d.what].stuff; }
  // An empty lattice as large as the vessel, for ice born in open water.
  int sheet(World& w, int what = 0) {
    int m[3], from[3];
    const real h = cell / iceParts;
    Vec3 lo = w.size, hi;
    for (int i = 0; i < count; i++) if (drop[i].what == what) for (int c = 0; c < 3; c++) lo[c] = min(lo[c], drop[i].x[c]), hi[c] = max(hi[c], drop[i].x[c]);
    for (int c = 0; c < 3; c++) {  // no larger than the water: a vessel may hold several
      const int first = int(lo[c] * per) - 1, last = int(hi[c] * per) + 2;
      from[c] = first < 0 ? 0 : first;
      m[c] = ((last > n[c] ? n[c] : last) - from[c]) * iceParts + 4;
    }
    const int b = w.addIce(liquid[what].stuff, w.size * real(0.5), Vec3{h, h, h}, h, 0, false);
    if (b < 0) return -1;
    w.frozen.release(w.body[b].lump);
    const int l = w.frozen.create(b, m, h, Vec3{real(from[0] * iceParts - 2), real(from[1] * iceParts - 2), real(from[2] * iceParts - 2)} * h);
    w.body[b].lump = l;
    w.body[b].x = {};
    w.body[b].v = w.body[b].w = {};
    if (l < 0) { w.body[b].alive = false; return -1; }
    return b;
  }
  void pourInto(World& w, int b, Vec3 x, real volume) {
    Lump& l = w.frozen.lump[w.body[b].lump];
    const int what = liquidOf(w, w.body[b].stuff);
    const real amount_ = volume * liquid[what].density / (w.stuff[w.body[b].stuff].density * l.h * l.h * l.h);
    // A drop holds the room of its half of a cell on every side, not a point: spread so, neighbours make one smooth body.
    const real wide = cell * real(0.6) / l.h;
    real part[3][8], sum[3] = {};
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) {
      const real q = (x[a] - l.corner[a]) / l.h - real(0.5);
      lo[a] = max(int(q - wide + 1), 1); hi[a] = min(int(q + wide), min(l.n[a] - 2, lo[a] + 7));
      for (int k = lo[a]; k <= hi[a]; k++) sum[a] += part[a][k - lo[a]] = max(1 - abs(real(k) - q) / wide, real(1e-4));
    }
    for (int k = lo[2]; k <= hi[2]; k++) for (int j = lo[1]; j <= hi[1]; j++) for (int i = lo[0]; i <= hi[0]; i++)
      w.frozen.fill[l.at(i, j, k)] += amount_ * part[0][i - lo[0]] * part[1][j - lo[1]] * part[2][k - lo[2]] / (sum[0] * sum[1] * sum[2]);
  }
  // Loose ice in a lattice sinks into solid ice, column by column, around whatever stands there; the lattice then becomes a body.
  void finish(World& w, int b) {
    Lump& l = w.frozen.lump[w.body[b].lump];
    const Vec3 g = w.gravity.at(w.size * real(0.5));
    const int up = abs(g.y) >= abs(g.x) && abs(g.y) >= abs(g.z) ? 1 : abs(g.x) > abs(g.z) ? 0 : 2, p = (up + 1) % 3, q = (up + 2) % 3;
    real over = 0;
    for (int j = 0; j < l.n[q]; j++) for (int i = 0; i < l.n[p]; i++) {
      // Each run of cells that hold anything is packed towards its lowest cell.
      auto index = [&](int k) { int c[3]; c[up] = g[up] < 0 ? k : l.n[up] - 1 - k; c[p] = i; c[q] = j; return l.at(c[0], c[1], c[2]); };
      auto room = [&](int k) { int c[3]; c[up] = g[up] < 0 ? k : l.n[up] - 1 - k; c[p] = i; c[q] = j; const Vec3 x = l.middle(c[0], c[1], c[2]); if (x[p] < 0 || x[q] < 0 || x[p] > w.size[p] || x[q] > w.size[q] || x[up] < 0 || x[up] > w.size[up]) return false; return free(w, b, x, l.h * real(0.6)); };
      for (int k = 0; k < l.n[up];) {
        if (w.frozen.fill[index(k)] <= 0) { k++; continue; }
        int end = k;
        real sum = 0;
        while (end < l.n[up] && w.frozen.fill[index(end)] > 0) sum += w.frozen.fill[index(end)], w.frozen.fill[index(end)] = 0, end++;
        sum += over;
        over = 0;
        int put = k;
        for (; put < l.n[up] && sum > 0; put++) {
          if (!room(put)) continue;
          real& f = w.frozen.fill[index(put)];
          const real part = min(1 - f, sum);
          if (part <= 0) continue;
          f += part;
          sum -= part;
        }
        over = max(sum, 0);
        k = put > end ? put : end;
      }
    }
    const int what = liquidOf(w, w.body[b].stuff);
    const real shrinks = w.stuff[w.body[b].stuff].density / liquid[what].density;
    owe[what] += over * l.h * l.h * l.h * shrinks;
    w.frozen.crop(w.body[b].lump);
    l.changed = true;
    w.weigh(b);
    owe[what] += w.parted(b, [](int, int) { return true; }) * shrinks;
  }

 public:
  // All the heat is taken away at once: the water becomes ice in the very shape its surface has, only a twelfth larger, as ice is.
  // Where the heat goes is not asked: this is a wish, not a process. Ice that is already there is taken into the same block.
  // Another wish: all water at once gets this temperature.
  void bathe(real t) {
    for (int i = 0; i < count; i++) if (!drop[i].what) drop[i].temperature = clamp(t, freezing + real(0.05), boiling), drop[i].hidden = 0;
    asleep = false;
  }
  void freezeAll(World& w, real degrees) {
    if (ice < 0 || !n[0] || wholes() <= 0) return;
    liquid[0].stuff = ice;
    drawBodies(w);
    drawn = false;
    draw(w);
    const int b = sheet(w);
    if (b < 0) return;
    const Lump& l = w.frozen.lump[w.body[b].lump];
    real* fill = w.frozen.fill;
    const real perHalf = 2 * per, one_ = volumeOfDrop() * density / (w.stuff[ice].density * l.h * l.h * l.h);
    real want = 0;
    auto thinly = [&](const Drop& d) { return d.x.y < cell && sheetOf[cellOf(d.x)] > 0; };
    for (int i = 0; i < count; i++) if (!drop[i].what && !thinly(drop[i])) want += drop[i].share * one_;
    for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int i = 0; i < l.n[0]; i++) {
      const Vec3 x = l.middle(i, j, k);
      real& f = f_[l.at(i, j, k)];
      f = 0;
      if (!free(w, b, x, l.h * real(0.6))) continue;
      int c[3];
      real t[3];
      for (int a = 0; a < 3; a++) { const real q = clamp(x[a] * perHalf - real(0.5), 0, real(fine[a]) - real(1.0005)); c[a] = int(q); t[a] = q - real(c[a]); }
      const real* r = thick + c[0] + c[1] * fine[0] + c[2] * fine[0] * fine[1];
      for (int m = 0; m < 8; m++) f += r[(m & 1) + (m >> 1 & 1) * fine[0] + (m >> 2) * fine[0] * fine[1]] * ((m & 1 ? t[0] : 1 - t[0]) * (m >> 1 & 1 ? t[1] : 1 - t[1]) * (m >> 2 ? t[2] : 1 - t[2]));
      if (f > 0) for (int o = 0; o < w.bodies; o++) {
        const Body& other = w.body[o];
        if (o == b || !other.alive || other.lump < 0) continue;
        const Vec3 y = back(other.q.matrix(), x - other.x);
        if (length(y) < other.radius + l.h && w.frozen.full(w.frozen.lump[other.lump], y) > real(0.5)) f = 0;
      }
    }
    // The height at which the surface is drawn is the one that leaves as much ice as there was water.
    real low = real(0.01), high = 1;
    for (int turn = 0; turn < 20; turn++) {
      const real level = (low + high) / 2;
      real sum = 0;
      for (int e = l.first; e < l.first + l.total; e++) sum += fill[e] = f_[e] > 0 ? clamp(real(0.5) + (f_[e] - level) * 3, 0, 1) : real(0);
      (sum > want ? low : high) = level;
      if (abs(sum - want) < real(0.001) * want || turn == 19) { owe[0] += (want - sum) * l.h * l.h * l.h * w.stuff[ice].density / density; break; }
    }
    for (int i = 0; i < count; i++) if (!drop[i].what && thinly(drop[i])) pourInto(w, b, drop[i].x, drop[i].share * volumeOfDrop());  // puddles
    frozen += wholes();
    for (int i = 0; i < count;) if (!drop[i].what) drop[i] = drop[--count]; else i++;
    for (int e = l.first; e < l.first + l.total; e++) w.frozen.warm[e] = degrees;
    finish(w, b);
    for (int o = 0; o < w.bodies && w.body[b].alive; o++) if (o != b && w.body[o].alive && w.body[o].lump >= 0 && w.body[o].stuff == ice && length(w.body[o].x - w.body[b].x) < w.body[o].radius + w.body[b].radius) w.merge(b, o);
    asleep = drawn = false;
  }
  int iceParts = 3;  // cells of ice along one cell of water

 private:
  friend class Whole;
  real iceShare[maxCells] = {}, iceCover[3][maxCells] = {};
  real drawnKey[4] = {0, -1, 0, 0};
  int icy[maxCells], plain[maxCells];  // body of ice in a cell or beside it; the nearest body of another kind
  int film_[Frozen::maxCells];
  real apart_[Frozen::maxCells];
  real f_[Frozen::maxCells], thawed[World::maxBodies] = {};
  int owner[maxCells], nearBody[maxCells], ownPiece[maxCells], coverBy[3][maxCells], list[maxCells];
  unsigned char kind[maxCells];  // 0 air, 1 water, 2 body in water
  real distance[maxCells], cover[3][maxCells], speed[3][maxCells], before[3][maxCells], weight[3][maxCells], ease[3][maxCells];
  real gives[3][maxCells];  // how readily the part taken by a body yields to pressure, against water
  real gape[3][maxCells], moved_[3][maxCells];  // share of a face that immovable things leave to water, and what they carry through it themselves
  real sun_[maxCells];
  real dry_[maxCells], join_[maxCells], parch_[maxCells], blend_[maxCells];  // kg to go and to come, of water and of the other liquid
  unsigned char other_[maxCells];  // which other liquid is in a cell
  real crowd[maxCells], excess[maxCells], pressure[maxCells], warmth[maxCells], amount[maxCells], gain[maxCells];
  bool thin_[maxCells], aired[maxCells];
  bool low_[maxCells];  // a layer thinner than a cell lies here, whether or not it belongs to a pool: for drawing
  real sheetOf[maxCells], topOf[maxCells]; int wait_[maxCells];  // height of water in cells it only covers thinly
  real rush[maxCells], blend[2][maxCells], part_[2][maxCells], mean_[2][maxCells], tends_[2][maxCells], over_[maxCells];
  Poisson balance;
  real thick[maxFine], room[maxFine], line[maxFine / 8];
  Drop sorted[maxDrops];
  int turn = 0, rowY = 1, rowZ = 1;  // steps to the next cell along y and z
  real owe[maxLiquids] = {};  // m3 of each melt too small to be a drop when its piece vanished
  real foreign[maxCells], mass_[maxCells], much_[maxCells], light_[3][maxCells];
  real flown = 0;
  bool unsettled = false;
  real poured = 0, idle = 0, quiet = 0, unheated = 0;
  int sleepers = 0;
  static constexpr int maxMelts = 6000;
  struct Melt { Vec3 x, v; int what; } melt_[maxMelts];  // drops thawed at this look: they join when the heat of the others is settled
  int melts = 0;
  real changes = 0;
  Vec3 coming[World::maxBodies];
  real gust[World::maxBodies] = {};  // what wind adds to the air's touch, W/(m2 K)
  real blown[World::maxBodies] = {}, inside[World::maxPieces] = {};  // W/K times seconds from the air; m2 K/W from the skin to the heart
  real taken[World::maxBodies] = {}, given[World::maxBodies] = {}, passing[World::maxBodies] = {};  // J of one look; share that only passes through
  bool anyBody = false;
  int meltTurn = 0;
  unsigned random = 90210;
};

}  // namespace stiff
