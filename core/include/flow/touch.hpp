// Two solids cannot be in one place, and rub where they touch. The skin of a piece is where the mean of matter over a cell falls to a
// half; how far a place is from it follows from that mean. A contact stops what would go in, gives back its share of a blow, and holds
// along the skin up to friction times the pressure (Coulomb); until it slips it holds the place, not only the speed (Cundall and Strack 1979). Solved for all contacts together, one after another, in short parts of a step
// (Macklin et al. 2019).
#pragma once
#include "rigid.hpp"

namespace flow {

class Touch {
 public:
  static constexpr int most = 40000, few = 8, parts = 4;
  struct Contact { int a, b; Vec3 x, ra, rb, n; real gap, friction, bounce, was = 0, press = 0; Vec3 rub; real ease[3]; Vec3 t[2]; int next; bool hit = false; real bore = 0; Vec3 held, slid, pulls; } contact[most];
  int contacts = 0;

  // Finds where pieces touch or may touch within a step.
  void find(const Grid& g, Matter& m, Rigid& r) {
    contacts = 0;
    if (!r.pieces) return;
    r.list(g, m);
    h = g.h;
    if (table[0] == 0) lay();
    for (int i = 0; i < m.count; i++) if (r.stale[i]) { if (m.parcel[i].piece) skin(g, m, r, i); r.stale[i] = false; }
    for (int p = 0; p < r.pieces; p++) frame[p] = r.piece[p].turn.matrix();
    for (int k = 0; k < pairs; k++) hash[k] = -1;
    met = 0;
    // a fixed piece matters only where something that can move is by
    for (int e = 0; e < g.all; e++) moves[e] = false;
    for (int i = 0; i < m.count; i++) if (const int p = m.parcel[i].piece) if (!r.piece[p - 1].fixed) {
      const int e = g.cellOf(m.parcel[i].x);
      if (moves[e]) continue;
      int c[3] = {e % g.step[1], e % g.step[2] / g.step[1], e / g.step[2]};
      for (int k = -2; k <= 2; k++) for (int j = -2; j <= 2; j++) for (int l = -2; l <= 2; l++) if (c[0] + l >= 0 && c[1] + j >= 0 && c[2] + k >= 0 && c[0] + l < g.n[0] && c[1] + j < g.n[1] && c[2] + k < g.n[2]) moves[g.at(c[0] + l, c[1] + j, c[2] + k)] = true;
    }
    const Vec3 size = g.size();
    for (int i = 0; i < m.count; i++) {
      const Parcel& p = m.parcel[i];
      if (!p.piece || !p.skin) continue;
      const int a = p.piece - 1;
      const Piece& q = r.piece[a];
      if (q.fixed && !moves[g.cellOf(p.x)]) continue;
      const Vec3 x = p.x + frame[a] * p.out;
      const real bead = p.skin == 4 ? h * real(0.31) : real(0);
      const Substance& s = m.of(p);
      if (!q.fixed) for (int c = 0; c < 3; c++) for (int side = 0; side < 2; side++) {
        const real gap = (side ? size[c] - x[c] : x[c]) - bead;
        if (gap > h / 2) continue;
        Vec3 n;
        n[c] = side ? real(-1) : real(1);
        add(a, -1 - c * 2 - side, x - n * bead, n, gap, s.friction, s.bounce, r);
      }
      // every other piece near this place
      int who[4], known = 0, what[4];
      real mean[4];
      Vec3 slope[4];
      r.about(g, x, [&](int o) {
        const Parcel& b = m.parcel[o];
        if (b.piece == p.piece || (q.fixed && r.piece[b.piece - 1].fixed) || !b.piece) return;
        const Vec3 d = x - b.x;
        const real d2 = dot(d, d) / (h * h);
        if (d2 >= 1) return;
        int k = 0;
        while (k < known && who[k] != b.piece) k++;
        if (k == 4) return;
        if (k == known) who[known++] = b.piece, mean[k] = 0, slope[k] = {}, what[k] = b.what;
        const real u = 1 - d2, v = m.volume(b) / (h * h * h) * real(1.5667);  // 315 / (64 pi)
        mean[k] += v * u * u * u; slope[k] += d * (v * u * u);
      });
      for (int k = 0; k < known; k++) {
        const real l = length(slope[k]);
        if (mean[k] < real(0.002) || l < real(1e-9)) continue;
        const Substance& o = m.substance[what[k]];
        // A face knows which way it looks; an edge lies on the face of the other.
        const Vec3 own = frame[a] * p.out;
        const real wide = length(own);
        const Vec3 up = slope[k] * (1 / l);
        add(a, who[k] - 1, x - up * bead, p.skin == 1 && wide > 0 ? own * (-1 / wide) : up, -depth(mean[k]) - bead, sqrt(s.friction * o.friction), min(s.bounce, o.bounce), r);
      }
    }
    thin(r);
  }

  // How deep a place is in solid, which way is out and whose it is. False when there is none within a cell.
  bool feel(const Grid& g, const Matter& m, const Rigid& r, Vec3 x, real& deep, Vec3& out, int& whose) {
    h = g.h;
    if (table[0] == 0) lay();
    real mean = 0, close = h * h;
    Vec3 slope;
    r.about(g, x, [&](int o) {
      const Parcel& b = m.parcel[o];
      const Vec3 d = x - b.x;
      const real d2 = dot(d, d), u = 1 - d2 / (h * h);
      if (u <= 0 || !b.piece) return;
      if (d2 < close) close = d2, whose = b.piece - 1;
      const real v = m.volume(b) / (h * h * h) * real(1.5667);
      mean += v * u * u * u; slope += d * (v * u * u);
    });
    const real l = length(slope);
    if (mean < real(0.002) || l < real(1e-9)) return false;
    deep = depth(mean); out = slope * (1 / l);
    return true;
  }

  // No piece goes on into what it already lies on.
  void brace(Rigid& r, real dt) {
    for (int c = 0; c < contacts; c++) contact[c].was = speed(r, contact[c]), contact[c].hit = false;
    recall(r, dt);
    for (int c = 0; c < contacts; c++) contact[c].pulls = contact[c].slid * (real(0.2) / dt);
    settle([&](Contact& c) { return solve(r, c, max(c.gap, 0) / dt); });
    for (int c = 0; c < contacts; c++) contact[c].hit = contact[c].press > 0, contact[c].bore = contact[c].press, contact[c].held = contact[c].rub;
  }
  // Pieces go on through the step.
  void go(Rigid& r, real dt, real weight) {
    for (int c = 0; c < contacts; c++) contact[c].press = 0, contact[c].rub = {}, contact[c].pulls = {};
    const real h_ = dt / parts;
    for (int k = 0; k < parts; k++) {
      settle([&](Contact& q) { return solve(r, q, q.gap > 0 ? q.gap / h_ : max(q.gap * real(0.2) / h_, -real(0.4))); });
      for (int p = 0; p < r.pieces; p++) { Piece& q = r.piece[p]; if (q.used && !q.fixed) q.now += q.v * h_, q.turn.turn(q.w * h_); }
      for (int c = 0; c < contacts; c++) { Contact& q = contact[c]; const Vec3 s = slip(r, q); const real n = dot(s, q.n); q.gap += n * h_; q.slid += (s - q.n * n) * h_; }
      settle([&](Contact& c) { return solve(r, c, max(c.gap, 0) / h_); });
    }
    // the share of a blow that comes back; matter at rest under its own weight strikes nothing
    for (int c = 0; c < contacts; c++) if ((contact[c].hit || contact[c].press > 0) && contact[c].was < -2 * weight * dt) solve(r, contact[c], contact[c].bounce * contact[c].was);
    // what each has borne is where the next step begins
    olds = 0;
    for (int k = 0; k < pairs; k++) old_[k] = -1;
    for (int c = 0; c < contacts && olds < most; c++) {
      const Contact& q = contact[c];
      if (q.bore <= 0) continue;
      const unsigned key = keyOf(q.a, q.b);
      const Vec3 rub = q.t[0] * q.held.x + q.t[1] * q.held.y;
      const bool slips = length(q.held) > real(0.98) * q.friction * q.bore;
      old[olds] = {q.a, q.b, q.x, rub, slips ? Vec3{} : q.slid, q.bore, dt, old_[key]}; old_[key] = olds++;
    }
  }

 private:
  static constexpr int pairs = 4096;
  struct Pair { int a, b, first, next; } pair[pairs];
  bool moves[Grid::most];
  int hash[pairs], met = 0;
  real h = 1, table[65] = {};
  Mat3 frame[Rigid::most];

  // Mean of matter over a ball of a cell at depth t under a flat skin, weight (1 - d^2)^3: integral of 315/256 (1 - t^2)^4.
  void lay() {
    real sum = 0;
    for (int k = 0; k <= 64; k++) {
      table[k] = max(sum, real(1e-6));
      for (int j = 0; j < 8; j++) { const real t = -1 + (k + (j + real(0.5)) / 8) / 32, u = 1 - t * t; sum += u * u * u * u * real(1.23047) / 256; }
    }
  }
  real depth(real mean) const {
    int lo = 0, hi = 64;
    if (mean >= table[64]) return h;
    while (hi - lo > 1) { const int k = (lo + hi) / 2; (table[k] <= mean ? lo : hi) = k; }
    return (-1 + (lo + (mean - table[lo]) / max(table[hi] - table[lo], real(1e-9))) / 32) * h;
  }
  // From each outer parcel of a piece to its skin, if it has none from birth.
  void skin(const Grid& g, Matter& m, const Rigid& r, int i) {
    Parcel& p = m.parcel[i];
    real mean = 0;
    Vec3 slope;
    r.about(g, p.x, [&](int o) {
      const Parcel& b = m.parcel[o];
      if (b.piece != p.piece) return;
      const Vec3 d = p.x - b.x;
      const real u = 1 - dot(d, d) / (h * h);
      if (u <= 0) return;
      const real v = m.volume(b) / (h * h * h) * real(1.5667);
      mean += v * u * u * u; slope += d * (v * u * u);
    });
    const real l = length(slope);
    if (mean > real(0.93)) { p.skin = 0; return; }
    if (p.skin == 1 || p.skin == 3) return;
    if (mean < real(0.45)) { p.skin = 4; p.out = {}; return; }  // alone or nearly so: a bead
    const real half = m.volume(p) / (h * h / 4) / 2;  // a parcel is about so thick
    p.skin = 2;
    p.out = Rigid::back(r.piece[p.piece - 1].turn.matrix(), slope * (clamp(depth(mean), half, h / 2) / l));
  }
  void add(int a, int b, Vec3 x, Vec3 n, real gap, real friction, real bounce, const Rigid& r) {
    if (contacts >= most) return;
    // of two pieces the fixed one is second
    if (b >= 0 && r.piece[a].fixed) { const int t = a; a = b; b = t; n = n * real(-1); }
    const int lo = b < 0 ? a : a < b ? a : b, hi = b < 0 ? b : a < b ? b : a;
    unsigned key = (unsigned(lo) * 73856093u ^ unsigned(hi + 7) * 19349663u) % pairs;
    int k = hash[key];
    while (k >= 0 && !(pair[k].a == lo && pair[k].b == hi)) k = pair[k].next;
    if (k < 0) { if (met >= pairs) return; k = met++; pair[k] = {lo, hi, -1, hash[key]}; hash[key] = k; }
    Contact& c = contact[contacts];
    c = Contact{};
    c.a = a; c.b = b; c.x = x; c.n = n; c.gap = gap; c.friction = friction; c.bounce = bounce;
    c.ra = x - r.piece[a].now; c.rb = b < 0 ? Vec3{} : x - r.piece[b].now;
    c.next = pair[k].first; pair[k].first = contacts++;
  }
  // Of many places where two pieces touch a few hold them as well as all: the deepest, and then those farthest from the ones taken.
  void thin(const Rigid& r) {
    int kept = 0;
    for (int k = 0; k < met; k++) {
      int took[few], n = 0;
      while (n < few) {
        int best = -1;
        real value = -1e30f;
        for (int c = pair[k].first; c >= 0; c = contact[c].next) {
          real near = 1e30f;
          for (int j = 0; j < n; j++) near = min(near, length(contact[c].x - contact[took[j]].x));
          if (n && near < h / 4) continue;
          const real v = (n ? near : real(0)) - 4 * max(contact[c].gap, -h / 4);
          if (v > value) value = v, best = c;
        }
        if (best < 0) break;
        took[n++] = best;
      }
      for (int j = 0; j < n; j++) list[kept++] = took[j];
    }
    for (int k = 0; k < kept; k++) keep[k] = contact[list[k]];
    contacts = kept;
    for (int k = 0; k < kept; k++) {
      Contact& c = contact[k] = keep[k];
      const Vec3 other = abs(c.n.x) > real(0.6) ? Vec3{0, 1, 0} : Vec3{1, 0, 0}, t = cross(c.n, other);
      c.t[0] = t * (1 / length(t)); c.t[1] = cross(c.n, c.t[0]);
      for (int j = 0; j < 3; j++) { const Vec3 d = j ? c.t[j - 1] : c.n; c.ease[j] = 1 / (gives(r.piece[c.a], c.ra, d) + (c.b < 0 ? real(0) : gives(r.piece[c.b], c.rb, d))); }
    }
  }
  int list[pairs * few];
  Contact keep[pairs * few];
  struct Old { int a, b; Vec3 x, rub, slid; real press, dt; int next; } old[most];
  int olds = 0, old_[pairs];
  static unsigned keyOf(int a, int b) { const int lo = b < 0 ? a : a < b ? a : b, hi = b < 0 ? b : a < b ? b : a; return (unsigned(lo) * 73856093u ^ unsigned(hi + 7) * 19349663u) % pairs; }
  // Contacts of the last step hand on their load to the nearest of the new ones.
  void recall(Rigid& r, real dt) {
    if (!olds) return;
    for (int c = 0; c < contacts; c++) {
      Contact& q = contact[c];
      for (int o = old_[keyOf(q.a, q.b)]; o >= 0; o = old[o].next) {
        Old& w = old[o];
        if (w.a != q.a || w.b != q.b || w.press <= 0) continue;
        const Vec3 d = w.x - q.x;
        if (dot(d, d) > h * h / 9) continue;
        const real k = dt / w.dt;
        q.press = w.press * k; q.rub = {dot(w.rub, q.t[0]) * k, dot(w.rub, q.t[1]) * k, 0};
        act(r, q, q.n * q.press + q.t[0] * q.rub.x + q.t[1] * q.rub.y);
        q.slid = w.slid - q.n * dot(w.slid, q.n);
        w.press = 0;
        break;
      }
    }
  }

  static real gives(const Piece& p, Vec3 r, Vec3 d) { if (p.fixed) return 0; const Vec3 c = cross(r, d); return 1 / p.mass + dot(c, p.turned(c)); }
  static Vec3 slip(const Rigid& r, const Contact& c) { return r.piece[c.a].at(c.ra) - (c.b < 0 ? Vec3{} : r.piece[c.b].at(c.rb)); }
  static real speed(const Rigid& r, const Contact& c) { return dot(slip(r, c), c.n); }
  static void act(Rigid& r, const Contact& c, Vec3 j) { r.piece[c.a].push(c.ra, j); if (c.b >= 0) r.piece[c.b].push(c.rb, j * real(-1)); }
  // One contact after another, there and back, until none is changed by more than a tenth of a millimetre a second.
  template <class One>
  void settle(One&& one) {
    for (int k = 0; k < 200; k++) {
      real worst = 0;
      if (k & 1) for (int c = contacts - 1; c >= 0; c--) worst = max(worst, one(contact[c]));
      else for (int c = 0; c < contacts; c++) worst = max(worst, one(contact[c]));
      if (worst < real(1e-4)) return;
    }
  }
  // `room`: how fast they may still come together. Says by how much the speeds there have changed.
  static real solve(Rigid& r, Contact& c, real room) {
    const real had = c.press;
    c.press = max(had - (speed(r, c) + room) * c.ease[0], 0);
    act(r, c, c.n * (c.press - had));
    real moved = abs(c.press - had) / c.ease[0];
    if (c.press <= 0 && c.rub.x == 0 && c.rub.y == 0) return moved;
    const Vec3 s = slip(r, c) + c.pulls;
    Vec3 to = c.rub;
    for (int k = 0; k < 2; k++) to[k] -= dot(s, c.t[k]) * c.ease[k + 1];
    const real l = sqrt(to.x * to.x + to.y * to.y), can = c.friction * c.press;
    if (l > can) to = to * (can / max(l, real(1e-20)));
    act(r, c, c.t[0] * (to.x - c.rub.x) + c.t[1] * (to.y - c.rub.y));
    moved = max(moved, max(abs(to.x - c.rub.x) / c.ease[1], abs(to.y - c.rub.y) / c.ease[2]));
    c.rub = to;
    return moved;
  }
};

}  // namespace flow
