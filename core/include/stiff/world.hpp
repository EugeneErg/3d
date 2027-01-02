// A world of stiff matter: whole until a blow exceeds its real strength.
#pragma once
#include "gravity.hpp"
#include "contacts.hpp"
#include "tie.hpp"
#include "frozen.hpp"
#include "dune.hpp"
#include "fall.hpp"
#include "ground.hpp"
#include "flight.hpp"
#include "meet.hpp"
#include "sheet.hpp"
#include "mantle.hpp"
#include "stress.hpp"
#include "inner.hpp"

namespace stiff {

struct Load { Vec3 at, force; };  // in the frame of the body

class World {
 public:
  static constexpr int floatCalm = 20;  // a floating body never falls asleep: water moves it
  static constexpr int maxBodies = 26000, maxPieces = 6000, maxBonds = 12000, maxSheets = 24, maxContacts = 120000, maxStuff = 16, maxRods = 24;

  Vec3 size;
  bool walls = true;
  int pane = -1;  // what the vessel is made of; -1: rubs like whatever touches it
  Gravity<> gravity;
  Stuff stuff[maxStuff];
  int stuffs = 0;
  Body body[maxBodies];
  int bodies = 0;
  Piece piece[maxPieces];
  int pieces = 0;
  Bond bond[maxBonds];
  int bonds = 0;
  Rod rod[maxRods];
  int rods = 0;
  Sheet sheet[maxSheets];
  int sheets = 0;
  static constexpr real quickest = 40;  // m/s: faster things are followed along their whole way at once
  static constexpr int maxMantles = 4;
  Mantle mantle[maxMantles];
  real bare[maxMantles];  // masses of their cores
  real attraction = 0;    // the constant of gravity between all bodies; on the ground it is too small to matter
  int loose = -1, looked = 0;
  Frozen frozen;
  Inner inner;
  static constexpr int maxTies = 4000;
  Ties<maxTies, maxBodies> ties;  // who is frozen to whom: whoever leads the world tells it before every step
  Contact contact[maxContacts];
  int contacts = 0;
  int substeps = 12;
  int blows = 0, broken = 0;  // for diagnostics
  void (*debug)(real, real, real) = nullptr;

  void open(Vec3 interior) {
    size = interior;
    bodies = pieces = bonds = contacts = stuffs = blows = broken = rods = sheets = 0;
    dune.close(); for (Heap& h : shelf) h.close(); fall.clear(); ground.clear(); turns = false; laid.clear(); for (Orb& o : orb) o.on = false; inner.close();
    attraction = 0; loose = -1; looked = 0;
    for (Mantle& m : mantle) m.body = -1;
    skips = heats = strucks = scraps = 0;
    crumbled = 0;
    wind.on = stream.on = false;
    frozen.clear();
    walls = true; pane = -1; ties.clear();
    gravity.clear();
    random = 77123;
  }
  int addStuff(const Stuff& s) { stuff[stuffs] = s; return stuffs++; }

  int addBall(int material, Vec3 at, real radius, Vec3 velocity) {
    int i = newBody();
    if (i < 0) return -1;
    Body& b = body[i];
    b.ball = true;
    b.x = at; b.v = velocity;
    b.stuff = material;
    b.radius = radius;
    real mass = stuff[material].density * real(4.18879) * radius * radius * radius;
    b.inverseMass = 1 / mass;
    b.localInverse = b.inverseInertia = Sym3::identity(1 / (real(0.4) * mass * radius * radius));
    return i;
  }
  // Makes a ball immovable.
  void hold(int i) {
    body[i].fixed = true;
    body[i].inverseMass = 0;
    body[i].localInverse = body[i].inverseInertia = {};
  }
  int addBox(int material, Vec3 at, Vec3 half, Vec3 velocity, bool fixed = false) {
    int i = newBody(), p = newPiece();
    if (i < 0 || p < 0) return -1;
    Body& b = body[i];
    b.x = at; b.v = velocity;
    b.stuff = material;
    b.fixed = fixed;
    piece[p].shape = Polyhedron::box(half);
    piece[p].body = i;
    piece[p].damp = stuff[material].soaks / 12;
    b.piece = p;
    weigh(i);
    return i;
  }
  // A lump of ready convex pieces; shapes are given around `at`, a face names its neighbour by the number in the list.
  int addLump(int material, const Polyhedron* shape, int count, Vec3 at, Vec3 velocity, Vec3 spin) {
    static int name[maxPieces];
    const int i = newBody();
    if (i < 0) return -1;
    Body& b = body[i];
    b.x = at; b.v = velocity; b.w = spin;
    b.stuff = material;
    for (int k = 0; k < count; k++) {
      const int p = name[k] = newPiece();
      if (p < 0) { remove(i); return -1; }
      piece[p].shape = shape[k]; piece[p].body = i; piece[p].next = b.piece;
      b.piece = p;
    }
    for (int k = 0; k < count; k++) { Polyhedron& s = piece[name[k]].shape; for (int f = 0; f < s.faces; f++) if (s.face[f].neighbour >= 0) s.face[f].neighbour = name[s.face[f].neighbour]; }
    weigh(i);
    return i;
  }
  // A box of ice made of small cells.
  int addIce(int material, Vec3 at, Vec3 half, real h, real degrees, bool fixed, bool round = false) {
    int n[3];
    Vec3 corner;
    for (int a = 0; a < 3; a++) n[a] = int(2 * half[a] / h + real(0.999)) + 4, corner[a] = -real(n[a]) * h / 2;
    const int i = newBody();
    if (i < 0) return -1;
    const int l = frozen.create(i, n, h, corner);
    if (l < 0) { body[i].alive = false; return -1; }
    const Lump& o = frozen.lump[l];
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int x = 0; x < n[0]; x++) {
      const Vec3 c = o.middle(x, j, k);
      real share = 1;
      for (int a = 0; a < 3; a++) share *= clamp((half[a] - abs(c[a])) / h + real(0.5), 0, 1);
      if (round) share = clamp((half.x - length(c)) / h + real(0.5), 0, 1);
      frozen.fill[o.at(x, j, k)] = share;
      frozen.warm[o.at(x, j, k)] = degrees;
    }
    body[i].lump = l;
    body[i].stuff = material;
    body[i].x = at;
    body[i].fixed = fixed;
    weigh(i);
    return i;
  }
  // The same body made of small cells, at its melting point and ready to lose them one by one. -1 if there is no room for it.
  int cast(int i, real h) {
    const Body was = body[i];
    Vec3 half;
    if (was.ball) half = Vec3{1, 1, 1} * was.radius;
    else for (int p = was.piece; p >= 0; p = piece[p].next) for (int v = 0; v < piece[p].shape.vertices; v++) for (int a = 0; a < 3; a++) half[a] = max(half[a], abs(piece[p].shape.vertex[v][a]));
    const real volume = volumeOf(i) * was.left;
    const int b = addIce(was.stuff, was.x, half, h, 0, was.fixed, was.ball);
    if (b < 0) return -1;
    const int l = body[b].lump;
    const Lump& o = frozen.lump[l];
    if (!was.ball) for (int k = 0; k < o.n[2]; k++) for (int j = 0; j < o.n[1]; j++) for (int x = 0; x < o.n[0]; x++) {
      const Vec3 c = o.middle(x, j, k);
      int in = 0;
      for (int m = 0; m < 27; m++) {
        const Vec3 y = c + Vec3{real(m % 3 - 1), real(m / 3 % 3 - 1), real(m / 9 - 1)} * (h / 3);
        for (int p = was.piece; p >= 0; p = piece[p].next) {
          const Polyhedron& s = piece[p].shape;
          bool inside = true;
          for (int f = 0; f < s.faces && inside; f++) inside = dot(s.face[f].normal, y) < s.face[f].distance;
          if (inside) { in++; break; }
        }
      }
      frozen.fill[o.at(x, j, k)] = real(in) / 27;
    }
    const real got = frozen.volume(l);
    if (got <= 0) { remove(b); return -1; }
    for (int e = o.first; e < o.first + o.total; e++) frozen.fill[e] = min(frozen.fill[e] * volume / got, real(1.02));
    frozen.lump[l].changed = true;
    body[b].q = was.q; body[b].v = was.v; body[b].w = was.w; body[b].temperature = stuff[was.stuff].melting;
    weigh(b);
    remove(i);
    return b;
  }
  // Cuts a piece into small blocks that hold together as before: fire spreads from one to the next.
  bool dice(int p) {
    static Vec3 seed[64];
    Vec3 lo = {1e30f, 1e30f, 1e30f}, hi = lo * -1;
    const Polyhedron& s = piece[p].shape;
    for (int v = 0; v < s.vertices; v++) for (int a = 0; a < 3; a++) lo[a] = min(lo[a], s.vertex[v][a]), hi[a] = max(hi[a], s.vertex[v][a]);
    int n[3], all = 1;
    real step = real(0.05);
    do { all = 1; for (int a = 0; a < 3; a++) n[a] = int((hi[a] - lo[a]) / step + real(0.5)), n[a] = n[a] < 1 ? 1 : n[a], all *= n[a]; step *= real(1.15); } while (all > 60);
    if (all < 2 || !spare(all)) return false;
    int put = 0;
    for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
      const Vec3 x = {lo.x + (hi.x - lo.x) * (i + real(0.5)) / n[0], lo.y + (hi.y - lo.y) * (j + real(0.5)) / n[1], lo.z + (hi.z - lo.z) * (k + real(0.5)) / n[2]};
      bool in = true;
      for (int f = 0; f < s.faces && in; f++) in = dot(s.face[f].normal, x) < s.face[f].distance;
      if (in) seed[put++] = x;
    }
    if (put < 2) return false;
    split(p, seed, put, false);
    return true;
  }
  // A piece has burnt out. What hung on it hangs no more.
  void ashes(int p) {
    const int i = piece[p].body;
    const bool still = body[i].fixed;
    const Vec3 at = body[i].x + body[i].q.matrix() * piece[p].centre;
    const real rest_ = piece[p].volume / piece[p].shrunk * real(0.01), wide = piece[p].radius;
    const int s = body[i].stuff;
    rouse(at, piece[p].radius * 2 + real(0.02));  // what lay on it has nothing to lie on any more
    for (int k = bonds - 1; k >= 0; k--) if (bond[k].a == p || bond[k].b == p) loosen(k);
    unlink(p);
    if (body[i].piece < 0) body[i].alive = false;
    else { separate(i); if (still) keepFixed(i); else weigh(i); body[i].calm = 0; }
    ash(s, at, rest_, wide);
  }

  // Thin metal, see sheet.hpp and shot.hpp.
  int addSheet(int material, Vec3 at, Vec3 half, bool fixed);

  // A bar along x or z (whichever is longer) that bends when overloaded.
  int addRod(int material, Vec3 at, Vec3 half, Vec3 velocity) {
    int i = newBody();
    if (i < 0 || rods >= maxRods) return -1;
    Body& b = body[i];
    b.x = at; b.v = velocity;
    b.stuff = material;
    b.rod = rods;
    Rod& r = rod[rods++];
    r.body = i;
    bool alongX = half.x >= half.z;
    real reach = alongX ? half.x : half.z;
    r.half[0] = half.y;
    r.half[1] = alongX ? half.z : half.x;
    r.count = int(clamp(2 * reach / real(0.03), 8, Rod::most));
    Vec3 t = alongX ? Vec3{1, 0, 0} : Vec3{0, 0, 1}, up = {0, 1, 0};
    for (int k = 0; k <= r.count; k++) {
      r.at[k] = t * (reach * (2 * real(k) / real(r.count) - 1));
      r.frame[k] = {{t, up, cross(t, up)}};
    }
    for (int k = 0; k < r.count; k++) {
      int p = newPiece();
      if (p < 0) return -1;
      r.piece[k] = p;
      piece[p].body = i;
      piece[p].next = b.piece;
      b.piece = p;
    }
    shape(r);
    for (int k = 1; k < r.count; k++) bond[bonds++] = {r.piece[k - 1], r.piece[k], {}, {}, 4 * r.half[0] * r.half[1], 0};
    weigh(i);
    return i;
  }

  // Opens the faces a bond covers, without breaking it.
  void expose(const Bond& b, bool fresh) {
    for (int side = 0; side < 2; side++) {
      Piece& q = piece[side ? b.b : b.a];
      Polyhedron& s = q.shape;
      q.carved |= !fresh;
      Vec3 n = side ? b.normal * -1 : b.normal;
      real d = side ? -b.distance : b.distance;
      for (int f = 0; f < s.faces; f++)
        if (s.face[f].neighbour >= 0 && dot(s.face[f].normal, n) > real(0.9995) && abs(s.face[f].distance - d) < real(2e-4)) s.face[f].neighbour = -1, s.face[f].fresh = fresh;
    }
  }
  // Pieces that no longer hang together become bodies of their own, moving as the whole did.
  void separate(int i);

  // A cone of grains at rest: the slope of a heap at rest is known beforehand, so there is nothing to wait for.
  int addHeap(int material, Vec3 top) {
    if (!dune.here()) {
      dune.open(material, size, stuff[material].friction, stuff[material].density);
      dune.body = newBody();
      if (dune.body >= 0) { Body& b = body[dune.body]; b.fixed = true; b.stuff = material; b.calm = Body::sleepAfter; b.x = {-9, -9, -9}; }
    }
    dune.cone(top, dune.slope * real(0.92));
    return 1;
  }

  // A heap of separate grains, slightly disordered.
  int addGrains(int material, Vec3 centre, Vec3 half, real radius, real apart = 1, Vec3 velocity = {}) {
    loose = material;
    int added = 0;
    real d = radius * real(2.02) * apart, row = d * real(0.8660254), layer = d * real(0.8164966);
    for (int j = 0; (j + real(0.5)) * layer < 2 * half.y; j++)
      for (int k = 0; (k + real(0.5)) * row < 2 * half.z; k++)
        for (int i = 0; (i + real(0.5)) * d < 2 * half.x; i++) {
          real shift = ((k + j) & 1) ? d / 2 : 0;
          Vec3 p = {radius + i * d + shift, radius + j * layer, radius + k * row + ((j & 1) ? row / 3 : 0)};
          if (p.x > 2 * half.x - radius * real(0.9) || p.z > 2 * half.z - radius * real(0.9)) continue;
          if (apart > 1) {  // a cloud is round
            const Vec3 off = {p.x / half.x - 1, p.y / half.y - 1, p.z / half.z - 1};
            if (dot(off, off) > 1) continue;
          }
          Vec3 jitter = Vec3{uniform(), uniform(), uniform()} * (radius * (real(0.02) + (apart - 1)));
          if (addBall(material, centre - half + p + jitter, radius * (real(0.86) + real(0.14) * uniform()), velocity) < 0) return added;
          added++;
        }
    return added;
  }

  // Heat of the blows of the last step: which body, where, how many joules.
  static constexpr int maxHeats = 4000;
  struct Heat { int body; Vec3 at; real joules; } heat_[maxHeats];
  int heats = 0;
  static constexpr int maxStrucks = 256;
  struct Struck { Vec3 at; real joules; int body; } struck[maxStrucks];  // solids of cells wait here for the next look at heat
  int strucks = 0;
  Dune dune;       // loose matter at rest on the floor
  Heap shelf[Ground::grounds - 1];  // and on other grounds: shelves, nooks
  Fall fall;       // and on its way from one to another; places are as the map lies
  Ground ground;
  Heap* heap_[Ground::grounds] = {&dune, &shelf[0], &shelf[1]};
  bool turns = false; real grid_ = real(0.01);  // whether the map follows the pull
  template <class F> void heaps(F&& f) { if (round()) return; if (dune.here()) f(dune); for (Heap& h : shelf) if (h.here()) f(h); }
  template <class F> void heaps(F&& f) const { if (round()) return; if (dune.here()) f(dune); for (const Heap& h : shelf) if (h.here()) f(h); }
  // The heap that catches what falls from here.
  Heap* below(real x, real y, real z) { Heap* best = nullptr; heaps([&](Heap& h) { if (!h.lies(x, z)) return; const real f = h.floor[h.column(x, z)]; if (f < y - real(1e-4) && (!best || f > best->floor[best->column(x, z)])) best = &h; }); return best; }
  // Loose matter of this kind in a room with these shelves (ground.add before). It may be pulled any way.
  void sand(int which, real friction, real slides, real packed_, real step, real coarse) {
    for (Heap* h : heap_) h->open(which, size, friction, packed_ / Heap::packed, step), h->smooth = slides, h->coarse = coarse; grid_ = step; turns = true; dune.flies = false; ground.lay(heap_, Ground::lie({0, 1, 0}, size), size, step); laid.clear();
  }
  static constexpr int centres = 2;
  Orb orb[centres]; Flight flight[centres]; Gravity<> laid;  // heaps around masses inside the room; what the maps are laid for
  bool round() const { return orb[0].on; }
  // A column along this ray.
  Lie ray(const Orb& o, Vec3 w) const { Lie q; q.from = o.middle; q.up = w; const Vec3 a = abs(w.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0}; q.right = Orb::unit(cross(a, w)); q.fore = cross(q.right, w); return q; }
  // The point that sand let go here falls to.
  int drawn(Vec3 x) const { int best = 0; real most = -1e9f; const Vec3 g = gravity.at(x); for (int n = 0; n < centres; n++) if (orb[n].on) { const Vec3 d = orb[n].middle - x; const real q = dot(g, d) / max(length(d), real(1e-6)); if (q > most) most = q, best = n; } return best; }
  // A mass inside the room draws from all sides: no one map lies across such a pull.
  bool inside(Vec3 x) const { return x.x > 0 && x.y > 0 && x.z > 0 && x.x < size.x && x.y < size.y && x.z < size.z; }
  // The pull has turned: maps are laid across it anew, and the sand stays where it was. Within a few degrees an even pull will do with the old map: what of it goes along the map just drives the sand.
  void turn_() {
    if (!turns) return; bool same = laid.count == gravity.count, in = false; for (int k = 0; k < gravity.count; k++) { const auto &a = gravity.mass[k], &b = laid.mass[k]; same &= k < laid.count && a.gm == b.gm && length(a.position - b.position) < real(1e-6) * length(a.position) + real(1e-6); in |= inside(a.position) && a.gm > 0; }
    if (same) return; const Vec3 pull = gravity.at(size * real(0.5)); const real g = length(pull); if (!in && !round()) { if (g < real(1e-6) || dot(pull, dune.lie.up) < -near_ * g) return; } laid = gravity;
    static Moving moving; static struct Piece { Vec3 x; real v; } piece[1 << 19]; int many = 0; auto keep = [&](Vec3 x, real v) { if (many < 1 << 19) piece[many++] = {x, v}; else piece[many - 1].v += v; };
    for (const Heap* h : heap_) Moving::take(*h, keep); for (Orb& o : orb) if (o.on) { scatter(o, keep); o.on = false; } for (Flight& f : flight) { f.each(keep); f.on = false; } fall.each(g, keep); fall.clear();
    if (in) { int n = 0; for (int k = 0; k < gravity.count && n < centres; k++) if (inside(gravity.mass[k].position) && gravity.mass[k].gm > 0) { orb[n].open(gravity.mass[k].position, gravity.mass[k].gm, gravity.mass[k].core, dune.slope, dune.density); reach(orb[n++]); } }
    const Lie lie = in || g < real(1e-6) ? dune.lie : Ground::lie(pull * (-1 / g), size); ground.lay(heap_, lie, size, grid_); moving.clear(dune.n[0] * dune.n[1]);
    if (in) hover(piece, many); else for (int k = 0; k < many; k++) moving.put(heap_, piece[k].x, piece[k].v);
    moving.settle(heap_); for (int i = 0; i < bodies; i++) if (!body[i].fixed) body[i].calm = 0;
  }
  // What of every ray is open: to a wall, or where something else pulls harder.
  void reach(Orb& o) {
    for (int e = 0; e < Orb::cells; e++) { const Vec3 w = Orb::net.way[e]; real to = 1e9f; for (int a = 0; a < 3; a++) if (abs(w[a]) > real(1e-6)) to = min(to, ((w[a] > 0 ? size[a] : 0) - o.middle[a]) / w[a]);
      const real step = to / 64; bool held = false; for (int k = 1; k <= 64; k++) { const bool in = dot(gravity.at(o.middle + w * (step * k)), w) <= 0; if (held && !in) { to = step * (k - 1); break; } held |= in; }  // right at the point its own pull is nothing, and the other mass has the upper hand there: the ray goes on
      real cut[2 * Ground::blocks + 2] = {0, to}; int many = 1;  // open stretches between shelves; a ray serves the longest
      for (int b = 0; b < ground.many; b++) { real in = 0, out = to; for (int a = 0; a < 3; a++) { const real s = 1 / (abs(w[a]) < real(1e-6) ? real(1e-6) : w[a]), p = (ground.block[b].low[a] - o.middle[a]) * s, q = (ground.block[b].high[a] - o.middle[a]) * s; in = max(in, min(p, q)); out = min(out, max(p, q)); } if (in >= out) continue;
        for (int k = many - 1; k >= 0; k--) { real &from = cut[2 * k], &till = cut[2 * k + 1]; if (out <= from || in >= till) continue; if (out < till && in > from) cut[2 * many] = out, cut[2 * many++ + 1] = till; if (in > from) till = in; else from = min(out, till); } }
      int best = 0; for (int k = 1; k < many; k++) if (cut[2 * k + 1] - cut[2 * k] > cut[2 * best + 1] - cut[2 * best]) best = k; o.stretch(e, cut[2 * best], cut[2 * best + 1]); }
  }
  // Pieces of sand hang on the rays they are on; each belongs to the point it is drawn to. What a shelf hides from both goes to the end of the ray nearest to it.
  template <class P> void hover(const P* piece, int many) {
    auto whose = [&](Vec3 x) { int best = 0; real far = -1; for (int n = 0; n < centres; n++) if (orb[n].on) { const Vec3 d = x - orb[n].middle; const real r = length(d), spare = (r > 0 ? orb[n].roof[Orb::cellAt(d)] : real(1)) - r; if (far == -1 || spare > far) far = spare, best = n; } return best; };
    for (int n = 0; n < centres; n++) if (orb[n].on) { const Vec3 mid = orb[n].middle; Vec3 low{1e9f, 1e9f, 1e9f}, high = low * real(-1); for (int k = 0; k < many; k++) if (whose(piece[k].x) == n) for (int a = 0; a < 3; a++) low[a] = min(low[a], piece[k].x[a] - mid[a]), high[a] = max(high[a], piece[k].x[a] - mid[a]); if (low.x > high.x) continue;
      const real edge = dune.d / 4; for (int a = 0; a < 3; a++) low[a] = max(low[a] - edge, -mid[a]), high[a] = min(high[a] + edge, size[a] - mid[a]); flight[n].open(mid, low, high, dune.d); for (int k = 0; k < many; k++) if (whose(piece[k].x) == n) flight[n].put(piece[k].x - mid, piece[k].v); }
  }
  // A heap in pieces: four to a cell across.
  template <class F> static void scatter(const Orb& o, F&& give) {
    for (int e = 0; e < Orb::cells; e++) if (const real from = o.bed[e], deep = o.high[e] - from; deep > real(1e-6)) { const int k = int(deep / real(0.005)) + 1; for (int c = 0; c < k; c++) { const real a = from + deep * c / k, b = from + deep * (c + 1) / k, mid = (a + b) / 2; for (int s = 0; s < 4; s++) give(o.middle + Orb::unit(Orb::net.way[e] + Orb::net.along[e][0] * (Orb::net.width[e][1] * (s & 1 ? real(.25) : real(-.25))) + Orb::net.along[e][1] * (Orb::net.width[e][0] * (s & 2 ? real(.25) : real(-.25)))) * mid, o.room(e, a, b) / 4); } }
  }
  static constexpr real near_ = real(0.996);  // cosine: five degrees
  Meeting meeting;
  real frame = 0;  // length of the step now
  int dusts = 0;   // grains of it in flight
  // What is too small for a lattice of cells. A splinter of ice is a grain; a scrap of what sets from melt is a thin flake or a bead that
  // sticks where it lies, and goes on as set drops of its liquid (Water::scraps_), not as a ball.
  struct Scrap { Vec3 x, v; real volume, temperature; int stuff; } scrap[256];
  int scraps = 0;
  // Returns whether it has found its place.
  bool splinter(int s, Vec3 x, real volume, Vec3 v, Vec3 spin, real temperature, const Quat* q = nullptr) {
    if (stuff[s].liquid > 0 && scraps < 256) { scrap[scraps++] = {x, v, volume, temperature, s}; return true; }
    const int g = addBall(s, x, real(0.62035) * exp(log(volume) / 3), v);
    if (g < 0) return false;
    body[g].temperature = temperature; body[g].w = spin; body[g].angular = true;
    if (q) body[g].q = *q;
    return true;
  }
  real crumbled = 0;  // kg of crumbs too fine to be bodies: they go on as drops

  // A magic fan: it makes air in front of it move, out of nowhere, and that is the one law it breaks. Beyond the fan the stream
  // goes by the laws of air (air.hpp): it is held up by what stands in its way and flows round it. Where a scene has no air of its
  // own in cells, the formula of a free jet stands for it.
  struct Wind {
    static constexpr real air = real(1.2);  // kg/m3
    bool on = false;
    Vec3 at, along;  // the source and a unit direction
    real speed = 0, radius = real(0.18);
    Vec3 operator()(Vec3 x) const {
      const Vec3 d = x - at;
      const real far = dot(d, along);
      if (far < 0) return {};
      const Vec3 off = d - along * far;
      const real wide = radius + far * real(0.1);  // a free jet widens by about a tenth
      return along * (speed * radius / wide * exp(-dot(off, off) / (wide * wide)));
    }
  } wind;
  // The stream of air as it is computed in cells, when it is; and what its pressure does to bodies that are large in those cells.
  struct Stream {
    bool on = false;
    const void* self = nullptr;
    Vec3 (*at)(const void*, Vec3) = nullptr;
    real cell = 0;
    unsigned char seen[maxBodies];  // 0: finer than cells, 1: stands in them but is thin, 2: large
    Vec3 force[maxBodies], torque[maxBodies];
  } stream;
  Vec3 breath(Vec3 x) const { return stream.on ? stream.at(stream.self, x) : wind.on ? wind(x) : Vec3{}; }
  // A stream carries heat off faster than still air: along a plate 3.9 sqrt(v / L), W/(m2 K).
  real swept(int i) const {
    if (!walls || body[i].radius < real(0.008)) return 0;
    const Body& b = body[i];
    const real ahead = stream.on && stream.seen[i] ? b.radius + stream.cell : real(0);
    const Vec3 u = ahead > 0 ? breath(b.x + Vec3{0, ahead, 0}) - b.v : breath(b.x) - b.v;
    const real v = length(u);
    return v > real(0.5) ? real(3.9) * sqrt(v / (2 * b.radius)) : real(0);
  }
  // Air presses on everything that moves through it or stands in its way.
  void blow(real dt) {
    if (!walls) return;
    const bool windy = stream.on || wind.on;
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      if (!b.alive || b.fixed || b.inverseMass <= 0) continue;
      if (!windy && dot(b.v, b.v) + dot(b.w, b.w) * b.radius * b.radius < 4) continue;  // slower than 2 m/s it is not felt
      Vec3 force, torque;
      const int seen = stream.on ? stream.seen[i] : 0;
      const real ahead = seen ? stream.cell * real(1.5) : real(0);  // close to a body that stands in cells air has already given way
      if (seen == 2) force = stream.force[i], torque = stream.torque[i];
      else if (b.ball || b.lump >= 0) {
        Vec3 u = breath(b.x) - b.v;
        if (seen) { Vec3 way = b.v; if (dot(way, way) < real(1e-4)) way = {0, 1, 0}; u = breath(b.x + way * ((b.radius + ahead) / length(way))) - b.v; }
        const real wide = b.ball ? b.radius : real(0.62) * exp(log(max(volumeOf(i), real(1e-9))) / 3);
        force = u * (real(0.5) * Wind::air * (b.ball ? real(0.47) : real(1)) * real(3.1416) * wide * wide * length(u));
      } else {
        const Mat3 r = b.q.matrix();
        for (int p = b.piece; p >= 0; p = piece[p].next) for (int f = 0; f < piece[p].shape.faces; f++) {
          const Face& a = piece[p].shape.face[f];
          if (a.neighbour >= 0) continue;
          real area;
          const Vec3 c = r * piece[p].shape.middle(a, area), n = r * a.normal;
          const real u = dot(breath(b.x + c + n * ahead) - b.at(c), n);  // pressure on the windward side, a weaker pull on the lee one
          const Vec3 push = n * (real(0.5) * Wind::air * area * u * abs(u) * (u < 0 ? real(1) : real(0.3)));
          force += push; torque += cross(c, push);
        }
      }
      if (b.asleep() && length(force) * b.inverseMass < 1) continue;
      if (length(force) * b.inverseMass > 1) b.calm = 0;
      Vec3 gains = force * (b.inverseMass * dt);
      const real most = length(b.v) + 40 * dt * 60, much = length(gains);  // air never throws a crumb faster than it flows itself
      if (seen < 2) { const real fast = length(breath(b.x) - b.v); if (much > fast && much > 0) gains = gains * (fast / much); }
      else if (much > most) gains = gains * (most / much);
      b.push += gains;
      b.twist += b.inverseInertia * torque * dt;
    }
  }
  void step(real dt) {
    bool still = true;
    for (int i = 0; i < bodies && still; i++) still = !body[i].alive || body[i].fixed || body[i].asleep();
    if (dune.here()) loosen_(dt);
    if (still && !wind.on && !stream.on) return;  // nothing moves: there is nothing to compute
    blow(dt);
    attract(dt);
    shots(dt);
    // Small steps make a heap of thin plates come to rest (Macklin et al. 2019): with 5 they trembled for ever, with 12 never.
    // Where contacts are many, as in a crowd of grains, time does not allow it.
    substeps = contacts > 6000 ? 5 : contacts > 2500 ? 8 : 12;
    skips = 0;
    for (int bent = 0;;) {
      collide(dt);
      remember();
      solve(dt);
      if (bent < maxSkips && overload(dt)) { bent++; continue; }  // steel gives way by bending or tearing
      if (!findBlow(dt)) break;
      recall();  // the body gives way instead of stopping the blow: replay the moment with the broken pieces
      body[target].blown = true;  // its pieces inherit this, so every body breaks at most once in a step and the loop ends
      breakUp();
    }
    skips = 0;
    for (int i = 0; i < bodies; i++) body[i].flown = body[i].blown = false;
    for (int i = 0; i < heats; i++) {
      Body& b = body[heat_[i].body];
      if (!b.alive) continue;
      if (b.lump >= 0) { if (strucks < maxStrucks) struck[strucks++] = {back(b.q.matrix(), heat_[i].at - b.x), heat_[i].joules, heat_[i].body}; }  // warmed where it was struck
      else {
        b.temperature += heat_[i].joules / (stuff[b.stuff].density * volumeOf(heat_[i].body) * stuff[b.stuff].heatCapacity);
        inner.heat(*this, heat_[i].body, heat_[i].at, heat_[i].joules);
      }
    }
    pit();
    // A flake thinner than a cell has hardly any skin to stand on: it goes on as a crumb of the same mass.
    for (int l = 0; l < Frozen::maxLumps; l++) {
      const int i = frozen.lump[l].body;
      if (i >= 0 && !frozen.lump[l].changed && frozen.lump[l].knobs < 10 && !body[i].fixed && frozen.volume(l) < real(6e-5)) crumbled += pellet(i) * stuff[body[i].stuff].density;
    }
    settle(dt);
    if (dune.here()) sift();
    gather(dt);
  }

  // Signed distance from the surface of a piece (free faces only), and the free face it was measured to.
  static real depth(const Piece& p, Vec3 x, int& face, real tolerance) {
    real most = -1e30f;
    face = -1;
    for (int f = 0; f < p.shape.faces; f++) {
      const Face& a = p.shape.face[f];
      real s = dot(a.normal, x) - a.distance;
      if (a.neighbour >= 0) { if (s > tolerance) return 1e30f; continue; }
      if (s > most) most = s, face = f;
    }
    return face < 0 ? real(1e30f) : most;
  }

  // Mass, centre and inertia of a lump from its pieces. The origin of the frame moves to the centre of mass.
  // What a piece weighs now against what it weighed when dry as a room: coal, and water in its pores.
  real remains(int p, int s) const { return (max(1 - piece[p].burnt, real(0.01)) + piece[p].damp * max(1 - piece[p].burnt, 0) - stuff[s].soaks / 12 * max(1 - piece[p].burnt, 0)) / piece[p].shrunk; }
  // Wood that chars draws together to about half its volume, more across than along where it is held by its neighbours, and cracks part it
  // from them. Then coal, as dense as before, burns away from the outside. Ash falls off as it goes.
  bool shrivel(int i, int p) {
    Piece& o = piece[p];
    const real coal = stuff[body[i].stuff].ash, gives = 1 - coal, left = 1 - o.burnt;
    const real wants = o.burnt < gives ? 1 - real(0.5) * o.burnt / gives : real(0.5) * max(left, real(0.01)) / coal, ratio = wants / o.shrunk;
    if (ratio > real(0.97)) return false;
    Vec3 lo = Vec3{1, 1, 1} * real(1e9), hi = lo * -1;
    for (int v = 0; v < o.shape.vertices; v++) for (int a = 0; a < 3; a++) lo[a] = min(lo[a], o.shape.vertex[v][a]), hi[a] = max(hi[a], o.shape.vertex[v][a]);
    bool held[3][2] = {};
    for (int f = 0; f < o.shape.faces; f++) if (o.shape.face[f].neighbour >= 0) for (int a = 0; a < 3; a++) if (abs(o.shape.face[f].normal[a]) > real(0.7)) held[a][o.shape.face[f].normal[a] > 0] = true;
    real gives_[3], all = 0;
    for (int a = 0; a < 3; a++) gives_[a] = held[a][0] && held[a][1] ? real(0.15) : held[a][0] || held[a][1] ? real(0.6) : real(1), all += gives_[a];
    Vec3 scale, hold;
    for (int a = 0; a < 3; a++) scale[a] = exp(log(ratio) * gives_[a] / all), hold[a] = held[a][0] == held[a][1] ? (lo[a] + hi[a]) / 2 : held[a][1] ? hi[a] : lo[a];
    o.shape.squeeze(hold, scale);
    o.shrunk *= ratio;
    o.carved = true;
    const Vec3 at = body[i].x + body[i].q.matrix() * o.centre;
    rouse(at, o.radius * 2 + real(0.02));
    body[i].calm = 0;
    if (left < coal * (real(0.75) - real(0.25) * o.shed) && o.shed < 3) { o.shed++; ash(body[i].stuff, at, o.volume / o.shrunk * real(0.01), o.radius); }
    return true;
  }
  void ash(int s, Vec3 at, real volume, real wide) {
    const int g = addBall(s, at + Vec3{uniform() - real(0.5), uniform() - real(0.5), uniform() - real(0.5)} * wide, real(0.62035) * exp(log(volume) / 3), {});
    if (g >= 0) body[g].temperature = 600, body[g].angular = true;
  }
  void weigh(int i) {
    Body& b = body[i];
    Moments all;
    if (b.lump >= 0) all = frozen.moments(b.lump);
    for (int p = b.piece; p >= 0; p = piece[p].next) all.add(piece[p].shape, remains(p, b.stuff));
    if (all.volume <= 0) return;
    Vec3 c = all.centre();
    Mat3 r = b.q.matrix();
    b.x += r * c;
    b.v = b.at(r * c);
    b.radius = 0;
    if (b.lump >= 0) {
      Lump& l = frozen.lump[b.lump];
      l.corner = l.corner - c;
      if (l.changed) frozen.dress(b.lump);
      else {
        for (int k = 0; k < l.knobs; k++) frozen.knob[l.knob + k].at = frozen.knob[l.knob + k].at - c;
        for (int k = 0; k < frozen.corners[b.lump]; k++) frozen.corner[frozen.cornerFirst[b.lump] + k].at = frozen.corner[frozen.cornerFirst[b.lump] + k].at - c;
      }
      for (int k = 0; k < l.knobs; k++) b.radius = max(b.radius, length(frozen.knob[l.knob + k].at));
      b.radius += l.h;
    }
    for (int p = b.piece; p >= 0; p = piece[p].next) {
      Piece& s = piece[p];
      s.shape.move(c * -1);
      s.shift += c;
      Moments m;
      m.add(s.shape);
      s.volume = m.volume;
      if (s.whole <= 0) s.whole = m.volume;
      s.centre = m.centre();
      s.radius = 0;
      for (int k = 0; k < s.shape.vertices; k++) {
        b.radius = max(b.radius, length(s.shape.vertex[k]));
        s.radius = max(s.radius, length(s.shape.vertex[k] - s.centre));
      }
    }
    for (int k = 0; k < bonds; k++) if (piece[bond[k].a].body == i) bond[k].centre = bond[k].centre - c, bond[k].distance -= dot(bond[k].normal, c);
    if (b.piece >= 0) { real whole = 0; for (int p = b.piece; p >= 0; p = piece[p].next) whole += piece[p].volume; b.left = all.volume / whole; }
    real density = stuff[b.stuff].density;
    b.inverseMass = b.fixed ? 0 : 1 / (density * all.volume);
    b.localInverse = b.fixed ? Sym3{} : inverse(all.inertia() * density);
    turnInertia(b);
    if (b.sheet >= 0) sheet[b.sheet].origin = sheet[b.sheet].origin - c;
    if (b.rod >= 0) {
      Rod& r = rod[b.rod];
      for (int k = 0; k <= r.count; k++) r.at[k] = r.at[k] - c;
      join(r);
    }
  }
  void resize(int i, real radius) {  // of a ball that thaws
    Body& b = body[i];
    b.radius = radius;
    b.inverseMass = b.fixed ? 0 : 1 / (stuff[b.stuff].density * volumeOf(i));
    const real spin = b.inverseMass / (real(0.4) * radius * radius);
    b.localInverse = b.inverseInertia = {spin, spin, spin, 0, 0, 0};
  }
  real volumeOf(int i) const {
    const Body& b = body[i];
    if (b.ball) return real(4.18879) * b.radius * b.radius * b.radius;
    if (b.lump >= 0) return frozen.volume(b.lump);
    real v = 0;
    for (int p = b.piece; p >= 0; p = piece[p].next) v += piece[p].volume;
    return v;
  }
  void wake(int i) { body[i].calm = 0; }
  void rouse(Vec3 at, real reach) { for (int i = 0; i < bodies; i++) if (body[i].alive && !body[i].fixed && length(body[i].x - at) < reach + body[i].radius) wake(i); }
  void remove(int i) {
    for (int p = body[i].piece; p >= 0;) { int n = piece[p].next; freePiece(p); p = n; }
    if (body[i].lump >= 0) frozen.release(body[i].lump), body[i].lump = -1;
    body[i].alive = false;
    body[i].piece = -1;
  }

 private:
 public:
  bool speck_(const Body& b) const { return speck(b); }
 private:
  bool speck(const Body& b) const;
  void attract(real dt);
  int cover(int i, int stuff);
  void reckon(int m);
  void gather(real dt);
  void mantleContacts(real dt);
  void slabs(Sheet& s);
  void fallApart(int k);
  real carve(int i, const Vec3* normal, const real* distance, int planes);
  real drill(int i, Vec3 from, Vec3 way, real radius, real deep, real end);
  void unlink(int p);
  bool spare(int want) const { for (int i = 0; i < maxPieces && want > 0; i++) want -= i >= pieces || piece[i].body == -1; return want <= 0; }
  static real shared(const Polyhedron& s, const Face& a, const Polyhedron& other, Vec3& centre);
  real hardnessOf(int s, real temperature, real rate) const;
  void spray(int stuff, Vec3 at, Vec3 way, real speed, real volume, real temperature, Vec3 own);
  bool chord(int j, Vec3 x, Vec3 way, real far, real& in, real& out) const;
  bool meets(int j, Vec3 x, Vec3 u, real radius, real dt, real& t) const;
  static Vec3 back_(const Mat3& r, Vec3 v);
  void shots(real dt);
  void fly(int i, real dt);
  void kick(int j, Vec3 at, Vec3 push);
  void dent(int i, int j, Vec3& x);
  void strike(int i, int j, Vec3& x, real deep);
  void keepFixed(int j);
  void bore(Vec3 x, Vec3 way, real radius, real deep, real temperature, int stuff, Vec3 out);
  int newBody() {
    for (int i = bodies < maxBodies ? bodies : 0; i < maxBodies; i++) {
      if (i < bodies && body[i].alive) continue;
      body[i] = Body{};
      body[i].alive = true;
      if (i >= bodies) bodies = i + 1;
      return i;
    }
    return -1;
  }
  int newPiece() {
    for (int i = 0; i < maxPieces; i++) {
      if (i < pieces && piece[i].body != -1) continue;
      if (i >= pieces) pieces = i + 1;
      piece[i].body = -2;
      piece[i].next = -1;
      piece[i].shift = {};
      piece[i].melted = 0;
      piece[i].skin = 293; piece[i].burnt = 0; piece[i].damp = 0; piece[i].shrunk = 1; piece[i].shed = 0;
      piece[i].carved = false;
      piece[i].whole = 0;
      return i;
    }
    return -1;
  }
  void freePiece(int p) {
    piece[p].body = -1;
    for (int k = 0; k < bonds;) if (bond[k].a == p || bond[k].b == p) bond[k] = bond[--bonds]; else k++;
  }
  static void turnInertia(Body& b) {
    if (!b.ball) b.inverseInertia = congruent(b.q.matrix(), b.localInverse);
  }

  // --- finding contacts -----------------------------------------------------------------------------------------
  // Contacts are seen a whole frame ahead, when the bodies may still be far apart: how far the point of a stands from the point of b it will meet.
  Vec3 between(int a, int b, Vec3 normal, real gap) const {
    if (gap <= 0) return {};
    const Vec3 u = body[a].v - (b >= 0 ? body[b].v : Vec3{});
    const real into = -dot(u, normal);
    return into * frame > gap ? u * (-gap / into) : normal * gap;
  }
  void touch(int a, int b, int feature, Vec3 at, Vec3 normal, real gap, bool onB = false) {
    for (int i = 0; i < skips; i++) if ((a == skip[i][0] && b == skip[i][1]) || (a == skip[i][1] && b == skip[i][0])) return;
    if (contacts >= maxContacts || body[a].flown || (b >= 0 && body[b].flown) || ties.hold(a, b)) return;
    const Stuff &s = stuff[body[a].stuff], &t = b >= 0 ? stuff[body[b].stuff] : pane >= 0 ? stuff[pane] : s;
    Contact& c = contact[contacts];
    c = Contact{};
    c.a = a; c.b = b; c.feature = feature;
    c.normal = normal;
    c.round = body[a].ball && (b < 0 || body[b].ball);
    c.ra = at - body[a].x;
    if (b >= 0) c.rb = at - body[b].x;
    const Vec3 apart = between(a, b, normal, gap);
    c.onA = onB ? c.ra + apart : c.ra;
    c.onB = onB ? c.rb : c.rb - apart;
    c.gap = gap;
    c.friction = min(s.friction, t.friction);  // the softer of the two slips over itself: the same rule as in the law of solids (engine/solid/meet.hpp)
    real r = body[a].ball ? body[a].radius : real(0);
    if (b >= 0 && body[b].ball) r = r > 0 ? min(r, body[b].radius) : body[b].radius;
    // a splinter is counted as a ball, but it has corners and does not roll like one
    const bool angular = (body[a].ball && body[a].angular) || (b >= 0 && body[b].ball && body[b].angular);
    c.rolling = max(max(s.rolling, t.rolling), angular ? real(0.3) : real(0)) * r;
    c.bounce = min(s.bounce, t.bounce);
    int old = memory.find(a, b, feature);
    if (old >= 0) {
      c.normalPush = past[old].push;
      c.tangentPush = past[old].tangent - normal * dot(past[old].tangent, normal);
      c.spinPush = past[old].spin;
    }
    contacts++;
  }
  // Two bodies need only a few points of support: the deepest one, then those farthest from the chosen.
  // Yesterday's points are preferred, so that a body at rest is held by the same points all the time.
  struct Point { int feature; Vec3 at, normal; real gap; bool onB, old, taken; };
  static constexpr int maxPoints = 512;
  Point point[maxPoints];
  int points = 0;
  void offer(int a, int b, int feature, Vec3 at, Vec3 normal, real gap, bool onB = false) {  // onB: at lies on b, otherwise on a
    int to = points;
    if (points < maxPoints) points++;
    else {  // full: the least pressed one gives way, or a sheet of a thousand corners would sink with those that found no room
      to = 0;
      for (int i = 1; i < points; i++) if (point[i].gap > point[to].gap) to = i;
      if (point[to].gap <= gap) return;
    }
    point[to] = {feature, at, normal, gap, onB, memory.find(a, b, feature) >= 0, false};
  }
  void choose(int a, int b, int most) {
    if (points <= most) { for (int i = 0; i < points; i++) touch(a, b, point[i].feature, point[i].at, point[i].normal, point[i].gap, point[i].onB); points = 0; return; }
    static real apart[maxPoints];
    int next = 0;
    for (int i = 0; i < points; i++) {
      apart[i] = 1e30f;
      if (point[i].gap < point[next].gap) next = i;
    }
    for (int k = 0; k < most; k++) {
      const Point p = point[next];
      point[next].taken = true;
      touch(a, b, p.feature, p.at, p.normal, p.gap, p.onB);
      real best = -1;
      for (int i = 0; i < points; i++) {
        if (point[i].taken) continue;
        Vec3 d = point[i].at - p.at, n = point[i].normal - p.normal;
        apart[i] = min(apart[i], length(d) + real(0.05) * length(n));
        real worth = apart[i] * (point[i].old ? real(1.5) : real(1)) - 2 * max(point[i].gap, 0) + max(-point[i].gap, 0);
        if (worth > best) best = worth, next = i;
      }
      if (best <= real(0.004)) break;
    }
    points = 0;
  }
  static bool resting(const Body& b) { return b.fixed || b.asleep(); }
  real margin(const Body& a, real dt) const { return real(0.002) + (length(a.v) + length(a.w) * (a.ball ? real(0) : a.radius)) * dt; }

  void collide(real dt) {
    frame = dt;
    memory.clear();
    for (int i = 0; i < contacts; i++) {
      past[i] = {contact[i].normalPush, contact[i].tangentPush, contact[i].spinPush};
      if (contact[i].normalPush > 0) memory.put(contact[i], i);
    }
    contacts = 0;
    vesselContacts(dt);
    duneContacts(dt);
    mantleContacts(dt);
    sortGrains(dt);
    grainContacts(dt);
    lumpContacts(dt);
  }

  // --- heaps -----------------------------------------------------------------------------------------------------
  // Places on the skin of a body that press into a heap. Each is held as if by a hard floor until the ground there yields.
  template <class F>
  void soles(int i, F&& f) const {  // f(place, outward normal, area, feature)
    const Body& b = body[i];
    if (b.ball) {
      constexpr int many = 48;
      const real area = real(12.566) * b.radius * b.radius / many;
      for (int k = 0; k < many; k++) {  // a spiral over the sphere
        const real y = 1 - 2 * (k + real(0.5)) / many, r = sqrt(1 - y * y), a = real(k) * real(2.39996);
        const Vec3 u = {r * cosine(a), y, r * cosine(a - real(1.5708))};
        f(b.x + u * b.radius, u, area, k);
      }
      return;
    }
    const Mat3 r = b.q.matrix();
    if (b.lump >= 0) {
      const Lump& l = frozen.lump[b.lump];
      const real area = real(12.566) * b.radius * b.radius * real(0.5) / max(real(l.knobs), 1);
      for (int k = 0; k < l.knobs; k++) f(b.x + r * frozen.knob[l.knob + k].at, r * frozen.knob[l.knob + k].normal, area, k);
      return;
    }
    for (int p = b.piece; p >= 0; p = piece[p].next) for (int e = 0; e < piece[p].shape.faces; e++) {
      const Face& w = piece[p].shape.face[e];
      if (w.neighbour >= 0) continue;
      real area;
      const Vec3 c = piece[p].shape.middle(w, area);
      const int parts = w.count + 1;
      f(b.x + r * c, r * w.normal, area / parts, p * 512 + e * 12);
      for (int k = 0; k < w.count; k++) f(b.x + r * (c + (piece[p].shape.vertex[piece[p].shape.loop[w.first + k]] - c) * real(0.8)), r * w.normal, area / parts, p * 512 + e * 12 + 1 + k % 11);
    }
  }
  bool dust(const Body& b) const { return b.ball && b.stuff == dune.stuff && b.radius < real(0.012); }
  void duneContacts(real dt) { if (round()) { for (Orb& o : orb) if (o.on) lean(o, dt); return; } heaps([&](const Heap& h) { press(h, dt); }); }
  void press(const Heap& dune, real dt) {
    const real g = length(gravity.at(size * real(0.5)));
    for (int i = 0; i < bodies; i++) {
      const Body& b = body[i];
      if (!b.alive || resting(b) || dust(b)) continue;
      const Vec3 at = dune.lie.in(b.x); const real around = level(dune, at, b.radius); if (at.y - b.radius > around + real(0.3)) continue;
      real wide = 0;
      soles(i, [&](Vec3 x_, Vec3 n_, real area, int) { const Vec3 x = dune.lie.in(x_), n = dune.lie.turn(n_); if (n.y < real(-0.2) && x.y < dune.at(x.x, x.z) + real(0.002)) wide += area * -n.y; });
      wide = sqrt(wide);
      soles(i, [&](Vec3 x_, Vec3 n_, real area, int feature) {
        const Vec3 x = dune.lie.in(x_), n = dune.lie.turn(n_); if (x.x < 0 || x.z < 0 || x.x > dune.n[0] * dune.d || x.z > dune.n[1] * dune.d) return;
        const int e = dune.column(x.x, x.z); if (dune.none[e] || dune.wide[e] > 0 || x.y < dune.floor[e] || x.y > dune.roof[e]) return;
        const real over = x.y - dune.at(x.x, x.z);
        const real fast = max(dot(b.at(x_ - b.x), n_), 0);
        if (over > real(0.0015) + fast * dt || n.y > real(0.5)) return;
        const int had = contacts;
        touch(i, -1, 1 << 20 | feature, x_, n_ * -1, max(over, 0));
        if (contacts == had) return;
        Contact& c = contact[had];
        // At speed the ground must also be thrown aside: rho v^2.
        yields(c, b, (dune.bears(around - x.y, wide, g, dune.soaked(e)) + dune.density * fast * fast) * area * dt);
      });
    }
  }
  // A place where a body stands on sand that bears no more than `most`, N s.
  void yields(Contact& c, const Body& b, real most) const {
    c.most = most / real(substeps);
    // Yesterday's push of a blow must not throw the body back: loose ground gives nothing back.
    if (length(b.v) > real(0.25)) c.normalPush = 0, c.tangentPush = c.spinPush = {};
    c.normalPush = min(c.normalPush, c.most); c.friction = min(sqrt(stuff[b.stuff].friction * dune.slope), dune.slope); c.bounce = 0;
    c.rolling = b.ball ? real(0.25) * b.radius : real(0); c.round = false;  // it stands in its own dent
  }
  // Mean height of the heap around a body.
  real level(Vec3 x, real radius) const { return level(dune, x, radius); }
  static real level(const Heap& dune, Vec3 x, real radius) {
    real sum = 0; int many = 0;  // x as the map lies
    for (int k = 0; k < 8; k++) { const real a = real(k) * real(0.785398), r = radius * real(1.25) + real(0.01), h = dune.at(x.x + r * cosine(a), x.z + r * cosine(a - real(1.5708))); if (h > real(-1e8)) sum += h, many++; }
    return many ? sum / many : real(-1e9);
  }
  // The lowest and the highest point of a body in a column of the map.
  bool span(const Lie& lie, int i, real x, real z, real& low, real& high_) const {
    const Body& b = body[i]; const Vec3 o = lie.in(b.x);
    low = 1e30f; high_ = -1e30f;
    if (b.ball) {
      const real h2 = b.radius * b.radius - (x - o.x) * (x - o.x) - (z - o.z) * (z - o.z);
      if (h2 <= 0) return false;
      low = o.y - sqrt(h2); high_ = o.y + sqrt(h2);
      return true;
    }
    const Mat3 r = b.q.matrix();
    const Vec3 from = back(r, lie.out({x, 0, z}) - b.x), way = back(r, lie.up);
    for (int p = b.piece; p >= 0; p = piece[p].next) {
      real in = -1e30f, out = 1e30f;
      for (int f = 0; f < piece[p].shape.faces && in < out; f++) {
        const Face& w = piece[p].shape.face[f];
        const real gap = dot(w.normal, from) - w.distance, pace = dot(w.normal, way);
        if (abs(pace) < real(1e-6)) { if (gap > 0) out = in; continue; }
        if (pace < 0) in = max(in, -gap / pace); else out = min(out, -gap / pace);
      }
      if (in < out) low = min(low, in), high_ = max(high_, out);
    }
    return low < high_;
  }
  // What a body sinking into a heap pushes away goes to the rim around it; at speed a part of it flies.
  void loosen_(real dt) {
    turn_(); if (round()) { around(dt); return; } const Vec3 force = gravity.at(size * real(0.5)); const Vec3 pull = dune.lie.turn(force); const real g = -pull.y;
    heaps([&](Heap& h) { aside(h); });
    if (dune.here() && (wind.on || stream.on)) erode(dt);
    int which = 0;
    heaps([&](Heap& h) { which++; if (g > 0) h.drain(dt, g, [&](real x, real z, real v, real speed, real) { lost[0] += v; lost[1] += v * x; lost[2] += v * z; lost[3] = speed; lost[4] += v * h.floor[h.column(x, z)]; }); if (lost[0] > 0 && !fall.leave(which, lost[1] / lost[0], lost[4] / lost[0], lost[2] / lost[0], lost[3], lost[0], dt, h.lie)) h.sow(lost[1] / lost[0], lost[2] / lost[0], 0, lost[0]); for (real& q : lost) q = 0; });
    if (g > 0) fall.live(dt, [&](const Fall::Stream&) { return g; }, [&](const Fall::Stream& s, const Fall::Portion& p) { const Heap* h = below(p.x, s.y, p.z); return h ? h->level(h->column(p.x, p.z)) : real(-1e9); }, [&](const Fall::Stream& s, const Fall::Portion& p, real radius) { below(p.x, s.y, p.z)->sow(p.x, p.z, radius, p.volume); });
    heaps([&](Heap& h) { if (g > 0) h.drop_(dt, g); h.seep(dt); lid(h); h.slide(dt, pull); });
  }
  // --- heaps around centres ---
  void around(real dt) {
    auto pull = [&](Vec3 x) { return gravity.at(x); };
    for (Orb& o : orb) if (o.on) { aside(o); o.clear(); near(o, [&](int i, int e, real low, real top) { (void)i; o.cover(e, low, top); }, false); }
    fall.live(dt, [&](const Fall::Stream& s) { return length(gravity.at(s.lie.out({0, s.y * real(0.6), 0}))); }, [&](const Fall::Stream& s, const Fall::Portion&) { return orb[s.home].at(s.lie.up); }, [&](const Fall::Stream& s, const Fall::Portion& p, real radius) { orb[s.home].sow(s.lie.up, radius, p.volume); });
    for (int n = 0; n < centres; n++) { flight[n].live(dt, orb[n]); orb[n].live(dt, pull); }
  }
  // Rays that meet a body: f(body, ray, where it enters, where it leaves).
  template <class F> void near(const Orb& o, F&& f, bool awake) const {
    for (int i = 0; i < bodies; i++) { const Body& b = body[i]; if (!b.alive || b.fixed || (awake && resting(b)) || b.lump >= 0) continue; const Vec3 d = b.x - o.middle; const real far = length(d), wide = far > b.radius ? sqrt(far * far - b.radius * b.radius) / far : real(-1); 
      for (int e = 0; e < Orb::cells; e++) { if (far > b.radius && dot(Orb::net.way[e], d) < wide * far) continue; real low, top; if (span(ray(o, Orb::net.way[e]), i, 0, 0, low, top) && top > 0) f(i, e, low, top); } }
  }
  void aside(Orb& o) {
    int now = -1; real moved = 0; static bool own[Orb::cells]; auto done = [&] { if (now >= 0 && moved > 0) { const Body& b = body[now]; const Vec3 d = b.x - o.middle; o.rim(length(d) > 0 ? Orb::unit(d) : Vec3{1, 0, 0}, b.radius, moved, [&](int e) { return !own[e]; }); } for (bool& q : own) q = false; moved = 0; };
    done(); near(o, [&](int i, int e, real low, real top) { if (i != now) done(), now = i; own[e] = true; const real h = o.high[e], left = max(low, o.bed[e]); if (top < h || h - left < real(0.0003)) return; moved += o.room(e, left, h); o.high[e] = left; o.restless = true; }, true); done();
  }
  // Bodies on a heap around a point: as `press`.
  void lean(const Orb& o, real dt) {
    for (int i = 0; i < bodies; i++) {
      const Body& b = body[i]; if (!b.alive || resting(b) || dust(b) || b.fixed) continue; const Vec3 d = b.x - o.middle; const real far = length(d); if (far < real(1e-6)) continue; const Vec3 up = d * (1 / far); real around_ = 0; const Lie l = ray(o, up);
      for (int k = 0; k < 8; k++) { const real a = real(k) * real(0.785398), r = b.radius * real(1.25) + real(0.01); around_ += o.at(Orb::unit(d + l.right * (r * cosine(a)) + l.fore * (r * cosine(a - real(1.5708))))) / 8; } if (far - b.radius > around_ + real(0.3)) continue;
      const real g = length(gravity.at(b.x)); real wide = 0; auto each = [&](auto&& f) { soles(i, [&](Vec3 x, Vec3 n, real area, int feature) { const Vec3 q = x - o.middle; const real r = length(q); if (r < real(1e-6)) return; const Vec3 w = q * (1 / r); f(x, n, area, feature, r, dot(n, w), r - o.at(w)); }); };
      each([&](Vec3, Vec3, real area, int, real, real in, real over) { if (in < real(-0.2) && over < real(0.002)) wide += area * -in; }); wide = sqrt(wide);
      each([&](Vec3 x, Vec3 n, real area, int feature, real r, real in, real over) { const real fast = max(dot(b.at(x - b.x), n), 0); if (over > real(0.0015) + fast * dt || in > real(0.5)) return; const int had = contacts; touch(i, -1, 1 << 20 | feature, x, n * -1, max(over, 0)); if (contacts == had) return; yields(contact[had], b, (dune.bears(around_ - r, wide, g) + dune.density * fast * fast) * area * dt); });
    }
  }
  real lost[5] = {};
  // What a body pushes away in one heap.
  void aside(Heap& dune) {
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      if (!b.alive || resting(b) || dust(b) || b.lump >= 0) continue;
      const Vec3 o = dune.lie.in(b.x);
      const int i0 = int(clamp((o.x - b.radius) / dune.d, 0, real(dune.n[0] - 1))), i1 = int(clamp((o.x + b.radius) / dune.d, 0, real(dune.n[0] - 1)));
      const int j0 = int(clamp((o.z - b.radius) / dune.d, 0, real(dune.n[1] - 1))), j1 = int(clamp((o.z + b.radius) / dune.d, 0, real(dune.n[1] - 1)));
      real moved = 0;
      for (int j = j0; j <= j1; j++) for (int k = i0; k <= i1; k++) {
        real& h = dune.high[k + dune.n[0] * j];
        real low, top;
        const int e = k + dune.n[0] * j;
        if (h <= 0 || !span(dune.lie, i, (k + real(0.5)) * dune.d, (j + real(0.5)) * dune.d, low, top)) continue;
        if (dune.none[e] || low > dune.roof[e]) continue; low -= dune.floor[e]; top -= dune.floor[e]; if (top <= 0) continue;  // all of it is below the support
        const real beneath = dune.beneath(e), left = min(beneath, max(low, 0)); if (beneath - left < real(0.0003)) continue;  // what lies on it stays
        moved += beneath - left;
        h -= beneath - left;
      }
      if (moved <= 0) continue;
      moved *= dune.d * dune.d;
      const real fast = length(b.v), grain = real(0.0045), one_ = real(4.18879) * grain * grain * grain / Dune::packed;
      const int fly = !dune.flies ? 0 : int(min(moved * clamp((fast - 1) / 8, 0, real(0.6)) / one_, 600));
      const Vec3 way = {b.v.x, 0, b.v.z};
      for (int k = 0; k < fly && dusts < 5000; k++) {
        const real a = uniform() * real(6.2831853), r = b.radius * (real(0.7) + real(0.5) * uniform());
        const Vec3 u = {cosine(a), 0, cosine(a - real(1.5708))};
        Vec3 x = b.x + u * r;
        x.x = clamp(x.x, grain, size.x - grain); x.z = clamp(x.z, grain, size.z - grain);
        x.y = dune.at(x.x, x.z) + grain * 2 + uniform() * real(0.02);
        const real throw_ = fast * (real(0.12) + real(0.4) * uniform() * uniform());
        if (addBall(dune.stuff, x, grain, u * (throw_ * real(0.6)) + Vec3{0, throw_, 0} + way * real(0.15)) < 0) break;
        dusts++;
        moved -= one_;
      }
      if (moved > 0) dune.rim(o.x, o.z, b.radius, moved, [&](real x, real z) { real low, top; return !span(dune.lie, i, x, z, low, top); });
      dune.restless = true;
      dune.number++;
    }
  }
  // Where bodies lie in the heap.
  void lid(Heap& dune) {
    dune.clear();
    static int list[maxBodies]; int many = 0;
    for (int i = 0; i < bodies; i++) if (const Body& b = body[i]; b.alive && !dust(b) && b.lump < 0 && i != dune.body) { int k = many++; for (; k > 0 && dot(body[list[k - 1]].x - b.x, dune.lie.up) > 0; k--) list[k] = list[k - 1]; list[k] = i; }  // from below upwards
    for (int k_ = 0; k_ < many; k_++) {
      const int i = list[k_]; const Body& b = body[i]; const Vec3 o = dune.lie.in(b.x);
      auto at = [&](real x, int a) { return int(clamp(x / dune.d, 0, real(dune.n[a] - 1))); };
      for (int j = at(o.z - b.radius, 1); j <= at(o.z + b.radius, 1); j++) for (int k = at(o.x - b.radius, 0); k <= at(o.x + b.radius, 0); k++) {
        real low, top; if (span(dune.lie, i, (k + real(0.5)) * dune.d, (j + real(0.5)) * dune.d, low, top)) { const int e = k + dune.n[0] * j; if (!dune.none[e] && top > dune.floor[e] && low < dune.roof[e]) dune.cover(e, max(low - dune.floor[e], 0), top - dune.floor[e]); }
      }
    }
  }
  // Wind lifts grains where it is faster than about 6 m/s at the ground, the flux growing as its cube (Bagnold 1941).
  void erode(real dt) {
    const real grain = real(0.0045), one_ = real(4.18879) * grain * grain * grain / Dune::packed;
    for (int k = 0; k < 160 && dusts < 5000; k++) {
      const real x = uniform() * size.x, z = uniform() * size.z, h = dune.at(x, z);
      if (h < real(0.004)) continue;
      const Vec3 u = breath(Vec3{x, h + (stream.on ? stream.cell * real(0.8) : real(0.01)), z});
      const real fast = length(u);
      if (fast < 6 || uniform() > fast * fast * fast / 64000 * dt * 60) continue;
      const Vec3 n = dune.normal(x, z), along = u - n * dot(u, n);
      if (addBall(dune.stuff, Vec3{x, h, z} + n * (grain * 2), grain, along * real(0.12) + n * (fast * real(0.05))) < 0) break;
      dusts++;
      dune.add(x, z, -one_);
      const int e = dune.column(x, z);
      if (dune.high[e] < 0) dune.high[e] = 0;
    }
  }
  // Grains that come down on the heap or the floor slowly enough stay there as part of it.
  void sift() {
    dusts = 0;
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      if (!b.alive || !dust(b)) continue;
      const real over = b.x.y - b.radius - dune.at(b.x.x, b.x.z);
      if (over > real(0.002)) { dusts++; continue; }
      const Vec3 n = dune.normal(b.x.x, b.x.z);
      const real into = dot(b.v, n);
      const Vec3 along = b.v - n * into;
      if (length(along) < real(0.8) && into > real(-3)) { dune.add(b.x.x, b.x.z, volumeOf(i) / Dune::packed); b.alive = false; continue; }
      b.x.y = dune.at(b.x.x, b.x.z) + b.radius;
      b.v = along * real(0.6) + n * max(-into * real(0.15), 0);
      dusts++;
    }
  }

  void vesselContacts(real dt) {
    if (!walls) return;
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      if (!b.alive || resting(b)) continue;
      real m = margin(b, dt);
      Mat3 r = b.q.matrix();
      for (int a = 0; a < 3; a++)
        for (int side = 0; side < (a == 1 ? 1 : 2); side++) {
          Vec3 n;
          n[a] = side ? real(-1) : real(1);
          real plane = side ? -size[a] : real(0), d = dot(n, b.x) - plane;
          if (d - b.radius > m) continue;
          if (b.ball) {
            const int had = contacts;
            touch(i, -1, a * 2 + side, b.x - n * b.radius, n, d - b.radius);
            if (contacts > had && a == 1 && dune.here() && level(b.x, b.radius) > real(0.01)) contact[had].bounce = 0;  // sand between them
            continue;
          }
          if (b.lump >= 0) {
            const Lump& l = frozen.lump[b.lump];
            for (int k = 0; k < l.knobs; k++) {
              const Vec3 x = r * frozen.knob[l.knob + k].at;
              const real g = d + dot(n, x);
              if (g < m) offer(i, -1, k * 8 + a * 2 + side, b.x + x - n * g, n, g);
            }
          }
          if (b.sheet >= 0) {  // each corner of the net once, not once for every slab that shares it
            const Sheet& s = sheet[b.sheet];
            const real thick = abs(dot(n, r * s.frame.column[2])) * s.half;
            for (int k = 0; k < s.nodes; k++) {
              const Vec3 x = r * s.at(k);
              const real g = d + dot(n, x) - thick;
              if (g < m) offer(i, -1, k * 8 + a * 2 + side, b.x + x - n * (g + thick), n, g);
            }
            choose(i, -1, 8);
            continue;
          }
          for (int p = b.piece; p >= 0; p = piece[p].next) {
            const Polyhedron& s = piece[p].shape;
            if (d + dot(n, r * piece[p].centre) - piece[p].radius > m) continue;
            for (int k = 0; k < s.vertices; k++) {
              Vec3 x = r * s.vertex[k];
              real g = d + dot(n, x);
              if (g < m) offer(i, -1, (p * 128 + k) * 8 + a * 2 + side, b.x + x - n * g, n, g);
            }
          }
          choose(i, -1, 8);
        }
    }
  }

  // Grains are sorted into cells no smaller than a grain, so only neighbours meet.
  void sortGrains(real dt) {
    cellSize = real(0.01);
    for (int i = 0; i < bodies; i++) if (body[i].alive && body[i].ball && body[i].radius < bigBall) cellSize = max(cellSize, 2 * body[i].radius + real(0.004));
    for (int a = 0; a < 3; a++) cells[a] = int(min(size[a] / cellSize + 1, 64));
    int n = cells[0] * cells[1] * cells[2];
    while (n > maxCells) { cellSize *= real(1.2); for (int a = 0; a < 3; a++) cells[a] = int(min(size[a] / cellSize + 1, 64)); n = cells[0] * cells[1] * cells[2]; }
    for (int c = 0; c <= n; c++) start[c] = 0;
    bigs = 0;
    for (int i = 0; i < bodies; i++) {
      if (!body[i].alive || !body[i].ball) continue;
      // one that flies past its neighbours within a step has to be tried against everything on its way
      quick[i] = false;
      if (body[i].radius >= bigBall || length(body[i].v) * dt > cellSize) { if (bigs < maxBigs) { big[bigs++] = i; quick[i] = true; continue; } if (body[i].radius >= bigBall) continue; }
      start[cellOf(body[i].x) + 1]++;
    }
    for (int c = 0; c < n; c++) start[c + 1] += start[c];
    for (int c = 0; c < n; c++) fillAt[c] = start[c];
    for (int i = 0; i < bodies; i++) if (body[i].alive && body[i].ball && body[i].radius < bigBall && !quick[i]) grain[fillAt[cellOf(body[i].x)]++] = i;
  }
  int cellAlong(real x, int a) const { return int(clamp(x / cellSize, 0, real(cells[a]) - real(0.5))); }
  int cellOf(Vec3 x) const { return cellAlong(x.x, 0) + cells[0] * (cellAlong(x.y, 1) + cells[1] * cellAlong(x.z, 2)); }

  void ballPair(int i, int j, real dt) {
    const Body &a = body[i], &b = body[j];
    if (resting(a) && resting(b)) return;
    Vec3 d = a.x - b.x;
    real l2 = dot(d, d), reach = a.radius + b.radius, m = real(0.001) + length(a.v - b.v) * dt;
    if (l2 >= (reach + m) * (reach + m) || l2 <= 0) return;
    real l = sqrt(l2);
    Vec3 n = d * (1 / l);
    const Vec3 u = a.v - b.v;
    if (l > reach + real(0.002) && length(u) * dt > min(a.radius, b.radius)) {  // when do they meet? |d + u t| = reach
      const real uu = dot(u, u), ud = dot(u, d), under = ud * ud - uu * (l2 - reach * reach);
      if (ud >= 0 || under <= 0) return;
      const real t = (-ud - sqrt(under)) / uu;
      if (t > dt) return;
      n = Polyhedron::unit(d + u * t);
      l = reach - dot(u, n) * t;
    }
    if (i < j) touch(i, j, 0, b.x + n * b.radius, n, l - reach); else touch(j, i, 0, a.x - n * a.radius, n * -1, l - reach);
  }
  void grainContacts(real dt) {
    if (!bigs && !start[cells[0] * cells[1] * cells[2]]) return;  // no balls at all
    static constexpr int half[13][3] = {{1, 0, 0}, {-1, 1, 0}, {0, 1, 0}, {1, 1, 0}, {-1, -1, 1}, {0, -1, 1}, {1, -1, 1}, {-1, 0, 1}, {0, 0, 1}, {1, 0, 1}, {-1, 1, 1}, {0, 1, 1}, {1, 1, 1}};
    for (int k = 0; k < cells[2]; k++)
      for (int j = 0; j < cells[1]; j++)
        for (int i = 0; i < cells[0]; i++) {
          int c = i + cells[0] * (j + cells[1] * k);
          if (start[c] == start[c + 1]) continue;
          for (int a = start[c]; a < start[c + 1]; a++) for (int b = a + 1; b < start[c + 1]; b++) ballPair(grain[a], grain[b], dt);
          for (auto& h : half) {
            int x = i + h[0], y = j + h[1], z = k + h[2];
            if (x < 0 || y < 0 || x >= cells[0] || y >= cells[1] || z >= cells[2]) continue;
            int o = x + cells[0] * (y + cells[1] * z);
            for (int a = start[c]; a < start[c + 1]; a++) for (int b = start[o]; b < start[o + 1]; b++) ballPair(grain[a], grain[b], dt);
          }
        }
    for (int a = 0; a < bigs; a++) {
      for (int b = a + 1; b < bigs; b++) ballPair(big[a], big[b], dt);
      real m = body[big[a]].radius + length(body[big[a]].v) * dt;
      nearGrains(body[big[a]].x, m, [&](int g) { ballPair(big[a], g, dt); });
    }
  }
  template <class F>
  void nearGrains(Vec3 x, real reach, F&& f) {
    int lo[3], hi[3];
    for (int a = 0; a < 3; a++) lo[a] = cellAlong(x[a] - reach - cellSize, a), hi[a] = cellAlong(x[a] + reach + cellSize, a);
    for (int k = lo[2]; k <= hi[2]; k++)
      for (int j = lo[1]; j <= hi[1]; j++) {
        int c = cells[0] * (j + cells[1] * k);
        for (int g = start[c + lo[0]]; g < start[c + hi[0] + 1]; g++) f(grain[g]);
      }
  }

  static Vec3 closest(const Piece& p, Vec3 q) {
    for (int pass = 0; pass < 4; pass++)
      for (int e = 0; e < p.shape.faces; e++) {
        const Face& w = p.shape.face[e];
        const real o = dot(w.normal, q) - w.distance;
        if (o > 0) q = q - w.normal * o;
      }
    return q;
  }
  void ballPiece(int i, int p, const Mat3& r, real dt) {
    const Body &a = body[i], &b = body[piece[p].body];
    if (resting(a) && resting(b)) return;
    Vec3 x = back(r, a.x - b.x), d = x - piece[p].centre;
    real m = real(0.002) + length(a.v - b.v) * dt + length(b.w) * b.radius * dt, reach = piece[p].radius + a.radius + m;
    if (dot(d, d) > reach * reach) return;
    int f;
    real s = depth(piece[p], x, f, 0) - a.radius;
    if (f < 0 || s > m) return;
    const Vec3 u = back(r, a.v - b.v);
    if (s > real(0.002) && length(u) * dt > a.radius) {
      // When does it meet the piece? Every face, moved out by the radius, is entered or left at one moment; the last to be
      // entered is the one struck, if none is left before.
      real in = 0, out = dt;
      int struck_ = -1;
      for (int e = 0; e < piece[p].shape.faces; e++) {
        const Face& w = piece[p].shape.face[e];
        const real gap = dot(w.normal, x) - w.distance - a.radius, pace = dot(w.normal, u);
        if (abs(pace) < real(1e-6)) { if (gap > 0) return; continue; }
        const real t = -gap / pace;
        if (pace < 0) { if (t > in) in = t, struck_ = e; } else out = min(out, t);
      }
      if (struck_ < 0 || in > out || piece[p].shape.face[struck_].neighbour >= 0) return;  // a cut inside the body belongs to its neighbour
      // Edges and corners of the moved-out piece are sharp, the true ones are round: there the ball still has some way to go.
      Vec3 n = piece[p].shape.face[struck_].normal;
      for (int k = 0; k < 12; k++) {
        const Vec3 y = x + u * in, away = y - closest(piece[p], y);
        const real l = length(away);
        if (l < real(1e-5)) break;
        n = away * (1 / l);
        if (l < a.radius + real(0.0005)) break;
        const real pace = -dot(n, u);
        if (pace <= 0) return;
        in += (l - a.radius) / pace;
        if (in > min(out, dt)) return;
      }
      touch(i, piece[p].body, p, a.x - r * n * a.radius, r * n, -dot(n, u) * in);
      return;
    }
    Vec3 n = r * piece[p].shape.face[f].normal;
    // Beyond an edge or a corner the nearest point is not on that plane.
    Vec3 out = x - closest(piece[p], x);
    real away = length(out);
    if (away > real(1e-4)) { s = away - a.radius; if (s > m) return; n = r * (out * (1 / away)); }
    touch(i, piece[p].body, p, a.x - n * a.radius, n, s);
  }

  // Is there ice in front of a ball: on its axis or at its rim?
  bool inFront(const Lump& l, Vec3 y, Vec3 u, real radius) const {
    const Vec3 f = Polyhedron::unit(u), s = Polyhedron::unit(cross(f, abs(f.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), q = cross(f, s);
    if (frozen.full(l, y + f * radius) > real(0.4) || frozen.full(l, y) > real(0.4)) return true;
    for (int k = 0; k < 8; k++) {
      const real c = k % 4 == 0 ? real(1) : k % 4 == 2 ? real(0) : real(0.707), z = k % 4 == 0 ? real(0) : k % 4 == 2 ? real(1) : real(0.707);
      const real a = k < 3 || k > 5 ? c : -c, b = k < 5 ? z : -z;
      if (frozen.full(l, y + (s * a + q * b) * (radius * real(0.8)) + f * (radius * real(0.5))) > real(0.4)) return true;
    }
    return false;
  }
  // How far a ball is from ice and which way is out, in the frame of the ice.
  bool iceField(const Lump& l, Vec3 x, real radius, real m, real& nearest, Vec3& out) const {
    const real reach = radius + m + l.h;
    int lo[3], hi[3];
    for (int k = 0; k < 3; k++) {
      lo[k] = int(max((x[k] - reach - l.corner[k]) / l.h, 0));
      hi[k] = int(min((x[k] + reach - l.corner[k]) / l.h, real(l.n[k] - 1)));
      if (x[k] + reach < l.corner[k] || lo[k] > hi[k]) return false;
    }
    // The distance is a soft minimum over cells, and the direction is exactly its slope. When the two did not agree (the nearest cell
    // for one, a mean over cells for the other), the ice drove a ball in a hollow to and fro for ever.
    const real edge = l.h * real(0.12);
    out = {};
    nearest = 1e30f;
    real whole = 0;
    for (int pass = 0; pass < 2; pass++) {
      if (pass && nearest - radius > m + 8 * edge) return false;
      for (int p = lo[2]; p <= hi[2]; p++) for (int q = lo[1]; q <= hi[1]; q++) for (int s = lo[0]; s <= hi[0]; s++) {
        const real f = frozen.soft[l.at(s, q, p)];
        if (f < real(0.25)) continue;
        const Vec3 d = x - l.middle(s, q, p);
        const real far = length(d), away = far - (f - real(0.5)) * l.h * 2;
        if (!pass) { nearest = min(nearest, away); continue; }
        if (away > nearest + 10 * edge) continue;
        const real part = exp((nearest - away) / edge);
        whole += part; out += d * (part / (far + real(1e-6)));
      }
    }
    if (whole <= 0) return false;
    // on a flat face about 2 pi R edge / h^2 cells take part; that much is not depth
    nearest -= edge * log(whole / max(real(6.2832) * radius * edge / (l.h * l.h), 1));
    nearest -= radius;
    if (nearest > m || length(out) < real(1e-6)) return false;
    out = Polyhedron::unit(out);
    return true;
  }
  // The cell of ice nearest to a ball holds it; the direction is the mean over all cells it presses on.
  void ballIce(int i, int j, const Mat3& r, real dt) {
    const Body &a = body[i], &b = body[j];
    if (resting(a) && resting(b)) return;
    const Lump& l = frozen.lump[b.lump];
    Vec3 x = back(r, a.x - b.x);
    const Vec3 u = back(r, a.v - b.v);
    const real run = length(u) * dt;
    real ahead = 0, m = real(0.002) + run + length(b.w) * b.radius * dt;
    if (run > a.radius) {  // goes along its way to the first place where it touches
      const real step = max(a.radius * real(0.5), l.h);
      const int steps = int(run / step) + 1;
      m = step + real(0.002);
      bool met = false;
      for (int k = 0; k < steps && !met; k++) {
        const Vec3 y = x + u * (dt * k / steps);
        if (dot(y, y) > (b.radius + a.radius + m) * (b.radius + a.radius + m)) continue;
        met = inFront(l, y, u, a.radius + step);
        if (met) ahead = dt * k / steps, x = y;
      }
      if (!met) return;
    }
    Vec3 out;
    real nearest;
    if (!iceField(l, x, a.radius, m, nearest, out)) return;
    const Vec3 n = r * Polyhedron::unit(out);
    touch(i, j, 0, a.x - n * a.radius, n, max(nearest, -real(0.03)) + max(-dot(u, Polyhedron::unit(out)) * ahead, 0));
  }

  void lumpContacts(real dt) {
    lumps = 0;
    for (int i = 0; i < bodies; i++) {
      if (!body[i].alive || body[i].ball) continue;
      lump[lumps++] = i;
      Mat3 r = body[i].q.matrix();
      if (body[i].lump >= 0) {
        nearGrains(body[i].x, body[i].radius + margin(body[i], dt), [&](int g) { ballIce(g, i, r, dt); });
        for (int b = 0; b < bigs; b++) ballIce(big[b], i, r, dt);
      }
      for (int p = body[i].piece; p >= 0; p = piece[p].next) {
        Vec3 c = body[i].x + r * piece[p].centre;
        real reach = piece[p].radius + margin(body[i], dt);
        nearGrains(c, reach, [&](int g) { ballPiece(g, p, r, dt); });
        for (int b = 0; b < bigs; b++) ballPiece(big[b], p, r, dt);
      }
    }
    // sweep along x
    for (int i = 1; i < lumps; i++)
      for (int k = i; k > 0 && left(lump[k]) < left(lump[k - 1]); k--) { int t = lump[k]; lump[k] = lump[k - 1]; lump[k - 1] = t; }
    for (int i = 0; i < lumps; i++)
      for (int j = i + 1; j < lumps; j++) {
        const Body &a = body[lump[i]], &b = body[lump[j]];
        real m = margin(a, dt) + margin(b, dt);
        if (left(lump[j]) > a.x.x + a.radius + real(0.3)) break;
        Vec3 d = a.x - b.x;
        real reach = a.radius + b.radius + m;
        if ((resting(a) && resting(b)) || dot(d, d) > reach * reach) continue;
        lumpPair(lump[i], lump[j], m);
      }
  }
  real left(int i) const { return body[i].x.x - body[i].radius; }

  // Whether two balls, d apart (from the first to the second), come within reach in this step when the first moves by u against the second.
  bool nears(Vec3 d, Vec3 u, real reach) const {
    const real u2 = dot(u, u), t = u2 > 0 ? clamp(dot(d, u) / u2, 0, frame) : real(0);
    const Vec3 left = d - u * t;
    return dot(left, left) <= reach * reach;
  }
  void lumpPair(int i, int j, real m) {
    const Body &a = body[i], &b = body[j];
    // Fast things are looked at only along their way: what cannot meet on it is left out before the exact look, which would say the same.
    const Vec3 way = a.v - b.v;
    const bool fast = length(way) * frame > real(0.01);
    if (fast && !nears(b.x - a.x, way, a.radius + b.radius + real(0.01))) return;
    Mat3 ra = a.q.matrix(), rb = b.q.matrix();
    for (int p = a.piece; p >= 0; p = piece[p].next) {
      Vec3 cp = a.x + ra * piece[p].centre;
      Vec3 inB = cp - b.x;
      if (length(inB) > b.radius + piece[p].radius + m) continue;
      if (fast && !nears(inB * -1, way, b.radius + piece[p].radius + real(0.01))) continue;
      for (int s = b.piece; s >= 0; s = piece[s].next) {
        Vec3 cs = b.x + rb * piece[s].centre;
        if (length(cp - cs) > piece[p].radius + piece[s].radius + m) continue;
        if (fast && !nears(cs - cp, way, piece[p].radius + piece[s].radius + real(0.01))) continue;
        const bool first = i < j;
        const int base = int((first ? unsigned(p) * 6007u + unsigned(s) : unsigned(s) * 6007u + unsigned(p)) << 8);
        auto place = [&](int feature, Vec3 x, Vec3 n, real gap) { offer(first ? i : j, first ? j : i, base ^ feature * 7919, x, n, gap); };
const Vec3 u = a.v - b.v;
        if (length(u) * frame > real(0.01)) {  // seen at the moment they meet, and from there told back to now
          const real t = meeting.meets(piece[p].shape, a.x, ra, piece[s].shape, b.x, rb, u, frame);
          if (t < 0) continue;
          const Vec3 xa = a.x + u * t;
          const real near = real(0.002) + min((length(a.w) * a.radius + length(b.w) * b.radius) * frame + length(u) * (frame - t), real(0.1));
          auto now_ = [&](int feature, Vec3 x, Vec3 n, real gap) { place(feature, first ? x : x - u * t, n, gap - dot(u, first ? n : n * -1) * t); };
          if (first) meeting(piece[p].shape, xa, ra, piece[s].shape, b.x, rb, near, now_, true); else meeting(piece[s].shape, b.x, rb, piece[p].shape, xa, ra, near, now_, true);
          continue;
        }
        if (first) meeting(piece[p].shape, a.x, ra, piece[s].shape, b.x, rb, m, place); else meeting(piece[s].shape, b.x, rb, piece[p].shape, a.x, ra, m, place);
      }
    }
    if (a.lump >= 0) knobs(i, a, ra, j, b, rb, m), sunk(j, b, rb, i, a, ra, m);
    if (b.lump >= 0) knobs(j, b, rb, i, a, ra, m), sunk(i, a, ra, j, b, rb, m);
    choose(i < j ? i : j, i < j ? j : i, 10);
  }
  // Points of a skin of ice against another body, made of pieces or of ice.
  void knobs(int i, const Body& a, const Mat3& ra, int j, const Body& b, const Mat3& rb, real m) {
    const Lump& l = frozen.lump[a.lump];
    for (int k = 0; k < l.knobs; k++) {
      const Vec3 x = a.x + ra * frozen.knob[l.knob + k].at, y = back(rb, x - b.x);
      if (dot(y, y) > (b.radius + m) * (b.radius + m)) continue;
      Vec3 out;
      real d = 1e30f;
      if (b.lump >= 0) { if (i > j) continue; d = frozen.gap(frozen.lump[b.lump], y, out); }
      for (int s = b.piece; s >= 0; s = piece[s].next) {
        int f;
        const real own = depth(piece[s], y, f, real(0.0005));
        if (f >= 0 && own < d) d = own, out = piece[s].shape.face[f].normal;
      }
      probe(i, j, k * 2, x, rb * out, d, m);
    }
  }
  // Corners of pieces, or points of a skin, inside ice.
  void sunk(int i, const Body& a, const Mat3& ra, int j, const Body& b, const Mat3& rb, real m) {
    const Lump& l = frozen.lump[b.lump];
    for (int p = a.piece; p >= 0; p = piece[p].next)
      for (int k = 0; k < piece[p].shape.vertices; k++) {
        const Vec3 x = a.x + ra * piece[p].shape.vertex[k];
        Vec3 out;
        const real d = frozen.gap(l, back(rb, x - b.x), out);
        probe(i, j, (p * 128 + k) * 2 + 1, x, rb * out, d, m);
      }
  }
  void probe(int i, int j, int feature, Vec3 x, Vec3 n, real d, real m) {
    if (d > m || d < -real(0.05)) return;
    if (i < j) offer(i, j, feature * 2, x - n * d, n, d, true); else offer(j, i, feature * 2 + 1, x, n * -1, d);
  }
  // --- moving --------------------------------------------------------------------------------------------------
  void remember() { for (int i = 0; i < bodies; i++) kept[i] = {body[i].x, body[i].v, body[i].w, body[i].q}; }
  void recall() {
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      b.x = kept[i].x; b.v = kept[i].v; b.w = kept[i].w; b.q = kept[i].q;
      if (b.alive) turnInertia(b);
    }
  }
  void solve(real dt) {
    // whatever touches a moving body wakes up; a sleeping one is as heavy as a rock until then
    for (int i = 0; i < contacts; i++) {
      Contact& c = contact[i];
      if (c.b < 0) continue;
      Body &a = body[c.a], &b = body[c.b];
      constexpr real stir = real(0.3);
      if (a.asleep() && !b.asleep() && !b.fixed && length(b.v) + length(b.w) * b.radius > stir) a.calm = 0;
      if (b.asleep() && !a.asleep() && !a.fixed && length(a.v) + length(a.w) * a.radius > stir) b.calm = 0;
    }
    ties.rouse(body);
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      held[i] = b.inverseMass;
      if (b.alive && b.asleep()) b.inverseMass = 0, b.inverseInertia = {}, b.v = b.w = {};
    }
    // Nothing leaves a blow faster than twice the fastest that took part in it. The solver, stopped before its end, may break
    // this: a grain between a heavy ball and the floor would keep the push of the ball and shoot out.
    for (int i = 0; i < bodies; i++) allowed[i] = length(body[i].v) + length(body[i].push);
    for (int round = 0; round < 3; round++) for (int i = 0; i < contacts; i++) {
      const Contact& c = contact[i];
      if (c.b < 0) continue;
      const real most = max(allowed[c.a], allowed[c.b]);
      allowed[c.a] = allowed[c.b] = most;
    }
    auto bound = [&] {
      for (int i = 0; i < bodies; i++) {
        Body& b = body[i];
        if (!b.ball || !b.alive || b.inverseMass <= 0) continue;
        const real most = 2 * allowed[i] + real(0.1), v2 = dot(b.v, b.v);
        if (v2 > most * most) b.v = b.v * (most / sqrt(v2));
      }
    };
    real h = dt / real(substeps);
    ContactSolver solver(body, contact, contacts, h);
    solver.prepare();
    ties.aim(body);
    for (int i = 0; i < bodies; i++) body[i].support = body[i].v * -1;
    for (int s = 0; s < substeps; s++) {
      for (int i = 0; i < bodies; i++) if (body[i].alive && body[i].inverseMass > 0) {
        Body& b = body[i];
        Vec3 outer = (gravity.at(b.x) * dt + b.push) * (1 / real(substeps));
        b.v += outer;
        b.w += b.twist * (1 / real(substeps));
        b.support = b.support - outer;
      }
      // A ball rolling in a hollow of ice turns with it at every small step: with one slope for a whole frame it was lifted a little too
      // high each time and swung for ever.
      for (int k = 0; k < contacts; k++) {
        Contact& c = contact[k];
        if (c.b < 0 || body[c.b].lump < 0 || !body[c.a].ball || body[c.a].radius < real(0.02)) continue;
        const Body &a = body[c.a], &b = body[c.b];
        const real run = length(a.v - b.v) * dt;
        if (a.asleep() || run > a.radius * real(0.5) || run < real(0.0002)) continue;
        const Mat3 r = b.q.matrix();
        real gap;
        Vec3 out;
        if (!iceField(frozen.lump[b.lump], back(r, a.x - b.x), a.radius, real(0.02), gap, out)) continue;
        c.normal = r * out; c.gap = max(gap, -real(0.03));
        c.ra = c.normal * -a.radius; c.rb = a.x + c.ra - b.x;
        c.tangentPush = c.tangentPush - c.normal * dot(c.tangentPush, c.normal);
      }
      solver.warmStart();
      solver.solve(false);
      ties.solve(body, h, false);
      bound();
      for (int i = 0; i < bodies; i++) {
        Body& b = body[i];
        if (!b.alive || b.inverseMass <= 0) continue;
        b.x += b.v * h;
        if (b.ball) { b.q.turn(b.w * h); continue; }
        // What keeps in free flight is the moment of momentum, not the spin: a plate thrown about its middle axis tumbles.
        const Vec3 turns = b.q.matrix() * (inverse(b.localInverse).full() * back(b.q.matrix(), b.w));
        const Mat3 loose = b.localInverse.full();
        const auto spin = [&](const Quat& q) { const Mat3 r = q.matrix(); return r * (loose * back(r, turns)); };
        Quat half = b.q;
        half.turn(b.w * (h / 2));
        b.q.turn(spin(half) * h);  // turned by the spin of the middle of the way: by that of its start the plate would gain energy for ever
        b.w = spin(b.q);
      }
      solver.advanceGaps();
      ties.aim(body);
      solver.solve(true);
      ties.solve(body, h, true);
      solver.count_();
      bound();
    }
    solver.bounce();
    bound();
    heats = 0;
    for (int i = 0; i < contacts && heats + 2 <= maxHeats; i++) {
      const real joules = solver.lost(contact[i]);
      if (joules <= real(1e-5)) continue;
      const Contact& c = contact[i];
      // Of two that touch, the one that leads warmth away better takes more: sqrt(conductivity density capacity).
      const Stuff &p = stuff[body[c.a].stuff], &q = stuff[body[c.b < 0 ? c.a : c.b].stuff];
      const real own = sqrt(p.conductivity * p.density * p.heatCapacity), other = sqrt(q.conductivity * q.density * q.heatCapacity), part = c.b < 0 ? real(1) : own / (own + other);
      heat_[heats++] = {c.a, body[c.a].x + c.ra, joules * part};
      if (c.b >= 0) heat_[heats++] = {c.b, body[c.b].x + c.rb, joules * (1 - part)};
    }
    for (int i = 0; i < bodies; i++) body[i].support += body[i].v;
    for (int i = 0; i < bodies; i++) if (body[i].alive && body[i].asleep()) body[i].inverseMass = held[i];
  }
  void settle(real) {
    for (int i = 0; i < bodies; i++) {
      Body& b = body[i];
      const bool urged = dot(b.push, b.push) > 0;  // by water or wind
      const bool afloat = dot(b.push, b.push) > dot(b.support, b.support);
      b.push = b.twist = {};
      if (!b.alive || b.fixed) continue;
      turnInertia(b);
      if (b.asleep()) { b.stays = 0; continue; }
      // What is carried by water and not by a support has nothing to rest on: it neither falls asleep nor loses its motion to one.
      if (afloat) { b.stays = 0; b.calm = min(b.calm, floatCalm); continue; }
      // What has gone nowhere for a second is at rest, however it trembles on its supports.
      const Vec3 now = {b.q.x, b.q.y, b.q.z}, then = {b.spot.x, b.spot.y, b.spot.z}, turned = now * b.spot.w - then * b.q.w - cross(then, now);
      if (urged || length(b.x - b.place) + 2 * length(turned) * min(b.radius, real(0.3)) > real(0.002)) b.stays = 0, b.place = b.x, b.spot = b.q;
      else if (++b.stays >= 60) { b.calm = Body::sleepAfter; b.v = b.w = {}; continue; }
      real speed = length(b.v) + length(b.w) * min(b.radius, real(0.3));
      // Things that lean on others rock with losses: supports slip a little, air is squeezed between plates.
      if (!b.ball && speed < real(0.25) && dot(b.support, b.support) > real(1e-6)) b.w = b.w * (1 - real(0.15) * (1 - speed * 4));
      if (speed < real(0.05)) { b.calm++; b.v = b.v * real(0.98); b.w = b.w * real(0.96); } else b.calm = 0;
      if (b.asleep()) b.v = b.w = {};
    }
  }

  // --- bars ----------------------------------------------------------------------------------------------------
  // Pieces follow the sections, so a bent bar has no gaps.
  void shape(Rod& r) {
    for (int k = 0; k < r.count; k++) {
      Vec3 c[8];
      for (int v = 0; v < 8; v++) {
        const int s = k + (v & 1);
        c[v] = r.at[s] + r.frame[s].column[1] * (v & 2 ? r.half[0] : -r.half[0]) + r.frame[s].column[2] * (v & 4 ? r.half[1] : -r.half[1]);
      }
      Piece& p = piece[r.piece[k]];
      p.shape = Polyhedron::block(c);
      p.shape.face[0].neighbour = k ? r.piece[k - 1] : -1;
      p.shape.face[1].neighbour = k + 1 < r.count ? r.piece[k + 1] : -1;
      p.shape.face[0].fresh = k == 0 && r.torn[0];
      p.shape.face[1].fresh = k + 1 == r.count && r.torn[1];
    }
  }
  void join(const Rod& r) {
    for (int k = 1; k < r.count; k++)
      for (int b = 0; b < bonds; b++)
        if (bond[b].a == r.piece[k - 1] && bond[b].b == r.piece[k]) {
          const Face& f = piece[r.piece[k - 1]].shape.face[1];
          bond[b].centre = r.at[k];
          bond[b].normal = f.normal;
          bond[b].distance = f.distance;
        }
  }

  // A bar under a blow. Its supports and its ends determine the bending moment at once, no iterations:
  // the moment at a section is that of all forces on one side of it.
  bool overload(real dt) {
    int hitAt = -1;
    real hardest = 0;
    for (int i = 0; i < contacts; i++) {
      const Contact& c = contact[i];
      if (c.approach < real(0.3) || c.total <= hardest) continue;
      bool a = body[c.a].rod >= 0 && stuff[body[c.a].stuff].yield < real(1e29), b = c.b >= 0 && body[c.b].rod >= 0 && stuff[body[c.b].stuff].yield < real(1e29);
      if (a || b) hardest = c.total, hitAt = i;
    }
    if (hitAt < 0) return false;
    const Contact blow = contact[hitAt];
    const bool first = body[blow.a].rod >= 0 && stuff[body[blow.a].stuff].yield < real(1e29);
    const int i = first ? blow.a : blow.b, other = first ? blow.b : blow.a;
    Rod& r = rod[body[i].rod];
    const Stuff& s = stuff[body[i].stuff];
    const Mat3 turn = quatOf(i).matrix();

    // All forces on the bar while it is being hit, as impulses; scale does not matter yet.
    static Vec3 force[Rod::most], torque[Rod::most];
    Vec3 sum, spin;
    for (int k = 0; k < r.count; k++) force[k] = torque[k] = {};
    real low = 1e30f, high = -1e30f;  // the outermost supports, as section numbers
    Vec3 press;
    for (int c = 0; c < contacts; c++) {
      const Contact& q = contact[c];
      if ((q.a != i && q.b != i) || q.total <= 0) continue;
      real sign = q.a == i ? real(1) : real(-1);
      Vec3 at = back(turn, q.a == i ? q.ra : q.rb), f = back(turn, q.normal * q.total) * sign;
      int k = 0;
      for (int j = 1; j < r.count; j++) if (length(piece[r.piece[j]].centre - at) < length(piece[r.piece[k]].centre - at)) k = j;
      force[k] += f;
      torque[k] += cross(at - piece[r.piece[k]].centre, f);
      sum += f;
      spin += cross(at, f);
      if ((q.a == i ? q.b : q.a) == other) press += f; else low = min(low, real(k)), high = max(high, real(k) + 1);
    }
    const real unit = length(press);
    if (unit <= 0) return false;
    Vec3 drift = sum * body[i].inverseMass, whirl = body[i].localInverse * spin;
    for (int k = 0; k < r.count; k++) force[k] = force[k] - (drift + cross(whirl, piece[r.piece[k]].centre)) * (s.density * piece[r.piece[k]].volume);

    // Bending moment, greatest stress and compliance per newton of the blow.
    static Vec3 moment[Rod::most + 1];
    static real stressed[Rod::most + 1];
    const real h = r.half[0], w = r.half[1], area = 4 * h * w, stiffUp = area * h * h / 3, stiffSide = area * w * w / 3;
    real worstStress = 0, give = 0;
    int weakest = 1;
    for (int k = 1; k < r.count; k++) {
      Vec3 m;
      for (int j = k; j < r.count; j++) m += torque[j] + cross(piece[r.piece[j]].centre - r.at[k], force[j]);
      const Mat3& f = r.frame[k];
      real aboutSide = dot(m, f.column[2]), aboutUp = dot(m, f.column[1]), step = length(r.at[k + 1] - r.at[k - 1]) / 2;
      moment[k] = f.column[2] * aboutSide + f.column[1] * aboutUp;
      stressed[k] = (abs(aboutSide) * h / stiffUp + abs(aboutUp) * w / stiffSide) / unit;
      give += (aboutSide * aboutSide / stiffUp + aboutUp * aboutUp / stiffSide) * step / s.young / (unit * unit);
      if (stressed[k] > worstStress) worstStress = stressed[k], weakest = k;
    }
    if (worstStress <= 0 || give <= 0) return false;
    // The greatest force if everything stayed elastic: that of a mass on a spring, or of a hard blow if it is shorter.
    const real striker = other >= 0 && body[other].inverseMass > 0 ? 1 / body[other].inverseMass : 1 / max(body[i].inverseMass, real(1e-6));
    const real peak = min(blow.approach * sqrt(striker / give), real(1.57) * blow.approach * striker / blowTime(blow));
    const real rise = real(1.57) * sqrt(striker * give), rate = s.flow(body[i].temperature, 1) / s.young / rise;
    const real flow = s.flow(body[i].temperature, rate);
    if (peak * worstStress < min(flow, s.tensile)) return false;  // springs back

    if (flow >= s.tensile) {  // tears before it can flow
      recall();
      blows++; broken++;
      split(body[i].rod, weakest);
      return true;
    }
    // Fully plastic: a rectangular section bears 3/2 of what makes its skin flow, and no more.
    const real limit = real(1.5) * flow / worstStress, stop = blow.approach * striker / limit;
    const real travel = stop < dt ? blow.approach * stop / 2 : (blow.approach - limit * dt / striker / 2) * dt;
    real share[Rod::most + 1], work = 0;
    for (int k = 1; k < r.count; k++) {
      share[k] = max(stressed[k] / worstStress - real(0.72), 0);
      work += share[k] * length(moment[k]) / unit;
    }
    if (work <= 0) return false;
    recall();
    const Vec3 fixedLow = section(r, low < 1e29f ? low : real(0)), fixedHigh = section(r, high > -1e29f && high > low + 1 ? high : real(r.count));
    const Vec3 before = fixedHigh - fixedLow;
    for (int k = 1; k < r.count; k++) {
      if (share[k] <= 0) continue;
      const Vec3 by = moment[k] * (min(share[k] * travel / work, real(0.5)) / length(moment[k]));
      const Mat3 half_ = turnBy(by * real(0.5)), full = turnBy(by);
      for (int j = k + 1; j <= r.count; j++) r.at[j] = r.at[k] + full * (r.at[j] - r.at[k]), r.frame[j] = full * r.frame[j];
      r.frame[k] = half_ * r.frame[k];
    }
    // What stood on supports still stands on them.
    const Vec3 newLow = section(r, low < 1e29f ? low : real(0)), newHigh = section(r, high > -1e29f && high > low + 1 ? high : real(r.count)), after = newHigh - newLow;
    Vec3 axis = cross(after, before);
    real sine = length(axis) / (length(after) * length(before));
    const Mat3 fix = sine > real(1e-6) ? turnBy(axis * (atSine(sine) / length(axis))) : Mat3::identity();
    const Vec3 centre = (fixedLow + fixedHigh) * real(0.5), middle = (newLow + newHigh) * real(0.5);
    for (int k = 0; k <= r.count; k++) r.at[k] = centre + fix * (r.at[k] - middle), r.frame[k] = fix * r.frame[k];
    shape(r);
    weigh(i);
    body[i].calm = 0;
    if (other >= 0) {
      const Vec3 away = first ? blow.normal * -1 : blow.normal;  // from the bar to the other body
      const real lost = stop < dt ? blow.approach : limit * dt / striker;
      body[other].v += away * lost;
      skip[skips][0] = i; skip[skips][1] = other;
      skips++;
    }
    blows++;
    return true;
  }
  static real atSine(real s) { return s + s * s * s / 6 + s * s * s * s * s * real(0.075); }
  static Vec3 section(const Rod& r, real k) { int a = int(clamp(k, 0, real(r.count))); return r.at[a]; }
  static Mat3 turnBy(Vec3 by) {
    Quat q;
    const int parts = 1 + int(length(by) * 20);
    for (int i = 0; i < parts; i++) q.turn(by * (1 / real(parts)));
    return q.matrix();
  }
  // The bar parts at a section; each half is a bar again.
  void split(int which, int k) {
    if (rods >= maxRods) return;
    Rod& r = rod[which];
    Rod& far = rod[rods];
    const int body_ = r.body;
    for (int b = 0; b < bonds; b++) if (bond[b].a == r.piece[k - 1] && bond[b].b == r.piece[k]) { loosen(b); break; }
    far = r;
    far.count = r.count - k;
    for (int j = 0; j < far.count; j++) far.piece[j] = r.piece[j + k];
    for (int j = 0; j <= far.count; j++) far.at[j] = r.at[j + k], far.frame[j] = r.frame[j + k];
    r.count = k;
    r.torn[1] = far.torn[0] = true;
    body[body_].rod = -1;  // until the halves know their bodies
    separate(body_);
    for (int side = 0; side < 2; side++) {
      Rod& q = side ? far : r;
      q.body = piece[q.piece[0]].body;
      body[q.body].rod = side ? rods : which;
      // sections as they stand in the new frame
      for (int j = 0; j <= q.count; j++) {
        const Polyhedron& s = piece[q.piece[j < q.count ? j : j - 1]].shape;
        const int end = j < q.count ? 0 : 1;
        q.at[j] = (s.vertex[end] + s.vertex[end + 2] + s.vertex[end + 4] + s.vertex[end + 6]) * real(0.25);
      }
      join(q);
    }
    rods++;
  }

  // --- breaking ------------------------------------------------------------------------------------------------
  // How long a blow lasts: Hertz's formula for two elastic bodies.
  real blowTime(const Contact& c) const {
    const Body& a = body[c.a];
    real mass = a.inverseMass, young = (1 - real(0.09)) / stuff[a.stuff].young, bend = 1 / (a.ball ? a.radius : real(0.05));
    if (c.b >= 0) {
      const Body& b = body[c.b];
      mass += b.inverseMass;
      young += (1 - real(0.09)) / stuff[b.stuff].young;
      bend = max(bend, 1 / (b.ball ? b.radius : real(0.05)));
    } else young += (1 - real(0.09)) / real(3e10);
    if (mass <= 0) return 1;
    real k = 1 / (mass * mass) * bend * young * young / max(c.approach, real(0.1));
    return real(2.87) * exp(log(k) / 5);
  }

  // Small pieces have only small flaws and are stronger, as the root of size (Griffith 1921); strength is given for 10 cm.
  static real finer(real volume) { return clamp(exp(log(volume * 1000) * real(-0.16667)), 1, 3); }
  // How far a crack runs under a blow.
  real crackOf(real force, int s) const {
    const real q = real(0.05) * force / stuff[s].toughness;
    return q > real(1e-9) ? exp(log(q) * real(0.6667)) : real(0);
  }
  // The size of pieces at a distance from a blow (Grady 1982): matter stretched faster has less time to let one crack take the strain
  // off its neighbours, so s = (sqrt(24) K / (density c rate))^(2/3). Near the tip the rate is speed / size of the tip, and falls
  // with the square of the distance (an estimate).
  real rush = 1, tip = real(0.05);  // of the blow being looked at
  real splinter(real far, int s) const {
    const Stuff& m = stuff[s];
    if (m.toughness > real(1e29)) return 0;
    const real near = tip / (tip + far), rate = rush / (2 * tip) * near * near;
    return exp(log(real(4.9) * m.toughness / (sqrt(m.density * m.young) * rate)) * real(0.6667));
  }
  // A soft brittle body is crushed where it is struck, and that bounds the force: the energy of the blow E goes into a dent of
  // volume E / p under a tip of radius R, and p times its area is 2 sqrt(pi R p E). Without this every small splinter of ice
  // struck the floor like steel and broke again and again.
  real crush(const Contact& c) const {
    const Body& a = body[c.a];
    real p = stuff[a.stuff].hardness, tip = a.ball ? a.radius : real(0.2) * a.radius;
    if (c.b >= 0) {
      const Body& b = body[c.b];
      p = min(p, stuff[b.stuff].hardness);
      const real other = b.ball ? b.radius : real(0.2) * b.radius;
      tip = a.ball != b.ball ? (a.ball ? tip : other) : min(tip, other);
    }
    if (p > real(1e29)) return 1e30f;
    return 2 * sqrt(real(3.1416) * tip * p * c.total * max(c.approach, 0) / 2);
  }

  // The hardest blow of this moment that some body does not bear.
  bool findBlow(real dt) {
    target = -1;
    for (int i = 0; i < lumps; i++) worst[lump[i]] = {-1, 0};
    for (int i = 0; i < contacts; i++) {
      const Contact& c = contact[i];
      if (c.approach < real(0.4) || c.total <= 0) continue;
      for (int side = 0; side < 2; side++) {
        int b = side ? c.b : c.a;
        if (b < 0 || body[b].ball || body[b].rod >= 0 || body[b].sheet >= 0 || stuff[body[b].stuff].tensile > real(1e20)) continue;
        if (c.total > worst[b].push) worst[b] = {i, c.total};
      }
    }
    real most = 0;
    for (int i = 0; i < lumps; i++) {
      int b = lump[i];
      if (worst[b].contact < 0) continue;
      const Contact& c = contact[worst[b].contact];
      real time = min(blowTime(c), dt), force = real(1.57) * c.total / time, v = volumeOf(b);
      const real bears_ = crush(c);
      if (force > bears_) force = bears_, time = min(real(1.57) * c.total / force, dt);
      // A slab of this volume and length cannot be stressed more than about this.
      real length_ = 2 * body[b].radius, section = v / length_, arm = max(length_ - real(1.3) * sqrt(section), 0), estimate = force * (1 / section + real(1.5) * arm / (section * sqrt(section)));
      real excess = estimate / (stuff[body[b].stuff].tensile * finer(v));
      // A crack long enough to run through also breaks it (see breakIce).
      if (body[b].lump >= 0) excess = max(excess, crackOf(force, body[b].stuff) / (real(0.35) * exp(log(v) / 3)));
      if (debug) debug(excess, c.total, time);
      if (body[b].blown || c.total <= body[b].borne * real(1.1)) continue;  // has already borne such a blow
      if (excess > 1 && excess > most && v > smallest) most = excess, target = b, targetContact = worst[b].contact, targetTime = time;
    }
    if (target < 0) return false;
    // Loads as the whole body felt them, in its own frame.
    const Mat3 r = quatOf(target).matrix();
    felt = 0;
    for (int i = 0; i < contacts && felt < maxFelt; i++) {
      const Contact& c = contact[i];
      if ((c.a != target && c.b != target) || c.total <= 0) continue;
      real sign = c.a == target ? real(1) : real(-1);
      feel[felt++] = {back(r, c.a == target ? c.onA : c.onB), back(r, c.normal * c.total + c.tangentPush) * (sign * real(1.57) / targetTime)};
    }
    const Contact& c = contact[targetContact];
    hit = back(r, c.a == target ? c.onA : c.onB);
    const int by = c.a == target ? c.b : c.a;
    rush = c.approach;
    tip = by >= 0 && body[by].ball ? body[by].radius : real(0.05);
    return true;
  }
  Quat quatOf(int i) const { return kept[i].q; }

  void breakUp() {
    blows++;
    if (body[target].lump >= 0) { breakIce(target); return; }
    int struck = -1;
    real nearest = 1e30f;
    for (int p = body[target].piece; p >= 0; p = piece[p].next) {
      real d = length(piece[p].centre - hit) - piece[p].radius;
      if (d < nearest) nearest = d, struck = p;
    }
    if (piece[struck].volume > smallest * 4) shatter(struck);
    int broke = tear(target);
    if (!broke) { body[target].borne = contact[targetContact].total; return; }
    broken += broke;
    separate(target);
  }

  // The same for ice of small cells: they are shared among irregular blocks, small near the blow, and the blocks are tried
  // for strength as pieces are.
  void breakIce(int i) {
    constexpr int most = 90;
    static Vec3 seed[most];
    static int link[most][most];
    const Lump l = frozen.lump[body[i].lump];
    int seeds = 0;
    const real room = 2 * body[i].radius, largest = real(0.9) * body[i].radius;
    for (int k = 0; k < 6000 && seeds < most; k++) {
      const real u = uniform(), radius = room * u * u;
      Vec3 d = {uniform() * 2 - 1, uniform() * 2 - 1, uniform() * 2 - 1};
      const real s = length(d);
      if (s > 1 || s < real(0.05)) continue;
      d = hit + d * (radius / s);
      bool good = frozen.full(l, d) > real(0.6);
      for (int o = 0; o < seeds && good; o++) good = length(seed[o] - d) > max(l.h * 2 + real(0.12) * length(d - hit), min(splinter(length(d - hit), body[i].stuff), largest));
      if (good) seed[seeds++] = d;
    }
    if (seeds < 2) { body[i].borne = contact[targetContact].total; return; }
    stress.count = stress.bonds = 0;
    static real weight[most];
    static Vec3 centre[most];
    static Bond bondOf[most * 14];
    int links = 0;
    for (int a = 0; a < seeds; a++) { weight[a] = 0; centre[a] = {}; for (int b = 0; b < seeds; b++) link[a][b] = -1; }
    for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int x = 0; x < l.n[0]; x++) {
      const int e = l.at(x, j, k);
      share_[e - l.first] = -1;
      if (frozen.fill[e] <= 0) continue;
      const Vec3 c = l.middle(x, j, k);
      real nearest = 1e30f;
      for (int s = 0; s < seeds; s++) { const Vec3 d = c - seed[s]; const real q = dot(d, d); if (q < nearest) nearest = q, share_[e - l.first] = short(s); }
      // Thin cells of the skin belong to a block too, though they carry nothing: left to nobody, they held halves together.
      if (frozen.fill[e] < real(0.3)) continue;
      const int own = share_[e - l.first];
      weight[own] += frozen.fill[e];
      centre[own] += c * frozen.fill[e];
      const int step[3] = {1, l.n[0], l.n[0] * l.n[1]}, at[3] = {x, j, k};
      for (int a = 0; a < 3; a++) {
        if (!at[a]) continue;
        const int o = share_[e - l.first - step[a]];
        if (o < 0 || o == own || frozen.fill[e - step[a]] < real(0.3)) continue;
        const int u = o < own ? o : own, v = own + o - u;
        if (link[u][v] < 0) { if (links >= most * 14) continue; link[u][v] = links; bondOf[links++] = {u, v, {}, Polyhedron::unit(seed[v] - seed[u]), 0, 0}; }
        Bond& b = bondOf[link[u][v]];
        Vec3 face = c;
        face[a] -= l.h / 2;
        b.area += l.h * l.h * real(0.7);  // steps of the lattice are longer than the cut itself
        b.centre += face * (l.h * l.h * real(0.7));
      }
    }
    Moments all = frozen.moments(body[i].lump);
    const real cell = l.h * l.h * l.h;
    for (int s = 0; s < seeds; s++) stress.add(weight[s] > 0 ? centre[s] * (1 / weight[s]) : seed[s]);
    for (int k = 0; k < links; k++) bondOf[k].centre = bondOf[k].centre * (1 / bondOf[k].area), stress.join(bondOf[k].a, bondOf[k].b, bondOf[k], stuff[body[i].stuff].young);
    Vec3 force, torque;
    const Vec3 c = all.centre();
    for (int k = 0; k < felt; k++) {
      int best = 0;
      for (int s = 1; s < seeds; s++) if (length(seed[s] - feel[k].at) < length(seed[best] - feel[k].at)) best = s;
      stress.load[best].force += feel[k].force;
      stress.load[best].torque += cross(feel[k].at - stress.place[best], feel[k].force);
      force += feel[k].force;
      torque += cross(feel[k].at - c, feel[k].force);
    }
    if (!body[i].fixed) {
      const Vec3 a = force * (1 / all.volume), turn = inverse(all.inertia()) * torque;
      for (int s = 0; s < seeds; s++) stress.load[s].force = stress.load[s].force - (a + cross(turn, stress.place[s] - c)) * (weight[s] * cell);
    }
    int cuts = crack(stuff[body[i].stuff].tensile * finer(volumeOf(i)));
    // Under the bitten place cracks run down along the force, as far as c = (chi P / K)^(2/3) (Lawn, Evans and Marshall 1980; chi
    // of a blunt blow is taken as 0.05). A crack that has gone through a good part of the block goes on by itself, and the
    // block falls in two. Strength alone does not tell this: large blocks break easier than small ones.
    Vec3 press;
    for (int k = 0; k < felt; k++) if (length(feel[k].at - hit) < real(0.02) && dot(feel[k].force, feel[k].force) > dot(press, press)) press = feel[k].force;
    const real load = length(press);
    if (load > 0) {
      const Vec3 way = press * (1 / load), side = Polyhedron::unit(cross(way, abs(way.x) < real(0.6) ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), other = cross(way, side);
      real deep = 0;  // how far the block goes along the force
      for (real t = l.h; t < 2 * body[i].radius && frozen.full(l, hit + way * t) > real(0.5); t += l.h) deep = t;
      const real first = uniform() * real(3.14159);
      for (int k = 0; k < 4; k++) {
        const real length_ = crackOf(load / real(k + 1), body[i].stuff);
        if (length_ < deep * real(0.35)) break;
        const real angle = first + (k == 0 ? real(0) : k == 1 ? real(1.4) : k == 2 ? real(0.7) : real(2.2));
        const Vec3 n = side * cosine(angle) + other * cosine(angle - real(1.5708));
        for (int e = 0; e < links; e++) {
          const int a = bondOf[e].a, b = bondOf[e].b;
          if (weight[a] <= 0 || weight[b] <= 0 || stress.beam[e].stretch <= 0) continue;
          if (dot(stress.place[a] - hit, n) * dot(stress.place[b] - hit, n) < 0) stress.cut(e), cuts++;
        }
      }
    }
    if (!cuts) { body[i].borne = contact[targetContact].total; return; }
    broken++;
    // Cells hang together within a block and through links that held.
    for (int k = 0; k < links; k++) if (stress.beam[k].stretch <= 0) link[bondOf[k].a][bondOf[k].b] = -1;
    // A crack is a plane between two blocks, and it cuts cells in two: each side gets its own part of a cell, so that the
    // break is flat and sharp instead of a staircase.
    static int group[most];
    for (int s = 0; s < seeds; s++) group[s] = s;
    auto find = [&](int s) { while (group[s] != s) s = group[s]; return s; };
    for (int a = 0; a < seeds; a++) for (int b = a + 1; b < seeds; b++) if (link[a][b] >= 0) group[find(a)] = find(b);
    for (int s = 0; s < seeds; s++) group[s] = find(s);
    for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int x = 0; x < l.n[0]; x++) {
      const int e = l.at(x, j, k) - l.first, own = share_[e];
      cutTo[e] = -1;
      if (own < 0) continue;
      const Vec3 c = l.middle(x, j, k);
      const int step[3] = {1, l.n[0], l.n[0] * l.n[1]}, at[3] = {x, j, k};
      const Vec3 d1 = c - seed[own];
      real nearest = l.h / 2;
      for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
        if (at[a] + d < 0 || at[a] + d >= l.n[a]) continue;
        const int o = e + d * step[a], other = share_[o];
        if (other < 0 || group[other] == group[own]) continue;
        const Vec3 d2 = c - seed[other], apart = seed[other] - seed[own];
        const real t = max(dot(d2, d2) - dot(d1, d1), 0) / (2 * length(apart));
        if (t < nearest) nearest = t, cutTo[e] = o, cutPart[e] = real(0.5) - t / l.h;
      }
    }
    parted(i, [&](int a, int b) { const int u = share_[a - l.first], v = share_[b - l.first]; return u == v || u < 0 || v < 0 || link[u < v ? u : v][u < v ? v : u] >= 0; }, 6, true);
  }
 public:
  // A lump too small for cells goes on as a grain of the same mass. Returns what is too fine even for that, m3.
  real pellet(int i) {
    const Body b = body[i];
    const real v = frozen.volume(b.lump), cold_ = frozen.chill(b.lump);
    remove(i);
    return v > real(5e-8) && splinter(b.stuff, b.x, v, b.v, b.w, stuff[b.stuff].melting + cold_, &b.q) ? real(0) : v;
  }

 private:
 public:
  // Ice crushed at the place of a blow leaves a pit of volume E / p; what was in it flies off as crumbs.
  void pit() {
    for (int k = 0, done = 0; k < contacts && done < 8; k++) {
      const Contact& c = contact[k];
      if (c.approach < 1 || c.total <= 0) continue;
      for (int side = 0; side < 2; side++) {
        const int i = side ? c.b : c.a;
        if (i < 0 || !body[i].alive || body[i].lump < 0 || stuff[body[i].stuff].hardness > real(1e29)) continue;
        Lump& l = frozen.lump[body[i].lump];
        const real cell = l.h * l.h * l.h, want = min(c.total * c.approach / 2 / stuff[body[i].stuff].hardness, frozen.volume(body[i].lump) / 10);
        if (want < cell / 2) continue;
        done++;
        const Mat3 r = body[i].q.matrix();
        const Vec3 at = back(r, side ? c.rb : c.ra);
        const real reach = real(1.3) * exp(log(want) / 3) + l.h;  // a flat dish, taken from the nearest cells outwards
        real got = 0;
        for (real far = l.h; got < want && far <= reach; far += l.h / 2)
          for (int z = 0; z < l.n[2]; z++) for (int y = 0; y < l.n[1]; y++) for (int x = 0; x < l.n[0] && got < want; x++) {
            real& f = frozen.fill[l.at(x, y, z)];
            if (f <= 0 || length(l.middle(x, y, z) - at) > far) continue;
            const real take = min(f, (want - got) / cell);
            f -= take; got += take * cell;
          }
        if (got <= 0) continue;
        const real cold_ = stuff[body[i].stuff].melting + frozen.chill(body[i].lump);
        const Vec3 out = c.normal * (side ? real(-1) : real(1)), where = body[i].x + r * at;
        const int bits = int(clamp(got / real(1.5e-6), 1, 10));
        for (int q = 0; q < bits; q++) {
          const Vec3 any = {uniform() * 2 - 1, uniform() * 2 - 1, uniform() * 2 - 1};
          const int g = addBall(body[i].stuff, where - out * real(0.01) + any * real(0.012), real(0.62035) * exp(log(got / bits) / 3), body[i].v + (any - out) * (c.approach * real(0.3)));
          if (g < 0) { crumbled += got / bits * stuff[body[i].stuff].density; continue; }
          body[g].temperature = cold_; body[g].angular = true;
        }
        l.changed = true;
        weigh(i);
        body[i].calm = 0;
      }
    }
  }

 private:
  int crack(real bearable) {
    int cuts = 0;
    for (int round = 0; round < 14; round++) {
      stress.solve(60);
      real most = 0;
      for (int k = 0; k < stress.bonds; k++) if (stress.beam[k].stretch > 0) most = max(most, stress.tension(k));
      if (most < bearable) break;
      const real limit = max(bearable, most * real(0.6));
      for (int k = 0; k < stress.bonds; k++) strained[k] = stress.beam[k].stretch > 0 && stress.tension(k) >= limit;
      for (int k = 0; k < stress.bonds; k++) if (strained[k]) stress.cut(k), cuts++;
    }
    return cuts;
  }

 public:
  // Parts of a lump of ice that no longer hang together become bodies of their own. Crumbs join nothing: their ice is
  // returned, so that it can go on as water. `holds(a, b)`: do these neighbouring cells hold each other?
  template <class F>
  real parted(int i, F&& holds, int least = 12, bool broken_ = false) {
    static int queue[Frozen::maxCells], part[Frozen::maxCells];
    const int own = body[i].lump;
    const Lump l = frozen.lump[own];
    const int step[3] = {1, l.n[0], l.n[0] * l.n[1]};
    int parts = 0;
    static int size_[4000];
    for (int e = 0; e < l.total; e++) part[e] = -1;
    for (int e = 0; e < l.total; e++) {
      if (part[e] >= 0 || frozen.fill[l.first + e] < real(0.05) || parts >= 4000) continue;
      int head = 0, tail = 0;
      queue[tail++] = e;
      part[e] = parts;
      while (head < tail) {
        const int c = queue[head++], x[3] = {c % l.n[0], c / l.n[0] % l.n[1], c / step[2]};
        for (int a = 0; a < 3; a++) for (int d = -1; d < 2; d += 2) {
          if (x[a] + d < 0 || x[a] + d >= l.n[a]) continue;
          const int o = c + d * step[a];
          if (part[o] >= 0 || frozen.fill[l.first + o] < real(0.05) || !holds(l.first + c, l.first + o)) continue;
          part[o] = parts;
          queue[tail++] = o;
        }
      }
      size_[parts++] = tail;
    }
    if (parts < 2) return 0;
    int largest = 0;
    for (int p = 1; p < parts; p++) if (size_[p] > size_[largest]) largest = p;
    real crumbs = 0;
    const real cell = l.h * l.h * l.h;
    const Body whole = body[i];
    const Mat3 turned = whole.q.matrix();
    // What each cell gives to the block across the crack.
    static real across[Frozen::maxCells];
    if (broken_) for (int e = 0; e < l.total; e++) {
      const int to = cutTo[e];
      across[e] = part[e] >= 0 && to >= 0 && part[to] >= 0 && part[to] != part[e] ? cutPart[e] * frozen.fill[l.first + e] : real(0);
    }
    for (int p = 0; p < parts; p++) {
      if (p == largest) continue;
      int lo[3] = {l.n[0], l.n[1], l.n[2]}, hi[3] = {-1, -1, -1};
      for (int e = 0; e < l.total; e++) if (part[e] == p) { const int x[3] = {e % l.n[0], e / l.n[0] % l.n[1], e / step[2]}; for (int a = 0; a < 3; a++) lo[a] = x[a] < lo[a] ? x[a] : lo[a], hi[a] = x[a] > hi[a] ? x[a] : hi[a]; }
      int n[3];
      for (int a = 0; a < 3; a++) n[a] = hi[a] - lo[a] + 5;
      int b = -1, m = -1;
      if (size_[p] >= least) {
        b = newBody();
        if (b >= 0) m = frozen.create(b, n, l.h, l.corner + Vec3{real(lo[0] - 2), real(lo[1] - 2), real(lo[2] - 2)} * l.h);
        if (b >= 0 && m < 0) body[b].alive = false;
      }
      const Lump from = frozen.lump[own];  // the store may have been packed
      real small = 0, chill = 0;
      Vec3 where;
      for (int e = 0; e < l.total; e++) {
        if (part[e] != p) continue;
        if (m >= 0) {
          const int to = frozen.lump[m].at(e % l.n[0] - lo[0] + 2, e / l.n[0] % l.n[1] - lo[1] + 2, e / step[2] - lo[2] + 2);
          frozen.fill[to] = frozen.fill[from.first + e] - (broken_ ? across[e] : real(0));
          frozen.warm[to] = frozen.warm[from.first + e];
        } else {
          const real v = (frozen.fill[from.first + e] - (broken_ ? across[e] : real(0))) * cell;
          small += v;
          chill += v * frozen.warm[from.first + e];
          where += l.middle(e % l.n[0], e / l.n[0] % l.n[1], e / step[2]) * v;
        }
        // what this block leaves to the largest one stays where it is
        frozen.fill[from.first + e] = broken_ && across[e] > 0 && part[cutTo[e]] == largest ? across[e] : real(0);
      }
      if (broken_) for (int e = 0; e < l.total; e++) {  // and what others leave to this one
        if (across[e] <= 0 || part[e] == p || part[cutTo[e]] != p) continue;
        if (m >= 0) {
          const int to = frozen.lump[m].at(e % l.n[0] - lo[0] + 2, e / l.n[0] % l.n[1] - lo[1] + 2, e / step[2] - lo[2] + 2);
          frozen.fill[to] = across[e];
          frozen.warm[to] = frozen.warm[from.first + e];
        } else small += across[e] * cell, chill += across[e] * cell * frozen.warm[from.first + e], where += l.middle(e % l.n[0], e / l.n[0] % l.n[1], e / step[2]) * (across[e] * cell);
        if (part[e] == largest) frozen.fill[from.first + e] -= across[e];
      }
      if (m < 0 && small > 0) {
        // A splinter too small for cells of its own is a grain; only melt goes on as water.
        const Vec3 at = whole.x + turned * (where * (1 / small));
        if (!(broken_ || small > real(5e-8)) || !splinter(whole.stuff, at, small, whole.at(at - whole.x), whole.w, stuff[whole.stuff].melting + chill / small)) crumbs += small;
      }
      if (m < 0) continue;
      Body& c = body[b];
      c = whole;
      c.fixed = false;
      c.lump = m;
      c.borne = 0;
      c.calm = 0;
      weigh(b);
    }
    frozen.lump[own].changed = true;
    body[i].borne = 0;
    body[i].calm = 0;
    if (size_[largest] < least) {
      const real rest_ = frozen.volume(own), cold_ = frozen.chill(own);
      remove(i);
      if (!(rest_ > (broken_ ? real(0) : real(5e-8))) || !splinter(whole.stuff, whole.x, rest_, whole.v, whole.w, stuff[whole.stuff].melting + cold_)) crumbs += rest_;
    } else weigh(i);
    return crumbs;
  }
  // One lump of ice takes in another where they lie: the second lattice is poured into the first.
  bool merge(int i, int j) {
    const Body &a = body[i], &b = body[j];
    if (i == j || !a.alive || !b.alive || a.lump < 0 || b.lump < 0) return false;
    const Mat3 ra = a.q.matrix(), rb = b.q.matrix();
    const Lump from = frozen.lump[b.lump], base = frozen.lump[a.lump];
    // room for both
    int lo[3], hi[3];
    for (int c = 0; c < 3; c++) lo[c] = 0, hi[c] = base.n[c];
    for (int k = 0; k < from.n[2]; k++) for (int q = 0; q < from.n[1]; q++) for (int p = 0; p < from.n[0]; p++) {  // for its ice, not for its empty margins
      if (frozen.fill[from.at(p, q, k)] <= 0) continue;
      const Vec3 y = (back(ra, b.x + rb * from.middle(p, q, k) - a.x) - base.corner) * (1 / base.h);
      for (int c = 0; c < 3; c++) { const int f = int(y[c] + 1000) - 1000; lo[c] = f - 2 < lo[c] ? f - 2 : lo[c]; hi[c] = f + 3 > hi[c] ? f + 3 : hi[c]; }
    }
    int n[3];
    for (int c = 0; c < 3; c++) n[c] = hi[c] - lo[c];
    const int l = frozen.create(i, n, base.h, base.corner + Vec3{real(lo[0]), real(lo[1]), real(lo[2])} * base.h);
    if (l < 0) return false;
    const Lump to = frozen.lump[l], one_ = frozen.lump[a.lump], two = frozen.lump[b.lump];
    for (int k = 0; k < one_.n[2]; k++) for (int q = 0; q < one_.n[1]; q++) for (int p = 0; p < one_.n[0]; p++) {
      const int e = to.at(p - lo[0], q - lo[1], k - lo[2]), o = one_.at(p, q, k);
      frozen.fill[e] = frozen.fill[o]; frozen.warm[e] = frozen.warm[o];
    }
    real extra = 0;
    const real ratio = two.h * two.h * two.h / (to.h * to.h * to.h);
    for (int k = 0; k < two.n[2]; k++) for (int q = 0; q < two.n[1]; q++) for (int p = 0; p < two.n[0]; p++) {
      const int o = two.at(p, q, k);
      const real f = frozen.fill[o] * ratio;
      if (f <= 0) continue;
      const Vec3 y = (back(ra, b.x + rb * two.middle(p, q, k) - a.x) - to.corner) * (1 / to.h) - Vec3{1, 1, 1} * real(0.5);
      const int c[3] = {int(y.x + 1) - 1, int(y.y + 1) - 1, int(y.z + 1) - 1};
      const real t[3] = {y.x - c[0], y.y - c[1], y.z - c[2]};
      for (int m = 0; m < 8; m++) {
        if (!to.holds(c[0] + (m & 1), c[1] + (m >> 1 & 1), c[2] + (m >> 2))) continue;
        const int e = to.at(c[0] + (m & 1), c[1] + (m >> 1 & 1), c[2] + (m >> 2));
        const real part = f * ((m & 1 ? t[0] : 1 - t[0]) * (m >> 1 & 1 ? t[1] : 1 - t[1]) * (m >> 2 ? t[2] : 1 - t[2]));
        if (part <= real(1e-7)) { extra += max(part, 0); continue; }
        const real sum = frozen.fill[e] + part;
        frozen.warm[e] = (frozen.warm[e] * frozen.fill[e] + frozen.warm[o] * part) / sum;
        frozen.fill[e] = min(sum, 1);
        extra += sum - frozen.fill[e];
      }
    }
    // What did not fit goes to cells that are not full yet.
    for (int e = to.first; e < to.first + to.total && extra > 0; e++) {
      if (frozen.fill[e] < real(0.5) || frozen.fill[e] >= 1) continue;
      const real take_ = min(extra, 1 - frozen.fill[e]);
      frozen.fill[e] += take_; extra -= take_;
    }
    crumbled += max(extra, 0) * to.h * to.h * to.h * stuff[a.stuff].density;  // no room left: it goes on as water
    const real ma = 1 / max(a.inverseMass, real(1e-9)), mb = 1 / max(b.inverseMass, real(1e-9));
    body[i].v = (a.v * ma + b.v * mb) * (1 / (ma + mb));
    body[i].w = (a.w * ma + b.w * mb) * (1 / (ma + mb));
    frozen.release(body[i].lump);
    body[i].lump = l;
    remove(j);
    body[i].calm = 0;
    frozen.crop(l);  // each merger leaves margins, and after a dozen of them there was no room for the next
    weigh(i);
    return true;
  }

 private:
  short share_[Frozen::maxCells];
  int cutTo[Frozen::maxCells];
  real cutPart[Frozen::maxCells];
  // Cuts a piece into cells around points that crowd near the blow (Voronoi).
  void shatter(int p) {
    static Vec3 seed[finest];
    const Polyhedron whole = piece[p].shape;
    int seeds = 0, want = int(clamp(piece[p].volume / smallest, 4, finest));
    real reach = 2 * piece[p].radius;
    for (int k = 0; k < 4000 && seeds < want; k++) {
      real u = uniform(), radius = reach * u * u;
      Vec3 d = {uniform() * 2 - 1, uniform() * 2 - 1, uniform() * 2 - 1};
      real l = length(d);
      if (l > 1 || l < real(0.05)) continue;
      Vec3 s = hit + d * (radius / l);
      bool inside = true;
      for (int f = 0; f < whole.faces && inside; f++) inside = dot(whole.face[f].normal, s) < whole.face[f].distance - real(0.002);
      for (int o = 0; o < seeds && inside; o++) inside = length(seed[o] - s) > real(0.018);
      if (inside) seed[seeds++] = s;
    }
    split(p, seed, seeds, true);
  }

  // Cuts a piece into the cells of the given points and joins the cells by bonds.
  void split(int p, const Vec3* seed, int seeds, bool fresh) {
    if (seeds < 2) return;
    static int child[maxPieces], order[maxPieces];
    const Polyhedron whole = piece[p].shape;
    const int body_ = piece[p].body;
    for (int k = 0; k < seeds; k++) { child[k] = k ? newPiece() : p; if (child[k] < 0) { seeds = k; break; } }
    for (int k = 0; k < maxPieces; k++) order[k] = -1;
    for (int k = 0; k < seeds; k++) order[child[k]] = k;
    for (int k = 0; k < seeds; k++) {
      Polyhedron cell = whole;
      bool left_ = true;
      for (int o = 0; o < seeds && left_; o++) {
        if (o == k) continue;
        Vec3 d = seed[o] - seed[k];
        real l = length(d);
        left_ = cell.cut(d * (1 / l), dot(d, (seed[o] + seed[k]) * real(0.5)) / l, child[o], fresh);
      }
      Piece& c = piece[child[k]];
      c.shape = cell;
      c.shift = piece[p].shift; c.skin = piece[p].skin; c.burnt = piece[p].burnt; c.damp = piece[p].damp; c.shrunk = piece[p].shrunk; c.shed = piece[p].shed;
      if (k) { c.body = body_; c.next = body[body_].piece; body[body_].piece = child[k]; }
      Moments m;
      m.add(cell);
      c.volume = c.whole = m.volume;
      c.centre = m.centre();
      c.radius = 0;
      for (int v = 0; v < cell.vertices; v++) c.radius = max(c.radius, length(cell.vertex[v] - c.centre));
    }
    for (int k = 0; k < bonds;) if (bond[k].a == p || bond[k].b == p) bond[k] = bond[--bonds]; else k++;
    for (int k = 0; k < seeds; k++)
      for (int f = 0; f < piece[child[k]].shape.faces; f++) {
        const Face& a = piece[child[k]].shape.face[f];
        if (a.neighbour < 0 || bonds >= maxBonds) continue;
        if (order[a.neighbour] >= 0 && order[a.neighbour] < k) continue;  // already joined from the other side
        real area;
        Vec3 c = piece[child[k]].shape.middle(a, area);
        if (area > real(1e-7)) bond[bonds++] = {child[k], a.neighbour, c, a.normal, area, a.distance};
      }
  }

  // Loosens the bonds that cannot bear the load, the most strained first, because a crack concentrates stress ahead of itself.
  int tear(int i) {
    static int node[maxPieces], which[maxBonds];
    stress.count = stress.bonds = 0;
    Moments all;
    for (int p = body[i].piece; p >= 0; p = piece[p].next) node[p] = stress.add(piece[p].centre), all.add(piece[p].shape);
    for (int k = 0; k < bonds; k++)
      if (piece[bond[k].a].body == i) which[stress.bonds] = k, stress.join(node[bond[k].a], node[bond[k].b], bond[k], stuff[body[i].stuff].young);
    if (!stress.bonds) return 0;
    Vec3 force, torque, c = all.centre();
    for (int k = 0; k < felt; k++) {
      int best = -1;
      real nearest = 1e30f;
      for (int p = body[i].piece; p >= 0; p = piece[p].next) {
        real d = 0;
        for (int f = 0; f < piece[p].shape.faces; f++) d = max(d, dot(piece[p].shape.face[f].normal, feel[k].at) - piece[p].shape.face[f].distance);
        if (d < nearest) nearest = d, best = p;
      }
      auto& l = stress.load[node[best]];
      l.force += feel[k].force;
      l.torque += cross(feel[k].at - piece[best].centre, feel[k].force);
      force += feel[k].force;
      torque += cross(feel[k].at - c, feel[k].force);
    }
    // Every part resists being accelerated together with the whole.
    if (!body[i].fixed) {
      Vec3 a = force * (1 / all.volume), turn = inverse(all.inertia()) * torque;
      for (int p = body[i].piece; p >= 0; p = piece[p].next) {
        Moments own;
        own.add(piece[p].shape);
        auto& l = stress.load[node[p]];
        l.force = l.force - (a + cross(turn, piece[p].centre - c)) * piece[p].volume;
        l.torque = l.torque - own.inertia() * turn;
      }
    }
    real bearable = stuff[body[i].stuff].tensile;
    int cuts = 0;
    for (int round = 0; round < 14; round++) {
      stress.solve(60);
      real most = 0;
      for (int k = 0; k < stress.bonds; k++) if (stress.beam[k].stretch > 0) most = max(most, stress.tension(k));
      if (most < bearable) break;
      real limit = max(bearable, most * real(0.6));
      for (int k = 0; k < stress.bonds; k++)
        if (stress.beam[k].stretch > 0 && stress.tension(k) >= limit) strained[k] = true; else strained[k] = false;
      for (int k = 0; k < stress.bonds; k++) if (strained[k]) stress.cut(k), cuts++;
    }
    for (int k = stress.bonds - 1; k >= 0; k--) if (stress.beam[k].stretch <= 0) loosen(which[k]);
    return cuts;
  }
  void loosen(int k) {
    expose(bond[k], true);
    bond[k] = bond[--bonds];
  }

  // The finest pieces are no longer worth their corners: they become grains.
  void crumble(int i) {
    real v = volumeOf(i);
    if (v > smallest / 4 || stuff[body[i].stuff].melting < real(1e8)) return;  // ice stays a lump: it still has to melt
    Body b = body[i];
    remove(i);
    if (v < real(1e-7)) return;
    int g = addBall(b.stuff, b.x, real(0.62035) * exp(log(v) / 3), b.v);
    if (g < 0) return;
    body[g].w = b.w;
    body[g].q = b.q;
    body[g].angular = true;
    body[g].temperature = b.temperature;
  }

  real uniform() {
    random ^= random << 13; random ^= random >> 17; random ^= random << 5;
    return static_cast<real>(random & 0xffffff) / 16777216;
  }

  static constexpr real smallest = real(6e-5);  // m3: a piece about 4 cm across is not cut further
  static constexpr int finest = 100;  // blocks a struck piece is tried in: only how exact the answer is. Granite breaks alike with 60, 100 and 200; 28 leave no room away from the blow
  static constexpr real bigBall = real(0.05);
  static constexpr int maxCells = 110000, maxFelt = 256;
  static constexpr int maxSkips = 8;
  int skip[maxSkips][2], skips = 0;  // while a bar yields under a body, that body sinks into the bend instead of hitting it
  unsigned random = 77123;
  struct Kept { Vec3 x, v, w; Quat q; } kept[maxBodies];
  real held[maxBodies], allowed[maxBodies];
  struct Past { real push; Vec3 tangent, spin; } past[maxContacts];
  ContactMemory<maxContacts> memory;
  real cellSize = 1;
  int cells[3], start[maxCells + 1], fillAt[maxCells + 1], grain[maxBodies], big[400], bigs = 0;
  static constexpr int maxBigs = 400;
  bool quick[maxBodies] = {};
  int lump[maxBodies], lumps = 0;
  struct Worst { int contact; real push; } worst[maxBodies];
  int target = -1, targetContact = -1, felt = 0;
  real targetTime = 0;
  Vec3 hit;
  Load feel[maxFelt];
  bool strained[maxBonds];
  StressSolver<maxPieces, maxBonds> stress;
};

inline void World::separate(int i) {
  static int group[maxPieces], root[maxPieces], own[maxPieces];
  int n = 0;
  for (int p = body[i].piece; p >= 0; p = piece[p].next) own[n++] = p, group[p] = p;
  auto find = [&](int p) { while (group[p] != p) p = group[p]; return p; };
  for (int k = 0; k < bonds; k++) if (piece[bond[k].a].body == i) { int a = find(bond[k].a), b = find(bond[k].b); if (a != b) group[a] = b; }
  int roots = 0;
  for (int k = 0; k < n; k++) if (find(own[k]) == own[k]) root[roots++] = own[k];
  if (roots < 2) { weigh(i); return; }
  for (int k = 0; k < n; k++) own[k] = own[k];
  const Body whole = body[i];
  int parts[maxPieces];
  for (int g = 0; g < roots; g++) {
    parts[g] = g ? newBody() : i;
    if (parts[g] < 0) parts[g] = i;
    Body& b = body[parts[g]];
    if (g) { b = whole; b.fixed = false; }
    b.piece = -1;
    b.borne = 0;
    b.calm = 0;
  }
  for (int k = 0; k < n; k++) {
    int p = own[k], g = 0, r = find(p);
    while (root[g] != r) g++;
    piece[p].body = parts[g];
    piece[p].next = body[parts[g]].piece;
    body[parts[g]].piece = p;
  }
  if (whole.fixed) body[i].fixed = false;
  for (int g = 0; g < roots; g++) {
    if (body[parts[g]].piece < 0) continue;
    weigh(parts[g]);
    crumble(parts[g]);
  }
}

}  // namespace stiff

#include "shot.hpp"
#include "cosmos.hpp"
