// Loose matter on its way down: a stream keeps together and only stretches, as grains below fall faster than those above (Royer et al. 2009).
// Nothing is kept of single grains: a stream is a row of portions, each with its time and volume. It breaks up into lumps a metre or two below; not here.
#pragma once
#include "heap.hpp"

namespace stiff {

class Fall {
 public:
  static constexpr int streams = 12, portions = 128;
  struct Portion { double from, to; real volume, x, z; };
  // Places are as the map `lie` has them; for a stream to a point `home` is its number. Left at height y with speed v; source names what it comes from.
  struct Stream { Lie lie; int home = 0, source = -1, first = 0, many = 0; real y = 0, v = 0; Portion portion[portions]; } stream[streams];
  double clock = 0;
  void clear() { for (Stream& s : stream) s.source = -1, s.many = 0; clock = 0; }
  real volume() const { real v = 0; for (const Stream& s : stream) for (int k = 0; k < s.many; k++) v += at(s, k).volume; return v; }
  static const Portion& at(const Stream& s, int k) { return s.portion[(s.first + k) % portions]; }
  // A volume leaves during the next dt. False: there is no room, and the volume stays with the giver.
  bool leave(int source, real x, real y, real z, real v, real volume, real dt, const Lie& lie, int home = 0) {
    Stream* s = nullptr; for (Stream& q : stream) if (q.many && q.source == source && q.y == y && length(q.lie.up - lie.up) < real(1e-4)) s = &q;
    if (!s) for (Stream& q : stream) if (!q.many) { s = &q; break; }
    if (!s || s->many == portions) return false;
    s->source = source; s->y = y; s->v = v; s->lie = lie; s->home = home;
    Portion* last = s->many ? &s->portion[(s->first + s->many - 1) % portions] : nullptr;
    if (last && last->to - last->from < brief && clock - last->to < dt / 2) { const real w = volume / (last->volume + volume); last->x += (x - last->x) * w; last->z += (z - last->z) * w; last->volume += volume; last->to = clock + dt; return true; }
    s->portion[(s->first + s->many++) % portions] = {clock, clock + dt, volume, x, z}; return true;
  }
  // How deep below its source is what left `age` ago, and how fast it goes.
  static real deep(const Stream& s, real age, real g) { age = max(age, 0); return age * (s.v + g * age / 2); }
  static real radius(const Stream& s, const Portion& p, real deep, real g) { return sqrt(p.volume / real(p.to - p.from) / (real(3.14159265) * sqrt(s.v * s.v + 2 * g * deep))); }
  // Everything on its way: where it is and how much.
  template <class F> void each(real g, F&& f) const { for (const Stream& s : stream) for (int k = 0; k < s.many; k++) { const Portion& p = at(s, k); f(s.lie.out({p.x, s.y - deep(s, real(clock - (p.from + p.to) / 2), g), p.z}), p.volume); } }
  // Time goes by. pull(stream): how hard it is drawn; top(stream, portion): height of what lies below; lands(stream, portion, radius) takes what has come to it.
  template <class Pull, class Top, class Lands> void live(real dt, Pull&& pull, Top&& top, Lands&& lands) {
    clock += dt;
    for (Stream& s : stream) if (s.many) {
      const real g = pull(s), far = s.y - top(s, at(s, 0));  // once: what lands now must not raise the ground to those behind it
      while (s.many) { const Portion& p = at(s, 0); if (deep(s, real(clock - p.to), g) < far) break; lands(s, p, radius(s, p, max(far, 0), g)); s.first = (s.first + 1) % portions; s.many--; }
    }
  }

 private:
  static constexpr double brief = 1.0 / 90;  // s: portions shorter than this are put together
};

}  // namespace stiff
