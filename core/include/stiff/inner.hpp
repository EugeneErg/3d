// Warmth inside a body. A body has one temperature, the mean of it; when it is heated or cooled in one place, that place differs
// from the rest until conduction evens it out. Such a body gets a block of 8 x 8 x 8 cells with what each differs from the mean by.
// Only bodies that need it have one, and give it back when they are even again. The same cells tell where on the skin water lies.
#pragma once
#include "polyhedron.hpp"

namespace stiff {

class Inner {
 public:
  static constexpr int side = 8, cells = side * side * side, most = 48;
  struct Field {
    int body = -1, calm = 0;
    Vec3 low, step;       // the corner of the block and the size of a cell, in the frame of the body
    real volume = 0;
    real mean = 0;        // to be taken from every cell
    real off[cells];      // K above the mean
    real part[cells];     // share of a cell that the body fills
    real area[cells];     // m2 of skin in it
    real film[cells];     // kg of water on that skin
    Vec3 skin[cells], out[cells];  // the middle of that skin and where it looks
  } field[most];

  void close() { for (Field& f : field) f.body = -1; }

  // A body is even unless told otherwise; matter that burns has skins of its own, and thin or loose things have no depth.
  template <class W>
  static bool fits(const W& w, int i) {
    const auto& b = w.body[i];
    return b.alive && b.lump < 0 && b.rod < 0 && b.sheet < 0 && b.mantle < 0 && !b.angular && b.radius > real(0.025) && w.stuff[b.stuff].burns <= 0 && w.stuff[b.stuff].conductivity > 0;
  }
  template <class W>
  static real holds(const W& w, int i) { const auto& b = w.body[i]; return max(w.volumeOf(i) * w.stuff[b.stuff].density * b.left * w.stuff[b.stuff].heatCapacity, real(1e-6)); }

  // Temperature of a body at a place of the world.
  template <class W>
  real at(const W& w, int i, Vec3 x) const {
    const auto& b = w.body[i];
    if (b.inner < 0) return b.temperature;
    const Field& f = field[b.inner];
    real part[8], sum;
    int near[8];
    corners(f, back(b.q.matrix(), x - b.x), near, part, sum);
    real t = 0;
    for (int m = 0; m < 8; m++) t += f.off[near[m]] * part[m];
    return max(b.temperature + t / sum - f.mean, 1);
  }
  // From a place on the skin to the middle of the outermost cells, m2 K / W.
  template <class W>
  real depth(const W& w, int i) const { const Field& f = field[w.body[i].inner]; return min(f.step.x, min(f.step.y, f.step.z)) / 2 / w.stuff[w.body[i].stuff].conductivity; }

  // Warmth has come in at a place. The mean is changed by whoever calls: here is only what sets the place apart.
  template <class W>
  void heat(W& w, int i, Vec3 x, real joules) {
    auto& b = w.body[i];
    if (joules == 0) return;
    const real own = joules / holds(w, i);
    if (b.inner < 0) {
      if (abs(own) < real(2e-5) || !fits(w, i) || !open(w, i)) return;
    }
    Field& f = field[b.inner];
    real part[8], sum;
    int near[8];
    corners(f, back(b.q.matrix(), x - b.x), near, part, sum);
    const real one = own * whole(f) / sum;
    for (int m = 0; m < 8; m++) if (part[m] > 0) f.off[near[m]] += one * part[m] / f.part[near[m]];
    f.mean += own;
  }
  // Water has come to a place of the skin.
  template <class W>
  void wet(const W& w, int i, Vec3 x, real kg) {
    const auto& b = w.body[i];
    if (b.inner < 0) return;
    Field& f = field[b.inner];
    const Vec3 y = back(b.q.matrix(), x - b.x);
    int best = -1;
    real least = 1e30f;
    for (int e = 0; e < cells; e++) if (f.area[e] > 0) { const Vec3 d = f.skin[e] - y; const real far = dot(d, d); if (far < least) least = far, best = e; }
    if (best >= 0) f.film[best] += kg;
  }

  template <class W>
  void step(W& w, real dt) {
    for (int s = 0; s < most; s++) {
      Field& f = field[s];
      if (f.body < 0) continue;
      auto& b = w.body[f.body];
      if (!b.alive || b.inner != s) { f.body = -1; continue; }
      if (!fits(w, f.body)) { leave(w, s); continue; }
      if (abs(w.volumeOf(f.body) - f.volume) > real(0.01) * f.volume) shape(w, f);
      conduct(f, w.stuff[b.stuff].conductivity / (w.stuff[b.stuff].density * w.stuff[b.stuff].heatCapacity) * dt);
      real apart = 0, thick = 0, thin = 1e30f;
      for (int e = 0; e < cells; e++) {
        if (f.part[e] > 0) apart = max(apart, abs(f.off[e]));
        if (f.area[e] > 0) thick = max(thick, f.film[e] / f.area[e]), thin = min(thin, f.film[e] / f.area[e]);
      }
      f.calm = apart < real(0.3) && thick - thin < real(0.02) ? f.calm + 1 : 0;
      if (f.calm > 60) leave(w, s);
    }
  }

  // For drawing: temperature and water (as a share, see `shown`) of every cell; those outside take after their neighbours.
  template <class W>
  void draw(const W& w, int s, real* to, real wets, real frosts) const {
    const Field& f = field[s];
    const auto& b = w.body[f.body];
    static real value[cells][2];
    static bool known[cells];
    for (int e = 0; e < cells; e++) {
      known[e] = f.part[e] > 0;
      const real t = b.temperature + f.off[e] - f.mean;
      value[e][0] = t;
      value[e][1] = f.area[e] > 0 ? min(sqrt(f.film[e] / f.area[e] / (t < 272 ? frosts : wets)), 1) : real(-1);
    }
    for (int k = 0; k < 2; k++) for (int pass = 0; pass < 4; pass++) {
      static bool had[cells];
      for (int e = 0; e < cells; e++) had[e] = k ? value[e][1] >= 0 : known[e];
      bool rest = false;
      for (int e = 0; e < cells; e++) {
        if (had[e]) continue;
        real sum = 0, all = 0;
        around(e, [&](int o, int) { if (had[o]) sum += value[o][k], all += 1; });
        if (all > 0) { value[e][k] = sum / all; if (!k) known[e] = true; } else rest = true;
      }
      if (!rest) break;
    }
    for (int e = 0; e < cells; e++) to[e * 2] = value[e][0], to[e * 2 + 1] = max(value[e][1], 0);
  }

 private:
  template <class F>
  static void around(int e, F&& f) {
    const int c[3] = {e % side, e / side % side, e / side / side}, go[3] = {1, side, side * side};
    for (int a = 0; a < 3; a++) { if (c[a]) f(e - go[a], a); if (c[a] + 1 < side) f(e + go[a], a); }
  }
  static real whole(const Field& f) { real sum = 0; for (real p : f.part) sum += p; return sum; }
  // The eight cells around a place and their shares; a place outside is first moved in.
  static void corners(const Field& f, Vec3 y, int* near, real* part, real& sum) {
    const Vec3 middle = f.low + f.step * real(side / 2);
    for (int tries = 0; ; tries++) {
      real s[3];
      int c[3];
      for (int a = 0; a < 3; a++) { s[a] = clamp((y[a] - f.low[a]) / f.step[a] - real(0.5), 0, side - real(1.001)); c[a] = int(s[a]); s[a] -= c[a]; }
      sum = 0;
      for (int m = 0; m < 8; m++) {
        const int e = c[0] + (m & 1) + side * (c[1] + (m >> 1 & 1) + side * (c[2] + (m >> 2)));
        near[m] = e;
        part[m] = (m & 1 ? s[0] : 1 - s[0]) * (m & 2 ? s[1] : 1 - s[1]) * (m & 4 ? s[2] : 1 - s[2]) * f.part[e];
        sum += part[m];
      }
      if (sum > real(0.2) || tries > 12) break;
      y = middle + (y - middle) * real(0.85);
    }
    if (sum > 0) return;
    for (int m = 0; m < 8; m++) part[m] = 0;
    for (int e = 0; e < cells && !sum; e++) if (f.part[e] > 0) near[0] = e, part[0] = sum = f.part[e];
  }
  template <class W>
  bool open(W& w, int i) {
    for (int s = 0; s < most; s++) {
      Field& f = field[s];
      if (f.body >= 0 && w.body[f.body].alive && w.body[f.body].inner == s) continue;
      f.body = i; f.calm = 0; f.mean = 0;
      for (int e = 0; e < cells; e++) f.off[e] = f.film[e] = 0;
      shape(w, f);
      if (whole(f) < 4) { f.body = -1; return false; }
      real skin = 0;
      for (real a : f.area) skin += a;
      for (int e = 0; e < cells; e++) f.film[e] = w.body[i].dew * f.area[e] / max(skin, real(1e-9));
      w.body[i].inner = s;
      return true;
    }
    return false;
  }
  template <class W>
  void leave(W& w, int s) { w.body[field[s].body].inner = -1; field[s].body = -1; }

  template <class W>
  static bool within(const W& w, int i, Vec3 y) {
    const auto& b = w.body[i];
    if (b.ball) return dot(y, y) < b.radius * b.radius;
    for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      const Polyhedron& s = w.piece[p].shape;
      bool in = true;
      for (int f = 0; f < s.faces && in; f++) in = dot(s.face[f].normal, y) < s.face[f].distance;
      if (in) return true;
    }
    return false;
  }
  // Which cells the body fills and where its skin is.
  template <class W>
  static void shape(const W& w, Field& f) {
    const auto& b = w.body[f.body];
    Vec3 lo = Vec3{1, 1, 1} * -b.radius, hi = lo * -1;
    if (!b.ball) {
      lo = Vec3{1, 1, 1} * real(1e9); hi = lo * -1;
      for (int p = b.piece; p >= 0; p = w.piece[p].next) for (int v = 0; v < w.piece[p].shape.vertices; v++) for (int a = 0; a < 3; a++) lo[a] = min(lo[a], w.piece[p].shape.vertex[v][a]), hi[a] = max(hi[a], w.piece[p].shape.vertex[v][a]);
    }
    f.volume = w.volumeOf(f.body);
    f.low = lo; f.step = (hi - lo) * (real(1) / side);
    for (int e = 0; e < cells; e++) {
      const int c[3] = {e % side, e / side % side, e / side / side};
      int in = 0;
      for (int m = 0; m < 27; m++) {
        const real s[3] = {(m % 3 + real(0.5)) / 3, (m / 3 % 3 + real(0.5)) / 3, (m / 9 + real(0.5)) / 3};
        Vec3 y;
        for (int a = 0; a < 3; a++) y[a] = lo[a] + (c[a] + s[a]) * f.step[a];
        in += within(w, f.body, y);
      }
      f.part[e] = in > 1 ? in / real(27) : real(0);
      f.area[e] = 0; f.skin[e] = f.out[e] = {};
    }
    auto lay = [&](Vec3 y, Vec3 n, real area) {
      int c[3];
      for (int a = 0; a < 3; a++) c[a] = int(clamp((y[a] - n[a] * f.step[a] * real(0.25) - lo[a]) / f.step[a], 0, side - 1));
      const int e = c[0] + side * (c[1] + side * c[2]);
      f.area[e] += area; f.skin[e] += y * area; f.out[e] += n * area;
    };
    if (b.ball) {
      const int points = 1500;
      for (int k = 0; k < points; k++) {
        const real z = 1 - (2 * k + real(1)) / points, r = sqrt(max(1 - z * z, 0)), turn = real(2.399963) * k;
        const Vec3 n = {r * cosine(turn), z, r * cosine(turn - real(1.570796))};
        lay(n * b.radius, n, real(12.566) * b.radius * b.radius / points);
      }
    } else for (int p = b.piece; p >= 0; p = w.piece[p].next) {
      const Polyhedron& s = w.piece[p].shape;
      const real grain = min(f.step.x, min(f.step.y, f.step.z)) * real(0.6);
      for (int q = 0; q < s.faces; q++) {
        const Face& a = s.face[q];
        if (a.neighbour >= 0) continue;
        for (int k = 1; k + 1 < a.count; k++) {
          const Vec3 o = s.vertex[s.loop[a.first]], u = s.vertex[s.loop[a.first + k]] - o, v = s.vertex[s.loop[a.first + k + 1]] - o;
          const int cuts = int(clamp(max(length(u), length(v)) / grain + 1, 1, 24));
          const real one = length(cross(u, v)) / 2 / (cuts * cuts);
          for (int i = 0; i < cuts; i++) for (int j = 0; j < cuts - i; j++) {
            lay(o + u * ((i + real(0.333)) / cuts) + v * ((j + real(0.333)) / cuts), a.normal, one);
            if (i + j + 1 < cuts) lay(o + u * ((i + real(0.667)) / cuts) + v * ((j + real(0.667)) / cuts), a.normal, one);
          }
        }
      }
    }
    for (int e = 0; e < cells; e++) if (f.area[e] > 0) { f.skin[e] = f.skin[e] * (1 / f.area[e]); f.out[e] = f.out[e] * (1 / max(length(f.out[e]), real(1e-9))); } else f.film[e] = 0;
  }
  // `spreads` = diffusivity times time, m2.
  static void conduct(Field& f, real spreads) {
    real go[3];
    real fast = 0;
    for (int a = 0; a < 3; a++) go[a] = spreads / (f.step[a] * f.step[a]), fast += 2 * go[a];
    const int parts = int(clamp(fast / real(0.8) + 1, 1, 6));
    const real k = min(1 / real(parts), real(0.8) / max(fast, real(1e-9)));  // what is evened out within a step is not followed closer
    static real next[cells];
    for (int m = 0; m < parts; m++) {
      for (int e = 0; e < cells; e++) {
        next[e] = f.off[e];
        if (f.part[e] <= 0) continue;
        around(e, [&](int o, int a) { if (f.part[o] > 0) next[e] += (f.off[o] - f.off[e]) * go[a] * k * min(f.part[o], f.part[e]) / f.part[e]; });
      }
      for (int e = 0; e < cells; e++) f.off[e] = next[e];
    }
    real sum = 0, all = 0;
    for (int e = 0; e < cells; e++) sum += f.off[e] * f.part[e], all += f.part[e];
    for (int e = 0; e < cells; e++) f.off[e] -= sum / max(all, real(1e-9));
    f.mean = 0;
  }
};

}  // namespace stiff
