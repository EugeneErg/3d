// Bodies that keep their shape: balls (grains among them) and lumps glued of convex pieces.
#pragma once
#include "polyhedron.hpp"

namespace stiff {

// Real constants: nothing has to be softened, because sound is not simulated at all.
struct Stuff {
  real density = 1000, young = 1e10f;
  real tensile = 1e30f;   // Pa
  real friction = 0.6f, rolling = 0;
  real bounce = 0.2f;
  real heatCapacity = 1000, melting = 1e9f, meltingHeat = 0;
  // Flow of metals (Zerilli and Armstrong 1987), Pa: a part heat does not touch, and a part it helps to overcome.
  real yield = 1e30f, thermalYield = 0, yieldCooling = 0, yieldHurry = 0;
  real conductivity = 2;  // W/(m K)
  real poisson = 0;        // share of stretch that returns as thinning; needed only by matter that bends visibly
  real toughness = 1e30f;  // what holds the tip of a crack, Pa m^(1/2)
  real hardness = 1e30f;   // Pa: pressed harder than this at one spot, it is crushed there
  real stretch = 0.5f;     // of a metal sheet before it tears, a share of its length
  real burns = 0;          // J/kg of the gas it gives off when hot; 0: it does not burn
  real breaks = 600;       // K at which it begins to break up into gas and coal
  real ash = 0.22f;        // share left as coal when all gas is gone
  real soaks = 0;          // kg of water its pores can take for each kg; in the air of a room it holds a twelfth of that

  real liquid = 0;         // kg/m3 when molten; 0: it does not melt into a liquid of its own
  real liquidHeat = 1000, boils = 1e9f, steams = 1e9f;  // J/(kg K); K; J/kg
  real swells = 0;         // of the liquid: share of volume for each kelvin
  real runs = 1e-6f;       // of the liquid: kinematic viscosity, m2/s
  real pulls = 0;          // of the liquid: tension at its border, N/m
  real molar = 0;          // kg/mol of its vapour; 0: what boils off is lost from sight
  real clear = 0;          // 1: light goes through the liquid as through water
  real flares = 0, ignites = 650, soots = 0;  // of its vapour: J/kg when it burns, 0 if it does not; K at which it takes fire by itself; share that becomes soot

  // Stress at which it flows at this temperature when strained so many times per second.
  real flow(real temperature, real rate) const {
    if (yield > real(1e29)) return yield;
    real soft = temperature <= 293 ? real(1) : clamp(1 - (temperature - 293) / (melting - 293), 0, 1);
    real hurry = rate > 1 ? min(1, yieldHurry * log(rate)) : real(0);
    return (yield + thermalYield * exp(-yieldCooling * temperature * (1 - hurry))) * soft;
  }
};

struct Quat {
  real w = 1, x = 0, y = 0, z = 0;
  Mat3 matrix() const {
    return {{{1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)},
             {2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)},
             {2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)}}};
  }
  void turn(Vec3 a) {  // by a small rotation vector
    Quat q = {w - (a.x * x + a.y * y + a.z * z) / 2, x + (a.x * w + a.y * z - a.z * y) / 2,
              y + (a.y * w + a.z * x - a.x * z) / 2, z + (a.z * w + a.x * y - a.y * x) / 2};
    real n = 1 / sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    *this = {q.w * n, q.x * n, q.y * n, q.z * n};
  }
};
inline Vec3 back(const Mat3& r, Vec3 v) { return {dot(r.column[0], v), dot(r.column[1], v), dot(r.column[2], v)}; }

struct Body {
  Vec3 x, v, w;
  Vec3 push, twist;    // change of motion that water gives over the coming step, acts together with gravity
  Vec3 support;        // change of speed that contacts gave over the last step
  Quat q;
  real inverseMass = 0;
  real left = 1;  // share of its density that fire has left
  Sym3 localInverse, inverseInertia;
  real radius = 0;     // of a ball; for a lump, of the sphere around it
  bool ball = false, alive = false, fixed = false, angular = false;
  int stuff = 0, piece = -1;  // first piece of a lump
  int rod = -1;        // a bar that can bend
  int sheet = -1;      // thin metal that can be dented
  int mantle = -1;     // loose matter lying around this ball
  bool flown = false;  // its way in this step is known already
  bool blown = false;  // has already been tried for strength in this step
  int lump = -1;       // ice made of small cells
  int calm = 0;        // frames without motion
  Vec3 place; Quat spot; int stays = 0;  // where it was, how turned, and for how many frames it has not left that
  real borne = 0;      // the hardest blow it has survived, N s
  real temperature = 293;
  real warmed = 0;     // J taken since the last look
  int inner = -1;      // cells of its own warmth, if it is not even (inner.hpp)
  real watts = 0, upTo = 0;  // an electric heater inside, with a thermostat, K
  real soaked = 0;     // share of its weight that water has added since it was last weighed
  real dew = 0, skinArea = 0;  // kg of water on its skin, and the skin, m2
  real coat[4] = {};           // kg of the other liquids on its skin, by their numbers less one
  static constexpr int sleepAfter = 40;
  bool asleep() const { return calm >= sleepAfter; }
  Vec3 at(Vec3 r) const { return v + cross(w, r); }
};

struct Piece {
  Polyhedron shape;     // in the frame of the lump, origin at its centre of mass
  int body = -1, next = -1;
  Vec3 shift;           // shape coordinate + shift = coordinate in the first uncut body: keeps the texture in place
  Vec3 centre;
  real volume = 0, radius = 0;
  real melted = 0;      // m3 waiting to become water
  real whole = 0;       // volume before it began to melt
  bool carved = false;  // melting has opened its sides: they must be drawn and washed too
  real skin = 293;      // K, of the hottest side of matter that burns; its heart is as warm as the body
  real burnt = 0;       // share of its mass that has gone as gas and smoke
  real shrunk = 1;      // its volume against what it was before fire
  int shed = 0;         // how many times it has dropped ash
  real damp = 0;        // kg of water in its pores for each kg of its own
};

// A long bar: cross-sections one after another, a piece between each two. It bends by turning its sections.
struct Rod {
  static constexpr int most = 40;
  int body = -1, count = 0;  // pieces; sections are one more
  real half[2] = {0, 0};     // half of the depth (up) and of the breadth (side)
  Vec3 at[most + 1];
  Mat3 frame[most + 1];      // columns: along, up, side
  int piece[most];
  bool torn[2] = {false, false};
};

struct Bond {
  int a, b;
  Vec3 centre, normal;  // from a to b, in the frame of the lump
  real area, distance;
};

}  // namespace stiff
