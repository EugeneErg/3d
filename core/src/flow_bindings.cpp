// The new core of liquids for the page.
#define FLOW_PARCELS 80000
#include "flow/fluid.hpp"
#include "flow/look.hpp"
#include "flow/sight.hpp"

#define EXPORT extern "C" __attribute__((visibility("default")))
using namespace flow;

inline void* operator new(unsigned long, void* at) noexcept { return at; }
static Fluid fluid;
static Surface surface;
static Look look;
static Sight sight;
static float light_[4];
static float numbers[32];
struct Corner { Vec3 at, normal, rest; float look, heat; };
struct Skin { Vec3 at, normal; };
static Corner corner[900000];
static Skin skin[300000];
static int corners_, skins;
static bool clear_[Matter::kinds];

EXPORT float* substance() { return numbers; }  // fill in, then call `know`
EXPORT int know(int clear) {
  const float* q = numbers;
  Substance s;
  s.liquid = q[0]; s.solid = q[1]; s.swells = q[2]; s.viscosity = q[3]; s.tension = q[4]; s.heatLiquid = q[5]; s.heatSolid = q[6]; s.leads = q[7]; s.sets = q[8]; s.melts = q[9]; s.latent = q[10]; s.friction = q[11]; s.bounce = q[12]; s.boils = q[13]; s.steams = q[14]; s.molar = q[15]; s.burns = q[16]; s.fires = q[17]; s.soots = q[18]; s.gives = q[19];
  s.into = int(q[20]); s.gas = int(q[21]); s.left = q[22]; s.breaks = q[23]; s.needs = q[24]; s.takes = q[25]; s.glows = q[26]; s.bites = q[27]; s.stirs = q[28]; s.dust = q[29];
  const int k = fluid.know(s);
  clear_[k] = clear != 0;
  return k;
}
// One turns into the other in the same body, so they are drawn as one.
EXPORT void kin(int what, int with) { fluid.matter.substance[what].kin = with; }
// Nothing of the last scene is left: the whole of memory is made anew.
EXPORT int open(float x, float y, float z, float cell, float pace) { __builtin_memset(static_cast<void*>(&fluid), 0, sizeof fluid); new (&fluid) Fluid; look.close(); const bool fits = fluid.open({x, y, z}, cell); fluid.pace = pace; return fits; }
EXPORT void setAir(float tension, int wets, float room, float touch) { fluid.tension.air = tension; fluid.tension.wets = wets; fluid.heat.room = room; fluid.heat.touch = touch; }
EXPORT void setPlate(float x0, float z0, float x1, float z1, float warmth, int on) { fluid.heat.plate = {{x0, -1, z0}, {x1, 1, z1}, warmth, on != 0}; }
// Air and vapours; `humid`: the substance the room is damp with, or -1.
EXPORT void setGas(int on, int humid, float damp) { fluid.gas.on = on != 0; fluid.gas.humid = humid; fluid.gas.damp = damp; fluid.gas.room = fluid.heat.room; }
// It is held two and a half centimetres from the place that it is aimed at.
EXPORT void torch(int on, float x, float y, float z, float dx, float dy, float dz) { fluid.torch.on = on != 0; fluid.torch.way = {dx, dy, dz}; fluid.torch.at = Vec3{x, y, z} - fluid.torch.way * real(0.025); }
EXPORT int drawGas(float x, float y, float z, int lamp) { if (!fluid.gas.on || !fluid.gas.started) return 0; sight.draw(fluid.grid, fluid.gas, fluid.matter.substances, {x, y, z}, lamp != 0); return sight.any ? sight.number : 0; }
EXPORT const unsigned char* gasPicture() { return sight.picture; }
EXPORT int gasCells(int a) { return fluid.grid.n[a]; }
EXPORT const float* fireLight() { light_[0] = fluid.glow.heart.x; light_[1] = fluid.glow.heart.y; light_[2] = fluid.glow.heart.z; light_[3] = fluid.gas.on ? fluid.glow.shines : 0; return light_; }
EXPORT float vapour() { double s = 0; if (fluid.gas.on) for (int k = 0; k < fluid.matter.substances; k++) for (int e = 0; e < fluid.grid.all; e++) s += fluid.gas.kg[k][e] + fluid.gas.mist[k][e]; return float(s); }
EXPORT void setGravity(float x, float y, float z) { fluid.gravity = {x, y, z}; }
EXPORT void fill(float x0, float y0, float z0, float x1, float y1, float z1, int what, float warmth) { fluid.fill({x0, y0, z0}, {x1, y1, z1}, what, warmth); }
// All of a substance is brought to a temperature at once: a wish, not a law.
EXPORT void bathe(int what, float warmth) { for (int i = 0; i < fluid.matter.count; i++) if (fluid.matter.parcel[i].what == what) fluid.matter.parcel[i].heat = fluid.matter.substance[what].heatAt(warmth); }
// kind: 0 a box with half sides a, b, c; 1 a ball of radius a. Returns nought when there is no room, or when it is a liquid at such warmth.
EXPORT int body(int kind, float x, float y, float z, float a, float b, float c, int what, float warmth, float vx, float vy, float vz, int fixed, float watts, float upTo) {
  const int from = fluid.matter.count;
  const Vec3 at = {x, y, z}, v = {vx, vy, vz};
  const bool fits = kind ? fluid.ball(at, a, what, warmth, v, fixed) : fluid.box(at - Vec3{a, b, c}, at + Vec3{a, b, c}, what, warmth, v, fixed);
  if (fits && watts > 0) fluid.wire(from, watts, upTo);
  return fits;
}
EXPORT void spout(int on, int what, float warmth, float radius, float speed) { fluid.spout.on = on != 0; fluid.spout.what = what; fluid.spout.warmth = warmth; fluid.spout.radius = radius; fluid.spout.speed = speed; }
EXPORT void aim(float x, float y, float z) { fluid.spout.at = {x, y, z}; }
// How much time has been followed.
EXPORT float advance(float time, int most) {
  float done = 0;
  for (int k = 0; k < most && time - done > 1e-5f; k++) { const float dt = min(time - done, fluid.longest()); fluid.step(dt); done += dt; }
  return done;
}
EXPORT int count() { return fluid.matter.count; }
EXPORT float solidShare(int what) { double a = 0, b = 0; for (int i = 0; i < fluid.matter.count; i++) { const Parcel& p = fluid.matter.parcel[i]; if (p.what == what) a += p.piece ? p.mass : 0, b += p.mass; } return b > 0 ? float(a / b) : 0.f; }
EXPORT float warmth(int what) { double a = 0, b = 0; for (int i = 0; i < fluid.matter.count; i++) { const Parcel& p = fluid.matter.parcel[i]; if (p.what == what) a += double(fluid.matter.warmth(p)) * p.mass, b += p.mass; } return b > 0 ? float(a / b) : 0.f; }
// As fine as there is room for.
static real fine(int parts) { const Vec3 v = fluid.grid.size(); real s = fluid.grid.h / parts; while ((v.x / s + 4) * (v.y / s + 4) * (v.z / s + 4) > Surface::most) s *= real(1.1); return s; }
static real cube(real x) { return x > 0 ? exp(log(x) / 3) : real(0); }
static real volume(const Parcel& p) { return fluid.matter.volume(p); }
EXPORT int drawMatter() {
  corners_ = 0;
  const auto& m = fluid.matter;
  auto soft = [&](const Parcel& p) { return !p.piece || !look.shows(m, p); };
  auto put = [&](Vec3 x, Vec3 n, Vec3 rest, int what, real heat) { if (corners_ < 900000) corner[corners_++] = {x, n, rest, float(what), float(int(heat))}; };
  look.draw(fluid.grid, m, fluid.rigid, surface, [&](Vec3 x, Vec3 n, Vec3 rest, int what, int parcel) { 
    // how far it has turned into what comes next is told by the fraction
    const Parcel& p = m.parcel[parcel];
    const Substance& s = m.substance[p.what];
    // a front goes in from the skin, and half a millimetre of coal is black
    const real far = s.breaks > 0 ? s.charred(p.part) * fluid.grid.h / real(0.001) : p.part;
    put(x, n, rest, p.what, m.warmth(p) + (p.bare ? p.over[0] : real(0))); corner[corners_ - 1].look += float(real(0.94) * clamp(far, 0, 1)); });
  for (int k = 0; k < m.substances; k++) {
    if (clear_[k]) continue;
    bool any = false;
    for (int i = 0; i < m.count && !any; i++) any = m.parcel[i].what == k && soft(m.parcel[i]);
    if (any) surface.draw({}, fluid.grid.size(), fine(3), fluid.grid.h, true,
      [&](auto&& add) { for (int i = 0; i < m.count; i++) if (m.parcel[i].what == k && soft(m.parcel[i])) add(m.parcel[i].x, volume(m.parcel[i])); }, [](Vec3&, Vec3&) {},
      [&](Vec3 x, Vec3 n) { put(x, n, x, k, fluid.heat.at(fluid.grid.cellOf(x - n * (fluid.grid.h / 2)))); });
  }
  corners_ -= corners_ % 3;
  return corners_;
}
EXPORT const Corner* corners() { return corner; }
// Bubbles finer than a cell: a place and a radius for each. How much gas is in a cell of liquid is known, where in it is not.
static float bubble_[4 * 20000];
EXPORT int drawBubbles() {
  if (!fluid.gas.on || !fluid.gas.started) return 0;
  int n = 0;
  const Grid& g = fluid.grid;
  const float rise = fluid.bubble(length(fluid.gravity)) * fluid.age / g.h;
  g.cells([&](int e, const int* c) {
    const float share = fluid.gas.free[e];
    if (!fluid.pressure.wet[e] || share < 0.002f || n >= 20000) return;
    unsigned h = unsigned(e) * 2654435761u;
    auto next = [&] { h ^= h << 13; h ^= h >> 17; h ^= h << 5; return float(h & 0xffff) / 65536; };
    const int many = share > 0.2f ? 2 : 1;
    for (int k = 0; k < many && n < 20000; k++) {
      float up = next() + rise; up -= float(int(up));
      const float r = g.h * min(0.62f * cube(share / many * (0.4f + 1.2f * next())), 0.4f);
      float* b = bubble_ + 4 * n++;
      b[0] = (c[0] + next()) * g.h; b[1] = (c[1] + up) * g.h; b[2] = (c[2] + next()) * g.h; b[3] = r;
    }
  });
  return n;
}
EXPORT const float* bubbles() { return bubble_; }
// The clear liquid with all that is in it.
EXPORT int drawClear() {
  skins = 0;
  const auto& m = fluid.matter;
  bool any = false;
  for (int i = 0; i < m.count && !any; i++) any = clear_[m.parcel[i].what] && !m.parcel[i].piece;
  if (any) surface.draw({}, fluid.grid.size(), fine(2), fluid.grid.h, true,
    [&](auto&& add) { for (int i = 0; i < m.count; i++) { const Parcel& p = m.parcel[i]; if ((clear_[p.what] && (!p.piece || !look.shows(m, p))) || fluid.fields.level[fluid.grid.cellOf(p.x)] > real(0.6)) add(p.x, volume(p)); } }, [](Vec3&, Vec3&) {},
    [&](Vec3 x, Vec3 n) { if (skins < 300000) skin[skins++] = {x, n}; });
  skins -= skins % 3;
  return skins;
}
EXPORT const Skin* clears() { return skin; }

extern "C" void __wasm_call_ctors();
EXPORT void initialize() { __wasm_call_ctors(); }
extern "C" __attribute__((no_builtin("memset"))) void* memset(void* to, int c, unsigned long n) { char* p = static_cast<char*>(to); while (n--) *p++ = static_cast<char>(c); return to; }
extern "C" __attribute__((no_builtin("memcpy"))) void* memcpy(void* to, const void* from, unsigned long n) { char* p = static_cast<char*>(to); const char* q = static_cast<const char*>(from); while (n--) *p++ = *q++; return to; }
