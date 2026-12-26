// Water that settles on glass walls. Air beside a cold wall cannot hold its vapour, and the rest becomes droplets on the wall and
// warms it. When there is about a tenth of a kilogram on a square metre, droplets that have grown together run down, gather what
// lies in their way and leave a clear track. In dry air the film goes back into the air by the same law.
#pragma once
#include "air.hpp"

namespace stiff {

class Film {
 public:
  static constexpr int maxPatches = 90000, maxRuns = 256;
  static constexpr real bears = real(0.1);      // kg/m2 that droplets hold on upright glass before they run
  static constexpr real holds = 8 * 2.1f * 1000;  // J/(m2 K) of glass 8 mm thick
  static constexpr int kinds = Water::maxLiquids;
  real film_[kinds][maxPatches];                // kg/m2 of each liquid, water first
  real warmth[4][64 * 64];                      // K of glass beside each cell of air
  int wide[4] = {0, 0, 0, 0}, first[4] = {0, 0, 0, 0}, high = 0, all = 0;  // patches of the walls x = 0, x = W, z = 0, z = D
  real side = real(0.006);
  struct Run { int wall; real x, y, kg; int what; } run[maxRuns];
  int runs = 0, number = 0;
  bool any = false;

  void close() { all = runs = turn = 0; any = false; wait = 0; for (int k = 0; k < kinds; k++) owed[k] = 0, last[k] = {}, laid[k] = false; }
  void open(const Air& air) {
    close();
    if (!air.n[0]) return;
    const real w = air.n[0] * air.cell, h = air.n[1] * air.cell, d = air.n[2] * air.cell;
    airCell_ = air.cell;
    side = max(real(0.006), sqrt(2 * (w + d) * h / (maxPatches * real(0.95))));
    high = int(h / side) + 1;
    for (int s = 0; s < 4; s++) { wide[s] = int((s < 2 ? d : w) / side) + 1; first[s] = all; all += wide[s] * high; }
    if (all > maxPatches) { all = 0; return; }
    for (auto& wet : film_) for (int p = 0; p < all; p++) wet[p] = 0;
    for (auto& s : warmth) for (real& t : s) t = air.around;
    wait = 0;
    number++;
  }
  real kg(int what = 0) const { real m = 0; for (int p = 0; p < all; p++) m += film_[what][p]; m *= side * side; for (int r = 0; r < runs; r++) if (run[r].what == what) m += run[r].kg; return m + owed[what]; }

  // Film lives by the hastened time of heat, drops run by ordinary time.
  void step(Air& air, Water& water, real dt, real pace) {
    if (!all || pace <= 0) return;
    wait += dt;
    const bool awake = air.awake;
    if (!awake && !any) return;
    if (wait < (awake ? real(0.1) : real(0.25)) && !(runs && wait >= real(0.05))) return;
    const real h = min(wait, real(0.3));
    wait = 0;
    settle(air, water, h, pace);
    if (any) flow(water, h);
    number++;
  }

 private:
  real wait = 0, owed[kinds] = {};
  Vec3 last[kinds];
  bool laid[kinds] = {};  // is there any of it on the glass
  void settle(Air& air, Water& water, real h, real pace) {
    any = false;
    const real area = air.cell * air.cell, volume = area * air.cell, dampest = Air::holds(air.around);
    for (int s = 0; s < 4; s++) {
      const int m = s < 2 ? air.n[2] : air.n[0];
      if (m > 64 || air.n[1] > 64) return;
      for (int j = 0; j < air.n[1]; j++) for (int i = 0; i < m; i++) {
        const int e = s < 2 ? air.at(s ? air.n[0] - 1 : 0, j, i) : air.at(i, j, s == 3 ? air.n[2] - 1 : 0);
        real& t = warmth[s][i + 64 * j];
        // patches of the wall beside this cell
        const int x0 = int(i * air.cell / side), x1 = min(int((i + 1) * air.cell / side), wide[s]), y0 = int(j * air.cell / side), y1 = min(int((j + 1) * air.cell / side), high);
        const int count = max((x1 - x0) * (y1 - y0), 1);
        const int here = water.liquids < kinds ? water.liquids : kinds;
        real there[kinds] = {}, sum = 0;
        for (int k = 0; k < here; k++) if (laid[k]) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) there[k] += film_[k][first[s] + x + wide[s] * y]; there[k] /= count; sum += there[k]; }
        auto each = [&](int k, auto&& f) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) f(film_[k][first[s] + x + wide[s] * y]); };
        real under;
        const Vec3 at = air.middle(s < 2 ? (s ? air.n[0] - 1 : 0) : i, j, s < 2 ? i : s == 3 ? air.n[2] - 1 : 0);
        if (water.fills(at, under)) {  // water stands here: no droplets, and glass is as warm as water
          t += (under - t) * min(200 * h * pace / holds, 1);
          for (int k = 0; k < here; k++) if (there[k] > 0) owed[k] += there[k] * count * side * side, last[k] = at, each(k, [](real& f) { f = 0; });
          continue;
        }
        const bool open = air.awake && !air.blocked(e);
        if (air.awake && !open && sum <= 0) continue;
        const real gas = open ? air.q[e][Air::Heat] : air.around;
        const real passes = real(1.4) * exp(log(abs(t - gas) + 1) / 3), mass = passes / (Air::dense / gas * Air::heatCapacity), was = t;
        const real warms = passes * (gas - t) * h;
        real joules = warms - real(10) * (t - air.around) * h;
        for (int k = 0; k < here; k++) {
          if (k && (!air.strange || air.liquid[k].molar <= 0) && there[k] <= 0) continue;
          const real vapour = open ? air.vapour(e, k) : k ? real(0) : air.damp;
          // the same law as on water (Lewis); mist that drifts along the wall settles too
          real gains = (vapour - air.bears(k, k ? was : min(was, 373))) * mass * h;  // kg/m2 in the time of air
          if (open) gains = min(gains, max(vapour - (k ? real(0) : dampest * real(0.1)), 0) * air.cell * real(0.3));
          const real settled = open ? min(air.mist(e, k) * mass * h, air.mist(e, k) * air.cell * real(0.3)) : real(0);
          if (gains < 0) gains = max(gains, -there[k] / pace);
          joules += gains * (k ? air.liquid[k].steam : Air::latent);
          if (open) air.vapour(e, k) -= gains / air.cell, air.mist(e, k) -= settled / air.cell;
          const real adds = (gains + settled) * pace;
          if (there[k] + adds <= real(1e-7)) { if (there[k] > 0) each(k, [](real& f) { f = 0; }); continue; }
          any = laid[k] = true;
          if (adds >= 0) each(k, [&](real& f) { f += adds; });
          else { const real left = max(1 + adds / there[k], 0); each(k, [&](real& f) { f *= left; }); }
        }
        t = clamp(t + joules * pace / holds, 200, 700);
        if (open) air.warm(e, -clamp(warms * area, -Air::dense * Air::heatCapacity * volume * real(0.3), Air::dense * Air::heatCapacity * volume * real(0.3)));
      }
    }
    any |= runs > 0;
  }
  static real chance(int p, int k) { unsigned v = unsigned(p) * 2654435761u + unsigned(k) * 40503u; v ^= v >> 15; v *= 2246822519u; v ^= v >> 13; return real(v & 65535) / 65536; }
  void flow(Water& water, real h) {
    const real patch = side * side;
    turn++;
    for (int k = 0; k < kinds && k < water.liquids; k++) {
      if (!laid[k]) continue;
      real* wet = film_[k];
      const real bears_ = water.liquid[k].clings();
      for (int s = 0; s < 4; s++) for (int y = high - 1; y >= 0 && runs < maxRuns; y--) for (int x = 0; x < wide[s] && runs < maxRuns; x++) {
        const int p = first[s] + x + wide[s] * y;
        if (wet[p] < bears_ * (real(0.8) + chance(p, turn / 64)) || colder(s, x, y, water.liquid[k].freezing)) continue;  // what has frozen does not run
        run[runs++] = {s, x + real(0.5), y + real(0.5), wet[p] * patch * real(0.9), k};
        wet[p] *= real(0.1);
      }
    }
    for (int r = 0; r < runs; r++) {
      Run& o = run[r];
      real* wet = film_[o.what];
      const real bears_ = water.liquid[o.what].clings();
      // weight against the thin wedge of water under the rim: speed goes as weight over width
      real way = min(real(0.05) * exp(log(o.kg / real(4e-6)) * real(0.6667)), real(0.5)) * h / side;
      while (way > 0 && o.y > 0) {
        const int x = int(clamp(o.x, 0, wide[o.wall] - 1)), y = o.y < high ? int(o.y) : high - 1;
        real& here = wet[first[o.wall] + x + wide[o.wall] * y];
        o.kg += here * patch * real(0.85);
        here *= real(0.15);
        const real go = min(way, 1);
        o.y -= go; way -= go;
        // it wavers towards the wetter side
        const real left = x > 0 ? wet[first[o.wall] + x - 1 + wide[o.wall] * y] : real(0), other = x + 1 < wide[o.wall] ? wet[first[o.wall] + x + 1 + wide[o.wall] * y] : real(0);
        o.x = clamp(o.x + (other - left) / (other + left + bears_) * real(0.25), 0, wide[o.wall] - real(0.01));
        if (o.kg < real(1.5e-6)) break;
      }
      real t;
      const Vec3 at = place(o);
      if (water.fills(at, t)) {  // it joins its like without a splash, and falls into another liquid as a drop
        if (water.kindAt(at) == o.what) water.join(at, o.kg, o.what); else owed[o.what] += o.kg, last[o.what] = at;
        run[r--] = run[--runs];
      } else if (o.y <= real(0.5)) { owed[o.what] += o.kg; last[o.what] = at; run[r--] = run[--runs]; }
    }
    // What has run down joins the water in portions that a drop can hold.
    for (int k = 0; k < kinds && k < water.liquids; k++) {
      owed[k] += water.spill[k];
      water.spill[k] = 0;
      const real one = water.volumeOfDrop() * Water::density * water.liquid[k].weight;
      if (owed[k] > one * real(0.1) && water.add(last[k], {}, max(real(300), water.liquid[k].freezing + 1), min(owed[k] / one, 1), k)) owed[k] -= min(owed[k], one);
    }
  }
  bool colder(int s, int x, int y, real t) const {
    const int i = int((x + real(0.5)) * side / airCell_), j = int((y + real(0.5)) * side / airCell_);
    return warmth[s][(i < 63 ? i : 63) + 64 * (j < 63 ? j : 63)] < t;
  }
  real airCell_ = 1;
  int turn = 0;
  Vec3 place(const Run& o) const {
    const real u = o.x * side, far = side;
    return o.wall == 0 ? Vec3{far, o.y * side, u} : o.wall == 1 ? Vec3{reach.x - far, o.y * side, u} : o.wall == 2 ? Vec3{u, o.y * side, far} : Vec3{u, o.y * side, reach.z - far};
  }

 public:
  Vec3 reach;  // size of the vessel
  // For drawing: how thick the droplets are on each patch, 255 at the greatest that glass bears, and of what substance they are, 0
  // for what is clear; the walls stand side by side.
  int across() const { return wide[0] + wide[1] + wide[2] + wide[3]; }
  unsigned char picture[maxPatches * 2];
  void draw(const Water& water) {
    const int row = across(), here = water.liquids < kinds ? water.liquids : kinds;
    for (int s = 0, from = 0; s < 4; from += wide[s++]) for (int y = 0; y < high; y++) for (int x = 0; x < wide[s]; x++) {
      const int p = first[s] + x + wide[s] * y;
      real sum = 0, most = 0;
      int of = 0;
      for (int k = 0; k < here; k++) if (laid[k]) { const real part = film_[k][p] / water.liquid[k].clings(); sum += part; if (part > most) most = part, of = k; }
      unsigned char* q = picture + 2 * (from + x + row * y);
      q[0] = (unsigned char)(sqrt(min(sum, 1)) * 250 + real(0.5));
      q[1] = (unsigned char)(water.liquid[of].clear ? 0 : water.liquid[of].stuff + 1);
    }
    for (int r = 0; r < runs; r++) {
      int from = 0;
      for (int s = 0; s < run[r].wall; s++) from += wide[s];
      unsigned char* q = picture + 2 * (from + int(clamp(run[r].x, 0, wide[run[r].wall] - 1)) + row * int(clamp(run[r].y, 0, high - 1)));
      q[0] = 255; q[1] = (unsigned char)(water.liquid[run[r].what].clear ? 0 : water.liquid[run[r].what].stuff + 1);
    }
  }
};

}  // namespace stiff
