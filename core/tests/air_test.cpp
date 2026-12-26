#include "harness.hpp"
#include "stiff/film.hpp"
#include "stiff/dew.hpp"
#include "stiff/warmth.hpp"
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
  explicit Hearth(int layers = 5) {
    fire->close();
    Stuff s;
    s.density = 520; s.young = 1e10f; s.friction = 0.5f; s.bounce = 0.3f; s.heatCapacity = 1700; s.conductivity = 0.12f; s.burns = 1.35e7f; s.soaks = 1.44f;
    wood = world->addStuff(s);
    for (int layer = 0; layer < layers; layer++) for (int k = -1; k < 2; k++) {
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
      water->step(*world, 1 / 60.f, 6); world->inner.step(*world, 0.1f);
      air->step(*world, *water, 1 / 60.f, 6, fire->alive(*world), [&](real h) { fire->step(*world, *water, *air, h, 6); });
    }
  }
  void go(double time) { go(time, [] {}); }
  double kg() const { double m = 0; for (int p = 0; p < world->pieces; p++) if (world->piece[p].body >= 0) m += world->piece[p].volume * 520 * world->remains(p, wood); return m; }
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
  for (int j = 0; j < r.air->n[1]; j++) for (int k = 0; k < r.air->n[0]; k++) warm = std::max(warm, double(film->warmth[2][k + 64 * j]));
  // most of the steam leaves through the open top; how much meets the glass depends on eddies: 0.4 to 0.8 g between runs alike
  test::holds("on the glass from 180 g of steam, g", wet > 0.2 && wet < given, wet);
  test::holds("it has warmed the glass to, K", warm > 293.02 && warm < 373, warm);
  go(60, 0);
  const double most = wet, left = film->kg() * 1000;
  test::holds("a minute later the air of the room has taken a part of it back, g", left < wet && left > 0.02 * wet, left);
  r.air->awake = false;  // fresh air of the room
  for (int k = 0; k < 60 * 60; k++) film->step(*r.air, *r.water, 1 / 60.f, 60);
  test::holds("an hour later in the dry air of the room, g", film->kg() * 1000 < most * 0.5, film->kg() * 1000);
}

TEST(dewy, "room air leaves frost on a frozen ball and dew on a cold one, and none on a warm one") {
  Room r;
  Stuff s;
  s.density = 7800; s.heatCapacity = 460;
  const int steel = r.world->addStuff(s);
  const float at[3] = {230, 276, 293};
  int ball[3];
  for (int k = 0; k < 3; k++) { ball[k] = r.world->addBall(steel, {0.2f + 0.2f * k, 0.05f, 0.4f}, 0.05f, {}); r.world->body[ball[k]].temperature = at[k]; }
  auto dew = std::make_unique<Dew>();
  const double warm = r.world->body[ball[1]].temperature;
  for (int k = 0; k < 60 * 600; k++) dew->step(*r.world, *r.water, *r.air, 1 / 60.f, 1);  // ten minutes
  const double skin = 4 * 3.14159 * 0.05 * 0.05;
  // by hand: h = 1.4 (64)^(1/3) = 5.6 W/(m2 K), over 1210 J/(m3 K) is 4.6 mm/s; times 8.5 g/m3 over 600 s: about 24 g/m2
  const double frost = r.world->body[ball[0]].dew / skin * 1000, drops = r.world->body[ball[1]].dew / skin * 1000;
  test::holds("frost, g/m2", frost > 15 && frost < 35, frost);
  test::holds("dew, g/m2", drops > 1 && drops < frost, drops);
  test::holds("on the ball as warm as the room, g/m2", r.world->body[ball[2]].dew < 1e-9, r.world->body[ball[2]].dew);
  test::holds("dew has warmed the ball, K", r.world->body[ball[1]].temperature > warm, r.world->body[ball[1]].temperature - warm);
}

TEST(soaked, "a body bathed in water keeps a film, taken from the drops and given back whole") {
  Room r;
  Stuff s;
  s.density = 2600; s.heatCapacity = 800;
  const int stone = r.world->addStuff(s);
  const int b = r.world->addBox(stone, {0.4f, 0.05f, 0.4f}, {0.05f, 0.05f, 0.05f}, {});
  r.water->fill({0, 0, 0}, {0.8f, 0.1f, 0.8f}, 293);
  auto dew = std::make_unique<Dew>();
  auto kg = [&] { double m = 0; for (int i = 0; i < r.water->count; i++) m += r.water->drop[i].share; return m * r.water->volumeOfDrop() * Water::density; };
  const double before = kg();
  for (int k = 0; k < 120; k++) { r.world->step(1 / 60.f); r.water->step(*r.world, 1 / 60.f, 1); dew->step(*r.world, *r.water, *r.air, 1 / 60.f, 1); }
  const double film = r.world->body[b].dew;
  test::holds("film on the stone, g", film * 1000 > 0.5 && film * 1000 < 8, film * 1000);
  test::holds("water in all, change in g", std::abs(kg() + dew->kg(*r.world) - before) * 1000 < 0.5, (kg() + dew->kg(*r.world) - before) * 1000);
}

TEST(sodden, "wet wood takes fire later than dry wood") {
  double first[2] = {99, 99};
  for (int wet = 0; wet < 2; wet++) {
    Hearth r;
    if (wet) for (int i = 0; i < r.world->bodies; i++) { Body& b = r.world->body[i]; b.skinArea = Dew::area(*r.world, i); b.dew = b.skinArea * Dew::bears; }
    r.fire->torch.on = true;
    for (int k = 0; k < 150 && first[wet] > 90; k++) { r.go(0.1); if (r.fire->burnt > 2e-5) first[wet] = k * 0.1; }
  }
  test::holds("dry, s", first[0] < 10, first[0]);
  test::holds("wet, s", first[1] > first[0], first[1]);
}

TEST(sappy, "wood gives off its own water as it heats, and drinks what is poured on it") {
  Hearth r;
  r.fire->torch.on = true;
  r.go(12);
  double held = 0, heavy = 0;
  for (int p = 0; p < r.world->pieces; p++) if (r.world->piece[p].body >= 0) { const double m = r.world->piece[p].volume * 520; held += m * r.world->piece[p].damp; heavy += m; }
  test::holds("water driven out of 15 sticks, g", r.fire->boiled * 1000 > 5, r.fire->boiled * 1000);
  test::holds("what has come out was in them, g", std::abs(heavy * 0.12 - held - r.fire->boiled) < 0.05 * heavy * 0.12, (heavy * 0.12 - held - r.fire->boiled) * 1000);

  Hearth w;
  auto dew = std::make_unique<Dew>();
  Body& b = w.world->body[0];
  const double before = 1 / b.inverseMass;
  b.skinArea = Dew::area(*w.world, 0); b.dew = b.skinArea * Dew::bears;
  for (int k = 0; k < 60 * 600; k++) dew->step(*w.world, *w.water, *w.air, 1 / 60.f, 1);
  w.world->weigh(0);
  const double gained = (1 / b.inverseMass - before) * 1000;
  test::holds("a wet stick has drunk in ten minutes, g", gained > 0.3 && gained < 3.5, gained);
}

TEST(branded, "a red-hot iron ball laid on a plank chars it and may set it on fire; a warm one leaves no mark") {
  double coal[2], ball[2];
  for (int k = 0; k < 2; k++) {
    Hearth r(0);
    r.world->addBox(r.wood, {0.4f, 0.03f, 0.4f}, {0.15f, 0.03f, 0.1f}, {});
    Stuff s;
    s.density = 7870; s.heatCapacity = 460;
    const int b = r.world->addBall(r.world->addStuff(s), {0.4f, 0.12f, 0.4f}, 0.05f, {});
    r.world->body[b].temperature = k ? 1373 : 450;
    r.go(20);
    coal[k] = 0;
    for (int p = 0; p < r.world->pieces; p++) if (r.world->piece[p].body >= 0) for (int f = 0; f < r.world->piece[p].shape.faces; f++) coal[k] = std::max(coal[k], double(r.world->piece[p].shape.face[f].coal));
    ball[k] = r.world->body[b].temperature;
  }
  test::holds("coal under the ball of 177 degrees, kg/m2", coal[0] < 1e-6, coal[0]);
  test::holds("coal under the ball of 1100 degrees, kg/m2", coal[1] > 0.3, coal[1]);
  test::holds("the ball has cooled to, K", ball[1] < 1372, ball[1]);
}

namespace {
struct Tunnel {
  std::unique_ptr<World> world = std::make_unique<World>();
  std::unique_ptr<Water> water = std::make_unique<Water>();
  std::unique_ptr<Air> air = std::make_unique<Air>();
  int stuff = 0;
  explicit Tunnel(float density) {
    world->open({2, 1, 1});
    const float r = 6.371e6f;
    world->gravity.add({0, -r, 0}, 9.81f * r * r);
    air->open(world->size);
    Stuff s;
    s.density = density; s.friction = 0.5f; s.bounce = 0;
    stuff = world->addStuff(s);
  }
  void fan(float speed, float radius) { auto& w = world->wind; w.on = true; w.at = {-0.2f, 0.5f, 0.5f}; w.along = {1, 0, 0}; w.speed = speed; w.radius = radius; }
  template <class F> void go(double time, F&& also) { for (int k = 0; k < time * 60; k++) { also(); world->step(1 / 60.f); air->step(*world, *water, 1 / 60.f, 1); } }
  void go(double time) { go(time, [] {}); }
};
}  // namespace

TEST(jet, "a stream of air keeps its speed for about six of its widths, and stops behind a wall") {
  Tunnel t(2000);
  t.fan(20, 0.15f);
  t.go(2);
  double sum = 0; int n = 0;
  t.go(3, [&] { sum += t.air->blows({1.2f, 0.5f, 0.5f}).x; n++; });
  test::near("mean speed on the axis, 1.2 m away", sum / n, 20, 0.15);
  test::holds("beside the stream, m/s", std::abs(t.air->blows({1.2f, 0.9f, 0.5f}).x) < 8, t.air->blows({1.2f, 0.9f, 0.5f}).x);
  t.world->addBox(t.stuff, {0.8f, 0.4f, 0.5f}, {0.06f, 0.4f, 0.4f}, {}, true);
  t.go(2);
  test::holds("half a metre behind a wall, m/s", std::abs(t.air->blows({1.4f, 0.5f, 0.5f}).x) < 8, t.air->blows({1.4f, 0.5f, 0.5f}).x);
}

TEST(pressed, "pressure of a stream on a cube is near the measured one, and grows as the square of speed") {
  double force[2];
  for (int m = 0; m < 2; m++) {
    Tunnel t(1e5f);
    const int b = t.world->addBox(t.stuff, {1, 0.5f, 0.5f}, {0.1f, 0.1f, 0.1f}, {});
    t.fan(m ? 10 : 5, 0.45f);
    double sum = 0; int n = 0;
    t.go(4, [&] { Body& o = t.world->body[b]; o.x = {1, 0.5f, 0.5f}; o.v = o.w = {}; o.q = Quat{}; if (n++ > 120) sum += t.world->stream.force[b].x; });
    force[m] = sum / (n - 121);
  }
  // Hoerner: about 1.05 of rho v^2 / 2 times the side for a cube square to the stream; coarse cells lose the pull behind it
  test::near("drag coefficient of a cube", force[1] / (0.5 * 1.2 * 100 * 0.04), 1.05, 0.4);
  test::near("twice the speed, times the force", force[1] / force[0], 4, 0.15);
}

TEST(driving, "a ball that flies drives air before it and draws air after it; a light board falls slower than a stone") {
  Tunnel t(300);
  const int b = t.world->addBall(t.stuff, {0.3f, 0.5f, 0.5f}, 0.1f, {6, 0, 0});
  t.air->awake = true; t.air->calm();
  t.go(0.15);
  const Vec3 x = t.world->body[b].x;
  test::holds("air before it, m/s", t.air->blows(x + Vec3{0.13f, 0, 0}).x > 1, t.air->blows(x + Vec3{0.13f, 0, 0}).x);
  test::holds("air behind it, m/s", t.air->blows(x - Vec3{0.15f, 0, 0}).x > 1, t.air->blows(x - Vec3{0.15f, 0, 0}).x);
  test::holds("it has slowed down, m/s", t.world->body[b].v.x < 6, t.world->body[b].v.x);

  auto w = std::make_unique<World>();
  w->open({4, 30, 4});
  const float r = 6.371e6f;
  w->gravity.add({0, -r, 0}, 9.81f * r * r);
  Stuff s;
  s.density = 60;
  const int foam = w->addStuff(s);
  s.density = 2600;
  const int stone = w->addStuff(s);
  const int board = w->addBox(foam, {1, 28, 2}, {0.3f, 0.01f, 0.3f}, {}), rock = w->addBox(stone, {3, 28, 2}, {0.05f, 0.05f, 0.05f}, {});
  for (int k = 0; k < 120; k++) w->step(1 / 60.f);
  // flat: m g = 1.3 rho v^2 S / 2, v = sqrt(2 * 1.2 * 9.81 / (1.3 * 1.2)) = 3.9 m/s
  test::near("the board falls at, m/s", length(w->body[board].v), 3.9, 0.35);
  test::near("the stone falls at, m/s", length(w->body[rock].v), 19.6, 0.08);
}

TEST(cooling, "without water in the scene hot things cool too, share warmth by touch, and in space only shine") {
  auto make = [](bool space) { auto w = std::make_unique<World>(); w->open({4, 2, 4}); w->walls = !space; return w; };
  auto water = std::make_unique<Water>();
  Stuff s;
  s.density = 7800; s.heatCapacity = 460; s.conductivity = 40;
  auto heat = std::make_unique<Warmth>();
  auto go = [&](World& w, double time) { for (int k = 0; k < time * 60; k++) heat->step(w, *water, 1 / 60.f, 10); };
  {
    auto w = make(false);
    const int b = w->addBox(w->addStuff(s), {2, 1, 2}, {0.1f, 0.1f, 0.1f}, {}, true);
    w->body[b].temperature = 1273;
    go(*w, 60);
    // by hand, step by step: m c dT = -(10 (T - 293) + 0.8 sigma (T^4 - 293^4)) S / (1 + touch depth) dt; m = 62.4 kg, S = 0.24 m2
    double t = 1273;
    for (int k = 0; k < 6000; k++) { const double q = 10 * (t - 293) + 0.8 * 5.67e-8 * (std::pow(t, 4) - std::pow(293., 4)); t -= q * 0.24 / (62.4 * 460) * 0.1; }
    test::near("steel cube after ten minutes, degrees above the room", w->body[b].temperature - 293, t - 293, 0.06);
  }
  {
    auto w = make(false);
    water->airTouch = 0; water->radiates = false;
    const int m = w->addStuff(s), a = w->addBox(m, {2, 0.5f, 2}, {0.1f, 0.05f, 0.1f}, {}, true), b = w->addBox(m, {2, 0.6001f, 2}, {0.1f, 0.05f, 0.1f}, {}, true), c = w->addBox(m, {3, 0.6f, 2}, {0.1f, 0.05f, 0.1f}, {}, true);
    w->body[a].temperature = 380;
    go(*w, 60);
    test::near("two that touch meet halfway, K", w->body[a].temperature, 336.5, 0.01);
    test::near("no heat is lost, K", w->body[a].temperature + w->body[b].temperature, 673, 0.0005);
    test::holds("one that stands apart is as it was, K", w->body[c].temperature == 293, w->body[c].temperature);
    water->airTouch = 10; water->radiates = true;
  }
  {
    auto w = make(true);
    s.density = 100;
    const int b = w->addBall(w->addStuff(s), {2, 1, 2}, 0.05f, {});
    heat->airless = true;
    go(*w, 3600);
    // 0.7 * 1361 / 4 = 0.9 sigma T^4
    test::near("a ball in sunlight in space comes to, K", w->body[b].temperature, 261.4, 0.01);
    heat->sunny = false;
    go(*w, 600);
    test::holds("and in the dark cools without end, K", w->body[b].temperature < 200, w->body[b].temperature);
  }
}

TEST(uneven, "a body is warmed from the place it is touched at, evens out as Fourier says, and frost follows the cold") {
  Room r;
  Stuff rock; rock.density = 2650; rock.heatCapacity = 790; rock.conductivity = 2.8f;
  const int i = r.world->addBox(r.world->addStuff(rock), {0.4f, 0.5f, 0.4f}, {0.05f, 0.05f, 0.05f}, {}, false);
  auto& b = r.world->body[i];
  b.temperature = 293;
  const Vec3 low = b.x - Vec3{0, 0.05f, 0}, high = b.x + Vec3{0, 0.05f, 0};
  auto& inner = r.world->inner;
  // cooled over its lower side with 20 kW/m2 for a minute: a half-space would lose 2 q sqrt(t / (pi k rho c)) = 72 K on its skin
  const double c = Inner::holds(*r.world, i);
  for (int q = 0; q < 600; q++) {
    for (int m = 0; m < 25; m++) inner.heat(*r.world, i, low + Vec3{(m % 5 - 2) * 0.02f, 0, (m / 5 - 2) * 0.02f}, -20000 * 0.01f * 0.1f / 25);
    b.temperature -= 20000 * 0.01 * 0.1 / c;
    inner.step(*r.world, 0.1f);
  }
  // the outermost cells tell their middle; from there to the skin is half a cell more
  test::near("skin that was cooled, K below the start", 293 - inner.at(*r.world, i, low) + 20000 * inner.depth(*r.world, i), 2 * 20000 * std::sqrt(60 / (3.14159 * 2.8 * 2650 * 790)), 0.06);
  test::holds("the far side, K below the start", 293 - inner.at(*r.world, i, high) > -0.1 && 293 - inner.at(*r.world, i, high) < 5, 293 - inner.at(*r.world, i, high));
  double all = 0, whole = 0;
  const auto& f = inner.field[b.inner];
  for (int e = 0; e < Inner::cells; e++) all += (f.off[e] - f.mean) * f.part[e], whole += f.part[e];
  test::holds("mean of all differences, K", std::abs(all / whole) < 0.01, all / whole);
  // the slowest wave of a plate dies as exp(-pi^2 a t / L^2): 760 s for 10 cm of granite
  const double before = inner.at(*r.world, i, high) - inner.at(*r.world, i, low);
  for (int q = 0; q < 7600; q++) inner.step(*r.world, 0.1f);
  const double early = inner.at(*r.world, i, high) - inner.at(*r.world, i, low);
  test::holds("evens out, K", early < before * 0.5, early);
}

TEST(rime, "a stone ball laid on cold iron gets hoarfrost from below upwards") {
  Room r;
  auto dew = std::make_unique<Dew>();
  auto warmth = std::make_unique<Warmth>();
  Stuff rock; rock.density = 2650; rock.heatCapacity = 790; rock.conductivity = 2.8f; rock.young = 5e10f;
  Stuff iron; iron.density = 7800; iron.heatCapacity = 460; iron.conductivity = 75; iron.young = 2e11f;
  const int plate = r.world->addBox(r.world->addStuff(iron), {0.4f, 0.04f, 0.4f}, {0.2f, 0.04f, 0.2f}, {}, true), i = r.world->addBall(r.world->addStuff(rock), {0.4f, 0.141f, 0.4f}, 0.06f, {});
  r.world->body[plate].temperature = 150;
  auto& b = r.world->body[i];
  double low = 0, high = 0;
  for (int q = 0; q < 60 * 40; q++) {
    r.world->body[plate].temperature = 150;
    r.water->step(*r.world, 1 / 60.f, 30); r.air->step(*r.world, *r.water, 1 / 60.f, 30); dew->step(*r.world, *r.water, *r.air, 1 / 60.f, 30); warmth->step(*r.world, *r.water, 1 / 60.f, 30); r.world->step(1 / 60.f);
    if (q % 300 == 299) {
      const auto& k = r.world->inner;
      low = k.at(*r.world, i, b.x - Vec3{0, 0.06f, 0}); high = k.at(*r.world, i, b.x + Vec3{0, 0.06f, 0});
      double under = 0, over = 0;
      if (b.inner >= 0) for (int e = 0; e < Inner::cells; e++) (b.q.matrix() * k.field[b.inner].skin[e]).y < 0 ? under += k.field[b.inner].film[e] : over += k.field[b.inner].film[e];
      std::printf("      %2d s: below %.0f K, above %.0f K, mean %.0f K; water below %.2f g, above %.2f g\n", (q + 1) / 60, low, high, b.temperature, under * 1000, over * 1000);
    }
  }
  test::holds("colder below, K", low < high - 5, high - low);
}
