// The stiff world as seen from WebAssembly.
#include "stiff/elastic.hpp"
#include "stiff/water.hpp"

#define EXPORT extern "C" __attribute__((visibility("default")))

namespace {
using namespace stiff;
World world;
Water water;
Elastic elastic;
Stuff draft;
real heatPace = 1;
struct Corner { Vec3 at, normal, rest; real look, heat; };  // look = stuff + 0.5 on a fresh break, 0.25 where it was melting
constexpr int maxCorners = 160000;
Corner corner[maxCorners];
struct Round { Vec3 at; real radius; Quat turn; real look; };
Round round_[World::maxBodies];
int rounds = 0;
}  // namespace

extern "C" void __wasm_call_ctors();
EXPORT void initialize() { __wasm_call_ctors(); }

EXPORT int open(float x, float y, float z, float waterCell, float pace) {
  world.open({x, y, z});
  heatPace = pace;
  water.count = 0;
  water.n[0] = 0;
  water.ice = -1;
  elastic.open();
  return waterCell > 0 ? water.open(world.size, waterCell) : 1;
}
EXPORT int addMass(float x, float y, float z, float gm) { return world.gravity.add({x, y, z}, gm); }
EXPORT float* stuffDraft() { return &draft.density; }
EXPORT int stuffFields() { return sizeof(Stuff) / sizeof(real); }
EXPORT int addStuff() { return world.addStuff(draft); }
EXPORT int addBox(int s, float x, float y, float z, float hx, float hy, float hz, float vx, float vy, float vz, float t, int fixed) {
  int i = world.addBox(s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz}, fixed != 0);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addCrystals(int s, float x, float y, float z, float hx, float hy, float hz, float grain, float t, int fixed) {
  int i = world.addCrystals(s, {x, y, z}, {hx, hy, hz}, grain, fixed != 0);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT void setJet(int on, float x, float y, float z, float vx, float vy, float vz, float r, float t) {
  water.jet.on = on != 0;
  water.jet.at = {x, y, z};
  water.jet.velocity = {vx, vy, vz};
  water.jet.radius = r;
  water.jet.temperature = t;
}
EXPORT void setAir(float t, float touch) { water.airTemperature = t; water.airTouch = touch; }
EXPORT int addRod(int s, float x, float y, float z, float hx, float hy, float hz, float vx, float vy, float vz, float t) {
  int i = world.addRod(s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz});
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addHeap(int s, float x, float top, float z, float slope, float r) { return world.addHeap(s, {x, top, z}, slope, r); }
EXPORT void setMostWater(float litres) {
  int n = int(litres * real(0.001) / water.volumeOfDrop());
  water.most = n < Water::maxDrops ? n : Water::maxDrops;
}
// Kilograms: 0 of what can melt and is solid, 1 of water, 2 of steam.
EXPORT float massOf(int phase) {
  if (phase) return real(phase == 1 ? water.count : water.boiled) * water.volumeOfDrop() * Water::density;
  real m = 0;
  for (int i = 0; i < world.bodies; i++) {
    const Stuff& s = world.stuff[world.body[i].stuff];
    if (world.body[i].alive && s.melting == Water::freezing) m += world.volumeOf(i) * s.density;
  }
  return m;
}
EXPORT void setIce(int stuff) { water.ice = stuff; }
// Matter that bends visibly: a box, or a ball when only the first half-size is given.
EXPORT int addSoft(int s, float x, float y, float z, float hx, float hy, float hz, float spacing, float vx, float vy, float vz) {
  return hy > 0 ? elastic.addBox(world, s, {x, y, z}, {hx, hy, hz}, {vx, vy, vz}, spacing) : elastic.addBall(world, s, {x, y, z}, hx, {vx, vy, vz}, spacing);
}
EXPORT void setDrain(int on) { water.drain = on != 0; }
EXPORT void setWalls(int on) { world.walls = on != 0; }
EXPORT int addBall(int s, float x, float y, float z, float r, float vx, float vy, float vz, float t, int fixed) {
  int i = world.addBall(s, {x, y, z}, r, {vx, vy, vz});
  if (i >= 0 && fixed) world.hold(i);
  if (i >= 0) world.body[i].temperature = t;
  return i;
}
EXPORT int addGrains(int s, float x, float y, float z, float hx, float hy, float hz, float r) { return world.addGrains(s, {x, y, z}, {hx, hy, hz}, r); }
EXPORT void fillWater(float x, float y, float z, float hx, float hy, float hz, float t) { water.fill({x - hx, y - hy, z - hz}, {x + hx, y + hy, z + hz}, t); }

EXPORT float advance(float time, int maxSteps) {
  int n = int(time * 60 + real(0.99));
  if (n < 1) n = 1;
  real dt = time / real(n), done = 0;
  for (int i = 0; i < n && i < maxSteps; i++) {
    water.step(world, dt, heatPace);
    elastic.step(world, dt);
    world.step(dt);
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
    for (int p = b.piece; p >= 0; p = world.piece[p].next) {
      const Piece& s = world.piece[p];
      for (int f = 0; f < s.shape.faces; f++) {
        const Face& a = s.shape.face[f];
        if (a.neighbour >= 0 && !s.carved) continue;
        Vec3 n = r * a.normal;
        for (int k = 1; k + 1 < a.count && c + 3 <= maxCorners; k++) {
          const int fan[3] = {0, k, k + 1};
          for (int v : fan) {
            Vec3 q = s.shape.vertex[s.shape.loop[a.first + v]];
            corner[c++] = {b.x + r * q, n, q + s.shift, real(b.stuff) + (a.fresh ? real(0.5) : s.carved || abs(s.volume - s.whole) > real(0.01) * s.whole ? real(0.25) : real(0)), b.temperature};
          }
        }
      }
    }
  }
  elastic.surface([&](int stuff, Vec3 at, Vec3 normal, Vec3 rest) { if (c < maxCorners) corner[c++] = {at, normal, rest, real(stuff), 293}; });
  return c;
}
EXPORT const Round* balls() { return round_; }
EXPORT int drawBalls() {
  rounds = 0;
  for (int i = 0; i < world.bodies; i++) {
    const Body& b = world.body[i];
    if (b.alive && b.ball) round_[rounds++] = {b.x, b.radius, b.q, real(b.stuff)};
  }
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
EXPORT const unsigned char* film() { water.draw(); return water.film; }  // call first; the rest describes what it made
EXPORT int filmSide(int axis) { return water.fine[axis]; }
EXPORT int filmed() { return water.filmed; }
EXPORT const Vec3* looseDrops() { return water.loose; }
EXPORT int looseCount() { return water.looses; }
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
