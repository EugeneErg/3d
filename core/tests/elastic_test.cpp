// Rubber against formulas.
#include "harness.hpp"
#include "stiff/elastic.hpp"
using namespace test;
using stiff::Vec3;
namespace {
struct Bench {
  std::unique_ptr<stiff::World> world = std::make_unique<stiff::World>();
  std::unique_ptr<stiff::Elastic> soft = std::make_unique<stiff::Elastic>();
  explicit Bench(bool heavy) {
    world->open({1.5f, 1.2f, 0.9f});
    const float r = 6.371e6f;
    if (heavy) world->gravity.add({0.7f, -r, 0.4f}, 9.81f * r * r);
    soft->open();
  }
  int stuff(float density, float young, float poisson, float friction = 0.8f) {
    stiff::Stuff s;
    s.density = density; s.young = young; s.poisson = poisson; s.friction = friction;
    return world->addStuff(s);
  }
  void run(double seconds) { for (int i = 0; i < int(seconds * 60 + 0.5); i++) soft->step(*world, 1 / 60.f), world->step(1 / 60.f); }
};
}  // namespace

TEST(column, "a rubber column sinks under its own weight as Hooke says, and falls silent") {
  Bench b(true);
  int o = b.soft->addBox(*b.world, b.stuff(1100, 4e5f, 0.3f), {0.7f, 0.3f, 0.45f}, {0.1f, 0.3f, 0.1f}, {}, 0.05f);
  b.run(8);
  double top = 0;
  int n = 0;
  for (int i = 0; i < b.soft->nodes; i++) if (b.soft->node[i].rest.y > 0.299f) top += b.soft->node[i].x.y, n++;
  near("sinking, m", 0.6 - top / n, 1100 * 9.81 * 0.36 / 2 / 4e5, 0.15);
  holds("at complete rest", b.soft->solid[o].asleep, b.soft->solid[o].fastest);
}
TEST(ring, "a stretched rubber bar rings at its own pitch, almost incompressible too") {
  for (float poisson : {0.3f, 0.48f}) {
    Bench b(false);
    b.soft->addBox(*b.world, b.stuff(1100, 4e5f, poisson), {0.7f, 0.6f, 0.45f}, {0.08f, 0.3f, 0.08f}, {}, 0.05f);
    for (int i = 0; i < b.soft->nodes; i++) b.soft->node[i].x.y += 0.01f * std::sin(3.14159f * b.soft->node[i].rest.y / 0.6f);
    double was = 0, last = -1, sum = 0;
    int turns = 0;
    for (int f = 0; f < 240; f++) {
      b.soft->step(*b.world, 1 / 240.f);
      double l = 0;
      for (int i = 0; i < b.soft->nodes; i++) if (std::abs(b.soft->node[i].rest.y) > 0.299f) l += (b.soft->node[i].x.y - 0.6) * (b.soft->node[i].rest.y > 0 ? 1 : -1) - 0.3;
      if (was < 0 && l >= 0) { if (last > 0) sum += f / 240. - last, turns++; last = f / 240.; }
      was = l;
    }
    near("period, s", turns ? sum / turns : 0, 2 * 0.6 / std::sqrt(4e5 / 1100), 0.08);
  }
}
TEST(bounce, "a rubber ball bounces, keeps its volume and comes to rest") {
  Bench b(true);
  int o = b.soft->addBall(*b.world, b.stuff(1100, 6e5f, 0.47f), {0.7f, 0.8f, 0.45f}, 0.15f, {}, 0.045f);
  double high = 0, least = 1, whole = b.soft->volumeOf(o);
  bool hit = false;
  for (int f = 0; f < 60; f++) {
    b.run(1 / 60.);
    double y = 0;
    for (int i = 0; i < b.soft->nodes; i++) y += b.soft->node[i].x.y / b.soft->nodes;
    if (y < 0.15) hit = true;
    if (hit) high = std::max(high, y - 0.15);
    least = std::min(least, b.soft->volumeOf(o) / whole);
  }
  holds("height of the bounce, share", high / 0.65 > 0.25 && high / 0.65 < 0.9, high / 0.65);
  holds("least volume on impact, share", least > 0.95, least);
  b.run(14);
  holds("at complete rest", b.soft->solid[o].asleep, b.soft->solid[o].fastest);
}
TEST(softHit, "steel hits rubber: momentum passes over whole, some energy turns to heat") {
  Bench b(false);
  b.soft->addBox(*b.world, b.stuff(1100, 6e5f, 0.47f), {0.9f, 0.6f, 0.45f}, {0.15f, 0.15f, 0.15f}, {}, 0.05f);
  int ball = b.world->addBall(b.stuff(7800, 2e11f, 0, 0.4f), {0.4f, 0.6f, 0.45f}, 0.1f, {8, 0, 0});
  auto& steel = b.world->body[ball];
  auto momentum = [&] { double p = steel.v.x / steel.inverseMass; for (int i = 0; i < b.soft->nodes; i++) p += b.soft->node[i].mass * b.soft->node[i].v.x; return p; };
  auto energy = [&] { double e = dot(steel.v, steel.v) / steel.inverseMass / 2; for (int i = 0; i < b.soft->nodes; i++) e += b.soft->node[i].mass * dot(b.soft->node[i].v, b.soft->node[i].v) / 2; return e; };
  const double p = momentum(), e = energy();
  b.run(0.1);
  near("momentum, kg m/s", momentum(), p, 0.001);
  holds("energy did not grow, share left", energy() < e && energy() > 0.2 * e, energy() / e);
}
TEST(plank, "a light plank lies still on rubber") {
  Bench b(true);
  b.soft->addBox(*b.world, b.stuff(1100, 6e5f, 0.47f), {0.45f, 0.3f, 0.45f}, {0.15f, 0.3f, 0.15f}, {}, 0.06f);
  int chip = b.world->addBox(b.stuff(500, 1e10f, 0), {0.45f, 0.68f, 0.45f}, {0.06f, 0.03f, 0.06f}, {});
  b.run(8);
  auto& c = b.world->body[chip];
  holds("height of its middle, m (rubber ends at 0.6)", std::abs(c.x.y - 0.629) < 0.008, c.x.y);
  holds("slid aside, m", std::hypot(c.x.x - 0.45, c.x.z - 0.45) < 0.04, std::hypot(c.x.x - 0.45, c.x.z - 0.45));
  holds("speed, m/s", stiff::length(c.v) == 0, stiff::length(c.v));
}
