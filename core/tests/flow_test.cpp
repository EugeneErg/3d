// The new core of liquids: each law against a case whose answer is known.
#define FLOW_PARCELS 240000
#include "harness.hpp"
#include "flow/fluid.hpp"

using namespace flow;

namespace {
Substance water() { Substance s; s.tension = 0; return s; }
Substance still(double density, double viscosity, double tension) { Substance s; s.liquid = s.solid = float(density); s.viscosity = float(viscosity); s.tension = float(tension); return s; }
struct Tank {
  std::unique_ptr<Fluid> f = std::make_unique<Fluid>();
  Tank(Vec3 size, float cell) { f->open(size, cell); f->tension.air = 0; f->heat.touch = 0; f->tension.wets = -1; }
  double fastest() const { double v = 0; for (int i = 0; i < f->matter.count; i++) v = std::max(v, double(length(f->matter.parcel[i].v))); return v; }
  double crowd() const { double c = 0; f->grid.cells([&](int e, const int*) { c = std::max(c, double(f->fields.full[e])); }); return c; }
};
}  // namespace

TEST(flow_still, "flow: water in a vessel stands still, and its pressure is that of the depth") {
  Tank t({0.3f, 0.4f, 0.3f}, 0.025f);
  t.f->fill({0, 0, 0}, {0.3f, 0.3f, 0.3f}, t.f->know(water()), 293);
  const double was = t.f->energy();
  t.f->run(5);
  test::holds("fastest parcel after five seconds, m/s", t.fastest() < 0.02, t.fastest());
  test::near("pressure at the bottom, Pa", t.f->pressure.p[t.f->grid.at(6, 0, 6)], 1000 * 9.81 * (0.3 - 0.0125), 0.03);
  test::near("height of the middle, by energy, J", t.f->energy(), was, 0.02);
  test::holds("fullest cell", t.crowd() < 1.1, t.crowd());
}

TEST(flow_calm, "flow: water under air, with tension and in glass that it wets, comes to rest and stays so") {
  Tank t({0.15f, 0.3f, 0.15f}, 0.0125f);
  Substance s = still(1000, 6e-4, 0.0435);
  t.f->tension.air = 0.0285f;
  t.f->tension.wets = t.f->know(s);
  t.f->fill({0, 0, 0}, {0.15f, 0.2f, 0.15f}, 0, 293);
  t.f->run(12);
  double all = 0;
  for (int i = 0; i < t.f->matter.count; i++) all += dot(t.f->matter.parcel[i].v, t.f->matter.parcel[i].v);
  test::holds("fastest parcel, m/s", t.fastest() < 0.015, t.fastest());
  test::holds("on the whole, m/s", std::sqrt(all / t.f->matter.count) < 0.0015, std::sqrt(all / t.f->matter.count));
}

TEST(flow_wave, "flow: a standing wave swings with the period of the theory of small waves") {
  const float L = 0.8f, H = 0.2f;
  Tank t({L, 0.4f, 0.05f}, 0.0125f);
  const int k = t.f->know(water());
  t.f->fill({0, 0, 0}, {L, 0.4f, 0.05f}, k, 293, {}, [&](Vec3 x) { return x.y < H + 0.02 * std::cos(3.14159 * x.x / L); });
  auto lean = [&] { double s = 0; for (int i = 0; i < t.f->matter.count; i++) s += t.f->matter.parcel[i].x.x - L / 2; return s; };
  double last = lean(), crossed[3];
  const double high = std::abs(last);
  int n = 0;
  double top = 0;
  for (int q = 1; q < 600 && n < 3; q++) { t.f->run(1 / 120.f); const double now = lean(); if (now * last < 0) crossed[n++] = (q - 1 + last / (last - now)) / 120; if (n == 2) top = std::max(top, std::abs(now)); last = now; }
  const double w = std::sqrt(9.81 * 3.14159 / L * std::tanh(3.14159 * H / L));
  test::near("period, s", n == 3 ? crossed[2] - crossed[0] : 0, 2 * 3.14159 / w, 0.05);
  test::holds("what is left of the swing after one period", top / high > 0.75, top / high);
}

TEST(flow_shear, "flow: layers that slide over each other slow down as viscosity says, and nothing else does") {
  // u_x = sin(pi z / D) between walls that hold the liquid dies as exp(- nu (pi / D)^2 t); no weight, full vessel
  Tank t({0.2f, 0.2f, 0.2f}, 0.0125f);
  t.f->gravity = {};
  const double nu = 1e-3;
  t.f->fill({0, 0, 0}, {0.2f, 0.2f, 0.2f}, t.f->know(still(1000, 1000 * nu, 0)), 293);
  // a rigid turn has no shear and must not slow down away from the walls; checked by the drag alone
  auto& f = *t.f;
  f.fields.gather(f.grid, f.matter);
  f.grid.sides(0, [&](int e, const int* c) { f.fields.speed[0][e] = c[0] == 0 || c[0] == f.grid.n[0] ? 0.f : std::sin(3.14159 * (c[2] + 0.5) / f.grid.n[2]) * std::sin(3.14159 * (c[1] + 0.5) / f.grid.n[1]); });
  const int mid = f.grid.at(8, 8, 8);
  const double before = f.fields.speed[0][mid];
  f.cover.lay(f.grid, f.matter, f.rigid);
  for (int q = 0; q < 50; q++) f.viscosity.drag(f.grid, f.fields, f.cover, 0.01f);
  test::near("speed left in the middle after half a second", f.fields.speed[0][mid] / before, std::exp(-nu * 2 * std::pow(3.14159 / 0.2, 2) * 0.5), 0.05);
  f.fields.gather(f.grid, f.matter);
  auto spin = [&](int a, float x, float z) { return a == 0 ? z - 0.1f : a == 2 ? 0.1f - x : 0.f; };
  for (int a = 0; a < 3; a++) f.grid.sides(a, [&](int e, const int* c) { f.fields.speed[a][e] = c[a] == 0 || c[a] == f.grid.n[a] ? 0.f : spin(a, (c[0] + (a == 0 ? 0 : 0.5f)) * f.grid.h, (c[2] + (a == 2 ? 0 : 0.5f)) * f.grid.h); });
  const int off = f.grid.at(8, 8, 10);
  const double turning = f.fields.speed[0][off];
  f.viscosity.drag(f.grid, f.fields, f.cover, 0.05f);
  test::near("a rigid turn inside is not braked, m/s", f.fields.speed[0][off], turning, 0.01);
}

TEST(flow_drop, "flow: a drop of oil in water is round, presses by 2 s / R and swings as Lamb found") {
  const double s = 0.045, R = 0.03, omega = std::sqrt(24 * s / ((3 * 1000 + 2 * 1000) * R * R * R));
  double off[2];
  for (int fine = 0; fine < 2; fine++) {
  const float h = fine ? 0.004f : 0.006f;
  Tank t({0.12f, 0.12f, 0.12f}, h);
  t.f->gravity = {};
  const int o = t.f->know(still(1000, 1e-3, s)), w = t.f->know(still(1000, 1e-3, 0));
  t.f->tension.wets = w;
  auto in = [&](Vec3 x, double a) { x = x - Vec3{0.06f, 0.06f, 0.06f}; return x.x * x.x / (a * a) + (x.y * x.y + x.z * x.z) * a < R * R; };
  t.f->fill({0, 0, 0}, {0.12f, 0.12f, 0.12f}, o, 293, {}, [&](Vec3 x) { return in(x, 1.12); });
  t.f->fill({0, 0, 0}, {0.12f, 0.12f, 0.12f}, w, 293, {}, [&](Vec3 x) { return !in(x, 1.12); });
  auto stretch = [&] { double a = 0, b = 0; for (int i = 0; i < t.f->matter.count; i++) { const auto& p = t.f->matter.parcel[i]; if (p.what != o) continue; const Vec3 d = p.x - Vec3{0.06f, 0.06f, 0.06f}; a += d.x * d.x; b += (d.y * d.y + d.z * d.z) / 2; } return a / b - 1; };
  double last = stretch(), crossed[2];
  int n = 0;
  for (int q = 1; q < 400 && n < 2; q++) { t.f->run(1 / 60.f); const double now = stretch(); if (now * last < 0) crossed[n++] = (q - 1 + last / (last - now)) / 60; last = now; }
  off[fine] = (n == 2 ? crossed[1] - crossed[0] : 0) / (3.14159 / omega) - 1;
  if (fine) break;
  t.f->run(6);
  const int m = t.f->grid.at(10, 10, 10), out = t.f->grid.at(1, 1, 1);
  test::near("pressure inside over outside, Pa", t.f->pressure.p[m] - t.f->pressure.p[out], 2 * s / R, 0.1);
  test::holds("fastest parcel, m/s", t.fastest() < 0.02, t.fastest());
  }
  test::holds("period, share above theory, five cells to a radius", std::abs(off[0]) < 0.35, off[0]);
  test::holds("the same, seven and a half cells", std::abs(off[1]) < 0.7 * std::abs(off[0]), off[1]);
}

TEST(flow_rise, "flow: a thick light drop rises in a thick liquid as Hadamard and Rybczynski found") {
  const double mu = 2, R = 0.02;
  Tank t({0.16f, 0.24f, 0.16f}, 0.008f);
  const int o = t.f->know(still(900, mu, 0)), w = t.f->know(still(1000, mu, 0));
  auto in = [&](Vec3 x) { x = x - Vec3{0.08f, 0.06f, 0.08f}; return dot(x, x) < R * R; };
  t.f->fill({0, 0, 0}, {0.16f, 0.2f, 0.16f}, o, 293, {}, in);
  t.f->fill({0, 0, 0}, {0.16f, 0.2f, 0.16f}, w, 293, {}, [&](Vec3 x) { return !in(x); });
  auto high = [&] { double a = 0, b = 0; for (int i = 0; i < t.f->matter.count; i++) if (t.f->matter.parcel[i].what == o) a += t.f->matter.parcel[i].x.y, b++; return a / b; };
  t.f->run(1);
  const double from = high();
  t.f->run(3);
  // in endless liquid 2/3 (d rho) g R^2 / mu (mu + mu') / (2 mu + 3 mu'); in a round vessel four times as wide as the drop, L = 1/4, and
  // with equal viscosities it is slowed to 1 / (1 - 0.7017 * 5/2 L + ...) of that, 0.58 (Haberman and Sayre 1958); ours is square
  const double free = 2.0 / 3 * 100 * 9.81 * R * R / mu * 2 / 5;
  test::near("speed, m/s", (high() - from) / 3, free * 0.578, 0.1);
}

TEST(flow_heat, "flow: heat spreads as Fourier says, a melt sets as Neumann found, and none is lost") {
  Tank t({0.05f, 0.2f, 0.05f}, 0.005f);
  t.f->gravity = {};
  Substance s = still(1000, 1, 0);
  s.sets = 320; s.melts = 320.5f; s.latent = 1.9e5f; s.heatLiquid = s.heatSolid = 2500; s.leads = 0.25f;
  t.f->fill({0, 0, 0}, {0.05f, 0.2f, 0.05f}, t.f->know(s), 321);
  t.f->heat.plate = {{-1, -1, -1}, {1, 1, 1}, 290, true};
  t.f->pace = 600;
  auto all = [&] { double e = 0; for (int i = 0; i < t.f->matter.count; i++) e += double(t.f->matter.parcel[i].mass) * t.f->matter.parcel[i].heat; return e; };
  const double was = all();
  const double time = 7200;
  t.f->run(float(time / 600));
  double solid = 0;
  for (int i = 0; i < t.f->matter.count; i++) solid += t.f->matter.of(t.f->matter.parcel[i]).solidShare(t.f->matter.parcel[i].heat);
  // x exp(x^2) erf(x) = St / sqrt(pi), front 2 x sqrt(a t)
  const double st = 2500 * 30 / (1.9e5 + 1250), a = 0.25 / (1000 * 2500.0);
  double x = 0, top = 2;
  for (int k = 0; k < 40; k++) { const double mid = (x + top) / 2; (mid * std::exp(mid * mid) * std::erf(mid) < st / std::sqrt(3.14159) ? x : top) = mid; }
  test::near("thickness of what has set, m", solid * 0.2 / t.f->matter.count, 2 * x * std::sqrt(a * time), 0.1);
  test::near("heat given to the plate, J", all() - was, t.f->heat.given, 0.02);
}

TEST(flow_solid, "flow: what has set keeps its shape, falls as a body and sinks") {
  Tank t({0.2f, 0.4f, 0.2f}, 0.0125f);
  Substance s = still(1000, 1e-2, 0);
  s.solid = 1060; s.sets = 320; s.melts = 325; s.latent = 1.9e5f;
  const int k = t.f->know(s), w = t.f->know(water());
  t.f->fill({0.06f, 0.25f, 0.07f}, {0.15f, 0.3f, 0.12f}, k, 300);
  t.f->run(0.01f);
  const auto& m = t.f->matter;
  const int all = m.count;
  std::vector<Vec3> first;
  for (int i = 0; i < all; i++) first.push_back(m.parcel[i].x);
  t.f->run(0.1f);
  double v = 0;
  for (int i = 0; i < all; i++) v += m.parcel[i].v.y / all;
  test::near("falls with, m/s", v, -9.81 * 0.11, 0.02);
  test::holds("pieces", t.f->rigid.pieces == 1, t.f->rigid.pieces);
  t.f->fill({0, 0, 0}, {0.2f, 0.12f, 0.2f}, w, 300);
  t.f->run(3);
  double worst = 0, y = 0;
  for (int a = 0; a < all; a += 5) for (int b = a + 3; b < all; b += 7) worst = std::max(worst, std::abs(double(length(m.parcel[a].x - m.parcel[b].x) - length(first[a] - first[b]))));
  for (int i = 0; i < all; i++) y += m.parcel[i].x.y / all;
  test::holds("distances in it have changed by, mm", worst < 0.05, worst * 1000);
  test::holds("lies on the bottom, its middle at, m", y < 0.04, y);
}

namespace {
Substance hard(double density) { Substance s = still(density, 1, 0); s.solid = float(density); s.sets = 2000; s.melts = 2001; return s; }
}  // namespace

TEST(flow_touch, "flow: a block slides as Coulomb says, a ball gives back its share of a blow, a pile stands") {
  {
    Tank t({0.6f, 0.2f, 0.2f}, 0.0125f);
    Substance s = hard(2000); s.friction = 0.3f;
    t.f->gravity = {9.81f * 0.5f, -9.81f * 0.866f, 0};
    t.f->box({0.05f, 0, 0.05f}, {0.15f, 0.05f, 0.15f}, t.f->know(s), 293);
    t.f->run(0.4f);
    test::near("down a slope of 30 degrees, m/s", t.f->rigid.piece[0].v.x, 9.81 * (0.5 - 0.3 * 0.866) * 0.4, 0.05);
    test::holds("it does not turn, 1/s", length(t.f->rigid.piece[0].w) < 0.1, length(t.f->rigid.piece[0].w));
  }
  {
    Tank t({0.3f, 0.6f, 0.3f}, 0.0125f);
    Substance s = hard(2000); s.bounce = 0.7f;
    const Vec3 c = {0.15f, 0.4f, 0.15f};
    t.f->ball(c, 0.04f, t.f->know(s), 293);
    double down = 0, up = 0;
    for (int q = 0; q < 200 && !(up > 0 && t.f->rigid.piece[0].v.y < 0); q++) { t.f->run(1 / 200.f); const double v = t.f->rigid.piece[0].v.y; down = std::min(down, v); if (v > 0) up = std::max(up, v); }
    test::near("speed at the floor, m/s", -down, std::sqrt(2 * 9.81 * 0.36), 0.04);
    test::near("speed back over it", -up / down, 0.7, 0.05);
  }
  {
    Tank t({0.3f, 0.4f, 0.3f}, 0.0125f);
    const int k = t.f->know(hard(2000));
    for (int i = 0; i < 5; i++) t.f->box({0.1f, 0.05f * i, 0.1f}, {0.2f, 0.05f * (i + 1), 0.2f}, k, 293);
    t.f->run(5);
    double off = 0, v = 0;
    for (int i = 0; i < 5; i++) { const Piece& p = t.f->rigid.piece[i]; off = std::max(off, double(length(p.now - Vec3{0.15f, 0.05f * i + 0.025f, 0.15f}))); v = std::max(v, double(length(p.v))); }
    test::holds("five blocks after five seconds, off by, mm", off < 0.005, off * 1000);
    test::holds("and move with, m/s", v < 0.01, v);
  }
}

TEST(flow_float, "flow: what is lighter than water floats as deep as Archimedes says") {
  for (const double density : {400.0, 917.0}) {
    Tank t({0.2f, 0.25f, 0.2f}, 0.0125f);
    const int k = t.f->know(hard(density)), w = t.f->know(water());
    const Vec3 c = {0.1f, 0.12f, 0.1f};
    t.f->ball(c, 0.05f, k, 293);
    t.f->fill({0, 0, 0}, {0.2f, 0.125f, 0.2f}, w, 293, {}, [&](Vec3 x) { return dot(x - c, x - c) > 0.0025f; });
    double wet = 0;
    for (int i = 0; i < t.f->matter.count; i++) if (t.f->matter.parcel[i].what == w) wet += t.f->matter.parcel[i].mass / 1000;
    t.f->run(3);
    double mid = 0;
    for (int q = 0; q < 100; q++) { t.f->run(0.02f); mid += t.f->rigid.piece[0].now.y / 100; }
    // a cap of depth d has pi d^2 (R - d / 3); water stands where its own volume and that of the wet cap put it
    double d = 0, top = 0.1;
    const double all = 4.0 / 3 * 3.14159 * std::pow(0.05, 3), need = all * density / 1000;
    for (int q = 0; q < 40; q++) { const double m = (d + top) / 2; (3.14159 * m * m * (0.05 - m / 3) < need ? d : top) = m; }
    test::near("depth of its lowest place, of a cell", (( wet + need) / 0.04 - (mid - 0.05)) / 0.0125, d / 0.0125, 0.08);
  }
}

TEST(flow_stokes, "flow: a heavy ball sinks in a thick liquid as Stokes and Haberman found") {
  Tank t({0.16f, 0.24f, 0.16f}, 0.008f);
  const double mu = 2, R = 0.02;
  const int k = t.f->know(hard(1300)), w = t.f->know(still(1000, mu, 0));
  const Vec3 c = {0.08f, 0.16f, 0.08f};
  auto in = [&](Vec3 x) { return dot(x - c, x - c) < R * R; };
  t.f->ball(c, float(R), k, 293);
  double mass = 0;
  for (int i = 0; i < t.f->matter.count; i++) mass += t.f->matter.parcel[i].mass;
  t.f->fill({0, 0, 0}, {0.16f, 0.2f, 0.16f}, w, 293, {}, [&](Vec3 x) { return !in(x); });
  t.f->run(0.5f);
  const double from = t.f->rigid.piece[0].now.y;
  t.f->run(0.6f);
  const double free = mass / 1300 * 300 * 9.81 / (6 * 3.14159 * mu * R);
  test::near("speed, m/s", (from - t.f->rigid.piece[0].now.y) / 0.6, free * 0.505, 0.2);
}

TEST(flow_glow, "flow: a hot block cools by its glow as Stefan and Boltzmann say") {
  Tank t({0.3f, 0.8f, 0.3f}, 0.0125f);  // high over the floor, which gives back what it gets
  t.f->gravity = {};
  t.f->heat.touch = 1e-4f;
  Substance s = hard(7800); s.heatSolid = 460; s.leads = 5000; s.gives = 0.8f;
  t.f->box({0.1f, 0.6f, 0.1f}, {0.2f, 0.7f, 0.2f}, t.f->know(s), 1200);
  auto warm = [&] { double a = 0; for (int i = 0; i < t.f->matter.count; i++) a += t.f->matter.warmth(t.f->matter.parcel[i]); return a / t.f->matter.count; };
  t.f->pace = 10;
  t.f->run(20);
  // m c dT/dt = - e s A (T^4 - T0^4); the room gives and takes nine tenths
  double T = 1200;
  for (int k = 0; k < 20000; k++) T -= 0.01 * 0.8 * 0.9 * 5.67e-8 * 0.06 * (std::pow(T, 4) - std::pow(293, 4)) / (7.8 * 460);
  test::near("K after 200 s", warm(), T, 0.02);
}

TEST(flow_boil, "flow: water on a hot plate boils off as much as the heat that comes, and no kilogram and no joule is lost") {
  Tank t({0.2f, 0.25f, 0.2f}, 0.0125f);
  t.f->heat.touch = 10; t.f->heat.glass = 1e6f;  // glass that lets no heat out
  t.f->tension.air = 0.02f;
  Substance p = hard(7800); p.heatLiquid = p.heatSolid = 460; p.leads = 50; p.gives = 0;
  Substance s = water(); s.boils = 373.15f; s.tension = 0.04f; s.viscosity = 2.8e-4f; s.gives = 0;
  const int w = t.f->know(s), k = t.f->know(p);
  t.f->tension.wets = w; t.f->gas.on = true; t.f->gas.humid = w;
  t.f->box({0, 0, 0}, {0.2f, 0.025f, 0.2f}, k, 383, {}, true);
  t.f->wire(0, 2000, 500);
  t.f->fill({0, 0.025f, 0}, {0.2f, 0.1f, 0.2f}, w, 373);
  auto look = [&](double& water, double& heat) {
    water = heat = 0;
    for (int i = 0; i < t.f->matter.count; i++) { const Parcel& q = t.f->matter.parcel[i]; heat += double(q.mass) * q.heat; if (q.what == w) water += q.mass; }
  };
  t.f->run(2);
  double m0, e0, m1, e1;
  look(m0, e0);
  double air = t.f->gas.gone[w];
  auto over = [&] { double v = 0; for (int e = 0; e < t.f->grid.all; e++) v += t.f->gas.kg[w][e] + t.f->gas.mist[w][e] + t.f->boil.dew[w][e]; return v; };
  const double v0 = over(), given = t.f->heat.given;
  t.f->run(6);
  look(m1, e1);
  const double off = m0 - m1, each = s.heatAt(373.15f);
  test::near("water gone against vapour come, kg", over() - v0 + t.f->gas.gone[w] - air, off, 0.02);
  test::near("heater, J, against latent and what stayed", off * (s.steams + each) + e1 - e0, t.f->heat.given - given, 0.06);
}

TEST(flow_air, "flow: warm air goes up as fast as a plume does, and heat is neither made nor lost on its way") {
  Tank t({0.4f, 0.5f, 0.4f}, 0.0125f);
  t.f->gas.on = true; t.f->heat.touch = 0;
  t.f->know(water());
  t.f->step(0.01f);
  auto& g = t.f->gas;
  auto all = [&] { double j = 0; for (int e = 0; e < t.f->grid.all; e++) j += g.joule[e]; return j; };
  const double before = all() + g.lost;
  auto run = [&](real s) { while (s > real(1e-6)) { const real dt = min(s, t.f->longest()); t.f->step(dt); g.warm(t.f->grid, {0.2f, 0.05f, 0.2f}, 0.03f, 100 * dt); s -= dt; } };  // 100 W
  run(3);
  test::near("heat in the air and over the brim, J", all() + g.lost - before, 300, 0.02);
  // on the axis w = 4.7 B^(1/3) z^(-1/3), B = g Q / (rho cp T) (Rouse, Yih and Humphreys 1952)
  const double B = 9.81 * 100 / (1.2 * 1005 * 293), theory = 4.7 * std::cbrt(B / 0.25);
  // the plume sways, so its axis is where it is on the mean
  static double sum[32][32]; for (auto& r : sum) for (double& x : r) x = 0;
  int n = 0;
  for (; n < 150; n++) { run(0.03f); for (int i = 0; i < 32; i++) for (int k = 0; k < 32; k++) sum[i][k] += g.speed[1][t.f->grid.at(i, 24, k)]; }
  double up = 0;
  for (auto& r : sum) for (double x : r) up = std::max(up, x / n);
  // known to be a third too fast: whirls smaller than a cell do not mix air in (docs/physics-gaps.md)
  test::near("speed on the axis 25 cm over the fire, m/s", up, theory, 0.4);
}

// Numbers of pine, its coal, ash and gas, as in web/src/domain/flow.ts.
struct Pine { int wood, coal, ash, gas; };
static Pine pine(Fluid& f, bool burns) {
  Pine n;
  Substance g; g.liquid = 1100; g.solid = 1150; g.viscosity = 0.05f; g.tension = 0.015f; g.heatLiquid = 2000; g.heatSolid = 1800; g.leads = 0.15f; g.sets = 250; g.melts = 260; g.latent = 1e5f; g.boils = 430; g.steams = 4e5f; g.molar = 0.06f; g.burns = burns ? 1.17e7f : 0.f; g.fires = 640; g.soots = 0.015f;
  Substance a = hard(600); a.heatSolid = 900; a.leads = 0.1f; a.kin = 3;
  Substance c = hard(145); c.heatSolid = 1300; c.leads = 0.2f; c.gives = 0.95f; c.kin = 3; c.into = 1; c.dust = 0.02f; if (burns) c.glows = 3.28e7f, c.bites = 53, c.stirs = 9000;
  Substance w = hard(520); w.heatSolid = 1700; w.leads = 0.14f; w.kin = 3; w.into = 2; w.gas = 0; w.left = 0.196f; w.breaks = 7e7f; w.needs = 15150; w.takes = 5.5e5f;  // with the 12 % of water in it: 0.12 x 2.6 MJ to drive it out
  n.gas = f.know(g); n.ash = f.know(a); n.coal = f.know(c); n.wood = f.know(w);
  return n;
}
TEST(flow_wood, "flow: pine in a furnace chars as deep as the building code has it") {
  Tank t({0.05f, 0.12f, 0.05f}, 0.005f);
  t.f->gas.on = true; t.f->pace = 20; t.f->heat.touch = 10; t.f->heat.glass = 1e6f;
  const Pine n = pine(*t.f, false);
  Substance p = hard(7800); p.heatLiquid = p.heatSolid = 460; p.leads = 50; p.gives = 1;
  const int s = t.f->know(p);
  t.f->box({0, 0, 0}, {0.05f, 0.04f, 0.05f}, n.wood, 293, {}, true);
  t.f->box({0, 0.05f, 0}, {0.05f, 0.06f, 0.04f}, s, 293, {}, true);  // near, so that little of its glow goes by, with a way out for the gas
  auto deep = [&] { double kg = 0; for (int i = 0; i < t.f->matter.count; i++) { const Parcel& q = t.f->matter.parcel[i]; if (q.what == n.wood) kg += q.mass * (1 - q.part); } return 0.04 - kg / 520 / 0.0025; };
  double clock = 0;  // the furnace of ISO 834 grows hot by the logarithm of time
  auto hold = [&](double s_) { for (double u = 0; u < s_ / 20;) { const real dt = t.f->longest(); t.f->step(dt); u += dt; clock += dt * 20; const float now = float(293 + 345 * std::log10(8 * clock / 60 + 1)); for (int i = 0; i < t.f->matter.count; i++) if (t.f->matter.parcel[i].what == s) t.f->matter.parcel[i].heat = t.f->matter.substance[s].heatAt(now); } };
  hold(1200);
  test::near("charred in 20 minutes, mm", deep() * 1000, 13, 0.2);  // 0.65 mm a minute (EN 1995-1-2)
}
