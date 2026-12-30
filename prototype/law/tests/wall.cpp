// Брусок 24 см бросают торцом в стену из стекла: отскок, касание, смятие, куски. Стена бесконечно твёрдая – для сравнения.
// Железо медленно: время касания тонкого стержня – два пробега волны, 2L/c, плюс податливость стены.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "../yard.hpp"
#include "../stuffs.hpp"
namespace law { D power(D x, D y) { return std::pow(x, y); } }
using namespace law;
int main(int argc, char** argv) {
  const D tilt = argc > 1 ? atof(argv[1]) : 0;
  static stiff::World world; static Yard yard(world);
  const Matter row[4] = {iron, lead, brisk(rubber), granite}; const char* names[4] = {"железо", "свинец", "резина", "гранит"};
  for (int m = 0; m < 4; m++) for (D speed : {2.f, 5.f, 10.f, 20.f}) for (int hard = 0; hard < 2; hard++) {
    world.open({2, 1, 1});
    stiff::Stuff s; s.density = row[m].density; s.friction = row[m].rubs; s.bounce = .3f; world.addStuff(s); s.bounce = .1f; s.rolling = .3f; world.addStuff(s);
    yard.clear(); yard.wall[yard.walls++] = {{0, 0, 0}, {1, 0, 0}, hard ? 1e20f : 7e10f / (1 - .22f * .22f), .4f};
    yard.add(row[m], 0, 1, {.12f, .04f, .04f}, {{-.12f, .04f, 0}, .022f, .035f}, 77123, 0);
    Place p; const D c = std::cos(tilt * .0174533f), z = std::sin(tilt * .0174533f); p.turn.a[0][0] = c; p.turn.a[0][1] = -z; p.turn.a[1][0] = z; p.turn.a[1][1] = c; p.at = {.4f, .5f, .5f};
    yard.put(0, p, {-speed, 0, 0});
    int steps = 1 << 30; while (yard.clock < .1 && !yard.blows) yard.go(.1, steps);
    int n = 0; for (double end = 1; yard.clock < end;) { int one_ = 1; yard.go(end, one_); if (yard.busy) n++, end = 1; else if (end == 1) end = yard.clock + 2e-3; }
    double mass = 0, way = 0; for (int i = 0; i < world.bodies; i++) if (world.body[i].alive) mass += 1 / world.body[i].inverseMass, way += world.body[i].v.x / world.body[i].inverseMass;
    printf("%s %2.0f м/с, стена %s: ударов %d, шагов %4d, %6.3f мс, отскок %5.2f м/с (%.2f), частей %2d, лишней %+.1f %%\n", names[m], speed, hard ? "твёрдая" : "стекло ", yard.blows, n, yard.told * 1e3, way / mass, way / mass / speed, yard.parts(0), yard.extra * 100);
  }
}
