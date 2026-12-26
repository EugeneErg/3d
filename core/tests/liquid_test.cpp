// Liquids of different substances in one vessel: what floats, what melts, what keeps its mass and heat.
#include "harness.hpp"
#include "stiff/film.hpp"
#include "stiff/fire.hpp"
#include "stiff/dew.hpp"

using stiff::Stuff;
using stiff::Vec3;
using test::holds;

namespace {
struct Vessel {
  std::unique_ptr<stiff::World> world = std::make_unique<stiff::World>();
  std::unique_ptr<stiff::Water> water = std::make_unique<stiff::Water>();
  Vessel(Vec3 size, float cell) {
    world->open(size); water->open(size, cell);
    const float r = 6.371e6f;
    world->gravity.add({0, -r, 0}, 9.81f * r * r);
    Stuff ice; ice.density = 917; ice.heatCapacity = 2100; ice.conductivity = 2.2f; ice.melting = 273.15f; ice.meltingHeat = 3.34e5f;
    water->ice = world->addStuff(ice);
    water->airTouch = 0; water->radiates = false;
  }
  void run(double seconds, float pace) { for (int i = 0; i < seconds * 60; i++) water->step(*world, 1 / 60.f, pace), world->inner.step(*world, pace / 60.f), world->step(1 / 60.f); }
  double liquid(int k) const { return water->wholes(k) * water->volumeOfDrop() * water->liquid[k].density; }
  double solid(int stuff) const { double m = 0; for (int i = 0; i < world->bodies; i++) if (world->body[i].alive && world->body[i].stuff == stuff) m += world->volumeOf(i) * world->stuff[stuff].density; return m; }
  template <class F> double mean(int k, F&& of) const { double s = 0, n = 0; for (int i = 0; i < water->count; i++) if (water->drop[i].what == k) s += of(water->drop[i]) * water->drop[i].share, n += water->drop[i].share; return n > 0 ? s / n : 0; }
  double height(int k) const { return mean(k, [](const auto& d) { return d.x.y; }); }
  double warmth(int k) const { return mean(k, [](const auto& d) { return d.temperature; }); }
};
Stuff liquidOf(float density, float heat, float leads, float melting, float meltingHeat, float solid, float solidHeat) {
  Stuff s; s.density = solid; s.heatCapacity = solidHeat; s.conductivity = leads; s.melting = melting; s.meltingHeat = meltingHeat; s.liquid = density; s.liquidHeat = heat;
  s.boils = 3134; s.steams = 6e6f; s.runs = 1e-6f;
  return s;
}
Stuff iron() { Stuff s = liquidOf(7000, 820, 75, 1811, 2.47e5f, 7800, 460); s.young = 2e11f; s.friction = 0.4f; s.swells = 1.3e-4f; return s; }
Stuff wax() { Stuff s = liquidOf(994, 2500, 0.25f, 320, 1.9e5f, 1060, 2200); s.swells = 1.1e-3f; s.runs = 1e-5f; s.pulls = 0.02f; return s; }
}  // namespace

TEST(oil_and_water, "oil poured under water comes to the top, both keep their mass and lie in clean layers") {
  Vessel v({0.5f, 0.5f, 0.3f}, 0.025f);
  Stuff s = liquidOf(930, 2000, 0.17f, 256, 1.5e5f, 940, 2000);
  s.runs = 6e-5f; s.pulls = 0.025f;
  const int k = v.water->liquidOf(*v.world, v.world->addStuff(s));
  v.water->fill({0, 0, 0}, {0.5f, 0.12f, 0.3f}, 293, k);
  v.water->fill({0, 0.12f, 0}, {0.5f, 0.24f, 0.3f}, 293);
  const double oil = v.liquid(k), water = v.liquid(0), top = (oil / 930 + water / 1000) / 0.15;
  v.run(12, 1);
  test::near("oil, kg", v.liquid(k), oil, 1e-3);
  test::near("water, kg", v.liquid(0), water, 1e-3);
  test::near("middle of the oil, m", v.height(k), top - oil / 930 / 0.15 / 2, 0.05);
  test::near("middle of the water, m", v.height(0), water / 1000 / 0.15 / 2, 0.08);
}

TEST(iron_melts, "iron on a white-hot plate melts and, when the plate is cold, sets again: no gram is lost") {
  Vessel v({0.5f, 0.4f, 0.4f}, 0.025f);
  const int f = v.world->addStuff(iron());
  v.world->addBox(f, {0.25f, 0.1105f, 0.2f}, {0.05f, 0.05f, 0.05f}, {});
  v.world->body[0].temperature = 1800;
  Stuff s; s.density = 2600; s.heatCapacity = 800; s.conductivity = 30;
  const int plate = v.world->addBox(v.world->addStuff(s), {0.25f, 0.03f, 0.2f}, {0.2f, 0.03f, 0.15f}, {}, true);
  v.world->body[plate].temperature = 2600;
  const double was = v.solid(f);
  v.run(8, 10);
  const int k = v.water->liquidOf(*v.world, f);
  holds("has melted, kg", v.liquid(k) > 0.3 * was, v.liquid(k));
  test::near("solid and liquid, kg", v.liquid(k) + v.solid(f), was, 0.01);
  v.world->body[plate].temperature = 400;
  const double melt = v.liquid(k);
  v.run(5, 10);
  holds("has set, kg", v.liquid(k) < 0.7 * melt, melt - v.liquid(k));
  test::near("solid and liquid, kg", v.liquid(k) + v.solid(f), was, 0.01);
}

TEST(iron_quenched, "liquid iron poured into water sets as shot, and its heat is found in the water and steam") {
  Vessel v({0.5f, 0.5f, 0.3f}, 0.025f);
  const int f = v.world->addStuff(iron()), k = v.water->liquidOf(*v.world, f);
  v.water->fill({0, 0, 0}, {0.5f, 0.2f, 0.3f}, 293);
  v.water->fill({0.2f, 0.35f, 0.12f}, {0.3f, 0.4f, 0.2f}, 1900, k);
  const double was = v.liquid(k), water = v.liquid(0);
  v.run(20, 4);
  double solid = 0, warmth = 0;
  for (int i = 0; i < v.world->bodies; i++) if (v.world->body[i].alive && v.world->body[i].stuff == f) { const double m = v.world->volumeOf(i) * 7800; solid += m; warmth += m * v.world->body[i].temperature; }
  for (int i = 0; i < v.water->count; i++) { const auto& d = v.water->drop[i]; if (d.what == k) { const double m = d.share * v.water->volumeOfDrop() * 7000; solid += m; warmth += m * d.temperature; } }  // a crust thinner than a cell stays drops
  test::near("solid iron, kg", solid, was, 0.01);
  warmth /= solid;
  const double boiled = v.water->boiled * v.water->volumeOfDrop() * 1000;
  test::near("heat got by water, J", v.liquid(0) * 4186 * (v.warmth(0) - 293) + boiled * (4186 * 80 + 2.26e6), was * (820 * 89 + 2.47e5 + 460 * (1811 - warmth)), 0.05);
  test::near("water left, kg", v.liquid(0), water - boiled, 1e-3);
}

TEST(lava_lamp, "wax over a hot plate rises, cools, sinks, and goes on so") {
  Vessel v({0.15f, 0.5f, 0.15f}, 0.0125f);
  v.water->airTouch = 10;
  const int k = v.water->liquidOf(*v.world, v.world->addStuff(wax()));
  Stuff s; s.density = 7800; s.heatCapacity = 460; s.conductivity = 50;
  const int plate = v.world->addBox(v.world->addStuff(s), {0.075f, 0.00625f, 0.075f}, {0.05f, 0.00625f, 0.05f}, {}, true);
  v.water->fill({0, 0, 0}, {0.15f, 0.075f, 0.15f}, 337, k);
  v.water->fill({0, 0.075f, 0}, {0.15f, 0.4f, 0.15f}, 328);
  const double was = v.liquid(k);
  int up = 0, down = 0;
  double crowd = 0, fastest = 0;
  for (int t = 0; t < 90; t++) {
    v.world->body[plate].temperature = 373;
    v.run(1, 2);
    if (t < 60) continue;
    for (int i = 0; i < v.water->count; i++) {
      const auto& d = v.water->drop[i];
      crowd = std::max(crowd, double(v.water->crowdAt(d.x))); fastest = std::max(fastest, double(length(d.v)));
      if (d.what == k) up += d.v.y > 0.008f, down += d.v.y < -0.008f;
    }
  }
  holds("after a minute wax still rises, drops", up > 1000, up);
  holds("and sinks", down > 1000, down);
  test::near("wax, kg", v.liquid(k), was, 1e-3);
  holds("no more drops in a cell than fit", crowd < 1.6, crowd);
  holds("and none is thrown, m/s", fastest < 0.3, fastest);
}

TEST(cold_steel, "water poured on steel of -170 degrees sets where it fell, and all its heat is in the steel") {
  Vessel v({0.6f, 0.5f, 0.45f}, 0.025f);
  Stuff s; s.density = 7800; s.young = 2e11f; s.heatCapacity = 460; s.conductivity = 50;
  const int b = v.world->addBox(v.world->addStuff(s), {0.3f, 0.05f, 0.22f}, {0.12f, 0.05f, 0.12f}, {}, true);
  v.world->body[b].temperature = 103;
  const double steel = 7800 * v.world->volumeOf(b) * 460;
  v.water->fill({0.25f, 0.15f, 0.17f}, {0.35f, 0.2f, 0.27f}, 288);
  const double was = v.liquid(0);
  v.run(20, 10);
  double set = 0, given = 0, ice = 0, high = 0;
  for (int i = 0; i < v.water->count; i++) {
    const auto& d = v.water->drop[i];
    const double m = d.share * v.water->volumeOfDrop() * 1000;
    given += m * ((288 - d.temperature) * (d.temperature < 273.1 ? 2100 : 4186) + (d.temperature < 273.1 ? 14.85 * (4186 - 2100) : 0) - d.hidden);
    if (d.hidden <= -3.33e5) set += m, high = std::max(high, double(d.x.y));
  }
  for (int i = 0; i < v.world->bodies; i++) if (v.world->body[i].alive && v.world->body[i].stuff == v.water->ice) {
    const auto& o = v.world->body[i];
    const double m = v.world->volumeOf(i) * 917;
    ice += m; given += m * (14.85 * 4186 + 3.34e5 + 2100 * (o.lump >= 0 ? -v.world->frozen.chill(o.lump) : 273.15 - o.temperature));
  }
  test::near("ice and water, kg", ice + v.liquid(0), was, 2e-3);
  holds("has set, kg", ice + set > 0.1 * was, ice + set);
  test::near("heat given by water, J", given, steel * (v.world->body[b].temperature - 103), 0.05);
}

// Spirit on a steel plate in a vessel open at the top, with air, glass and a ball above.
struct Still : Vessel {
  std::unique_ptr<stiff::Air> air = std::make_unique<stiff::Air>();
  std::unique_ptr<stiff::Film> film = std::make_unique<stiff::Film>();
  std::unique_ptr<stiff::Dew> dew = std::make_unique<stiff::Dew>();
  std::unique_ptr<stiff::Fire> fire = std::make_unique<stiff::Fire>();
  int spirit, plate, ball;
  float pace;
  double was;
  Still(float warmth, float pace_) : Vessel({0.5f, 0.6f, 0.3f}, 0.025f), pace(pace_) {
    water->airTouch = 10;
    air->open(world->size); film->reach = world->size; film->open(*air); fire->close();
    Stuff s = liquidOf(789, 2440, 0.17f, 159, 1.08e5f, 900, 2000);
    s.boils = 351.4f; s.steams = 8.4e5f; s.pulls = 0.022f; s.molar = 0.046f; s.clear = 1; s.flares = 2.68e7f; s.ignites = 636; s.soots = 0.008f;
    spirit = water->liquidOf(*world, world->addStuff(s));
    Stuff m; m.density = 7800; m.young = 2e11f; m.heatCapacity = 460; m.conductivity = 50;
    const int steel = world->addStuff(m);
    plate = world->addBox(steel, {0.25f, 0.0125f, 0.15f}, {0.25f, 0.0125f, 0.15f}, {}, true);
    ball = world->addBall(steel, {0.25f, 0.35f, 0.15f}, 0.06f, {});
    world->hold(ball);
    world->body[plate].temperature = warmth;
    water->fill({0, 0.025f, 0}, {0.5f, 0.05f, 0.3f}, warmth, spirit);
    was = liquid(spirit);
  }
  void step() {
    water->step(*world, 1 / 60.f, pace); world->inner.step(*world, pace / 60.f);
    air->step(*world, *water, 1 / 60.f, pace, fire->alive(*world), [&](float h) { fire->step(*world, *water, *air, h, pace); });
    film->step(*air, *water, 1 / 60.f, pace); dew->step(*world, *water, *air, 1 / 60.f, pace); world->step(1 / 60.f);
  }
  void go(double seconds) { for (int q = 0; q < seconds * 60; q++) step(); }
  double hottest() const { double t = 0; for (int e = 0; e < air->cells(); e++) t = std::max(t, double(air->q[e][stiff::Air::Heat])); return t; }
  // Air lives by ordinary time, heat of solids and liquids may run faster, so a gram of vapour stands for `pace` grams.
  double all() const { return liquid(spirit) + (air->wetness(spirit) + air->away[spirit] + fire->burnt) * pace + film->kg(spirit) + dew->kgOf(*world, spirit); }
};

TEST(distilled, "spirit boils off a hot plate, settles on glass and on a cold ball, and none is lost") {
  Still v(340, 10);
  v.world->body[v.ball].temperature = 250;
  double hottest = 0;
  for (int q = 0; q < 30 * 60; q++) {
    v.world->body[v.plate].temperature = 370;
    v.step();
    if (q % 60 == 0) hottest = std::max(hottest, v.hottest());
  }
  holds("boiled off, kg", v.liquid(v.spirit) < 0.3 * v.was, v.was - v.liquid(v.spirit));
  holds("on the glass, kg", v.film->kg(v.spirit) > 0.05, v.film->kg(v.spirit));
  holds("on the ball, g", v.dew->kgOf(*v.world, v.spirit) > 1e-3, v.dew->kgOf(*v.world, v.spirit) * 1000);
  holds("gone over the brim, kg", v.air->away[v.spirit] > 0, v.air->away[v.spirit] * v.pace);
  test::near("in all, kg", v.all(), v.was, 0.03);
  holds("hottest air over a plate of 370, K", hottest < 376, hottest);
}

TEST(flares, "vapour of spirit takes fire from a burner and keeps itself burning; what is told is only heat, ignition and soot") {
  Still v(293, 1);
  v.go(3);
  holds("without fire nothing burns, kg", v.fire->burnt == 0, v.fire->burnt);
  v.fire->torch.on = true; v.fire->torch.at = {0.25f, 0.12f, 0.15f};
  v.go(2);
  v.fire->torch.on = false;
  v.go(4);
  const double before = v.fire->burnt;
  v.go(6);
  // Koseki 1989 and others: 15-30 g from a square metre each second for pools of this size; in a vessel hot air comes back to the pool
  const double flux = (v.fire->burnt - before) / 6 / 0.15 * 1000, hottest = v.hottest();
  holds("burns by itself, g from a square metre in a second", flux > 10 && flux < 40, flux);
  holds("hottest cell, K", hottest > 1000 && hottest < 2300, hottest);
  test::near("liquid, vapour, dew, what has burnt and gone, kg", v.all(), v.was, 0.01);
}

TEST(whole, "wax that has set stays the same drops: it keeps its shape, sinks as one body, and melts back") {
  Vessel v({0.2f, 0.4f, 0.2f}, 0.0125f);
  auto& w = *v.water;
  w.whole = true; w.glass = false; w.airTouch = 0;
  Stuff s = wax(); s.pulls = 0.045f;
  const int k = w.liquidOf(*v.world, v.world->addStuff(s));
  w.fill({0, 0, 0}, {0.2f, 0.2f, 0.2f}, 310);
  w.fill({0.06f, 0.2f, 0.07f}, {0.15f, 0.25f, 0.12f}, 319, k);
  w.fill({0, 0.25f, 0}, {0.2f, 0.32f, 0.2f}, 310);
  for (int i = 0; i < w.count; i++) if (w.drop[i].what == k) w.drop[i].hidden = -w.liquid[k].melt;
  const double was = v.liquid(k);
  v.run(0.5, 1);
  int one = 0, set = 0;
  for (int i = 0; i < w.count; i++) if (w.drop[i].what == k) one = w.drop[i].piece, set++;
  struct Mark { Vec3 rest, x; };
  auto marks = [&] { std::vector<Mark> m; for (int i = 0; i < w.count; i++) if (w.drop[i].piece == one) m.push_back({w.drop[i].rest, w.drop[i].x}); return m; };
  const double high = v.height(k);
  v.run(4, 1);
  double worst = 0;
  const auto m = marks();
  for (std::size_t a = 0; a < m.size(); a += 7) for (std::size_t b = a + 3; b < m.size(); b += 11) worst = std::max(worst, std::abs(double(length(m[a].x - m[b].x) - length(m[a].rest - m[b].rest))));
  holds("one piece of drops", one > 0 && int(m.size()) == set, double(m.size()));
  holds("distances in it have changed by, mm", worst < 0.05, worst * 1000);
  holds("it has sunk by, m", high - v.height(k) > 0.1, high - v.height(k));
  test::near("wax, kg", v.liquid(k), was, 1e-4);
  holds("no lumps or balls were made of it", v.world->bodies == 0, v.world->bodies);
  for (int i = 0; i < w.count; i++) if (!w.drop[i].what) w.drop[i].temperature = 370;
  v.run(30, 20);
  int left = 0;
  for (int i = 0; i < w.count; i++) left += w.drop[i].piece > 0;
  holds("in hot water it melts, drops still solid", left < int(m.size()) / 20, left);
  holds("and rises, m", v.height(k) > 0.2, v.height(k));
}
