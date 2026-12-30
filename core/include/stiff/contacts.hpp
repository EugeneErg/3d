// Touching bodies push and rub, never pull. Constraints instead of springs: small steps with soft constraints
// (Macklin et al. 2019 "Small steps", Catto's soft step).
#pragma once
#include "body.hpp"

namespace stiff {

struct Contact {
  int a, b;  // b = -1 is the vessel
  int feature;
  bool round;  // both sides are balls (or a wall): the normal force does not turn them
  Vec3 normal;  // from b to a
  Vec3 ra, rb;
  Vec3 onA, onB;  // the same, but each on the surface of its own body: where the blow is felt
  real gap, friction, rolling, bounce;
  real normalMass, tangentMass, spinMass;
  real most = 1e30f;  // loose ground yields: it cannot push harder than this in one small step
  real rubbed = 0;  // J that friction has turned into heat over the frame
  real normalPush, approach, total;  // impulses; speed of approach before the solve; whole impulse of the frame
  Vec3 tangentPush, spinPush;
};

template <int Max>
struct ContactMemory {  // yesterday's impulses, so that piles do not start from nothing every frame
  static constexpr int slots = Max * 2;
  struct Slot { int a, b, feature, contact; } slot[slots];
  void clear() { for (int i = 0; i < slots; i++) slot[i].contact = -1; }
  static unsigned hash(int a, int b, int f) { return (unsigned(a) * 73856093u) ^ (unsigned(b) * 19349663u) ^ (unsigned(f) * 83492791u); }
  void put(const Contact& c, int index) {
    unsigned h = hash(c.a, c.b, c.feature) % slots;
    while (slot[h].contact >= 0) h = (h + 1) % slots;
    slot[h] = {c.a, c.b, c.feature, index};
  }
  int find(int a, int b, int f) const {
    unsigned h = hash(a, b, f) % slots;
    for (; slot[h].contact >= 0; h = (h + 1) % slots)
      if (slot[h].a == a && slot[h].b == b && slot[h].feature == f) return slot[h].contact;
    return -1;
  }
};

class ContactSolver {
 public:
  ContactSolver(Body* bodies, Contact* contacts, int count, real h) : body(bodies), contact(contacts), count(count), h(h) {
    const real omega = 2 * real(3.14159) * min(60, real(0.25) / h), damping = 10;
    real a1 = 2 * damping + h * omega, a2 = h * omega * a1, a3 = 1 / (1 + a2);
    biasRate = omega / a1;
    massScale = a2 * a3;
    impulseScale = a3;
  }

  static real mobility(const Body& b, Vec3 r, Vec3 n) {
    Vec3 c = cross(r, n);
    return b.inverseMass + dot(c, b.inverseInertia * c);
  }
  void prepare() {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      const Body& a = body[c.a];
      Vec3 t = abs(c.normal.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
      t = Polyhedron::unit(cross(c.normal, t));
      Vec3 u = cross(c.normal, t);
      real n = mobility(a, c.ra, c.normal), s = max(mobility(a, c.ra, t), mobility(a, c.ra, u)), spin = a.inverseInertia.xx;
      Vec3 dv = a.at(c.ra);
      if (c.b >= 0) {
        const Body& b = body[c.b];
        n += mobility(b, c.rb, c.normal);
        s += max(mobility(b, c.rb, t), mobility(b, c.rb, u));
        spin += b.inverseInertia.xx;
        dv = dv - b.at(c.rb);
      }
      c.normalMass = n > 0 ? 1 / n : 0;
      c.tangentMass = s > 0 ? 1 / s : 0;
      c.spinMass = spin > 0 ? 1 / spin : 0;
      c.approach = -dot(dv, c.normal);
      c.total = c.rubbed = 0;
    }
  }
  void warmStart() {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      if (c.most < real(1e29) && c.approach > real(0.25)) c.normalPush = 0, c.tangentPush = c.spinPush = {};  // loose ground being struck
      if (c.round) { pushRound(c, c.normal * c.normalPush, c.tangentPush, c.spinPush); continue; }
      push(c, c.normal * c.normalPush + c.tangentPush);
      if (c.rolling > 0) twist(c, c.spinPush);
    }
  }
  void solve(bool relax) {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      if (c.round) { solveRound(c, relax); continue; }
      Vec3 dv = relative(c);
      real vn = dot(dv, c.normal), bias = 0, mass = 1, soft = 0;
      if (c.gap > 0) bias = c.gap / h;  // may still come closer by this much
      else if (!relax) bias = max(biasRate * c.gap, -2), mass = massScale, soft = impulseScale;
      real before = c.normalPush;
      c.normalPush = clamp(before - c.normalMass * mass * (vn + bias) - soft * before, 0, c.most);
      push(c, c.normal * (c.normalPush - before));

      dv = relative(c);
      Vec3 slide = dv - c.normal * dot(dv, c.normal), was = c.tangentPush, now = was - slide * c.tangentMass;
      real limit = c.friction * c.normalPush, size = length(now);
      if (size > limit) now = now * (limit / (size + real(1e-20)));
      c.tangentPush = now;
      push(c, now - was);

      if (c.rolling > 0) {
        Vec3 dw = body[c.a].w - (c.b >= 0 ? body[c.b].w : Vec3{});
        was = c.spinPush;
        now = was - dw * c.spinMass;
        limit = c.rolling * c.normalPush;
        size = length(now);
        if (size > limit) now = now * (limit / (size + real(1e-20)));
        c.spinPush = now;
        twist(c, now - was);
      }
    }
  }
  // All that was pushed in this small step, and the work of friction: its impulse times the speed at which the sides slip.
  void count_() {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      c.total += c.normalPush;
      if (c.normalPush <= 0) continue;
      const Vec3 dv = relative(c), slide = dv - c.normal * dot(dv, c.normal);
      real work = -dot(c.tangentPush, slide);
      if (c.rolling > 0) work -= dot(c.spinPush, body[c.a].w - (c.b >= 0 ? body[c.b].w : Vec3{}));
      if (work > 0) c.rubbed += work;
    }
  }
  void bounce() {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      if (c.approach < real(0.5) || c.total <= 0) continue;
      real vn = dot(relative(c), c.normal), before = c.normalPush;
      c.normalPush = clamp(before - c.normalMass * (vn - c.bounce * c.approach), 0, c.most);
      if (vn < c.bounce * c.approach) push(c, c.normal * (c.normalPush - before)), c.total += c.normalPush - before;
    }
  }
  // Energy of motion a blow has turned into heat: its whole impulse times the mean of the speeds before and after.
  // Heat of friction comes on top.
  real lost(const Contact& c) const { return c.rubbed + (c.approach < real(0.3) ? real(0) : max(c.total * (c.approach - dot(relative(c), c.normal)) / 2, 0)); }
  void advanceGaps() {
    for (int i = 0; i < count; i++) {
      Contact& c = contact[i];
      Vec3 dv = c.round ? (c.b >= 0 ? body[c.a].v - body[c.b].v : body[c.a].v) : relative(c);
      c.gap += h * dot(dv, c.normal);
    }
  }

 private:
  // The same three laws for two balls, where the lever is along the normal and inertia is a number.
  void solveRound(Contact& c, bool relax) {
    Body& a = body[c.a];
    Body* b = c.b >= 0 ? &body[c.b] : nullptr;
    Vec3 dv = b ? a.v - b->v : a.v;
    if (c.normalPush <= 0 && dot(dv, c.normal) * h + c.gap > 0) return;
    real vn = dot(dv, c.normal), bias = 0, mass = 1, soft = 0;
    if (c.gap > 0) bias = c.gap / h;
    else if (!relax) bias = max(biasRate * c.gap, -2), mass = massScale, soft = impulseScale;
    real before = c.normalPush;
    c.normalPush = clamp(before - c.normalMass * mass * (vn + bias) - soft * before, 0, c.most);
    Vec3 press = c.normal * (c.normalPush - before);
    Vec3 dw = b ? a.w - b->w : a.w;
    Vec3 slide = dv - c.normal * vn + cross(a.w, c.ra);
    if (b) slide = slide - cross(b->w, c.rb);
    Vec3 was = c.tangentPush, now = was - slide * c.tangentMass;
    real limit = c.friction * c.normalPush, size2 = dot(now, now);
    if (size2 > limit * limit) now = now * (limit / sqrt(size2 + real(1e-30)));  // a push as small as nothing divided by itself made numbers that are not numbers
    c.tangentPush = now;
    Vec3 wasSpin = c.spinPush, spin = wasSpin - dw * c.spinMass;
    limit = c.rolling * c.normalPush;
    size2 = dot(spin, spin);
    if (size2 > limit * limit) spin = spin * (limit / sqrt(size2 + real(1e-30)));
    c.spinPush = spin;
    pushRound(c, press, now - was, spin - wasSpin);
  }
  void pushRound(const Contact& c, Vec3 press, Vec3 rub, Vec3 spin) {
    Body& a = body[c.a];
    Vec3 p = press + rub;
    a.v += p * a.inverseMass;
    a.w += (cross(c.ra, rub) + spin) * a.inverseInertia.xx;
    if (c.b < 0) return;
    Body& b = body[c.b];
    b.v = b.v - p * b.inverseMass;
    b.w = b.w - (cross(c.rb, rub) + spin) * b.inverseInertia.xx;
  }

  Vec3 relative(const Contact& c) const {
    Vec3 dv = body[c.a].at(c.ra);
    return c.b >= 0 ? dv - body[c.b].at(c.rb) : dv;
  }
  void push(const Contact& c, Vec3 p) {
    Body& a = body[c.a];
    a.v += p * a.inverseMass;
    a.w += a.inverseInertia * cross(c.ra, p);
    if (c.b < 0) return;
    Body& b = body[c.b];
    b.v = b.v - p * b.inverseMass;
    b.w = b.w - b.inverseInertia * cross(c.rb, p);
  }
  void twist(const Contact& c, Vec3 l) {
    body[c.a].w += body[c.a].inverseInertia * l;
    if (c.b >= 0) body[c.b].w = body[c.b].w - body[c.b].inverseInertia * l;
  }

  Body* body;
  Contact* contact;
  int count;
  real h, biasRate, massScale, impulseScale;
};

}  // namespace stiff
