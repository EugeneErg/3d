// The core as seen from WebAssembly: plain functions around one World.
#include "matter/world.hpp"

#define EXPORT extern "C" __attribute__((visibility("default")))

namespace {
using namespace matter;
constexpr int maxParticles = 40000;
World<maxParticles, 200000> world;
struct Piece { real x, y, z, look, temperature; };  // look = material + 0.25 if melted, 0.5 if broken
Piece piece[maxParticles];
}  // namespace

// Must be called once, first. Referring to the constructors here also stops the linker
// from silently running them again on every exported call.
extern "C" void __wasm_call_ctors();
EXPORT void initialize() { __wasm_call_ctors(); }

EXPORT int open(float x, float y, float z, float spacing) { return world.open({x, y, z}, spacing); }
EXPORT int addMass(float x, float y, float z, float gm) { return world.gravity.add(world.origin() + Vec3{x, y, z}, gm); }
// Numbers of a new material, in the order of the fields of Material; written by the caller before addMaterial().
static Material draft;
EXPORT float* materialDraft() { return &draft.density; }
EXPORT int materialFields() { return sizeof(Material) / sizeof(real); }
EXPORT int addMaterial() { return world.addMaterial(draft); }
EXPORT void setHeatPace(float pace) { world.heatPace = pace; }
EXPORT int addBox(int material, float x, float y, float z, float hx, float hy, float hz,
                  float vx, float vy, float vz, float temperature, int broken) {
  return world.addBox(material, {x, y, z}, {hx, hy, hz}, {{vx, vy, vz}, temperature, broken != 0});
}
EXPORT int addBall(int material, float x, float y, float z, float r,
                   float vx, float vy, float vz, float temperature, int broken) {
  return world.addBall(material, {x, y, z}, r, {{vx, vy, vz}, temperature, broken != 0});
}
EXPORT float advance(float time, int maxSteps) { return world.advance(time, maxSteps); }
EXPORT int count() { return world.particles.count; }
EXPORT const Piece* pieces() {
  Vec3 o = world.origin();
  for (int b = 0; b < world.particles.bodyCount; b++) {
    const Body& body = world.particles.body[b];
    for (int i = body.begin; i < body.end; i++) {
      Vec3 p = world.particles.position[i] - o;
const State& s = world.particles.state[i];
      real shape = s.phase == Phase::liquid ? real(0.25) : s.broken ? real(0.5) : real(0);
      piece[i] = {p.x, p.y, p.z, real(body.material) + shape, s.temperature};
    }
  }
  return piece;
}

// clang may emit calls to these even without a standard library; no_builtin keeps them from calling themselves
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
