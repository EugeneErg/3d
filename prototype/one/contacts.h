// Касания всех форм: найти, продолжить прошлые. Сама сила касания – в Touch.
#pragma once
#include <functional>
#include "neighbours.h"
#include "shape.h"
#include "touch.h"
// Числа схемы, не вещества.
// Насколько касание вправе быть жёстче, чем шаг может разглядеть: столкновение короче шага всё равно выйдет одним толчком, а искать его в тысячи раз дольше. Лежащее само уходит на g·dt²/SHARP – микроны. При мелком шаге, как в ударе, работает настоящая жёсткость вещества.
constexpr D SHARP = 30;
constexpr D CRUST = 10;   // во сколько раз касание части твёрже самой части
constexpr D SINKS = 1e-4; // нагруженное стопкой проседает не глубже этой доли своего размера
constexpr D EASES = 0.2;  // с: за столько расходится захват, который никто не выжимал. Сразу – он выстрелил бы, как пружина
class Contacts {
 public:
  std::vector<Touch> all;
  std::function<bool(int, int)> joined = [](int, int) { return false; }; // эту пару ещё держит вещество
  void find(const std::vector<Unknown>& u, const std::vector<Shape>& shapes, D dt, V fall) {
    place(u, shapes, dt, fall); std::vector<Touch> was; was.swap(all); std::unordered_map<long long, std::vector<int>> old; for (int k = 0; k < (int)was.size(); k++) old[key(from[k])].push_back(k); from.clear();
    for (Pair p : neighbours(box, who)) {
      auto &a = shapes[p[0]], &b = shapes[p[1]]; Meeting m; if ((a.held(u) && b.held(u)) || (a.round > 0 && b.round > 0) || joined(p[0], p[1]) || !meet(a, hull[p[0]], b, hull[p[1]], u, reach[p[0]] + reach[p[1]], m)) continue;
      auto& mine = old[key(p)]; D held = 0; for (int k : mine) held += was[k].press / mine.size();
      const D small = std::min(a.size, b.size), many = (D)m.spots.size(), real = 1 / (yields(a) + yields(b)) * small / many;
      const D firm = a.who.stiff && b.who.stiff ? std::min(real, std::max(SHARP * std::max(a.mass(u), b.mass(u)) / (dt * dt * many), held / (SINKS * small))) : real;
      size_t begin = all.size(); D spare = 0; int fresh = 0; std::vector<const Touch*> bore;
      for (auto& s : m.spots) {
        Touch t; t.one = a.hold(u, s.one); t.two = b.hold(u, s.two); t.out = m.out; t.firm = firm; t.bears = std::min(dents(a), dents(b)) * small * small / many; t.rubs = std::min(a.m->rubs, b.m->rubs); // пара разных веществ: берём меньшее, долг – таблица измеренных пар
        int best = -1; D least = 0.1 * small; for (int k : mine) if (!taken(was[k])) { D d = len(was[k].one.spot(u) - s.one); if (d < least) least = d, best = k; }
        if (best >= 0) { Touch& w = was[best]; bore.push_back(&w); t.slid = (w.slid - m.out * dot(w.slid, m.out)) * (w.firm / firm); t.most = w.most; w.taken = true; } else bore.push_back(nullptr), fresh++;
        all.push_back(t); from.push_back(p);
      }
      // Опоры сменились, а сила между телами – нет: что держали пропавшие, делят новые, но не больше, чем сами вдавлены.
      for (int k : mine) if (!taken(was[k])) spare += was[k].press; for (size_t k = 0; k < bore.size(); k++) { Touch& t = all[begin + k]; D deep = -dot(m.spots[k].one - m.spots[k].two, m.out); const Touch* w = bore[k];
        // Прошлую вмятину продолжаем вместе с её силой. Захват прибавляется, только если его дала новая форма, а не недосчитанный шаг: иначе тело по капле тонуло бы.
        if (deep > 0) t.owed = (w ? w->owed + w->press * (1 / w->firm - 1 / firm) + std::max(0., deep - w->owed - w->deep) : std::max(0., deep - spare / fresh / firm)) * std::max(0., 1 - dt / EASES); }
    }
  }
 private:
  std::vector<Pair> from; std::vector<Hull> hull; std::vector<Box> box; std::vector<D> reach; std::vector<int> who; // чьё касание; где чья форма; на сколько она успеет сдвинуться за шаг
  static long long key(Pair p) { return (long long)p[0] << 32 | p[1]; }
  static bool taken(const Touch& t) { return t.taken; }
  // Мнётся местом касания только жёсткая форма из металла. Часть течёт сама, камень крошится сам: второй раз эту работу не берём.
  static D dents(const Shape& s) { return s.who.stiff && s.m->flows() ? s.m->dents : NEVER; }
  // Податливость, 1/Па. Жёсткая форма мнётся у касания сама (Hertz). Часть уже гнётся сеткой: её касание должно быть твёрже её самой, иначе у тела вырастает мягкая корка.
  static D yields(const Shape& s) { D k = (1 - s.m->poisson() * s.m->poisson()) / s.m->young(); return s.who.stiff ? k : k / CRUST; }
  void place(const std::vector<Unknown>& u, const std::vector<Shape>& shapes, D dt, V fall) {
    size_t n = shapes.size(); hull.assign(n, {}); box.assign(n, {}); reach.assign(n, 0); who.clear();
    for (size_t i = 0; i < n; i++) {
      auto& s = shapes[i]; if (!s.alive) continue; who.push_back((int)i); hull[i] = s.placed(u); for (V c : hull[i].corners) box[i].take(c); if (s.round > 0) box[i].take(u[s.who.who[0]].at), box[i].widen(s.round);
      D half = box[i].wide() / 2, fast = 0; for (int k = 0; k < s.who.many; k++) { auto& q = u[s.who.who[k]]; fast = std::max(fast, len(q.speed) + len(q.spin) * half + len(fall) * dt); } reach[i] = fast * dt + 1e-3 * s.size; box[i].widen(reach[i]);
    }
  }
};
