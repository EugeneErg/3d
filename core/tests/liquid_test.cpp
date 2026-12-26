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
  void run(double seconds, float pace) { for (int i = 0; i < seconds * 60; i++) water->step(*world, 1 / 60.f, pace), world->step(1 / 60.f); }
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

TEST(distilled, "spirit boils off a hot plate, settles on glass and on a cold ball, and none is lost") {
  Vessel v({0.5f, 0.6f, 0.3f}, 0.025f);
  auto& w = *v.water;
  w.airTouch = 10;
  auto air = std::make_unique<stiff::Air>();
  auto film = std::make_unique<stiff::Film>();
  auto dew = std::make_unique<stiff::Dew>();
  air->open(v.world->size); film->reach = v.world->size; film->open(*air);
  Stuff s = liquidOf(789, 2440, 0.17f, 159, 1.08e5f, 900, 2000);
  s.boils = 351.4f; s.steams = 8.4e5f; s.pulls = 0.022f; s.molar = 0.046f; s.clear = 1;
  const int k = w.liquidOf(*v.world, v.world->addStuff(s));
  Stuff m; m.density = 7800; m.young = 2e11f; m.heatCapacity = 460; m.conductivity = 50;
  const int steel = v.world->addStuff(m), plate = v.world->addBox(steel, {0.25f, 0.0125f, 0.15f}, {0.25f, 0.0125f, 0.15f}, {}, true), ball = v.world->addBall(steel, {0.25f, 0.35f, 0.15f}, 0.06f, {});
  v.world->hold(ball);
  v.world->body[ball].temperature = 250;
  w.fill({0, 0.025f, 0}, {0.5f, 0.05f, 0.3f}, 340, k);
  const double was = v.liquid(k);
  double hottest = 0;
  for (int q = 0; q < 30 * 60; q++) {
    v.world->body[plate].temperature = 370;
    w.step(*v.world, 1 / 60.f, 10); air->step(*v.world, w, 1 / 60.f, 10); film->step(*air, w, 1 / 60.f, 10); dew->step(*v.world, w, *air, 1 / 60.f, 10); v.world->step(1 / 60.f);
    if (q % 60 == 0) for (int e = 0; e < air->cells(); e++) hottest = std::max(hottest, double(air->q[e][stiff::Air::Heat]));
  }
  holds("boiled off, kg", v.liquid(k) < 0.3 * was, was - v.liquid(k));
  holds("on the glass, kg", film->kg(k) > 0.05, film->kg(k));
  holds("on the ball, g", dew->kgOf(*v.world, k) > 1e-3, dew->kgOf(*v.world, k) * 1000);
  test::near("in all, kg", v.liquid(k) + air->wetness(k) * 10 + film->kg(k) + dew->kgOf(*v.world, k), was, 0.03);
  // the plate has 370; heat lost in carrying is given back to all warm air alike, and that may put a cell a few degrees above it
  holds("hottest air, K", hottest < 382, hottest);
}
