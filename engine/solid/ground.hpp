// Кто есть на дворе и где он стоит: тела закона, обломки, шары и стены. Здесь только хранят и отвечают на вопросы; решают – yard, foresee и rubble.
#pragma once
#include "../../core/include/stiff/world.hpp"
#include "crumb.hpp"
#include "solid.hpp"
#include "touch.hpp"
namespace law {
inline Vec3 narrow(V v) { return {v.x, v.y, v.z}; }
inline M3 wide(const stiff::Mat3& r) { M3 m; for (int u = 0; u < 3; u++) for (int w = 0; w < 3; w++) m.a[u][w] = r(u, w); return m; }

struct Ground {
  static constexpr int most_ = 72, stones_ = 400, blocks = Small::blocks_most;  // тел закона; обломков в один блок; блоков в теле
  struct Motion { V velocity, spin; };             // целиком, в осях мира
  // Тело закона. from – от какого оно бруска: куски одного бросают вместе.
  struct Thing {
    Small body; int stuff, from, id; bool alive = false, fresh = false;  // id – тело мира, пока ведёт мир; fresh – только что появилось, рисунку пора взглянуть
    Place place; V start;                         // место наших осей, когда тело отдали миру, и место того тела тогда
    Vec3 half; unsigned dice; bool raw;           // из какого бруска; ещё ни разу не ударен: можно нарезать заново
    bool lively; D owed, stride;                  // ещё дрожит после удара; сколько не додрожало, с; самый длинный шаг, который удаётся
  };
  struct Shot { Ball ball; int stuff, id; V spin; bool alive = false; };  // шар, который сам не мнётся; ball – пока его ведёт закон, id – пока мир
  struct Wall { V at, normal; D elastic, slides; };  // неподвижна и не ломается, но пружинит; elastic – E/(1 – ν²), Па
  struct Stone { Crumb crumb; Polyhedron shape; V middle; int stuff, from, id; bool alive = false; M3 turn; };  // форма и середина – в осях своего бруска; turn – как те были повёрнуты, когда обломок отдали миру
  stiff::World& world;
  Thing thing[most_]; int things = 0;
  Stone stone[stones_]; int stones = 0;
  static constexpr int shots_ = 40; Shot shot[shots_]; int shots = 0;
  Wall wall[8]; int walls = 0;
  Matter matter[stiff::World::maxStuff]; int dust_[stiff::World::maxStuff];  // вещество мира и его песок
  explicit Ground(stiff::World& w) : world(w) {}

  Place where(const Thing& t) const {
    if (t.id < 0) return t.place;
    const stiff::Body& b = world.body[t.id]; const M3 r = wide(b.q.matrix());
    return {r * t.place.turn, wide(b.x) + r * (t.place.at - t.start)};
  }
  static D volume(const Body& b) { D v = 0; for (int i = 0; i < b.blocks; i++) v += b.block[i].volume; return v; }
};
}
