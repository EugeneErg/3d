#include "harness.hpp"
#include "stiff/air.hpp"
#include <memory>
using namespace stiff;

namespace {
struct Room {
  std::unique_ptr<World> world = std::make_unique<World>();
  std::unique_ptr<Water> water = std::make_unique<Water>();
  std::unique_ptr<Air> air = std::make_unique<Air>();
  Room() {
    world->open({0.8f, 1, 0.8f});
    world->gravity.add({0, -6.371e6f, 0}, 9.81f * 6.371e6f * 6.371e6f);
    water->open(world->size, 0.04f);
    air->open(world->size);
  }
  void run(double time) { for (int k = 0; k < time * 60; k++) { water->step(*world, 1 / 60.f, 1); air->step(*world, *water, 1 / 60.f, 1); } }
};
}  // namespace

TEST(steam, "steam becomes mist in cool air and rises, and in hot air it cannot be seen") {
  for (bool hot : {false, true}) {
    Room r;
    if (hot) r.water->airTemperature = 420;
    for (int k = 0; k < 30; k++) { r.water->puffed({0.4f, 0.1f, 0.4f}, 2e-4f); r.run(1 / 30.0); }
    double mist = 0, height = 0;
    for (int e = 0; e < r.air->cells(); e++) { const double m = r.air->q[e][Air::Mist]; mist += m; height += m * ((e / r.air->n[0] % r.air->n[1]) + 0.5) * r.air->cell; }
    mist *= std::pow(r.air->cell, 3);
    if (hot) test::holds("mist in air of 150 degrees, g", mist < 1e-4, mist * 1000);
    else {
      test::holds("mist of 6 g of steam, g", mist > 2e-4, mist * 1000);
      test::holds("its middle has risen to, m", height * std::pow(r.air->cell, 3) / mist > 0.25, height * std::pow(r.air->cell, 3) / mist);
    }
  }
}

TEST(sleeping, "air over things of its own temperature is not computed") {
  Room r;
  r.run(1);
  test::holds("asleep", !r.air->awake, r.air->awake);
}
