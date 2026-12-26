// The new core of liquids for the page.
#define FLOW_PARCELS 80000
#include "flow/fluid.hpp"
#include "flow/surface.hpp"

#define EXPORT extern "C" __attribute__((visibility("default")))
using namespace flow;

static Fluid fluid;
static Surface surface;
static float numbers[16];
struct Corner { Vec3 at, normal, rest; float look, heat; };
struct Skin { Vec3 at, normal; };
static Corner corner[500000];
static Skin skin[300000];
static int corners_, skins, clear_ = -1;

EXPORT float* substance() { return numbers; }  // fill in, then call `know`
EXPORT int know(int clear) {
  const float* q = numbers;
  Substance s;
  s.liquid = q[0]; s.solid = q[1]; s.swells = q[2]; s.viscosity = q[3]; s.tension = q[4]; s.heatLiquid = q[5]; s.heatSolid = q[6]; s.leads = q[7]; s.sets = q[8]; s.melts = q[9]; s.latent = q[10];
  const int k = fluid.know(s);
  if (clear) clear_ = k;
  return k;
}
EXPORT int open(float x, float y, float z, float cell, float pace) { clear_ = -1; const bool fits = fluid.open({x, y, z}, cell); fluid.pace = pace; return fits; }
EXPORT void setAir(float tension, int wets, float room, float touch) { fluid.tension.air = tension; fluid.tension.wets = wets; fluid.heat.room = room; fluid.heat.touch = touch; }
EXPORT void setPlate(float x0, float z0, float x1, float z1, float warmth, int on) { fluid.heat.plate = {{x0, -1, z0}, {x1, 1, z1}, warmth, on != 0}; }
EXPORT void setGravity(float x, float y, float z) { fluid.gravity = {x, y, z}; }
EXPORT void fill(float x0, float y0, float z0, float x1, float y1, float z1, int what, float warmth) { fluid.fill({x0, y0, z0}, {x1, y1, z1}, what, warmth); }
// All of a substance is brought to a temperature at once: a wish, not a law.
EXPORT void bathe(int what, float warmth) { for (int i = 0; i < fluid.matter.count; i++) if (fluid.matter.parcel[i].what == what) fluid.matter.parcel[i].heat = fluid.matter.substance[what].heatAt(warmth); }
// How much time has been followed.
EXPORT float advance(float time, int most) {
  float done = 0;
  for (int k = 0; k < most && time - done > 1e-5f; k++) { const float dt = min(time - done, fluid.longest()); fluid.step(dt); done += dt; }
  return done;
}
EXPORT int count() { return fluid.matter.count; }
EXPORT float solidShare(int what) { double a = 0, b = 0; for (int i = 0; i < fluid.matter.count; i++) { const Parcel& p = fluid.matter.parcel[i]; if (p.what == what) a += p.piece ? p.mass : 0, b += p.mass; } return b > 0 ? float(a / b) : 0.f; }
EXPORT float warmth(int what) { double a = 0, b = 0; for (int i = 0; i < fluid.matter.count; i++) { const Parcel& p = fluid.matter.parcel[i]; if (p.what == what) a += double(fluid.matter.warmth(p)) * p.mass, b += p.mass; } return b > 0 ? float(a / b) : 0.f; }
EXPORT int drawMatter() {
  corners_ = 0;
  for (int k = 0; k < fluid.matter.substances; k++) if (k != clear_)
    surface.draw(fluid.grid, fluid.matter, 3, [&](const Parcel& p) { return p.what == k; }, [&](Vec3 x, Vec3 n) { if (corners_ < 500000) corner[corners_++] = {x, n, x, float(k), 293}; });
  corners_ -= corners_ % 3;
  return corners_;
}
EXPORT const Corner* corners() { return corner; }
// The clear liquid with all that is in it.
EXPORT int drawClear() {
  skins = 0;
  if (clear_ >= 0) surface.draw(fluid.grid, fluid.matter, 2, [](const Parcel&) { return true; }, [&](Vec3 x, Vec3 n) { if (skins < 300000) skin[skins++] = {x, n}; });
  skins -= skins % 3;
  return skins;
}
EXPORT const Skin* clears() { return skin; }

extern "C" void __wasm_call_ctors();
EXPORT void initialize() { __wasm_call_ctors(); }
extern "C" __attribute__((no_builtin("memset"))) void* memset(void* to, int c, unsigned long n) { char* p = static_cast<char*>(to); while (n--) *p++ = static_cast<char>(c); return to; }
extern "C" __attribute__((no_builtin("memcpy"))) void* memcpy(void* to, const void* from, unsigned long n) { char* p = static_cast<char*>(to); const char* q = static_cast<const char*>(from); while (n--) *p++ = *q++; return to; }
