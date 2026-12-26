// The stiff world as seen from WebAssembly.
#include "stiff/elastic.hpp"
#include "stiff/water.hpp"
#include "stiff/film.hpp"
#include "stiff/dew.hpp"
#include "stiff/warmth.hpp"
#include "stiff/fire.hpp"

#define EXPORT extern "C" __attribute__((visibility("default")))

namespace {
using namespace stiff;
World world;
Water water;
Air air;
Fire fire;
Film film;
Dew dew;
Warmth warmth;
Elastic elastic;
Stuff draft;
real heatPace = 1;
struct Corner { Vec3 at, normal, rest; real look, heat; };  // look = stuff + 0.5 on a fresh break, 0.25 where it was melting
constexpr int maxCorners = 240000;
Corner corner[maxCorners];
struct Round { Vec3 at; real radius; Quat turn; real look, heat; };
Round round_[World::maxBodies];
int rounds = 0;
}  // namespace

extern "C" void __wasm_call_ctors();
EXPORT void initialize() { __wasm_call_ctors(); }

EXPORT int open(float x, float y, float z, float waterCell, float pace) {
  world.open({x, y, z});
  heatPace = pace;
  air.close();
  fire.close();
  film.close();
  dew.close();
  warmth.close();
  water.count = 0;
  water.n[0] = 0;
  water.ice = -1;
  elastic.open();
  return waterCell > 0 ? water.open(world.size, waterCell) : 1;
}
EXPORT int addMass(float x, float y, float z, float gm) { return world.gravity.add({x, y, z}, gm); }
EXPORT void setAttraction(float g) { world.attraction = g; }
// Heaps around bodies: corners in the frame of the core, places and normals; ten numbers for each heap as for lumps of ice.
// Warmth of a body for drawing in whole kelvins; the fraction tells how much water is on it.
// A body whose warmth is uneven gives the number of its block of cells instead, less than nothing.
static real shown(const Body& b, real t) { return b.inner >= 0 && (!b.ball || b.radius >= real(0.05) || world.stuff[b.stuff].conductivity > 10) ? -real(b.inner + 1) : real(int(t)) + (b.dew + b.coat[0] + b.coat[1] + b.coat[2] + b.coat[3] > 0 && b.skinArea > 0 ? min(sqrt((b.dew + b.coat[0] + b.coat[1] + b.coat[2] + b.coat[3]) / b.skinArea / (t < 272 ? Dew::frosts : Dew::bears)), 1) * real(0.95) : real(0)); }
static Dune::Corner mantleCorner[World::maxMantles * 6 * Mantle::N * Mantle::N * 6];
static float mantleBlock[World::maxMantles * 10];
static int mantlePicture_ = 1000000, mantleKey = -1;
EXPORT int drawMantles() {
  int blocks = 0, key = 0;
  for (int m = 0; m < World::maxMantles; m++) key = key * 31 + (world.mantle[m].body < 0 ? 0 : world.mantle[m].number + 1);
  const bool fresh = key != mantleKey;
  if (fresh) mantleKey = key, mantlePicture_++;
  constexpr int N = Mantle::N, each = 6 * N * N * 6;
  static Vec3 lean[Mantle::tips], spot[Mantle::tips];
  for (int m = 0; m < World::maxMantles; m++) {
    const Mantle& o = world.mantle[m];
    if (o.body < 0) continue;
    const Body& b = world.body[o.body];
    const float data[10] = {float(m * each), float(each), b.x.x, b.x.y, b.x.z, b.q.w, b.q.x, b.q.y, b.q.z, float(o.stuff)};
    for (int k = 0; k < 10; k++) mantleBlock[blocks * 10 + k] = data[k];
    blocks++;
    if (!fresh) continue;
    for (int f = 0; f < 6; f++) for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
      const int t = f * (N + 1) * (N + 1) + i + (N + 1) * j;
      const Vec3 way = Mantle::place(f, float(i), float(j));
      spot[t] = way * (o.tip[t] - (o.tip[t] < o.core + 0.0008f ? 0.002f : 0.f));  // where there is no sand the core itself is seen
      lean[t] = o.normal(way);
    }
    int c = m * each;
    for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
      const int t = f * (N + 1) * (N + 1) + i + (N + 1) * j, order[6] = {t, t + 1, t + N + 1, t + 1, t + N + 2, t + N + 1};
      for (int k : order) mantleCorner[c++] = {spot[k], lean[k]};
    }
  }
  return blocks;
}
EXPORT const Dune::Corner* mantleCorners() { return mantleCorner; }
EXPORT int mantleTotal() { return World::maxMantles * 6 * Mantle::N * Mantle::N * 6; }
EXPORT const float* mantleBlocks() { return mantleBlock; }
EXPORT int mantlePicture() { return mantlePicture_; }
EXPORT float* stuffDraft() { return &draft.density; }
EXPORT int stuffFields() { return sizeof(Stuff) / sizeof(real); }
EXPORT int addStuff() { return world.addStuff(draft); }
EXPORT int addBox(int s, float x, float y, float z, float hx, float hy, float hz, float vx, float vy, float vz, float t, int fixed) {
  int i = world.addBox(s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz}, fixed != 0);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
// Ice made of small cells, a few along each cell of water; degrees Celsius.
EXPORT int addIce(int s, float x, float y, float z, float hx, float hy, float hz, float degrees, int fixed) { return world.addIce(s, {x, y, z}, {hx, hy, hz}, water.n[0] ? water.cell / real(water.iceParts) : real(0.012), degrees, fixed != 0); }
EXPORT int addIceBall(int s, float x, float y, float z, float r, float vx, float vy, float vz, float degrees) {
  const int i = world.addIce(s, {x, y, z}, {r, r, r}, water.n[0] ? water.cell / real(water.iceParts) : real(0.012), degrees, false, true);
  if (i >= 0) world.body[i].v = {vx, vy, vz};
  return i;
}
EXPORT void setHeater(int body, float watts, float upTo) { world.body[body].watts = watts; world.body[body].upTo = upTo; }
EXPORT void bathe(float t) { water.bathe(t); }
EXPORT void freezeAll(float degrees) { water.freezeAll(world, degrees); }
EXPORT void setJet(int on, float x, float y, float z, float vx, float vy, float vz, float r, float t, int stuff) {
  water.jet.on = on != 0;
  water.jet.what = stuff < 0 ? 0 : max(water.liquidOf(world, stuff), 0);
  water.jet.at = {x, y, z};
  water.jet.velocity = {vx, vy, vz};
  water.jet.radius = r;
  water.jet.temperature = t;
}
EXPORT void setWind(int on, float x, float y, float z, float ax, float ay, float az, float speed, float radius) {
  world.wind.on = on != 0; world.wind.at = {x, y, z}; world.wind.along = {ax, ay, az}; world.wind.speed = speed; world.wind.radius = radius;
}
EXPORT void setAir(float t, float touch) { water.airTemperature = t; water.airTouch = touch; }
EXPORT int addSheet(int s, float x, float y, float z, float hx, float hy, float hz, float t, int fixed) {
  const int i = world.addSheet(s, {x, y, z}, {hx, hy, hz}, fixed != 0);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addRod(int s, float x, float y, float z, float hx, float hy, float hz, float vx, float vy, float vz, float t) {
  int i = world.addRod(s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz});
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addHeap(int s, float x, float top, float z) { return world.addHeap(s, {x, top, z}); }
EXPORT int drawDune() { world.dune.draw(); return world.dune.corners; }  // call first; corners are places and normals
EXPORT const Dune::Corner* duneCorners() { return world.dune.corner; }
EXPORT int dunePicture() { return world.dune.number; }
EXPORT int duneStuff() { return world.dune.stuff; }
EXPORT void setMostWater(float litres) {
  int n = int(litres * real(0.001) / water.volumeOfDrop());
  water.most = n < Water::maxDrops ? n : Water::maxDrops;
}
// Kilograms: 0 of what can melt and is solid, 1 of water, 2 of steam.
EXPORT float massOf(int phase) {
  if (phase == 3) return world.dune.here() ? world.dune.water() * Water::density : real(0);
  if (phase > 0) return (phase == 1 ? water.wholes() : water.boiled + water.vapoured) * water.volumeOfDrop() * Water::density;
  real m = 0;
  if (phase == -1) { for (int k = 1; k < water.liquids; k++) m += water.wholes(k) * water.volumeOfDrop() * water.liquid[k].density; return m; }  // all other liquids
  for (int i = 0; i < world.bodies; i++) {
    const Stuff& s = world.stuff[world.body[i].stuff];
    if (world.body[i].alive && ((world.body[i].lump >= 0 && world.body[i].stuff == water.ice) || (world.body[i].ball && world.body[i].stuff == water.ice))) m += world.volumeOf(i) * s.density;
  }
  return m;
}
EXPORT void setIce(int stuff) { water.ice = stuff; }
// Matter that bends visibly: a box, or a ball when only the first half-size is given.
EXPORT int addSoft(int s, float x, float y, float z, float hx, float hy, float hz, float spacing, float vx, float vy, float vz) {
  return hy > 0 ? elastic.addBox(world, s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz}, spacing) : elastic.addBall(world, s, {x, y, z}, hx, {vx, vy, vz}, spacing);
}
EXPORT void setDrain(int on) { water.drain = on != 0; }
// Set liquids stay particles.
EXPORT void setWhole(int on) { water.whole = on != 0; water.solid.close(); }
EXPORT void setWalls(int on) { world.walls = on != 0; warmth.airless = !on; if (on) { air.open(world.size); film.reach = world.size; film.open(air); } }
// Air as a block of cells, four bytes each: mist, soot, warmth, light that gets there. Zero when there is nothing to see.
EXPORT int drawAir(float x, float y, float z, int point) { if (!air.seen()) return 0; air.draw({x, y, z}, point != 0); return air.number; }
EXPORT const unsigned char* airPicture() { return air.picture; }
EXPORT int airCells(int axis) { return air.n[axis]; }
// Droplets on the glass, a byte for each patch; zero when glass is dry.
EXPORT int drawFilm() { if (!film.any) return 0; film.draw(water); return film.number; }
EXPORT const unsigned char* filmPicture() { return film.picture; }
EXPORT int filmSize(int k) { return k < 4 ? film.wide[k] : film.high; }
EXPORT float filmSide() { return film.side; }
EXPORT float dewWater() { return dew.kg(world); }
EXPORT float filmWater() { return film.kg(); }
EXPORT float airCell() { return air.cell; }
EXPORT void setTorch(int on, float x, float y, float z, float dx, float dy, float dz) { fire.torch.on = on != 0; fire.torch.along = {dx, dy, dz}; fire.torch.at = Vec3{x, y, z} - fire.torch.along * real(0.05); }
// Light of the fire: where its middle is and how many watts it glows with.
static float fireLight_[4];
EXPORT float fireBurnt() { return fire.burnt; }
EXPORT const float* fireLight() { fireLight_[0] = fire.heart.x; fireLight_[1] = fire.heart.y; fireLight_[2] = fire.heart.z; fireLight_[3] = air.awake ? fire.power : 0; return fireLight_; }
EXPORT int addBall(int s, float x, float y, float z, float r, float vx, float vy, float vz, float t, int fixed) {
  int i = world.addBall(s, {x, y, z}, r, {vx, vy, vz});
  if (i >= 0 && fixed) world.hold(i);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addGrains(int s, float x, float y, float z, float hx, float hy, float hz, float r, float apart, float vx, float vy, float vz) { return world.addGrains(s, {x, y, z}, {hx, hy, hz}, r, apart, {vx, vy, vz}); }
EXPORT void fillLiquid(int stuff, float x, float y, float z, float hx, float hy, float hz, float t) { const int k = water.liquidOf(world, stuff); if (k >= 0) water.fill({x - hx, y - hy, z - hz}, {x + hx, y + hy, z + hz}, t, k); }
EXPORT void fillWater(float x, float y, float z, float hx, float hy, float hz, float t) { water.fill({x - hx, y - hy, z - hz}, {x + hx, y + hy, z + hz}, t); }

EXPORT float advance(float time, int maxSteps) {
  int n = int(time * 60 + real(0.99));
  if (n < 1) n = 1;
  real dt = time / real(n), done = 0;
  for (int i = 0; i < n && i < maxSteps; i++) {
    water.step(world, dt, heatPace);
    air.step(world, water, dt, heatPace, fire.alive(world), [&](real h) { fire.step(world, water, air, h, heatPace); });
    film.step(air, water, dt, heatPace);
    dew.step(world, water, air, dt, heatPace);
    warmth.step(world, water, dt, heatPace);
    // What lies between something soft and something heavy is told by both how to move, and must not wait long for the other's
    // word: at full steps a cube sank through the board that carried it.
    const int parts = elastic.solids ? 2 : 1;
    elastic.substeps = 16 / parts;
    for (int k = 0; k < parts; k++) { elastic.step(world, dt / real(parts)); world.step(dt / real(parts)); }
    done += dt;
  }
  return done;
}

EXPORT const Corner* corners() { return corner; }
EXPORT int drawCorners() {
  int c = 0;
  for (int i = 0; i < world.bodies; i++) {
    const Body& b = world.body[i];
    if (!b.alive || b.ball) continue;
    Mat3 r = b.q.matrix();
    // A dented sheet is one smooth surface: its corners take the mean direction of the slabs around them.
    static Vec3 lean[Sheet::maxNodes];
    const Sheet* net = b.sheet >= 0 ? &world.sheet[b.sheet] : nullptr;
    if (net) {
      for (int k = 0; k < net->nodes; k++) lean[k] = {};
      for (int t = 0; t < net->tris; t++) {
        const Sheet::Tri& q = net->tri[t];
        Vec3 n = cross(net->at(q.b) - net->at(q.a), net->at(q.c) - net->at(q.a));
        if (dot(n, net->frame.column[2]) < 0) n = n * -1;
        lean[q.a] += n; lean[q.b] += n; lean[q.c] += n;
      }
      for (int t = 0; t < net->tris; t++) for (int side = -1; side < 2; side += 2) {
        const int own[3] = {net->tri[t].a, net->tri[t].b, net->tri[t].c};
        for (int k : own) if (c < maxCorners) {
          const Vec3 q = net->at(k) + net->frame.column[2] * (net->half * real(side));
          corner[c++] = {b.x + r * q, r * lean[k] * (real(side) / length(lean[k])), q - net->origin, real(b.stuff), shown(b, b.temperature)};
        }
      }
    }
    for (int p = b.piece; p >= 0; p = world.piece[p].next) {
      const Piece& s = world.piece[p];
      for (int f = net ? 2 : 0; f < s.shape.faces; f++) {
        const Face& a = s.shape.face[f];
        if (a.neighbour >= 0 && !s.carved) continue;
        Vec3 n = r * a.normal;
        for (int k = 1; k + 1 < a.count && c + 3 <= maxCorners; k++) {
          const int fan[3] = {0, k, k + 1};
          for (int v : fan) {
            Vec3 q = s.shape.vertex[s.shape.loop[a.first + v]];
            corner[c++] = {b.x + r * q, n, q + s.shift, real(b.stuff) + (world.stuff[b.stuff].burns > 0 ? min(a.coal * real(2.5), 1) * real(0.85) : a.fresh ? real(0.5) : s.carved || abs(s.volume - s.whole) > real(0.01) * s.whole ? real(0.25) : real(0)), world.stuff[b.stuff].burns > 0 ? shown(b, a.skin) : shown(b, b.temperature)};
          }
        }
      }
    }
  }
  // Liquids that are not clear, and lumps of cells that are not ice.
  water.draw(world);
  for (int k = 0; k + 3 <= water.hots && c + 3 <= maxCorners; k += 3) for (int m = 0; m < 3; m++) { const Water::Hot& q = water.hot[k + m]; corner[c++] = {q.at, q.normal, q.at, q.stuff, real(int(q.warmth))}; }
  for (int l = 0; l < Frozen::maxLumps; l++) {
    const int i = world.frozen.lump[l].body;
    if (i < 0 || !world.frozen.corners[l] || world.body[i].stuff == water.ice || !water.n[0]) continue;
    const Body& b = world.body[i];
    const Mat3 r = b.q.matrix();
    for (int k = 0; k < world.frozen.corners[l] && c < maxCorners; k++) { const Frozen::Corner& q = world.frozen.corner[world.frozen.cornerFirst[l] + k]; corner[c++] = {b.x + r * q.at, r * q.normal, q.at, real(b.stuff), shown(b, b.temperature)}; }
    c -= c % 3;
  }
  elastic.surface([&](int stuff, Vec3 at, Vec3 normal, Vec3 rest) { if (c < maxCorners) corner[c++] = {at, normal, rest, real(stuff), 293}; });
  return c;
}
// The same bodies as sheets of planes, for rays: a row of 48 fours for each convex piece or ball. Where it is and how large, how
// it is turned, its body and substance, its shift and number of planes, then the planes.
struct Row { Vec3 centre; real radius; Quat turn; Vec3 body; real stuff; Vec3 shift; real planes; struct { Vec3 normal; real distance; } plane[44]; } row[256];
EXPORT const Row* solids() { return row; }
EXPORT int drawSolids() {
  int n = 0;
  for (int i = 0; i < world.bodies && n < 256; i++) {
    const Body& b = world.body[i];
    if (!b.alive || b.lump >= 0 || (b.ball && b.radius < real(0.02))) continue;
    if (b.ball) { row[n].centre = b.x; row[n].radius = b.radius; row[n].turn = b.q; row[n].body = b.x; row[n].stuff = real(b.stuff); row[n].shift = {}; row[n].planes = 0; n++; continue; }
    const Mat3 r = b.q.matrix();
    for (int p = b.piece; p >= 0 && n < 256; p = world.piece[p].next) {
      const Piece& s = world.piece[p];
      Row& w = row[n++];
      w.centre = b.x + r * s.centre; w.radius = s.radius; w.turn = b.q; w.body = b.x; w.stuff = real(b.stuff); w.shift = s.shift; w.planes = real(s.shape.faces);
      for (int f = 0; f < s.shape.faces; f++) { const Vec3 m = r * s.shape.face[f].normal; w.plane[f] = {m, s.shape.face[f].distance + dot(m, b.x)}; }
    }
  }
  return n;
}
// Uneven warmth: for each body that has it a block of cells, temperature and water in each, and where the block is in the frame of its picture.
static real warmCell[Inner::most * Inner::cells * 2], warmBox[Inner::most * 8];
EXPORT const real* warmCells() { return warmCell; }
EXPORT const real* warmBoxes() { return warmBox; }
EXPORT int drawWarmth() {
  int slots = 0;
  for (int s = 0; s < Inner::most; s++) {
    const Inner::Field& f = world.inner.field[s];
    if (f.body < 0 || !world.body[f.body].alive || world.body[f.body].inner != s) continue;
    slots = s + 1;
    world.inner.draw(world, s, warmCell + s * Inner::cells * 2, Dew::bears, Dew::frosts);
    const Body& b = world.body[f.body];
    const Vec3 lo = f.low + (b.piece >= 0 ? world.piece[b.piece].shift : Vec3{}), size = f.step * real(Inner::side);
    real* o = warmBox + s * 8;
    for (int a = 0; a < 3; a++) o[a] = lo[a], o[4 + a] = size[a];
  }
  return slots;
}
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls() {
  rounds = 0;
  for (int i = 0; i < world.bodies; i++) {
    const Body& b = world.body[i];
    if (b.alive && b.ball) round_[rounds++] = {b.x, b.radius, b.q, real(b.stuff) + (world.stuff[b.stuff].burns > 0 && b.radius < real(0.01) ? real(0.85) : real(0)), shown(b, b.temperature)};
  }
  for (int k = 0; k < water.beads && rounds < World::maxBodies; k++) { const Water::Bead& q = water.bead[k]; round_[rounds++] = {q.at, q.radius, Quat{}, q.stuff, real(int(q.warmth))}; }
  return rounds;
}
EXPORT const Water::Drop* drops() { return water.drop; }
EXPORT int dropFields() { return sizeof(Water::Drop) / sizeof(real); }
EXPORT int bodyCount() {
  int n = 0;
  for (int i = 0; i < world.bodies; i++) n += world.body[i].alive;
  return n + elastic.nodes;
}
EXPORT int isStill() { bool a = water.asleep || !water.count; for (int s = 0; s < elastic.solids; s++) a &= elastic.solid[s].asleep; return a; }
EXPORT int dropCount() { return water.count; }
EXPORT int drawWater() { water.draw(world); return water.corners; }  // call first; corners are places and normals
EXPORT const Water::Corner* waterCorners() { return water.corner; }
EXPORT int waterPicture() { return water.pictured; }
EXPORT const Water::Loose* looseDrops() { return water.loose; }
EXPORT int looseCount() { return water.looses; }
// Skins of ice: corners in the frame of each lump, and where the lumps are.
struct Block { real first, count; Vec3 at; Quat turn; real stuff; } block[Frozen::maxLumps];
EXPORT const Block* iceBlocks() { return block; }
EXPORT int drawIce() {
  int n = 0;
  for (int l = 0; l < Frozen::maxLumps; l++) {
    const int b = world.frozen.lump[l].body;
    if (b < 0 || !world.frozen.corners[l] || (water.n[0] && world.body[b].stuff != water.ice)) continue;
    const Body& body = world.body[b];
    block[n++] = {real(world.frozen.cornerFirst[l]), real(world.frozen.corners[l]), body.x, body.q, real(body.stuff) + min(sqrt(body.dew / (max(body.skinArea, real(1e-6)) * Dew::frosts)), 1) * (world.frozen.chill(l) < -1 ? real(0.18) : real(0))};
  }
  return n;
}
EXPORT const Frozen::Corner* iceCorners() { return world.frozen.corner; }
EXPORT int icePicture() { return world.frozen.number; }
EXPORT float waterCell() { return water.cell; }
EXPORT float temperature(int body) { return world.body[body].temperature; }

extern "C" __attribute__((no_builtin("memset"))) void* memset(void* to, int c, unsigned long n) {
  char* p = static_cast<char*>(to);
  while (n--) *p++ = static_cast<char>(c);
  return to;
}
extern "C" __attribute__((no_builtin("memcpy"))) void* memcpy(void* to, const void* from, unsigned long n) {
  char* p = static_cast<char*>(to);
  const char* q = static_cast<const char*>(from);
  while (n--) *p++ = *q++;
  return to;
}
