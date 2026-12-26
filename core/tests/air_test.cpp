#include "harness.hpp"
#include "stiff/film.hpp"
#include "stiff/fire.hpp"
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

namespace {
// Three layers of pine sticks crossed over each other, and a burner between them.
struct Hearth : Room {
  std::unique_ptr<Fire> fire = std::make_unique<Fire>();
  int wood = 0;
  Hearth() {
    fire->close();
    Stuff s;
    s.density = 520; s.young = 1e10f; s.friction = 0.5f; s.bounce = 0.3f; s.heatCapacity = 1700; s.conductivity = 0.12f; s.burns = 1.35e7f;
    wood = world->addStuff(s);
    for (int layer = 0; layer < 5; layer++) for (int k = -1; k < 2; k++) {
      const float y = 0.0155f + layer * 0.031f, off = k * 0.085f;
      world->addBox(wood, layer % 2 ? Vec3{0.4f, y, 0.4f + off} : Vec3{0.4f + off, y, 0.4f}, layer % 2 ? Vec3{0.13f, 0.015f, 0.015f} : Vec3{0.015f, 0.015f, 0.13f}, {});
    }
    fire->torch.along = {0, 0, -1};
    fire->torch.at = {0.4f, 0.045f, 0.55f};
  }
  template <class F> void go(double time, F&& also) {
    for (int k = 0; k < time * 60; k++) {
      also();
      world->step(1 / 60.f);
      water->step(*world, 1 / 60.f, 6);
      air->step(*world, *water, 1 / 60.f, 6, fire->alive(*world), [&](real h) { fire->step(*world, *water, *air, h, 6); });
    }
  }
  void go(double time) { go(time, [] {}); }
  double kg() const { double m = 0; for (int p = 0; p < world->pieces; p++) if (world->piece[p].body >= 0) m += world->piece[p].volume * 520 * (1 - world->piece[p].burnt); return m; }
  double weighs() const { double m = 0; for (int i = 0; i < world->bodies; i++) if (world->body[i].alive) m += 1 / world->body[i].inverseMass; return m; }
  double hottest() const { double t = 0; for (int p = 0; p < world->pieces; p++) if (world->piece[p].body >= 0) t = std::max(t, double(world->piece[p].skin)); return t; }
};
}  // namespace

TEST(burning, "a stack of wood takes fire from a burner, burns on by itself and grows lighter") {
  Hearth r;
  const double before = r.kg();
  r.fire->torch.on = true;
  r.go(0.2);
  test::holds("too early to burn after a fifth of a second, W", r.fire->power < 50, r.fire->power);
  r.go(11);
  r.fire->torch.on = false;
  r.go(30);
  test::holds("half a minute without the burner it glows with, W", r.fire->power > 500, r.fire->power);
  const double lost = before - r.kg(), gas = r.fire->burnt * 6;  // wood lives six times faster than air
  test::holds("wood has lost, kg", lost > 0.02, lost);
  test::holds("gas burnt for each kg lost", gas / lost > 0.5 && gas / lost < 1.15, gas / lost);
  test::holds("bodies weigh as much as is left in them, kg", std::abs(r.weighs() - r.kg()) < 0.03 * before, r.weighs() - r.kg());
  double hot = 0;
  for (int e = 0; e < r.air->cells(); e++) hot = std::max(hot, double(r.air->q[e][Air::Heat]));
  test::holds("the hottest cell of air, K (flame in it is hotter)", hot > 700 && hot < 1800, hot);
}

TEST(stifling, "without oxygen the same stack does not burn, and what burns goes out") {
  Hearth r;
  r.fire->torch.on = true;
  r.go(12);
  r.fire->torch.on = false;
  r.go(12);
  const double burns = r.fire->power, before = r.fire->burnt;
  r.go(6, [&] { for (int e = 0; e < r.air->cells(); e++) r.air->q[e][Air::Spent] = 0.24f * Air::dense / r.air->q[e][Air::Heat]; });
  test::holds("burnt before, W", burns > 300, burns);
  test::holds("gas burnt without oxygen, kg", r.fire->burnt - before < 1e-4, r.fire->burnt - before);
  r.go(40);
  test::holds("has not taken fire again, W", r.fire->power < 50, r.fire->power);
}

TEST(quenching, "water puts out fire and turns to steam") {
  Hearth r;
  r.fire->torch.on = true;
  r.go(12);
  r.fire->torch.on = false;
  r.go(10);
  const double burns = r.fire->power;
  int k = 0;
  r.go(25, [&] { if (k++ % 2 == 0 && r.water->count < 9000) for (int s = 0; s < 6; s++) r.water->add({0.3f + 0.04f * s, 0.6f, 0.3f + 0.2f * (k * 7 % 20) / 20}, {0, -1.5f, 0}, 290); });
  test::holds("burnt before, W", burns > 300, burns);
  test::holds("glows now with, W", r.fire->power < 50, r.fire->power);
  const double steam = r.water->vapoured * r.water->volumeOfDrop() * Water::density;
  test::holds("water gone as steam, kg", steam > 0.002, steam);
}

TEST(misted, "steam settles on cold glass, runs down it, and dry air takes the rest back") {
  Room r;
  auto film = std::make_unique<Film>();
  film->reach = r.world->size;
  film->open(*r.air);
  auto go = [&](double time, float kg) { for (int k = 0; k < time * 60; k++) {
    if (kg > 0 && k % 2 == 0) r.water->puffed({0.2f + 0.4f * (k % 7) / 7, 0.1f, 0.2f + 0.4f * (k % 11) / 11}, kg);
    r.water->step(*r.world, 1 / 60.f, 1); r.air->step(*r.world, *r.water, 1 / 60.f, 1); film->step(*r.air, *r.water, 1 / 60.f, 1);
  } };
  go(2, 0);
  test::holds("glass in room air stays dry, g", film->kg() < 1e-7, film->kg() * 1000);
  go(20, 3e-4f);
  const double wet = film->kg() * 1000, given = 600 * 3e-4 * 1000;
  double warm = 0;
  for (int k = 0; k < r.air->n[0]; k++) warm = std::max(warm, double(film->warmth[2][k + 64 * (r.air->n[1] / 2)]));
  test::holds("on the glass from 180 g of steam, g", wet > 0.5 && wet < given, wet);
  test::holds("it has warmed the glass to, K", warm > 293.05 && warm < 373, warm);
  go(60, 0);
  const double most = film->kg() * 1000;
  test::holds("damp air goes on settling, g", most > wet, most);
  r.air->awake = false;  // fresh air of the room
  for (int k = 0; k < 60 * 60; k++) film->step(*r.air, *r.water, 1 / 60.f, 60);
  test::holds("an hour later in the dry air of the room, g", film->kg() * 1000 < most * 0.5, film->kg() * 1000);
}
