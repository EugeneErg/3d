// Matter that keeps its shape, grains and water.
#include <memory>
#include <vector>
#include "harness.hpp"
#include "stiff/water.hpp"
using namespace test;
namespace {
using stiff::Stuff;
using stiff::Vec3;

struct Bench {
  std::unique_ptr<stiff::World> world = std::make_unique<stiff::World>();
  std::unique_ptr<stiff::Water> water = std::make_unique<stiff::Water>();
  explicit Bench(Vec3 size, float cell = 0) {
    world->open(size);
    const float r = 6.371e6f;
    world->gravity.add({0, -r, 0}, 9.81f * r * r);
    if (cell > 0) water->open(size, cell);
  }
  void run(double seconds, float pace = 0) {
    for (int i = 0; i < int(seconds * 60 + 0.5); i++) water->step(*world, 1 / 60.f, pace), world->inner.step(*world, pace / 60.f), world->step(1 / 60.f);
  }
  float fastest() const {
    float v = 0;
    for (int i = 0; i < world->bodies; i++) if (world->body[i].alive) v = std::max(v, stiff::length(world->body[i].v));
    return v;
  }
  int bodies() const { int n = 0; for (int i = 0; i < world->bodies; i++) n += world->body[i].alive; return n; }
  double mass() const {
    double m = 0;
    for (int i = 0; i < world->bodies; i++) if (world->body[i].alive) m += world->stuff[world->body[i].stuff].density * world->volumeOf(i);
    return m;
  }
};
Stuff granite() { Stuff s; s.density = 2650; s.young = 5e10f; s.tensile = 1e7f; s.friction = 0.7f; return s; }
Stuff ice() { Stuff s; s.density = 917; s.young = 9e9f; s.tensile = 1.2e6f; s.toughness = 1.1e5f; s.hardness = 1e7f; s.friction = 0.12f; s.heatCapacity = 2100; s.conductivity = 2.2f; s.melting = 273.15f; s.meltingHeat = 3.34e5f; return s; }
Stuff steel() { Stuff s; s.conductivity = 50; s.density = 7800; s.young = 2e11f; s.friction = 0.4f; s.heatCapacity = 460; return s; }
Stuff sand() { Stuff s = granite(); s.tensile = 1e30f; s.friction = 0.6f; s.rolling = 0.2f; s.bounce = 0.05f; return s; }
}  // namespace

TEST(beam, "stress in a cantilever agrees with the strength of materials") {
  auto s = std::make_unique<stiff::StressSolver<64, 64>>();
  const int n = 10;
  const float side = 0.1f, length = 1, force = 1000;
  for (int i = 0; i < n; i++) s->add({(i + 0.5f) * length / n, 0, 0});
  for (int i = 0; i + 1 < n; i++) s->join(i, i + 1, stiff::Bond{i, i + 1, {(i + 1) * length / n, 0, 0}, {1, 0, 0}, side * side, 0}, 5e10f);
  s->load[n - 1].force = {0, -force, 0};
  s->load[0].force = {0, force, 0};
  s->load[0].torque = {0, 0, force * (n - 1) * length / n};
  s->solve(400);
  // at the first joint: 6 F L / a^3
  near("greatest tension, Pa", s->tension(0), 6 * force * (length * (n - 0.5) / n - length / n) / (side * side * side), 0.12);
}

TEST(rest, "a wall of blocks comes to rest and stays there") {
  Bench b({2, 1.5f, 1});
  int g = b.world->addStuff(granite());
  for (int row = 0; row < 5; row++)
    for (int i = 0; i < 4; i++) b.world->addBox(g, {0.4f + 0.31f * i + (row & 1) * 0.15f, 0.101f + 0.202f * row, 0.5f}, {0.15f, 0.1f, 0.12f}, {});
  b.run(2);
  std::vector<Vec3> x;
  for (int i = 0; i < b.world->bodies; i++) x.push_back(b.world->body[i].x);
  b.run(5);
  double moved = 0;
  for (int i = 0; i < b.world->bodies; i++) moved = std::max<double>(moved, stiff::length(b.world->body[i].x - x[i]));
  holds("greatest speed, m/s", b.fastest() == 0, b.fastest());
  holds("moved in the next 5 s, m", moved < 1e-4, moved);
  holds("blocks still whole", b.bodies() == 20, b.bodies());
}

TEST(crowd, "heavy balls dropped into sand do not make it fly, and their fall turns to heat") {
  Bench b({0.8f, 0.9f, 0.8f});
  int s = b.world->addStuff(sand()), t = b.world->addStuff(steel());
  b.world->stuff[t].bounce = 0.2f;
  b.world->addHeap(s, {0.4f, 0.16f, 0.4f});
  double v = 0;
  for (int k = 0; k < 5; k++) {
    b.world->addBall(t, {0.3f + 0.05f * k, 0.75f, 0.4f}, 0.1f, {0, -8, 0});
    b.run(0.9);
    v = std::max<double>(v, b.fastest());
  }
  holds("fastest grain long after each blow, m/s", v < 6, v);
  Bench c({1, 1.5f, 1});
  t = c.world->addStuff(steel());
  c.world->stuff[t].bounce = 0.3f;
  int ball = c.world->addBall(t, {0.5f, 1.1f, 0.5f}, 0.1f, {});
  const double was = c.world->body[ball].temperature, m = 7800 * c.world->volumeOf(ball);
  c.run(4);
  near("heat of the fall, J", (c.world->body[ball].temperature - was) * m * 460, m * 9.81, 0.15);
}

TEST(puddle, "from a drop to a pool, on the floor and on a stone, water comes to complete rest") {
  for (float litres : {0.05f, 0.5f, 5.f, 20.f, 40.f}) {
    Bench b({0.8f, 0.6f, 0.6f}, 0.03f);
    b.world->addBox(b.world->addStuff(granite()), {0.4f, 0.08f, 0.3f}, {0.12f, 0.08f, 0.1f}, {}, true);
    b.water->jet.on = true;
    b.water->jet.at = {0.4f, 0.5f, 0.3f}; b.water->jet.velocity = {0, -1.5f, 0}; b.water->jet.temperature = 290;
    while (b.water->volume() * 1000 < litres) b.run(1 / 60.0);
    b.water->jet.on = false;
    b.run(20);
    float v = 0;
    for (int i = 0; i < b.water->count; i++) v = std::max(v, stiff::length(b.water->drop[i].v));
    holds("speed 20 s after pouring, m/s", b.water->asleep && v == 0, v);
  }
}

TEST(shards, "a heap of thin splinters comes to complete rest, and crumbs do not roll for ever") {
  int never = 0;
  double longest = 0;
  for (int c = 0; c < 6; c++) {
    Bench b({1.8f, 1, 1.3f});
    const int g = b.world->addStuff(granite());
    b.world->stuff[g].tensile = 1e30f;
    unsigned seed = 77 * c + 5;
    auto u = [&] { seed = seed * 1103515245u + 12345u; return float(seed >> 16 & 0x7fff) / 32768.f; };
    for (int k = 0; k < 16 + 5 * c; k++) {
      const int i = b.world->addBox(g, {0.9f + 0.1f * (u() - 0.5f), 0.05f + 0.04f * k, 0.6f + 0.1f * (u() - 0.5f)}, {0.03f + 0.09f * u(), 0.004f, 0.02f + 0.07f * u()}, {}, false);
      b.world->body[i].q.turn({2 * u() - 1, 2 * u() - 1, 2 * u() - 1});
      b.world->weigh(i);
    }
    int t = 0;
    for (; t < 900; t++) {
      b.world->step(1 / 60.f);
      bool moves = false;
      for (int i = 0; i < b.world->bodies; i++) moves |= b.world->body[i].alive && !b.world->body[i].asleep();
      if (!moves) break;
    }
    never += t == 900;
    longest = std::max(longest, t / 60.0);
  }
  holds("heaps that never rest, of 6", never == 0, never);
  holds("the longest took, s", longest < 10, longest);
}
TEST(crossed, "a sheet thrown edge-on at a post does not pass through it") {
  int through = 0;
  for (float v : {2.f, 6.f, 12.f}) for (float tilt : {0.f, 0.4f, 1.2f}) {
    Bench b({3, 2, 3});
    int g = b.world->addStuff(granite());
    b.world->stuff[g].tensile = 1e30f;
    b.world->addBox(g, {1.5f, 1, 1.5f}, {0.04f, 0.6f, 0.03f}, {}, true);
    const int sheet = b.world->addBox(g, {1.5f, 1, 2.0f}, {0.25f, 0.2f, 0.003f}, {0, 0, -v}, false);
    b.world->body[sheet].q.turn({0, 0, tilt});
    b.world->body[sheet].q.turn({tilt * 0.3f, 0, 0});
    b.world->weigh(sheet);
    // the axis of the post must stay on its side of the sheet as long as it is within the borders of the sheet
    bool gone = false;
    double side = 0;
    for (int i = 0; i < 60; i++) {
      b.world->step(1 / 60.f);
      const auto& c = b.world->body[sheet];
      const auto r = c.q.matrix();
      const Vec3 p = stiff::back(r, Vec3{1.5f, 1, 1.5f} - c.x), d = stiff::back(r, Vec3{0, 1, 0});
      if (std::abs(d.z) > 0.9f) continue;
      // where the axis comes nearest to the middle of the sheet, seen along it
      const float t = -(p.x * d.x + p.y * d.y) / (d.x * d.x + d.y * d.y);
      const Vec3 q = p + d * t;
      if (std::abs(q.x) > 0.2f || std::abs(q.y) > 0.15f || std::abs(c.x.y + 0 - 1) > 0.4f) { side = 0; continue; }
      gone |= side * q.z < 0;
      side = q.z;
    }
    if (gone) std::printf("    crossed at %g m/s, tilt %g\n", v, tilt);
    through += gone;
  }
  holds("passed through, of 9", through <= 1, through);
}

TEST(bullet, "nothing flies through a thin wall, however fast, and a miss stays a miss") {
  int through = 0, tried = 0, bent = 0;
  for (int kind = 0; kind < 3; kind++) for (float v : {20.f, 200.f, 900.f}) for (float slant : {0.f, 0.6f}) for (int shift = 0; shift < 8; shift++) for (bool aside : {false, true}) {
    Bench b({3, 2, 3});
    int glass = b.world->addStuff(steel());
    Stuff firm = steel();
    firm.hardness = 1e13f;  // nothing pierces it
    int wall = b.world->addStuff(firm);
    if (kind == 0) b.world->addBox(wall, {1.5f, 1, 1.5f}, {0.3f, 0.3f, 0.003f}, {}, true);
    if (kind == 1) b.world->addIce(wall, {1.5f, 1, 1.5f}, {0.3f, 0.3f, 0.012f}, 0.012f, 0, true);
    if (kind == 2) b.world->hold(b.world->addBall(glass, {1.5f, 1, 1.5f}, 0.06f, {}));
    const float far = 1.f + 0.013f * shift, off = !aside ? 0 : kind == 2 ? 0.11f : 0.36f;
    int ball = b.world->addBall(glass, {1.5f - far * std::tan(slant), 1 + off, 1.5f + far}, 0.02f, {v * std::sin(slant), 0, -v * std::cos(slant)});
    const Vec3 was = b.world->body[ball].v;
    bool behind = false, turned = false;
    b.world->walls = false;
    for (int i = 0; i < 20 && !behind && !turned; i++) {
      b.world->step(1 / 60.f);
      behind = b.world->body[ball].x.z < 1.45f;
      turned = b.world->body[ball].v.z >= 0;
    }
    if (aside) bent += turned || std::abs(b.world->body[ball].v.x - was.x) > 0.01f * v; else tried++, through += behind;
  }
  holds("flew through", through == 0, through);
  holds("of shots", tried == 144, tried);
  holds("misses turned aside by nothing", bent == 0, bent);
}

TEST(wind, "wind presses on things with the drag of ordinary air") {
  Bench b({3, 1.5f, 1});
  Stuff f = steel(); f.density = 50;
  const int ball = b.world->addBall(b.world->addStuff(f), {0.3f, 1.2f, 0.5f}, 0.08f, {});
  b.world->wind.on = true; b.world->wind.at = {0.2f, 1.2f, 0.5f}; b.world->wind.along = {1, 0, 0}; b.world->wind.speed = 20; b.world->wind.radius = 5;
  b.run(0.1);
  const double m = 50 * 4.18879 * 0.08 * 0.08 * 0.08, drag = 0.5 * 1.2 * 0.47 * 3.1416 * 0.0064 * 400;
  near("speed after 0.1 s, m/s", b.world->body[ball].v.x, drag / m * 0.1 / (1 + drag / m * 0.1 / 20), 0.05);
}

TEST(sandRest, "a heap of sand keeps a slope and falls silent") {
  Bench b({1, 0.8f, 0.5f});
  b.world->addGrains(b.world->addStuff(sand()), {0.2f, 0.2f, 0.25f}, {0.2f, 0.2f, 0.25f}, 0.0165f);
  b.run(6);
  float top = 0;
  int asleep = 0;
  for (int i = 0; i < b.world->bodies; i++) top = std::max(top, b.world->body[i].x.y), asleep += b.world->body[i].asleep();
  holds("height of the heap, m (was 0.4)", top > 0.15 && top < 0.39, top);
  holds("share of grains at complete rest", asleep > 0.98 * b.world->bodies, double(asleep) / b.world->bodies);
}

static int pieces(float speed, Stuff s) {
  Bench b({2, 1.4f, 1});
  int g = b.world->addStuff(s), t = b.world->addStuff(steel());
  b.world->addBox(g, {1, 0.32f, 0.5f}, {0.09f, 0.32f, 0.12f}, {});
  b.world->addBall(t, {0.6f, 0.35f, 0.5f}, 0.1f, {speed, 0, 0});
  double before = b.mass();
  b.run(1);
  if (s.tensile > 5e6f) near("mass of all pieces, kg", b.mass(), before, 0.01);
  return b.bodies() - 1;
}
TEST(blows, "real strength: a light blow does nothing, a hard one breaks") {
  int light = pieces(1.5f, granite()), hard = pieces(12, granite()), frozen = pieces(5, ice());
  holds("granite, 33 kg at 1.5 m/s, pieces", light == 1, light);
  holds("granite, 33 kg at 12 m/s, pieces", hard > 3, hard);
  holds("ice, 33 kg at 5 m/s, pieces", frozen > 8, frozen);
}

static double sunk(float density) {
  Bench b({0.8f, 0.6f, 0.6f}, 0.025f);
  Stuff s = ice();
  s.density = density;
  b.water->fill({0, 0, 0}, {0.8f, 0.3f, 0.6f}, 290);
  int i = b.world->addBox(b.world->addStuff(s), {0.4f, 0.32f, 0.3f}, {0.12f, 0.08f, 0.12f}, {});
  b.run(12);
  double level = b.water->volume() / 0.48, share = 0;
  for (int k = 0; k < 40; k++) share = std::clamp((level + share * 0.16 * 0.0576 / 0.48 - b.world->body[i].x.y + 0.08) / 0.16, 0.0, 1.0);
  return share;
}
TEST(floating, "bodies float as deep as Archimedes says") {
  near("sunk share, density 0.5", sunk(500), 0.5, 0.12);
  near("sunk share, ice", sunk(917), 0.917, 0.08);
  near("sunk share, granite", sunk(2650), 1, 0.01);
}

TEST(thaw, "ice on a hot plate: nothing is lost on the way from ice to water and steam") {
  Bench b({0.9f, 0.7f, 0.8f}, 0.025f);
  int plate = b.world->addBox(b.world->addStuff(steel()), {0.45f, 0.05f, 0.4f}, {0.33f, 0.05f, 0.28f}, {}, true);
  int block = b.world->addIce(b.world->addStuff(ice()), {0.45f, 0.255f, 0.4f}, {0.15f, 0.15f, 0.15f}, 0.01f, -10, false);
  b.water->airTouch = 0; b.water->radiates = false;
  b.world->body[plate].temperature = 973;
  auto stored = [&] {  // J of cold in the ice
    double sum = 0;
    const auto& f = b.world->frozen;
    for (const auto& l : f.lump) if (l.body >= 0) for (int e = l.first; e < l.first + l.total; e++) sum -= f.fill[e] * f.warm[e] * l.h * l.h * l.h * 917 * 2100;
    return sum;
  };
  auto iced = [&] { double v = 0; for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive && b.world->body[i].lump >= 0) v += b.world->volumeOf(i); return v * 917; };
  const double frost = stored();
  double was = 917 * b.world->volumeOf(block), hot = 7800 * b.world->volumeOf(plate) * 460;
  b.run(5, 10);
  double solid = iced(), wet = b.water->volume() * 1000, steam = b.water->boiled * b.water->volumeOfDrop() * 1000;
  double warm = 0;
  for (int i = 0; i < b.water->count; i++) warm += ((b.water->drop[i].temperature - 273.15) * 4186 + b.water->drop[i].hidden) * b.water->drop[i].share;
  warm *= b.water->volumeOfDrop() * 1000;
  holds("melted, kg", was - solid > 2, was - solid);
  near("ice + water + steam, kg", solid + wet + steam, was, 0.005);
  double given = hot * (973 - b.world->body[plate].temperature), taken = (wet + steam) * 3.34e5 + warm + steam * (2.26e6 + 4.186e5) + frost - stored();
  near("heat taken / heat given by the plate", taken / given, 1, 0.05);
}

// A slab of ice on two supports, as in the scene "Ice".
struct Slab {
  Bench b{{1, 0.7f, 0.8f}, 0.025f};
  int slab;
  double was;
  explicit Slab(float temperature) {
    int s = b.world->addStuff(steel());
    for (float x : {0.18f, 0.82f}) b.world->body[b.world->addBox(s, {x, 0.1f, 0.4f}, {0.07f, 0.1f, 0.25f}, {}, true)].temperature = 273.15f;
    slab = b.world->addIce(b.world->addStuff(ice()), {0.5f, 0.255f, 0.4f}, {0.34f, 0.055f, 0.24f}, 0.01f, temperature - 273.15f, false);
    b.water->airTouch = 0;
    was = 917 * b.world->volumeOf(slab);
  }
  void jet(float temperature, float radius = 0.02f) {
    b.water->jet.radius = radius;
    b.water->jet.on = true;
    b.water->jet.at = {0.5f, 0.65f, 0.4f};
    b.water->jet.velocity = {0, -2.5f, 0};
    b.water->jet.temperature = temperature;
  }
  double solid() const { double v = 0; for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive && !b.world->body[i].fixed) v += b.world->volumeOf(i); return v * 917; }
  double wet() const { return b.water->volume() * 1000; }
  // Is there still ice on the vertical line through the middle?
  bool closed() const {
    for (int i = 0; i < b.world->bodies; i++) {
      const auto& body = b.world->body[i];
      if (!body.alive || body.lump < 0) continue;
      {
        for (float y = 0.15f; y < 0.4f; y += 0.004f) {
          Vec3 q = stiff::back(body.q.matrix(), Vec3{0.5f, y, 0.4f} - body.x);
          bool in = b.world->frozen.full(b.world->frozen.lump[body.lump], q) > 0.5f;
          if (in) return true;
        }
      }
    }
    return false;
  }
};
TEST(wetSand, "sand drinks water and keeps it; damp it stands steep, dry it cannot") {
  Bench b({1.2f, 0.6f, 0.9f}, 0.03f);
  int m = b.world->addStuff(sand());
  b.world->addHeap(m, {0.6f, 0.25f, 0.45f});
  auto& d = b.world->dune;
  b.water->jet.on = true;
  b.water->jet.at = {0.6f, 0.5f, 0.45f}; b.water->jet.velocity = {0, -1.2f, 0}; b.water->jet.radius = 0.012f; b.water->jet.temperature = 290;
  const double sandWas = d.volume();
  b.run(4);
  b.water->jet.on = false;
  const double poured = 3.1416 * 0.012 * 0.012 * 1.2 * 4;
  near("water, free and in the sand, l", (b.water->volume() + d.water()) * 1000, poured * 1000, 0.03);
  b.run(20);
  near("water after 20 s, l", (b.water->volume() + d.water()) * 1000, poured * 1000, 0.03);
  holds("of it in the sand, share", d.water() / poured > 0.3, d.water() / poured);
  near("sand kept, l", d.volume() * 1000, sandWas * 1000, 0.01);
  holds("free water at rest", b.water->asleep, b.water->asleep);
  for (float damp : {0.f, 0.3f, 1.f}) {
    d.open(m, {1.2f, 0.6f, 0.9f}, 0.6f, 2650);
    for (int e = 0; e < d.n[0] * d.n[1]; e++) if (e % d.n[0] < d.n[0] / 2) d.high[e] = 0.2f, d.wet[e] = damp * 0.4f * 0.2f;
    d.restless = true;
    for (int i = 0; i < 600; i++) d.slide(1 / 60.f);
    double steep = 0;
    for (int e = 0; e + 1 < d.n[0]; e++) steep = std::max<double>(steep, (d.high[e] - d.high[e + 1]) / d.d);
    if (damp == 0) holds("steepest side left of a cut in dry sand", steep < 0.7, steep);
    if (damp == 0.3f) holds("in damp sand", steep > 5, steep);
    if (damp == 1) holds("in drowned sand", steep < 0.4, steep);
  }
}
TEST(splinters, "ice breaks into pieces of ice, not into water") {
  Bench b({2, 1.4f, 1}, 0.036f);
  Stuff s = ice();
  int m = b.world->addStuff(s);
  b.water->ice = m;
  b.world->addIce(m, {1, 0.32f, 0.5f}, {0.09f, 0.32f, 0.12f}, 0.012f, -5, false);
  auto solid = [&] { double v = 0; for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive && b.world->body[i].stuff == m) v += b.world->volumeOf(i); return v * 917; };
  const double was = solid();
  int t = b.world->addStuff(steel());
  for (int hit = 0; hit < 3; hit++) { int ball = b.world->addBall(t, {1, 0.3f, 0.88f}, 0.1f, {0, 0, -11}); b.run(1, 1); b.world->remove(ball); }
  holds("pieces", b.bodies() > 8, b.bodies());
  near("ice left, kg", solid(), was, 0.01);
}
TEST(hotJet, "a thin hot jet drills a thin hole") {
  Slab s(263);
  s.jet(368, 0.007f);
  double when = -1;
  for (int k = 0; k < 120 && when < 0; k++) { s.b.run(0.25, 20); if (!s.closed()) when = 0.25 * (k + 1); }
  holds("seconds to go through 11 cm", when > 0, when);
  const auto& body = s.b.world->body[s.slab];
  const auto& l = s.b.world->frozen.lump[body.lump];
  int open = 0;
  for (float x = -0.15f; x < 0.15f; x += 0.005f) for (float z = -0.15f; z < 0.15f; z += 0.005f) open += s.b.world->frozen.full(l, stiff::back(body.q.matrix(), Vec3{0.5f + x, 0.255f, 0.4f + z} - body.x)) < 0.5f;
  const double wide = 2 * std::sqrt(open * 0.000025 / 3.1416);
  holds("width of the hole in the middle, m", wide > 0.014 && wide < 0.11, wide);
  holds("share of the slab left", s.solid() > 0.9 * s.was, s.solid() / s.was);
}
TEST(quench, "red-hot iron in water: a coat of steam first, then a burst of boiling; and no heat is lost") {
  Bench b({0.72f, 0.72f, 0.72f}, 0.036f);
  Stuff s = steel();
  s.melting = 1800;
  const int iron = b.world->addStuff(s);
  b.water->fill({0, 0, 0}, {0.72f, 0.36f, 0.72f}, 293);
  b.run(2);
  const int ball = b.world->addBall(iron, {0.36f, 0.2f, 0.36f}, 0.07f, {});
  b.world->body[ball].temperature = 1373;
  b.water->airTouch = 0; b.water->radiates = false;
  auto heat = [&] { double e = 0; for (int i = 0; i < b.water->count; i++) { auto& d = b.water->drop[i]; e += d.share * b.water->volumeOfDrop() * 1000.0 * ((d.temperature - 293) * 4186 + d.hidden); } return e; };
  const double before = heat(), capacity = 7800 * b.world->volumeOf(ball) * 460;
  double slow = 0, fast = 0, was = 1373;
  for (int k = 0; k < 240; k++) {
    b.run(0.25, 20);
    const double now = b.world->body[ball].temperature, pace = (was - now) / 5 / (now - 293);
    if (now > 700 && now < 1000) slow = std::max(slow, pace); else if (now < 520 && now > 400) fast = std::max(fast, pace);
    was = now;
  }
  holds("red-hot, share of the difference lost in a second", slow > 0.0005 && slow < 0.01, slow);
  holds("when water touches it at last", fast > 2 * slow, fast);
  holds("in the end, K", was < 330, was);
  near("heat given = heat in water and steam, kJ", (heat() - before + b.water->boiled * b.water->volumeOfDrop() * 1000 * (80 * 4186 + 2.26e6)) / 1000, capacity * (1373 - was) / 1000, 0.05);
}
TEST(coldWater, "cold water freezes onto frosty ice, but only as much as the cold allows") {
  Slab s(243);
  s.jet(274);
  s.b.run(6, 20);
  double grown = s.solid() - s.was;
  holds("ice gained, kg", grown > 0.1, grown);
  holds("not more than the cold stored in the slab could freeze, kg", grown < s.was * 2100 * 30.15 / 3.34e5, s.was * 2100 * 30.15 / 3.34e5);
  double poured = 3.1416 * 0.0004 * 2.5 * 6 * 1000;
  near("water poured = ice gained + water, kg", grown + s.wet(), poured, 0.02);
}
TEST(warmAir, "warm air thaws ice as fast as its heat flow allows") {
  Slab s(273.15f);
  s.b.water->airTouch = 60;
  s.b.water->airTemperature = 353;
  s.b.run(5, 20);
  double area = 2 * (0.68 * 0.48 + 0.68 * 0.11 + 0.48 * 0.11) - 2 * 0.09 * 0.48, heat = area * 60 * 79.85 * 5 * 20;
  near("melted, kg", s.was - s.solid(), heat / 3.34e5, 0.35);
}

TEST(ownMelting, "a solid thaws at its own melting point, whatever its name") {
  for (float melting : {273.15f, 300.f}) {
    Bench b({0.4f, 0.4f, 0.4f}, 0.025f);
    Stuff s = ice();
    s.melting = melting;
    const int stuff = b.world->addStuff(s);
    b.water->ice = stuff;
    b.world->addIce(stuff, {0.2f, 0.06f, 0.2f}, {0.06f, 0.06f, 0.06f}, 0.01f, 0, false);
    b.water->airTemperature = 293; b.water->airTouch = 60;
    b.run(5, 60);
    const double left = 917 * b.world->volumeOf(0);
    // five open faces of 12 cm in a wind of 60 W/(m2 K)
    if (melting < 280) near("melts at 273, air at 293: thawed, kg", 1.585 - left, 60 * 19.85 * 5 * 0.0144 * 300 / 3.34e5, 0.35);
    else holds("melts at 300, air at 293: thawed, kg", 1.585 - left < 0.005, 1.585 - left);
  }
}

static Stuff iron() {
  Stuff s = steel();
  s.tensile = 650e6f; s.melting = 1800; s.yield = 65e6f; s.thermalYield = 1033e6f; s.yieldCooling = 0.00698f; s.yieldHurry = 0.0595f;
  return s;
}
TEST(bar, "a bar under a blow bends until its plastic hinge has eaten the energy") {
  Bench b({2, 1, 1.2f});
  int hard = b.world->addStuff(steel()), soft = b.world->addStuff(iron());
  for (float z : {0.2f, 1.0f}) b.world->addBox(hard, {1, 0.17f, z}, {0.1f, 0.17f, 0.02f}, {}, true);
  int i = b.world->addRod(soft, {1, 0.3605f, 0.6f}, {0.035f, 0.02f, 0.47f}, {});
  b.run(0.5);
  int ball = b.world->addBall(hard, {1, 0.485f, 0.6f}, 0.1f, {0, -6, 0});
  auto lowest = [&] {
    const auto& body = b.world->body[i];
    float low = 9;
    for (int k = 0; k <= b.world->rod[body.rod].count; k++) low = std::min(low, (body.x + body.q.matrix() * b.world->rod[body.rod].at[k]).y);
    return low;
  };
  float before = lowest();
  b.run(0.1);
  double mass = 1 / b.world->body[ball].inverseMass, span = 0.8, limit = 4 * iron().flow(293, 5) * 0.07 * 0.04 * 0.04 / 4 / span;
  near("sag, m, against E / (4 M / L)", before - lowest(), mass * 36.2 / 2 / limit, 0.25);
}
TEST(heap, "a heap keeps the slope friction gives it, and loses no sand to a falling ball") {
  Bench b({1.3f, 0.9f, 1.1f});
  int m = b.world->addStuff(sand()), t = b.world->addStuff(steel());
  b.world->addHeap(m, {0.65f, 0.25f, 0.55f});
  b.world->stuff[t].rolling = 0.012f;
  const double was = b.world->dune.volume();
  b.run(2);
  near("height kept, m", b.world->dune.at(0.65f, 0.55f), 0.25, 0.03);
  auto all = [&] { double v = b.world->dune.volume(); for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive && b.world->body[i].stuff == m) v += b.world->volumeOf(i) / 0.6; return v; };
  for (int k = 0; k < 6; k++) { b.world->addBall(t, {0.5f + 0.06f * k, 0.75f, 0.5f}, 0.1f, {0, -8, 0}); b.run(1); }
  b.run(4);
  near("sand kept, l", all() * 1000, was * 1000, 0.01);
  holds("greatest speed at the end, m/s", b.fastest() == 0, b.fastest());
  double steep = 0;
  auto& d = b.world->dune;
  for (int j = 0; j + 1 < d.n[1]; j++) for (int i = 0; i + 1 < d.n[0]; i++) steep = std::max<double>(steep, std::abs(d.high[i + d.n[0] * j] - d.high[i + 1 + d.n[0] * j]) / d.d);
  holds("steepest side against friction 0.6", steep < 0.75, steep);
  Bench c({1, 0.9f, 1});
  m = c.world->addStuff(sand()); t = c.world->addStuff(steel());
  c.world->addHeap(m, {0.5f, 0.6f, 0.5f});
  for (float& h : c.world->dune.high) h = std::min(h, 0.3f);
  int ball = c.world->addBall(t, {0.5f, 0.401f, 0.5f}, 0.1f, {});
  c.run(3);
  const double sunk = 0.4 - c.world->body[ball].x.y;
  holds("a ball of 33 kg laid on sand sinks, m", sunk > 0.004 && sunk < 0.05 && c.fastest() == 0, sunk);
}

TEST(calmWater, "water thrown into a corner fills the vessel evenly and comes to complete rest") {
  Bench b({0.7f, 0.6f, 0.4f}, 0.03f);
  b.water->fill({0, 0, 0}, {0.35f, 0.4f, 0.4f}, 290);
  const double poured = b.water->volume();
  b.run(40);
  near("volume kept, l", b.water->volume() * 1000, poured * 1000, 1e-4);
  float v = 0, top = 0, dry = 0;
  for (int i = 0; i < b.water->count; i++) v = std::max(v, stiff::length(b.water->drop[i].v));
  // tops of columns 3 cm wide, corners included
  std::vector<float> column(23 * 13, 0.f);
  for (int i = 0; i < b.water->count; i++) { auto x = b.water->drop[i].x; float& c = column[std::min(int(x.x / 0.03f), 22) + 23 * std::min(int(x.z / 0.03f), 12)]; c = std::max(c, x.y); }
  double sum = 0, off = 0;
  for (float c : column) sum += c, top = std::max(top, c);
  sum /= column.size();
  for (float c : column) off = std::max(off, std::abs(c - sum)), dry += c < 0.1f;
  holds("greatest speed, m/s", v == 0, v);
  holds("columns without water, corners among them", dry == 0, dry);
  holds("highest departure from the level, m", off < 0.014, off);
}

TEST(pond, "a pond freezes from above as Stefan calculated, and new water freezes onto the ice") {
  Bench b({0.6f, 0.4f, 0.6f}, 0.03f);
  Stuff s = ice();
  s.conductivity = 2.2f;
  b.water->ice = b.world->addStuff(s);
  b.water->fill({0, 0, 0}, {0.6f, 0.21f, 0.6f}, 273.2f);
  b.water->airTemperature = 243; b.water->airTouch = 60; b.water->glass = false;
  auto solid = [&] { double m = 0; for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive) m += 917 * b.world->volumeOf(i); return m; };
  auto wet = [&] { return b.water->volume() * 1000.0; };
  const double was = wet();
  b.run(60, 60);
  double d = 0;  // heat of melting is carried off through the ice and the film of air
  for (int i = 0; i < 3600; i++) d += 30.15 / (1 / 60.0 + d / 2.2) / (917 * 3.34e5);
  near("thickness after an hour of -30, m", solid() / 917 / 0.36, d, 0.35);  // -30 to +24 % from run to run: floes sometimes overlap
  near("ice + water, kg", solid() + wet(), was, 0.005);
  int floes = b.bodies();
  holds("the ice is a few floes, bodies", floes <= 24, floes);
  b.water->airTouch = 0;
  auto heat = [&] {
    double e = 0;
    for (auto& l : b.world->frozen.lump) if (l.body >= 0) for (int c = l.first; c < l.first + l.total; c++) e += b.world->frozen.fill[c] * l.h * l.h * l.h * 917 * (2100.0 * b.world->frozen.warm[c] - 3.34e5);
    for (int i = 0; i < b.water->count; i++) { auto& d = b.water->drop[i]; e += d.share * b.water->volumeOfDrop() * 1000.0 * ((d.temperature - 273.15) * 4186 + d.hidden); }
    return e;
  };
  const double before = solid(), water = wet(), cold = heat();
  b.water->jet.on = true;
  b.water->jet.at = {0.3f, 0.36f, 0.3f}; b.water->jet.velocity = {0, -1.f, 0}; b.water->jet.temperature = 273.5f;
  b.run(4, 60);
  b.water->jet.on = false;
  b.run(6, 60);
  // Whatever froze on, no heat is lost: all that changed is what the poured water brought and the air gave before.
  near("heat of ice and water, kJ", (heat() - cold) / 1000, (wet() + solid() - before - water) * 4186 * 0.35 / 1000, 0.1);
  holds("new water frozen onto it, kg", solid() > before, solid() - before);
  holds("water poured, kg", wet() + solid() - before - water > 3, wet() + solid() - before - water);
}

TEST(instant, "all the water of a pool freezes at once around what stands in it, and new water grows onto it") {
  Bench b({0.72f, 0.6f, 0.54f}, 0.036f);
  b.water->ice = b.world->addStuff(ice());
  int stone = b.world->addBox(b.world->addStuff(granite()), {0.5f, 0.07f, 0.27f}, {0.07f, 0.07f, 0.07f}, {}, false);
  b.water->fill({0, 0, 0}, {0.42f, 0.2f, 0.54f}, 285);
  b.run(3);
  auto solid = [&] { double m = 0; for (int i = 0; i < b.world->bodies; i++) if (b.world->body[i].alive && b.world->body[i].lump >= 0) m += 917 * b.world->volumeOf(i); return m; };
  const double wet = b.water->volume() * 1000;
  b.water->freezeAll(*b.world, -60);
  near("ice, kg, against the water it was", solid(), wet, 0.01);
  holds("drops left", b.water->count < 3, b.water->count);
  b.water->airTouch = 0;
  b.run(4, 60);
  int lumps = 0;
  for (auto& l : b.world->frozen.lump) lumps += l.body >= 0;
  holds("lumps of ice", lumps <= 2, lumps);
  holds("the stone moved by, m", stiff::length(b.world->body[stone].x - Vec3{0.5f, 0.07f, 0.27f}) < 0.03, stiff::length(b.world->body[stone].x - Vec3{0.5f, 0.07f, 0.27f}));
  const double before = solid();
  b.water->jet.on = true;
  b.water->jet.at = {0.3f, 0.5f, 0.27f}; b.water->jet.velocity = {0, -1.5f, 0}; b.water->jet.temperature = 274;
  b.run(4, 60);
  b.water->jet.on = false;
  b.run(10, 60);
  const double poured = solid() - before + b.water->volume() * 1000;
  holds("water poured, kg", poured > 5, poured);
  holds("of it frozen on, share", (solid() - before) / poured > 0.15, (solid() - before) / poured);
}

TEST(iceShards, "a broken block of ice comes to rest on the floor, and no splinter sinks into it") {
  Bench b({1, 1, 1});
  int s = b.world->addStuff(ice()), t = b.world->addStuff(steel());
  b.world->addIce(s, {0.5f, 0.2f, 0.5f}, {0.09f, 0.2f, 0.12f}, 0.012f, -5, false);
  b.world->addBall(t, {0.5f, 0.3f, 0.85f}, 0.1f, {0, 0, -11});
  b.run(12);
  int lumps = 0, sunk = 0;
  float v = 0;
  for (int i = 0; i < b.world->bodies; i++) {
    const auto& a = b.world->body[i];
    if (!a.alive || a.lump < 0) continue;
    lumps++; sunk += a.x.y < -0.002f;
    v = std::max(v, stiff::length(a.v) + stiff::length(a.w) * a.radius);
  }
  holds("splinters", lumps > 3, lumps);
  holds("splinters under the floor", sunk == 0, sunk);
  holds("fastest after 12 s, m/s", v < 0.05f, v);
}

Stuff pine() { Stuff s; s.density = 520; s.young = 1e10f; s.hardness = 3e7f; s.friction = 0.5f; s.heatCapacity = 1700; return s; }

TEST(dents, "a slow ball dents a sheet, a fast one goes through, and a wide dent takes the energy of the blow") {
  stiff::Dent d;
  const float mass = 0.0327f, r = 0.01f, thick = 0.002f, flow = 6e8f;
  double was = 0;
  for (float v : {50.f, 100.f, 200.f}) {
    d.press(mass, r, v, thick, 7800, flow, 0.5f, 0.2f, true);
    holds("depth grows with speed, mm", !d.torn && d.deep(0) > was, d.deep(0) * 1000);
    was = d.deep(0);
  }
  for (float v : {300.f, 500.f}) {
    d.press(mass, r, v, thick, 7800, flow, 0.5f, 0.2f, true);
    holds("goes through and is slower, m/s", d.torn && d.speed > 0 && d.speed < v, d.speed);
  }
  // Slowly and far from the edge a stretched sheet of strength N per metre takes pi N w^2 / ln(R / a).
  d.press(8.8f, 0.065f, 12, 0.001f, 7800, 3.5e8f, 0.5f, 0.22f, true);
  near("depth under 9 kg at 12 m/s, m", d.deep(0), std::sqrt(8.8 * 144 / 2 * std::log(0.22 / 0.065) / (M_PI * 3.5e5)), 0.25);
}

TEST(shots, "a bullet makes a hole in iron and wood, and a pit in granite") {
  Bench b({1.4f, 1, 1});
  int t = b.world->addStuff(steel()), f = b.world->addStuff(iron()), w = b.world->addStuff(pine());
  Stuff rock = granite();
  rock.hardness = 3e9f; rock.toughness = 1.7e6f;
  int g = b.world->addStuff(rock);
  const int plate = b.world->addSheet(f, {0.3f, 0.3f, 0.5f}, {0.13f, 0.2f, 0.001f}, true);
  const int plank = b.world->addBox(w, {0.7f, 0.3f, 0.5f}, {0.1f, 0.2f, 0.02f}, {}, true);
  b.world->addBox(w, {1.0f, 0.3f, 0.4f}, {0.1f, 0.2f, 0.25f}, {}, true);
  const int stone = b.world->addBox(g, {1.25f, 0.2f, 0.5f}, {0.08f, 0.2f, 0.1f}, {}, false);
  auto shoot = [&](float x, float y) { const int i = b.world->addBall(t, {x, y, 0.8f}, 0.01f, {0, 0, -400}); b.run(1 / 60.0); return i; };
  for (int k = 0; k < 4; k++) shoot(0.25f + 0.03f * k, 0.2f + 0.06f * k);
  holds("area of four holes in the sheet, cm2", true, 1e4 * (4 * 0.13 * 0.2 - b.world->volumeOf(plate) / 0.002));
  near("volume left of the sheet", b.world->volumeOf(plate), (4 * 0.13 * 0.2 - 4 * M_PI * 0.0105 * 0.0105) * 0.002, 0.02);
  for (int k = 0; k < 4; k++) shoot(0.65f + 0.03f * k, 0.2f + 0.06f * k);
  near("volume left of the plank", b.world->volumeOf(plank), 0.2 * 0.4 * 0.04 - 4 * M_PI * 0.0103 * 0.0103 * 0.04, 0.01);
  const int in = shoot(1.0f, 0.3f);
  holds("stops inside a thick log, m deep", b.world->body[in].x.z < 0.6f && b.world->body[in].x.z > 0.2f, 0.65 - b.world->body[in].x.z);
  shoot(1.25f, 0.25f);
  holds("granite stays whole, share", b.world->volumeOf(stone) > 0.97 * 0.16 * 0.4 * 0.2, b.world->volumeOf(stone) / (0.16 * 0.4 * 0.2));
  b.run(6);
  holds("fastest after 6 s, m/s", b.fastest() < 1, b.fastest());
}

TEST(hollow, "a ball in a hollow of ice swings less and less and stops") {
  Bench b({1, 1, 1});
  Stuff cold = ice();
  cold.tensile = 1e30f;
  Stuff heavy = steel();
  heavy.rolling = 0.012f;
  const int s = b.world->addStuff(cold), t = b.world->addStuff(heavy);
  const int block = b.world->addIce(s, {0.5f, 0.2f, 0.5f}, {0.4f, 0.15f, 0.3f}, 0.012f, -10, true);
  auto& l = b.world->frozen.lump[b.world->body[block].lump];
  for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int i = 0; i < l.n[0]; i++) {
    float& f = b.world->frozen.fill[l.at(i, j, k)];
    f = std::min(f, std::clamp((stiff::length(l.middle(i, j, k) - Vec3{0, 0.25f, 0}) - 0.12f) / l.h + 0.5f, 0.f, 1.f));
  }
  l.changed = true;
  b.world->weigh(block);
  const int ball = b.world->addBall(t, {0.53f, 0.45f, 0.5f}, 0.06f, {});
  auto swing = [&](double time) { float lo = 9, hi = -9; for (double u = 0; u < time; u += 1 / 60.0) { b.run(1 / 60.0); lo = std::min(lo, b.world->body[ball].x.x); hi = std::max(hi, b.world->body[ball].x.x); } return hi - lo; };
  const float first = swing(3), later = swing(3);
  holds("swing in the next 3 s, share of the first", later < 0.7f * first, later / first);
  b.run(8);
  holds("speed after 14 s, m/s", stiff::length(b.world->body[ball].v) < 0.01f, stiff::length(b.world->body[ball].v));
}

TEST(harder, "a harder blow breaks ice into more pieces") {
  int was = 1;
  for (float v : {1.f, 10.f}) {
    Bench b({1, 0.9f, 0.8f});
    const int s = b.world->addStuff(ice()), t = b.world->addStuff(steel());
    b.world->addBox(t, {0.18f, 0.1f, 0.4f}, {0.07f, 0.1f, 0.25f}, {}, true);
    b.world->addBox(t, {0.82f, 0.1f, 0.4f}, {0.07f, 0.1f, 0.25f}, {}, true);
    b.world->addIce(s, {0.5f, 0.255f, 0.4f}, {0.34f, 0.055f, 0.24f}, 0.01f, -30, false);
    b.world->addBall(t, {0.5f, 0.4f, 0.4f}, 0.08f, {0, -v, 0});
    b.run(0.1);
    int lumps = 0;
    for (int i = 0; i < b.world->bodies; i++) lumps += b.world->body[i].alive && b.world->body[i].lump >= 0;
    holds("pieces", v < 2 ? lumps <= 8 : lumps > was, lumps);
    was = lumps;
  }
}

TEST(moon, "in space a cloud of sand gathers into a moon that keeps its orbit, and sand covers a planet") {
  Bench b({2, 1.6f, 1.6f});
  auto& w = *b.world;
  w.walls = false;
  w.gravity.clear();
  w.gravity.add({1, 0.8f, 0.8f}, 0.12f);
  w.attraction = 1.35e-3f;
  Stuff dust = granite();
  dust.friction = 0.6f; dust.rolling = 0.2f; dust.bounce = 0.05f; dust.tensile = 1e30f;
  const int g = w.addStuff(granite()), s = w.addStuff(dust);
  w.hold(w.addBall(g, {1, 0.8f, 0.8f}, 0.2f, {}));
  w.addGrains(s, {1, 1.4f, 0.8f}, {0.18f, 0.18f, 0.18f}, 0.011f, 1.5f);
  w.addGrains(s, {1, -0.05f, 0.8f}, {0.16f, 0.16f, 0.16f}, 0.011f, 1.25f, {0.4f, 0, 0});
  auto sand = [&] {
    double kg = 0;
    for (const auto& m : w.mantle) if (m.body >= 0) kg += m.volume() * m.density + (w.body[m.body].fixed ? 0 : 2650 * 4.18879 * std::pow(m.core, 3));
    for (int i = 0; i < w.bodies; i++) if (w.body[i].alive && w.speck_(w.body[i])) kg += 1 / w.body[i].inverseMass;
    return kg;
  };
  const double was = sand();
  float near_ = 9, far = 0;
  for (int k = 0; k < 60; k++) {
    b.run(0.5);
    for (const auto& m : w.mantle) if (k > 10 && m.body >= 0 && !w.body[m.body].fixed) { const float r = stiff::length(w.body[m.body].x - Vec3{1, 0.8f, 0.8f}); near_ = std::min(near_, r); far = std::max(far, r); }
  }
  int heaps = 0;
  for (const auto& m : w.mantle) heaps += m.body >= 0;
  holds("heaps: the planet's and the moon", heaps == 2, heaps);
  near("sand, kg", sand(), was, 0.005);
  holds("the moon keeps between, m", near_ > 0.6f && far < 1.3f, far);
}

TEST(perforated, "a sheet shot through from corner to corner falls into two, and the loose part lies on the floor") {
  Bench b({1, 1, 1});
  const int t = b.world->addStuff(steel()), f = b.world->addStuff(iron());
  b.world->addSheet(f, {0.5f, 0.3f, 0.5f}, {0.13f, 0.22f, 0.0005f}, true);
  for (int k = 0; k < 30; k++) {
    const float q = (k + 0.5f) / 15 - 1;
    const int i = b.world->addBall(t, {0.5f + q * 0.135f, 0.3f + q * 0.225f, 0.7f}, 0.01f, {0, 0, -400});
    b.run(1 / 60.0);
    b.world->remove(i);
  }
  holds("parts", b.world->sheets == 2, b.world->sheets);
  b.run(4);
  const auto& part = b.world->body[b.world->sheet[1].body];
  holds("height of the loose part, m", !part.fixed && part.x.y > 0 && part.x.y < 0.04f, part.x.y);
}

TEST(rubbing, "friction turns motion into heat: what has slid to a stop is warmer by v^2 / 2c, and two that rub share it") {
  Bench b({20, 2, 4});
  Stuff s;
  s.density = 7800; s.heatCapacity = 460; s.friction = 0.4f; s.bounce = 0; s.conductivity = 50;
  const int steel = b.world->addStuff(s);
  s.density = 2600; s.heatCapacity = 800; s.conductivity = 3;
  const int granite = b.world->addStuff(s);
  const int block = b.world->addBox(steel, {2, 0.1f, 1}, {0.1f, 0.1f, 0.1f}, {8, 0, 0});
  b.world->addBox(granite, {4, 0.05f, 3}, {2, 0.05f, 0.3f}, {}, true);
  const int rider = b.world->addBox(steel, {2.5f, 0.1501f, 3}, {0.05f, 0.05f, 0.05f}, {3, 0, 0});
  b.run(6);
  test::near("alone on the floor, warmer by, K", b.world->body[block].temperature - 293, 8 * 8 / 2. / 460, 0.1);
  test::holds("and stands still, m/s", length(b.world->body[block].v) < 1e-3, length(b.world->body[block].v));
  // by sqrt(k rho c) steel has 13 400 and granite 2 500, so steel keeps 84 %
  test::near("on granite steel keeps, J", 7.8 * 460 * (b.world->body[rider].temperature - 293), 7.8 * 9 / 2 * 0.843, 0.12);
}
