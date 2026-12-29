// Удар по телу старого мира: тело – в блоки, силы удара – на блоки, порванные связи – обратно в тело.
#pragma once
#include "blocks.hpp"
#include "break.hpp"
namespace strike {
class Strike : public stiff::Breaker {
 public:
  static constexpr int Blocks = 2400, Links = Blocks * 10;
  Matter matter;
  int stuff = -1;
  stiff::real size = 0.045f;
  Outcome last;
  D spent = 0;       // Дж на трещины за всё время
  int calls = 0;
  void seed(unsigned s) { random = s; }
  Lattice<Blocks, Links> lattice;
  Cracking<Lattice<Blocks, Links>, Blocks> way;

  bool takes(int s) const override { return s == stuff; }

  bool breaks(stiff::World& w, int body, const stiff::Load* load, int loads, stiff::real time, stiff::real approach) override {
    calls++;
    last = {};
    dice(w, body);
    raise(w, body);
    if (lattice.links == 0) return false;
    press(w, body, load, loads, time, approach);
    last = way.run(lattice, matter);
    spent += last.spent;
    for (int k = lattice.links - 1; k >= 0; k--) if (!lattice.link[k].whole) loosen(w, which[k]);
    return last.torn > 0;
  }

  // Блоки тела и связи между ними.
  void raise(stiff::World& w, int body) {
    lattice.clear();
    for (int p = w.body[body].piece; p >= 0; p = w.piece[p].next) node[p] = lattice.add(wide(w.piece[p].centre));
    for (int k = 0; k < w.bonds && lattice.links < Links; k++) {
      const stiff::Bond& b = w.bond[k];
      if (w.piece[b.a].body != body) continue;
      which[lattice.links] = k;
      Link& l = lattice.link[lattice.links++];
      l = {node[b.a], node[b.b], wide(b.centre), wide(b.normal), b.area, 0, 0};
      l.reach = most(dot(lattice.at[l.b] - lattice.at[l.a], l.normal), 1e-4);
      l.strength = matter.tears * luck(b) * power(tested / (l.area * l.reach), 1 / matter.spread);
    }
  }
  // Режет крупные куски. Уже разрезанное тело не трогает.
  void dice(stiff::World& w, int body) {
    static stiff::Vec3 seed[Blocks];
    for (int p = w.body[body].piece; p >= 0; p = w.piece[p].next)
      if (!w.piece[p].carved && w.piece[p].volume > 8 * size * size * size) {
        const int n = scatter(w.piece[p].shape, size, random, seed, Blocks);
        if (n > 1) cut(w, p, seed, n);
        return;
      }
  }

 private:
  static constexpr D tested = 1e-4;  // м³: объём образца, на котором меряли прочность
  static V wide(stiff::Vec3 v) { return {v.x, v.y, v.z}; }
  static D power(D x, D y) { return stiff::exp(stiff::log(stiff::real(x)) * stiff::real(y)); }
  // Прочность места по Weibull; у одного и того же места она всегда одна.
  D luck(const stiff::Bond& b) const {
    unsigned h = __builtin_bit_cast(unsigned, b.area) * 2654435761u ^ __builtin_bit_cast(unsigned, b.distance);
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    const D u = (D(h & 0xffffff) + 0.5) / 16777216;
    return power(-stiff::log(stiff::real(u)), 1 / matter.spread);
  }
  // Кто давит, тот упёрся в свой блок; и каждый блок сопротивляется разгону.
  void press(stiff::World& w, int body, const stiff::Load* load, int loads, D time, D approach) {
    using namespace stiff;
    // Сила растёт и спадает синусом: к её вершине свободное тело сдвинулось на F t² (1/2π – 1/π²) / m, а вмятина в месте касания – v t / π.
    const D lag = (1 / 6.283185307 - 1 / 9.869604401) * time * time, density = w.stuff[w.body[body].stuff].density, dent = approach * time / 3.14159265359;
    Moments all;
    for (int p = w.body[body].piece; p >= 0; p = w.piece[p].next) {
      Moments own;
      own.add(w.piece[p].shape);
      all.add(w.piece[p].shape);
      lattice.heavy[node[p]] = density * own.volume / lag;
      lattice.swings[node[p]] = density * own.inertia().trace() / 3 / lag;
    }
    const V c = wide(all.centre());
    V force, torque;
    D strongest = 0;
    for (int k = 0; k < loads && lattice.pushes < 512; k++) {
      Vec3 where;
      const D f = length(load[k].force);
      if (f <= 0) continue;
      const int best = struck(w, body, load[k], where);
      const V at = wide(where), full = wide(load[k].force);
      lattice.push[lattice.pushes++] = {node[best], at, full * (1 / f), 0, f};
      force += full; torque += cross(at - c, full);
      strongest = most(strongest, f);
    }
    // Подобрано так, чтобы целое жёсткое тело получило ровно те силы, что насчитал удар.
    const Sym3 easy = inverse(all.inertia());
    const V turn = wide(easy * Vec3{real(torque.x), real(torque.y), real(torque.z)}) * (lag / density), move = force * (lag / (density * all.volume));
    int k = 0;
    for (int n = 0; n < loads && k < lattice.pushes; n++) {
      if (length(load[n].force) <= 0) continue;
      Push& p = lattice.push[k++];
      const D f = p.comes, soft = dent / strongest + lag * load[n].lazy;
      p.hold = 1 / soft;
      p.comes = f * soft + dot(move + cross(turn, p.where - c), p.way);
    }
  }
  // Касание замечают заранее, пока тела ещё сближаются: сила идёт по своей линии до поверхности и там достаётся блоку.
  static int struck(const stiff::World& w, int body, const stiff::Load& load, stiff::Vec3& where) {
    using namespace stiff;
    const real strong = length(load.force);
    const Vec3 way = load.force * (strong > 0 ? 1 / strong : real(0));
    int first = -1, near = -1;
    real soonest = 1e30f, nearest = 1e30f;
    for (int p = w.body[body].piece; p >= 0; p = w.piece[p].next) {
      const Polyhedron& s = w.piece[p].shape;
      real enters = -1e30f, leaves = 1e30f, off = -1e30f;
      for (int f = 0; f < s.faces; f++) {
        const real gap = dot(s.face[f].normal, load.at) - s.face[f].distance, runs = dot(s.face[f].normal, way);
        off = max(off, gap);
        if (abs(runs) < real(1e-6)) { if (gap > 0) leaves = -1e30f; }
        else if (runs < 0) enters = max(enters, gap / -runs); else leaves = min(leaves, -gap / runs);
      }
      if (off < nearest) nearest = off, near = p;
      if (enters < leaves && leaves > 0 && enters < soonest) soonest = enters, first = p;
    }
    where = first >= 0 ? load.at + way * soonest : load.at;
    return first >= 0 ? first : near;
  }
  unsigned random = 77123;
  int node[stiff::World::maxPieces], which[Links];
};
}
