// Air as a stream on a grid: it carries warmth, vapour, mist, soot, gas that can burn and the lack of oxygen. It is computed only
// while something stirs it. Stable steps after Stam (1999), sharper by MacCormack (Selle et al. 2008); hot gas is lighter and
// takes more room (low-Mach flow), pressure comes from the same multigrid as for water.
#pragma once
#include "poisson.hpp"
#include "water.hpp"

namespace stiff {

class Air {
 public:
  static constexpr int maxCells = 60000, maxFaces = 75000;
  static constexpr real heatCapacity = 1005, dense = real(353);  // density times temperature of air, kg K / m3
  static constexpr real latent = 2.26e6f, vapourGas = real(461.5);
  enum Kind { Heat, Vapour, Mist, Soot, Fuel, Spent, Tar, Kinds };  // K; the rest kg/m3; Spent: oxygen that is gone
  int n[3] = {0, 0, 0};
  real cell = real(0.03);
  // Eight numbers side by side: what is carried together is reckoned together.
  typedef real Eight __attribute__((vector_size(32)));
  union Load { Eight all; real v[8]; real& operator[](int k) { return v[k]; } real operator[](int k) const { return v[k]; } };
  Load q[maxCells];
  // Vapour and mist of the other liquids, two numbers for each; reckoned only while there are any.
  static constexpr int others = 4;
  Load more[maxCells];
  bool strange = false;
  Water::Liquid liquid[others + 1];
  real& vapour(int e, int what) { return what ? more[e][2 * what - 2] : q[e][Vapour]; }
  real& mist(int e, int what) { return what ? more[e][2 * what - 1] : q[e][Mist]; }
  // What air of this temperature can hold of a liquid's vapour, kg/m3.
  real bears(int what, real t) const { return what ? liquid[what].bears(t) : holds(t); }
  real u[3][maxFaces];
  real around = 293, damp = real(0.0086);  // the room: temperature and vapour, 50 % at 20 degrees
  bool awake = false;
  int number = 0;
  real taken = 0;  // kg of vapour and mist that have entered, for tests

  void close() { n[0] = n[1] = n[2] = 0; awake = false; wait = 0; }
  void open(Vec3 size) {
    // As with water: nothing of the scene before may live on, so all of it is made anew.
    const int pictures = number;
    char* byte = reinterpret_cast<char*>(this);
    for (decltype(sizeof(0)) i = 0; i < sizeof(Air); i++) byte[i] = 0;
    new (static_cast<void*>(this), Anew{}) Air;
    number = pictures;
    const real v = size.x * size.y * size.z;
    cell = max(real(0.024), exp(log(v / 26000) / 3));
    for (int a = 0; a < 3; a++) n[a] = int(size[a] / cell + real(0.5));
    n[0] = n[0] < 4 ? 4 : n[0]; n[1] = n[1] < 4 ? 4 : n[1]; n[2] = n[2] < 4 ? 4 : n[2];
    pressure.open(n);
    wait = 0;
    awake = false;
    number++;
    calm();
  }
  int at(int i, int j, int k) const { return i + n[0] * (j + n[1] * k); }
  int face(int i, int j, int k) const { return i + (n[0] + 1) * (j + (n[1] + 1) * k); }
  int cells() const { return n[0] * n[1] * n[2]; }
  Vec3 middle(int i, int j, int k) const { return Vec3{i + real(0.5), j + real(0.5), k + real(0.5)} * cell; }
  int cellOf(Vec3 x) const {
    const Vec3 p = x * (1 / cell);
    return at(int(clamp(p.x, 0, n[0] - real(0.5))), int(clamp(p.y, 0, n[1] - real(0.5))), int(clamp(p.z, 0, n[2] - real(0.5))));
  }
  // Vapour that air of this temperature can hold (Magnus), kg/m3.
  static real holds(real t) {
    const real c = clamp(t, 200, 480);
    return 611 * exp(real(17.27) * (c - real(273.15)) / (c - real(35.85))) / (vapourGas * c);
  }
  void calm() {
    const int all = cells(), faces = (n[0] + 1) * (n[1] + 1) * (n[2] + 1);
    for (int e = 0; e < all; e++) { q[e][Heat] = around; q[e][Vapour] = damp; q[e][Mist] = q[e][Soot] = q[e][Fuel] = q[e][Spent] = q[e][Tar] = swell[e] = flame[e] = 0; more[e].all = Eight{}; }
    strange = false; owes.all = Eight{};
    for (int a = 0; a < 3; a++) for (int f = 0; f < faces; f++) u[a][f] = 0;
    for (int e = 0; e < Poisson::maxCells; e++) pressure.answer[e] = 0;
  }

  // Gas that takes more room holds less in each cubic metre.
  void thin(int e, real k) { const real t = q[e][Heat]; q[e].all *= k; q[e][Heat] = t; if (strange) owes.all += more[e].all * (1 - k), more[e].all *= k; }
  Load owes;  // what expanding gas has pushed out of its cell; carrying gives it back to the neighbours, kg/m3 of one cell
  void turnTo(int e, real t) { thin(e, q[e][Heat] / t); q[e][Heat] = t; }
  // New gas comes in, its room a share of the cell's.
  void enter(int e, real share) { swell[e] += share; thin(e, 1 / (1 + share)); }
  // Joules given to the air of a cell: it grows warmer and takes more room.
  void warm(int e, real joules) {
    if (solid[e]) return;
    const real t = q[e][Heat], dt_ = joules * t / (dense * heatCapacity * cell * cell * cell), next = clamp(t + dt_, 200, 2600);
    swell[e] += (next - t) / t;
    turnTo(e, next);
  }
  // Hot gas takes the place of what was in a cell.
  void become(int e, real t) { if (t > q[e][Heat]) swell[e] += (t - q[e][Heat]) / t; turnTo(e, t); }
  // Steam comes in as hot as its liquid boils.
  void steam(Vec3 x, real kg, int what = 0) {
    if (what && liquid[what].molar <= 0) return;
    if (!awake) awake = true, calm();
    int e = cellOf(x);
    for (int up = 0; up < 4 && solid[e] && e + n[0] < cells(); up++) e += n[0];
    if (solid[e]) return;
    strange |= what > 0;
    if (what) { vapourInto(e, kg, what); return; }
    const real boil = what ? liquid[what].boiling : real(373), v = cell * cell * cell, room = kg / (bears(what, boil) * v), share = min(room, 1);  // it pushes away as much air as it needs room
    turnTo(e, q[e][Heat] + (boil - q[e][Heat]) * share);
    vapour(e, what) += kg / v;
    swell[e] += room;
    if (!what) taken += kg;
  }

  // New vapour of a liquid pushes away what was in the cell: there cannot be more of it than one atmosphere holds.
  void vapourInto(int e, real kg, int what) {
    const real v = cell * cell * cell, boil = liquid[what].boiling, pure = 101325 * liquid[what].molar / (real(8.314) * max(q[e][Heat], boil)), room = kg / (pure * v);
    turnTo(e, q[e][Heat] + max(boil - q[e][Heat], 0) * min(room, 1));
    enter(e, room);
    vapour(e, what) += kg / v;
  }

  // `fire(h)` is called between placing bodies and moving the air; while it is `busy`, air does not sleep.
  template <class W, class F>
  void step(World& w, W& water, real dt, real pace, bool busy, F&& fire) {
    if (!n[0]) return;
    around = water.airTemperature;
    damp = min(real(0.0086), holds(around) * real(0.5));
    wait += dt;
    for (int k = 1; k < water.liquids; k++) liquid[k] = water.liquid[k];
    for (int s = 0; s < water.puffs; s++) steam(water.puff[s].x, water.puff[s].kg / pace, water.puff[s].what);  // air lives by ordinary time, heat may run faster
    water.puffs = 0;
    if (wait < real(0.03)) return;
    const real h = min(wait, real(0.05));
    wait = 0;
    if (!awake) { if (!busy && (++look % 8 || !stirs(w, water))) return; awake = true; calm(); }
    stand(w, water);
    touch(w, water, h, pace);
    fire(h);
    condense(h);
    lift(w, h);
    share(w, water, h);
    press(w, h);
    thrust(w, h);
    carry(h);
    w.stream.on = true; w.stream.self = this; w.stream.cell = cell;
    w.stream.at = [](const void* a, Vec3 x) { return static_cast<const Air*>(a)->blows(x); };
    number++;
    if (++look % 15 == 0 && !busy && still() && !stirs(w, water)) awake = w.stream.on = false, number++;
  }
  template <class W>
  void step(World& w, W& water, real dt, real pace) { step(w, water, dt, pace, false, [](real) {}); }
  bool seen() const { return awake; }
  // Speed of air at a place of the vessel.
  Vec3 blows(Vec3 x) const { return x.y > n[1] * cell ? Vec3{} : Vec3{flow(0, x.x / cell, x.y / cell, x.z / cell), flow(1, x.x / cell, x.y / cell, x.z / cell), flow(2, x.x / cell, x.y / cell, x.z / cell)}; }

  short owner[maxCells];
  int held_[World::maxBodies];
  real flame[maxCells];  // share of a cell taken by flame
  // The temperature by which a cell shines: flame is much hotter than the mean, and light grows as the fourth power.
  real glows(int e) const {
    const real t = q[e][Heat];
    if (flame[e] < real(0.01) || t > 1600) return t;
    const real s = t * t * t * t;
    return sqrt(sqrt(s + (real(6.55e12) - s) * flame[e]));
  }

  // For drawing: how much mist and soot stop light per metre, warmth, and how much of the light comes through to each cell.
  unsigned char picture[maxCells * 4];
  static constexpr real mistStops = 150, sootStops = 8700, tarStops = 3500;  // m2/kg: droplets of 10 micrometres; soot (Mulholland and Croarkin 2000); droplets of tar of 0.4 micrometres
  void draw(Vec3 light, bool point) {
    static real kept[maxCells];
    for (int j = n[1] - 1; j >= 0; j--) for (int k = 0; k < n[2]; k++) for (int i = 0; i < n[0]; i++) {  // from the top down, along the ray to the light
      const int e = at(i, j, k);
      // A droplet turns light aside only a little (mean cosine 0.85) and takes none of it, so mist is dark no sooner than one with
      // 0.15 of its thickness; soot takes light away.
      real white = q[e][Mist] * mistStops + q[e][Tar] * tarStops;
      if (strange) for (int k = 1; k <= others; k++) if (more[e][2 * k - 1] > 0) white += more[e][2 * k - 1] * mistStops / liquid[k].weight;
      const real stops = white * real(0.15) + q[e][Soot] * sootStops;
      Vec3 d = point ? light - middle(i, j, k) : light;
      real before = 1, way = cell;
      if (d.y > real(0.05) && j + 1 < n[1]) {
        const real x = clamp(i + d.x / d.y, 0, n[0] - real(1.001)), z = clamp(k + d.z / d.y, 0, n[2] - real(1.001));
        const int a = int(x), c = int(z), o = at(a, j + 1, c);
        const real s = x - a, t = z - c;
        way = cell * length(d) / d.y;
        before = (kept[o] * (1 - s) + kept[o + 1] * s) * (1 - t) + (kept[o + n[0] * n[1]] * (1 - s) + kept[o + n[0] * n[1] + 1] * s) * t;
      }
      kept[e] = before * exp(-min(stops * way, 20));
      auto byte = [](real v) { return (unsigned char)(clamp(v, 0, 1) * 255 + real(0.5)); };
      picture[e * 4] = byte(1 - exp(-min(white * real(0.05), 20)));
      picture[e * 4 + 1] = byte(1 - exp(-min(q[e][Soot] * sootStops * real(0.05), 20)));
      picture[e * 4 + 2] = byte((glows(e) - 300) / 2200);
      picture[e * 4 + 3] = byte((before + kept[e]) / 2);
    }
  }
  real wetness(int what = 0) const { real m = 0; for (int e = 0; e < cells(); e++) if (!solid[e]) m += what ? more[e][2 * what - 2] + more[e][2 * what - 1] : q[e][Vapour] + q[e][Mist]; return m * cell * cell * cell; }
  real whirl() const { real m = 0; for (int e = 0; e < cells(); e++) if (!solid[e]) { int i = e % n[0], j = e / n[0] % n[1], k = e / n[0] / n[1]; m = max(m, abs(outflow(i, j, k) - wanted[e])); } return m; }  // worst imbalance, for tests
  // Below this a skin in the air of the room gathers dew (Magnus).
  real dewPoint() const { const real a = log(damp * real(461.5) * around / real(611.2)); return real(273.15) + real(243.1) * a / (real(17.62) - a); }
  bool blocked(int e) const { return solid[e] != 0; }
  real skinOf(int e) const { return skin[e]; }
  int whose(int e) const { return solid[e] == 1 ? owner[e] : -1; }  // the body in a cell
  bool within(Vec3 x) const { return x.x >= 0 && x.y >= 0 && x.z >= 0 && x.x < n[0] * cell && x.y < n[1] * cell && x.z < n[2] * cell; }
  void push(int a, int i, int j, int k, real v) { const int f = face(i, j, k); u[a][f] = v; u[a][f + (a == 0 ? 1 : a == 1 ? n[0] + 1 : (n[0] + 1) * (n[1] + 1))] = v; }
  // What a small surface sees around it, as the fourth power of a temperature: five rays through the cells to the nearest skin.
  real sees(Vec3 x, Vec3 normal) const {
    const Vec3 s = abs(normal.y) < real(0.8) ? Vec3{0, 1, 0} : Vec3{1, 0, 0}, a = cross(normal, s) * (1 / length(cross(normal, s))), b = cross(normal, a);
    const real room = around * around * around * around;
    real sum = 0;
    for (int k = 0; k < 5; k++) {
      const Vec3 d = k ? (normal + (k < 3 ? a : b) * (k & 1 ? real(1) : real(-1))) * real(0.7071) : normal;
      real got = room;
      for (int m = 1; m <= 8; m++) {
        const Vec3 y = x + d * (cell * m);
        if (y.x < 0 || y.y < 0 || y.z < 0 || y.x > n[0] * cell || y.y > n[1] * cell || y.z > n[2] * cell) break;
        const int e = cellOf(y);
        if (solid[e]) { const real t = skin[e]; got = t * t * t * t; break; }
      }
      sum += got;
    }
    return sum / 5;
  }
  // How fast air moves in a cell.
  real fast(int e) const {
    const int f = face(e % n[0], e / n[0] % n[1], e / n[0] / n[1]);
    const Vec3 v = {u[0][f] + u[0][f + 1], u[1][f] + u[1][f + n[0] + 1], u[2][f] + u[2][f + (n[0] + 1) * (n[1] + 1)]};
    return length(v) / 2;
  }

 private:
  Poisson pressure;
  real swell[maxCells], wanted[maxCells], fresh[3][maxFaces];
  Load next_[maxCells], back_[maxCells], nextMore_[maxCells], backMore_[maxCells];
  unsigned char solid[maxCells];
  real skin[maxCells];  // temperature of what stands in a cell
  real wait = 0;
  int look = 0;

  // Is anything hot enough to move the air?
  template <class W>
  bool stirs(const World& w, const W& water) const {
    if (w.wind.on) return true;
    for (int i = 0; i < w.bodies; i++) if (w.body[i].alive && !w.body[i].ball && w.body[i].temperature > around + 60) return true;
    for (int i = 0; i < w.bodies; i++) if (w.body[i].alive && w.body[i].ball && w.body[i].radius > real(0.02) && w.body[i].temperature > around + 60) return true;
    for (int i = 0; i < water.count; i += 7) if (water.drop[i].temperature > around + 25) return true;
    return false;
  }
  bool still() const {
    if (strange) for (int e = 0; e < cells(); e++) if (!solid[e]) for (int k = 1; k <= others; k++) if (more[e][2 * k - 2] + more[e][2 * k - 1] > real(1e-3)) return false;
    for (int e = 0; e < cells(); e++) if (!solid[e] && (abs(q[e][Heat] - around) > 6 || q[e][Mist] * mistStops > real(0.05) || q[e][Soot] * sootStops > real(0.05) || q[e][Tar] * tarStops > real(0.05) || q[e][Fuel] > real(1e-3))) return false;
    return true;
  }

  // Bodies and water on the grid.
  template <class W>
  void stand(World& w, const W& water) {
    const int all = cells();
    for (int e = 0; e < all; e++) solid[e] = 0;
    auto box = [&](Vec3 x, real r, auto&& f) {
      int lo[3], hi[3];
      for (int a = 0; a < 3; a++) { lo[a] = int(clamp((x[a] - r) / cell - 1, 0, real(n[a]))); hi[a] = int(clamp((x[a] + r) / cell + 1, 0, real(n[a] - 1))); }
      for (int k = lo[2]; k <= hi[2]; k++) for (int j = lo[1]; j <= hi[1]; j++) for (int i = lo[0]; i <= hi[0]; i++) f(at(i, j, k), middle(i, j, k));
    };
    for (int b = 0; b < w.bodies; b++) {
      const Body& o = w.body[b];
      if (!o.alive || (o.ball && o.radius < cell * real(0.6))) continue;
      if (o.ball) { box(o.x, o.radius, [&](int e, Vec3 x) { const Vec3 d = x - o.x; if (dot(d, d) < o.radius * o.radius) solid[e] = 1, skin[e] = o.temperature, owner[e] = short(b); }); continue; }
      const Mat3 r = o.q.matrix();
      if (o.lump >= 0) { const Lump& l = w.frozen.lump[o.lump]; box(o.x, o.radius, [&](int e, Vec3 x) { if (w.frozen.full(l, back(r, x - o.x)) > real(0.5)) solid[e] = 1, skin[e] = o.stuff == water.ice ? real(273) : o.temperature, owner[e] = short(b); }); continue; }
      for (int p = o.piece; p >= 0; p = w.piece[p].next) {
        const Piece& s = w.piece[p];
        box(o.x + r * s.centre, s.radius, [&](int e, Vec3 x) {
          const Vec3 y = back(r, x - o.x);
          real deep = 1e30f;
          float warmth = o.temperature;
          const bool burns = w.stuff[o.stuff].burns > 0;
          for (int f = 0; f < s.shape.faces; f++) {
            const Face& a = s.shape.face[f];
            const real d = a.distance - dot(a.normal, y);
            if (d < 0) return;
            if (burns && a.neighbour < 0 && d < deep) deep = d, warmth = a.skin;
          }
          solid[e] = 1; skin[e] = warmth; owner[e] = short(b);
        });
      }
    }
    for (int b = 0; b < w.bodies; b++) held_[b] = 0;
    for (int e = 0; e < all; e++) if (solid[e] == 1 && owner[e] >= 0) held_[owner[e]]++;
    for (int b = 0; b < w.bodies; b++) {
      const real room = held_[b] * cell * cell * cell;
      const bool large = held_[b] >= 8 && w.body[b].alive && abs(room - w.volumeOf(b)) < real(0.4) * room;
      w.stream.seen[b] = held_[b] ? large ? 2 : 1 : 0;
    }
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k);
      if (solid[e]) continue;
      const Vec3 x = middle(i, j, k);
      if (w.dune.here() && x.y < w.dune.at(x.x, x.z)) { solid[e] = 1; skin[e] = around; owner[e] = -1; continue; }
      real t;
      if (water.fills(x, t)) solid[e] = (unsigned char)(2 + water.kindAt(x)), skin[e] = t;  // two and the number of the liquid
    }
    for (int e = 0; e < all; e++) if (solid[e]) { q[e][Heat] = around; q[e][Vapour] = damp; q[e][Mist] = q[e][Soot] = q[e][Fuel] = q[e][Spent] = q[e][Tar] = swell[e] = flame[e] = 0; more[e].all = Eight{}; }
  }
  // Air by the skin of a body or of water takes its warmth; from water it also takes vapour, by the same law (Lewis): what carries
  // heat h carries vapour h / (density heatCapacity).
  template <class W>
  void touch(const World& w, W& water, real h, real pace) {
    const int go[3] = {1, n[0], n[0] * n[1]};
    const real area = cell * cell;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), p[3] = {i, j, k};
      if (solid[e]) continue;
      for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
        if (p[a] + d < 0 || p[a] + d >= n[a]) continue;
        const int o = e + d * go[a];
        if (!solid[o]) continue;
        const real apart = skin[o] - q[e][Heat];
        // free convection: h grows as the cube root of the difference, 10 at 400 degrees (McAdams 1954)
        const real passes = real(1.4) * exp(log(abs(apart) + 1) / 3), capacity = dense / q[e][Heat] * heatCapacity * area * cell;
        warm(e, apart * min(passes * area * h, capacity * real(0.3)));
        if (solid[o] >= 2) {
          const int what = solid[o] - 2;
          if (what && liquid[what].molar <= 0) continue;
          // where vapour is thicker than liquid of this temperature bears, it settles on the liquid
          const real boil = what ? liquid[what].boiling : real(373);
          real more = (bears(what, min(skin[o], boil)) - vapour(e, what)) * passes / (dense / q[e][Heat] * heatCapacity) * area * h;
          more = max(more, -vapour(e, what) * area * cell * real(0.3));
          if (what && !strange) { if (more * pace < real(1e-9)) continue; strange = true; }
          if (what && more > 0) enter(e, more / (area * cell) * real(8.314) * q[e][Heat] / (101325 * liquid[what].molar));
          vapour(e, what) += more / (area * cell);
          if (!what) taken += more;
          if (!what) swell[e] += max(more, 0) / (bears(what, boil) * area * cell);
          water.lose(middle(i, j, k) + Vec3{a == 0 ? d * cell : 0, a == 1 ? d * cell : 0, a == 2 ? d * cell : 0}, more * pace, what);
        }
      }
    }
    (void)w;
  }
  // Vapour above what the air can hold becomes mist and warms it; mist in dry air goes back.
  void condense(real) {
    if (strange) for (int k = 1; k <= others; k++) if (liquid[k].molar > 0) for (int e = 0; e < cells(); e++) {
      if (solid[e]) continue;
      real &gas = more[e][2 * k - 2], &drops = more[e][2 * k - 1];
      if (gas <= 0 && drops <= 0) continue;
      const real t = q[e][Heat], can = liquid[k].bears(t), over = gas - can;
      if ((over <= 0 && drops <= 0) || (over > 0 && t >= liquid[k].boiling)) continue;
      const real warms = liquid[k].steam * t / (dense * heatCapacity), slope = t < liquid[k].boiling ? can * liquid[k].steam * liquid[k].molar / (real(8.314) * t * t) : real(0);
      const real moved = max(min(over / (1 + warms * slope), (liquid[k].boiling - t) / warms), -drops);
      gas -= moved; drops += moved;
      turnTo(e, clamp(t + moved * warms, 200, 2600)); swell[e] += moved * warms / t;
    }
    for (int e = 0; e < cells(); e++) {
      if (solid[e]) continue;
      const real t = q[e][Heat], can = holds(t), over = q[e][Vapour] - can;
      if (over <= 0 && q[e][Mist] <= 0) continue;
      const real warms = latent * t / (dense * heatCapacity), slope = can * real(17.27) * real(237.3) / ((t - real(35.85)) * (t - real(35.85)));
      const real moved = max(over / (1 + warms * slope), -q[e][Mist]);
      q[e][Vapour] -= moved; q[e][Mist] += moved;
      turnTo(e, t + moved * warms); swell[e] += moved * warms / t;
    }
  }
  real heavy(int e) const {
    real sum = dense / q[e][Heat] - real(0.61) * (q[e][Vapour] - damp) + q[e][Mist] + q[e][Soot] + q[e][Tar];
    if (strange) for (int k = 1; k <= others; k++) if (liquid[k].molar > 0) sum += more[e][2 * k - 2] * (1 - real(0.029) / liquid[k].molar) + more[e][2 * k - 1];
    return sum;
  }
  // The fan fills a short stretch in front of it with moving air. If it stands behind the glass, it blows from the glass on.
  struct Fan { bool on = false; Vec3 from, along; real speed = 0, radius = 0, deep = 0; } fan_;
  bool fanned(Vec3 x) const {
    const Vec3 d = x - fan_.from;
    const real far = dot(d, fan_.along);
    if (far < -cell || far > fan_.deep) return false;
    const Vec3 off = d - fan_.along * far;
    return dot(off, off) < fan_.radius * fan_.radius;
  }
  void fan(const World& w) {
    const World::Wind& o = w.wind;
    fan_.on = o.on;
    if (!o.on) return;
    real in = 0;
    for (int a = 0; a < 3; a++) if (abs(o.along[a]) > real(1e-4) && a != 1) {
      const real t0 = -o.at[a] / o.along[a], t1 = (w.size[a] - o.at[a]) / o.along[a];
      in = max(in, min(t0, t1));
    }
    if (o.at.y > n[1] * cell && o.along.y < 0) in = max(in, (n[1] * cell - o.at.y) / o.along.y);
    fan_ = {true, o.at + o.along * in, o.along, o.speed, max(o.radius, cell), max(cell * 2, o.radius / 2)};
    for (int a = 0; a < 3; a++) for (int k = 0; k < n[2] + (a == 2); k++) for (int j = 0; j < n[1] + (a == 1); j++) for (int i = 0; i < n[0] + (a == 0); i++) {
      Vec3 x = middle(i, j, k);
      x[a] -= cell / 2;
      if (fanned(x)) u[a][face(i, j, k)] = o.along[a] * o.speed;
    }
  }
  // What is finer than cells is met by drag, and air gets the same push back: each small body and each drop in flight.
  template <class W>
  void share(const World& w, const W& water, real h) {
    fan(w);
    const real room = cell * cell * cell;
    auto pull = [&](Vec3 x, Vec3 v, real area) {
      if (!within(x)) return;
      const int e = cellOf(x);
      if (solid[e]) return;
      const Vec3 d = v - blows(x);
      const real fast = length(d);
      if (fast < real(0.3)) return;
      const real part = min(real(0.5) * area * fast * h / room, real(0.5)) / 2;
      const int f = face(e % n[0], e / n[0] % n[1], e / n[0] / n[1]), go[3] = {1, n[0] + 1, (n[0] + 1) * (n[1] + 1)};
      for (int a = 0; a < 3; a++) u[a][f] += d[a] * part, u[a][f + go[a]] += d[a] * part;
    };
    for (int i = 0; i < w.bodies; i++) {
      const Body& b = w.body[i];
      if (b.alive && !b.fixed && !w.stream.seen[i]) pull(b.x, b.v, (b.ball ? real(0.47) : real(1)) * real(3.1416) * b.radius * b.radius);
    }
    if (water.n[0]) { const real r = water.cell * real(0.31); for (int k = 0; k < water.count; k++) if (water.crowdAt(water.drop[k].x) < real(0.5)) pull(water.drop[k].x, water.drop[k].v, real(0.47) * real(3.1416) * r * r * water.drop[k].share); }
  }
  // Pressure of air on the bodies that stand in it.
  void thrust(World& w, real h) {
    for (int i = 0; i < w.bodies; i++) w.stream.force[i] = w.stream.torque[i] = {};
    const int go[3] = {1, n[0], n[0] * n[1]};
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), p[3] = {i, j, k};
      if (solid[e]) continue;
      const real pa = pressure.answer[pressure.at(i, j, k)] * dense / q[e][Heat] * cell / h;
      for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
        if (p[a] + d < 0 || p[a] + d >= n[a]) continue;
        const int o = e + d * go[a];
        if (solid[o] != 1 || owner[o] < 0) continue;
        Vec3 f, x = middle(i, j, k);
        x[a] += d * cell / 2;
        // Where a stream meets the side it stops within the last cell, and its speed turns into pressure (Bernoulli): the cell itself
        // is too coarse to show that.
        const Body& b = w.body[owner[o]];
        const int f0 = face(i, j, k), far = d > 0 ? f0 : f0 + (a == 0 ? 1 : a == 1 ? n[0] + 1 : (n[0] + 1) * (n[1] + 1));
        const real meets = max((u[a][far] - b.at(x - b.x)[a]) * d, 0);
        f[a] = d * (pa + dense / q[e][Heat] * meets * meets / 2) * cell * cell;  // towards the body
        w.stream.force[owner[o]] += f;
        w.stream.torque[owner[o]] += cross(x - w.body[owner[o]].x, f);
      }
    }
  }
  void lift(const World& w, real h) {
    const Vec3 g = w.gravity.at(w.size * real(0.5));
    const real room = dense / around;
    const int go[3] = {1, n[0], n[0] * n[1]};
    for (int a = 0; a < 3; a++) for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int p[3] = {i, j, k}, e = at(i, j, k), f = face(i, j, k);
      if (!p[a] || solid[e] || solid[e - go[a]]) continue;
      const real own = (heavy(e) + heavy(e - go[a])) / 2;
      u[a][f] += g[a] * (1 - room / max(own, real(0.15))) * h;
    }
  }
  real outflow(int i, int j, int k) const {
    const int f = face(i, j, k);
    return u[0][f + 1] - u[0][f] + u[1][f + n[0] + 1] - u[1][f] + u[2][f + (n[0] + 1) * (n[1] + 1)] - u[2][f];
  }
  Vec3 x_(int i, int j, int k, int a) const { Vec3 x = middle(i, j, k); x[a] -= cell / 2; return x; }
  // Where air that is now at x (in cells) was a step ago. Fast air crosses many cells, so its way is followed bit by bit; if it leads
  // into the fan, air has come from there.
  bool trace(Vec3& x, Vec3 v, real d) const {
    const int parts = int(clamp(length(v) * d / 2 + 1, 1, 16));
    const real bit = d / parts;
    for (int m = 0; m < parts; m++) {
      if (m) v = {flow(0, x.x, x.y, x.z), flow(1, x.x, x.y, x.z), flow(2, x.x, x.y, x.z)};
      const Vec3 y = x - v * bit;
      if (fan_.on && fanned(y * cell)) return true;
      if (y.x < 0 || y.z < 0 || y.y < 0 || y.x > n[0] || y.z > n[2] || y.y > n[1] || solid[cellOf(y * cell)] == 1) break;  // no farther than a wall
      x = y;
    }
    return false;
  }
  void press(const World& w, real h) {
    const int go[3] = {1, n[0], n[0] * n[1]}, over[3] = {1, n[0] + 1, (n[0] + 1) * (n[1] + 1)};
    // Walls and bodies let nothing through.
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), p[3] = {i, j, k}, f = face(i, j, k);
      for (int a = 0; a < 3; a++) {
        if (!p[a]) { u[a][f] = fan_.on && !solid[e] ? u[a][f] * real(fanned(x_(i, j, k, a))) : real(0); }
        else if (solid[e] || solid[e - go[a]]) {  // beside a body air moves as its side does: a body drives air before it
          const int s = solid[e] ? e : e - go[a];
          u[a][f] = 0;
          if (solid[s] == 1 && owner[s] >= 0 && (!solid[e] || !solid[e - go[a]])) {
            const Body& b = w.body[owner[s]];
            Vec3 x = middle(i, j, k);
            x[a] -= cell / 2;
            u[a][f] = b.asleep() || b.fixed ? real(0) : b.at(x - b.x)[a];
          }
        }
        if (p[a] + 1 == n[a] && (a != 1 || solid[e])) u[a][f + over[a]] = 0;
      }
    }
    pressure.clear();
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), c = pressure.at(i, j, k), p[3] = {i, j, k};
      wanted[e] = 0;
      if (solid[e]) { swell[e] = 0; continue; }
      pressure.live[c] = 1;
      for (int a = 0; a < 3; a++) if (p[a] && !solid[e - go[a]]) pressure.side[a][c] = 1;
      // The vessel is open at the top. Elsewhere air gives a little, as real air does: in a pocket shut on all sides pressure had
      // nowhere to go and grew without end.
      pressure.leak[c] = j + 1 == n[1] ? real(1) : real(1e-3);
      wanted[e] = min(swell[e], real(0.8)) * cell / h;
      swell[e] = 0;
      pressure.given[c] = fan_.on && fanned(middle(i, j, k)) ? real(0) : wanted[e] - outflow(i, j, k);  // the fan lets air in out of nowhere
    }
    pressure.solve(real(0.01), 6);
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), c = pressure.at(i, j, k), p[3] = {i, j, k}, f = face(i, j, k), far[3] = {1, pressure.at(0, 1, 0) - pressure.at(0, 0, 0), pressure.at(0, 0, 1) - pressure.at(0, 0, 0)};
      if (solid[e]) continue;
      for (int a = 0; a < 3; a++) if (p[a] && !solid[e - go[a]]) u[a][f] -= pressure.answer[c] - pressure.answer[c - far[a]];
      if (j + 1 == n[1]) u[1][f + over[1]] += pressure.answer[c];
    }
  }
  // Speed at a place given in cells.
  real flow(int a, real x, real y, real z) const {
    real p[3] = {x - real(0.5), y - real(0.5), z - real(0.5)};
    p[a] += real(0.5);
    int c[3];
    for (int b = 0; b < 3; b++) { p[b] = clamp(p[b], 0, real(b == a ? n[b] : n[b] - 1) - real(0.001)); c[b] = int(p[b]); p[b] -= c[b]; }
    const int f = face(c[0], c[1], c[2]), y1 = n[0] + 1, z1 = y1 * (n[1] + 1);
    const real* v = u[a];
    return ((v[f] * (1 - p[0]) + v[f + 1] * p[0]) * (1 - p[1]) + (v[f + y1] * (1 - p[0]) + v[f + y1 + 1] * p[0]) * p[1]) * (1 - p[2]) +
           ((v[f + z1] * (1 - p[0]) + v[f + z1 + 1] * p[0]) * (1 - p[1]) + (v[f + z1 + y1] * (1 - p[0]) + v[f + z1 + y1 + 1] * p[0]) * p[1]) * p[2];
  }
  static Eight least(Eight a, Eight b) { return a < b ? a : b; }
  static Eight most(Eight a, Eight b) { return a > b ? a : b; }
  // All that air carries, at a place given in cells; bodies hold nothing, above the brim is the room.
  template <bool Bounds>
  bool sample(const Load* from, real x, real y, real z, Eight& out, Eight& lo, Eight& hi, bool others_ = false) const {
    if (y > n[1]) { out = lo = hi = others_ ? Eight{} : room_.all; return true; }
    x = clamp(x - real(0.5), 0, n[0] - real(1.001)); y = clamp(y - real(0.5), 0, n[1] - real(1.001)); z = clamp(z - real(0.5), 0, n[2] - real(1.001));
    const int i = int(x), j = int(y), k = int(z), e = at(i, j, k);
    const real s = x - i, t = y - j, r = z - k;
    const int near[8] = {e, e + 1, e + n[0], e + n[0] + 1, e + n[0] * n[1], e + n[0] * n[1] + 1, e + n[0] * n[1] + n[0], e + n[0] * n[1] + n[0] + 1};
    const real part[8] = {(1 - s) * (1 - t) * (1 - r), s * (1 - t) * (1 - r), (1 - s) * t * (1 - r), s * t * (1 - r), (1 - s) * (1 - t) * r, s * (1 - t) * r, (1 - s) * t * r, s * t * r};
    real all = 0;
    out = Eight{};
    bool first = true;
    for (int m = 0; m < 8; m++) {
      const int o = near[m];
      if (solid[o]) continue;
      all += part[m];
      const Eight v = from[o].all;
      out += v * part[m];
      if (Bounds) { if (first) lo = hi = v, first = false; else lo = least(lo, v), hi = most(hi, v); }
    }
    if (all < real(0.02)) return false;
    out = out * (1 / all);
    return true;
  }
  Load room_;
  // Sums over all cells; for heat it is what is above the room, as 1 - around / T.
  Eight held() const {
    Load sum;
    sum.all = Eight{};
    real warm_ = 0;
    for (int e = 0; e < cells(); e++) if (!solid[e]) sum.all += q[e].all, warm_ += max(1 - around / q[e][Heat], 0);
    sum[Heat] = warm_;
    return sum.all;
  }
  Eight heldMore() const { Eight sum = Eight{}; for (int e = 0; e < cells(); e++) if (!solid[e]) sum += more[e].all; return sum; }
  Eight leavesMore(real d) const {
    Eight sum = Eight{};
    for (int k = 0; k < n[2]; k++) for (int i = 0; i < n[0]; i++) {
      real far = u[1][face(i, n[1], k)] * d;
      for (int j = n[1] - 1; j >= 0 && far > 0; j--, far -= 1) { const int e = at(i, j, k); if (solid[e]) break; sum += more[e].all * min(far, 1); }
    }
    return sum;
  }
  // What goes out over the brim in a step of h = d cells per m/s.
  Eight leaves(real d) const {
    Load sum;
    sum.all = Eight{};
    real warm_ = 0;
    for (int k = 0; k < n[2]; k++) for (int i = 0; i < n[0]; i++) {
      real far = u[1][face(i, n[1], k)] * d;
      for (int j = n[1] - 1; j >= 0 && far > 0; j--, far -= 1) {
        const int e = at(i, j, k);
        if (solid[e]) break;
        const real part = min(far, 1);
        sum.all += q[e].all * part; warm_ += max(1 - around / q[e][Heat], 0) * part;
      }
    }
    sum[Heat] = warm_;
    return sum.all;
  }
  real went(int a, Vec3 x, Vec3 v, real d) const {
    if (dot(v, v) * d * d < real(2.25)) {
      const Vec3 y = x - v * d;
      return fan_.on && fanned(y * cell) ? fan_.along[a] * fan_.speed : flow(a, y.x, y.y, y.z);
    }
    return trace(x, v, d) ? fan_.along[a] * fan_.speed : flow(a, x.x, x.y, x.z);
  }
  void carry(real h) {
    const real d = h / cell;
    const int y1 = n[0] + 1, z1 = y1 * (n[1] + 1), go[3] = {1, y1, z1};
    room_.all = Eight{};
    const Eight before = held() - leaves(d);
    Load otherBefore;
    otherBefore.all = strange ? heldMore() + owes.all - leavesMore(d) : Eight{};
    room_[Heat] = around; room_[Vapour] = damp * around;
    // Shares of mass travel, not kilograms in a cubic metre: hot and cold gas mix without making matter out of nothing.
    for (int e = 0; e < cells(); e++) { const real t = q[e][Heat]; q[e].all *= t; q[e][Heat] = t; if (strange) more[e].all *= t; }
    // speeds: along the face its own, across it the mean of the four nearest
    for (int a = 0; a < 3; a++) for (int k = 0; k < n[2] + (a == 2); k++) for (int j = 0; j < n[1] + (a == 1); j++) for (int i = 0; i < n[0] + (a == 0); i++) {
      const int p[3] = {i, j, k}, f = face(i, j, k);
      real v[3], x[3] = {i + real(0.5), j + real(0.5), k + real(0.5)};
      x[a] -= real(0.5);
      v[a] = u[a][f];
      for (int b = 0; b < 3; b++) if (b != a) {
        const int before = p[a] ? go[a] : 0, here = p[a] < n[a] ? 0 : go[a];  // both cells beside the face
        v[b] = (u[b][f - here] + u[b][f - here + go[b]] + u[b][f - before] + u[b][f - before + go[b]]) / 4;
      }
      fresh[a][f] = v[0] == 0 && v[1] == 0 && v[2] == 0 ? real(0) : went(a, {x[0], x[1], x[2]}, {v[0], v[1], v[2]}, d);
    }
    // what is carried: there and back shows the error of one way, half of it is taken off
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const int e = at(i, j, k), f = face(i, j, k);
      if (solid[e]) { if (!pass) next_[e].all = q[e].all, nextMore_[e].all = Eight{}; else back_[e].all = q[e].all, backMore_[e].all = Eight{}; continue; }
      const real x = i + real(0.5), y = j + real(0.5), z = k + real(0.5);
      const real p = (u[0][f] + u[0][f + 1]) / 2 * d, q_ = (u[1][f] + u[1][f + y1]) / 2 * d, r = (u[2][f] + u[2][f + z1]) / 2 * d;
      Eight v, lo, hi;
      if (strange) {
        Eight a;
        if (!pass) nextMore_[e].all = sample<false>(more, x - p, y - q_, z - r, v, lo, hi, true) ? v : more[e].all;
        else if (sample<false>(nextMore_, x + p, y + q_, z + r, v, lo, hi, true) && sample<true>(more, x - p, y - q_, z - r, a, lo, hi, true)) backMore_[e].all = least(most(nextMore_[e].all + (more[e].all - v) * real(0.5), lo), hi);
        else backMore_[e].all = nextMore_[e].all;
      }
      if (!pass) { next_[e].all = sample<false>(q, x - p, y - q_, z - r, v, lo, hi) ? v : q[e].all; continue; }
      Eight first;
      if (sample<false>(next_, x + p, y + q_, z + r, v, lo, hi) && sample<true>(q, x - p, y - q_, z - r, first, lo, hi)) back_[e].all = least(most(next_[e].all + (q[e].all - v) * real(0.5), lo), hi);
      else back_[e].all = next_[e].all;
    }
    for (int e = 0; e < cells(); e++) { const real t = back_[e][Heat]; q[e].all = back_[e].all * (1 / t); q[e][Heat] = t; if (strange) more[e].all = backMore_[e].all * (1 / t); }
    // Carrying by looking back does not count kilograms: near a wall one cell may be taken by several. What has appeared or been
    // lost this way is taken off everywhere in the same share.
    Load was, is;
    was.all = before; is.all = held();
    real k_[Kinds];
    for (int a = 0; a < Kinds; a++) k_[a] = a == Vapour || is[a] <= real(1e-6) ? real(1) : clamp(was[a] / is[a], real(0.7), real(1.1));
    if (strange) {
      Load now, part;
      now.all = heldMore(); part.all = Eight{};
      for (int a = 0; a < 2 * others; a++) part[a] = now[a] <= real(1e-7) ? real(1) : clamp(otherBefore[a] / now[a], real(0.7), real(1.2)), owes[a] = max(otherBefore[a], 0) - now[a] * part[a];
      for (int e = 0; e < cells(); e++) if (!solid[e]) more[e].all *= part.all;
    }
    Load all_;
    all_.all = Eight{};
    for (int a = 0; a < Kinds; a++) all_[a] = k_[a];
    for (int e = 0; e < cells(); e++) if (!solid[e]) {
      const real t = q[e][Heat], over = 1 - around / t;
      q[e].all *= all_.all;
      q[e][Heat] = t;
      if (over > real(0.01)) { const real next = around / (1 - min(over * k_[Heat], real(0.88))); turnTo(e, next); }
    }
    for (int a = 0; a < 3; a++) for (int f = 0; f < (n[0] + 1) * (n[1] + 1) * (n[2] + 1); f++) u[a][f] = fresh[a][f];
  }
};

}  // namespace stiff
