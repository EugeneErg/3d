// Один шаг мира: форма, в которой инерция и все связи уравновешены. Что это за связи, не знает.
// Каждый круг: сила и жёсткость на месте (Newton), затем общий сдвиг сопряжёнными направлениями (Hestenes и Stiefel, 1952). Местный спуск, вершина за вершиной, передаёт толчок за круг лишь соседу: камню его не хватает.
// Порядок обхода не важен: раскраска, которую ломает каждая трещина, не нужна.
#pragma once
#include "link.h"
struct Effort { int looks = 0, rounds = 0; D left = 0; };                         // сколько раз смотрели, сколько кругов, какая доля силы осталась
struct Solved { D m[6][6]; int n; };
inline Solved factor(const Block& b, int n) { // разложение Холецкого
  Solved s; s.n = n; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { s.m[i][j] = b.gg.a[i][j]; s.m[i + 3][j + 3] = b.ss.a[i][j]; s.m[j + 3][i] = b.gs.a[i][j]; }
  for (int j = 0; j < n; j++) {
    for (int k = 0; k < j; k++) s.m[j][j] -= s.m[j][k] * s.m[j][k];
    s.m[j][j] = std::sqrt(std::max(s.m[j][j], 1e-30));
    for (int i = j + 1; i < n; i++) { for (int k = 0; k < j; k++) s.m[i][j] -= s.m[i][k] * s.m[j][k]; s.m[i][j] /= s.m[j][j]; }
  }
  return s;
}
inline Six solve(const Solved& s, Six r) {
  D x[6] = {r.go.x, r.go.y, r.go.z, r.spin.x, r.spin.y, r.spin.z};
  for (int i = 0; i < s.n; i++) { for (int k = 0; k < i; k++) x[i] -= s.m[i][k] * x[k]; x[i] /= s.m[i][i]; }
  for (int i = s.n - 1; i >= 0; i--) { for (int k = i + 1; k < s.n; k++) x[i] -= s.m[k][i] * x[k]; x[i] /= s.m[i][i]; }
  return {{x[0], x[1], x[2]}, s.n > 3 ? V{x[3], x[4], x[5]} : V{}};
}
constexpr int LOOSENS = 4; // при мелком шаге предел трения берём с прошлого: он отстаёт на микросекунды
// Тело из точек целиком. Соседи держат точку в тысячи раз крепче, чем её же вес, и поправка «каждая точка сама» не замечает, что тело падает. Поэтому к ней прибавляем общую: сдвиг и поворот всего тела. При мелком шаге не нужно: там вес точки сравним с тем, как её держат.
class Flocks {
  struct Whole { D mass = 0; V mid; M light; Six sum; }; std::vector<Whole> all;  // light – обратный момент инерции
 public:
  void gather(const std::vector<Unknown>& u, D heavy) {
    all.clear(); auto each = [&](auto act) { for (auto& k : u) if (k.flock >= 0 && !k.held) act(k, all[k.flock]); }; int most = -1; for (auto& k : u) most = std::max(most, k.flock); all.resize(most + 1); std::vector<M> spread(most + 1);
    each([](const Unknown& k, Whole& w) { w.mass += k.mass; w.mid += k.at * k.mass; }); for (auto& w : all) if (w.mass > 0) w.mid = w.mid * (1 / w.mass);
    each([&](const Unknown& k, Whole& w) { V r = k.at - w.mid; spread[k.flock] = spread[k.flock] + one(dot(r, r) * k.mass) + outer(r, r * -k.mass); }); for (size_t i = 0; i < all.size(); i++) if (all[i].mass > 0) all[i].light = scaled(inverse(spread[i]), 1 / heavy), all[i].mass *= heavy;
  }
  void add(const std::vector<Unknown>& u, const std::vector<Six>& r, std::vector<Six>& z) {
    for (auto& w : all) w.sum = {}; for (size_t i = 0; i < u.size(); i++) if (u[i].flock >= 0 && !u[i].held) { auto& w = all[u[i].flock]; w.sum.go += r[i].go; w.sum.spin += cross(u[i].at - w.mid, r[i].go); }
    for (auto& w : all) if (w.mass > 0) w.sum = {w.sum.go * (1 / w.mass), mul(w.light, w.sum.spin)}; for (size_t i = 0; i < u.size(); i++) if (u[i].flock >= 0 && !u[i].held) { auto& w = all[u[i].flock]; z[i].go += w.sum.go + cross(w.sum.spin, u[i].at - w.mid); }
  }
};
class Settler {
  Flocks flocks;
 public:
  std::vector<Six> even, last;                                                    // силы упругого и касаний в найденной форме
  // close – какую долю сил разрешено оставить неуравновешенной.
  Effort settle(std::vector<Unknown>& u, const std::vector<Link*>& links, const Clock& c, D close, int looks = 60, int most = 1000) {
    size_t n = u.size(); const D heavy = c.heavy(), LAST = c.late(); Effort done; std::vector<Six> r(n), z(n), p(n), q, q4, go(n); std::vector<Block> b, b4; std::vector<Solved> own(n); std::vector<M> about(n);
    auto late = [&](const Link* l) { return l->last || !c.fine; };
    auto sum = [&](auto& x, auto& y) { D s = 0; for (size_t i = 0; i < n; i++) s += dot(x[i], y[i]); return s; };
    bool fresh = false; int loosened = 0;
    for (;; done.looks++) {
      even.assign(n, {}); last.assign(n, {}); b.assign(n, {}); b4.assign(n, {}); for (Link* l : links) l->look(u), l->force(late(l) ? last : even), l->block(late(l) ? b4 : b);
      D whole = 0, rz = 0; for (Link* l : links) whole += l->energy(); // у растянутого силы на узле гасят друг друга: мерим и против запаса
      for (size_t i = 0; i < n; i++) {
        auto& k = u[i]; r[i] = z[i] = {}; if (k.held) continue; about[i] = k.stiff ? k.about() : M{}; Six pull = even[i] + last[i] * LAST, inert{(k.aim - k.at) * (k.mass * heavy), k.stiff ? mul(about[i], turnOf(k.aimTurn * back(k.turn))) * heavy : V{}};
        b[i].gg = b[i].gg + scaled(b4[i].gg, LAST) + one(k.mass * heavy); b[i].gs = b[i].gs + scaled(b4[i].gs, LAST); b[i].ss = b[i].ss + scaled(b4[i].ss, LAST) + scaled(about[i], heavy); own[i] = factor(b[i], k.stiff ? 6 : 3);
        r[i] = pull + inert; if (!k.stiff) r[i].spin = pull.spin = {}; z[i] = solve(own[i], r[i]); Six moves{(k.aim - k.was - k.speed * c.dt) * (k.mass * heavy), {}}; // мерим против сил, а не против хода: у летящего быстро он заслонил бы трение
        whole += dot(solve(own[i], pull), pull) + dot(solve(own[i], moves), moves);
      }
      if (!c.fine) flocks.gather(u, heavy), flocks.add(u, r, z); rz = sum(r, z);
      done.left = whole > 0 ? std::sqrt(rz / whole) : 0; if (done.looks == 0 && rz > 0 && c.fine) done.left = std::max(done.left, close); // тихий разрыв в нагруженном теле мал против запаса: хоть раз двинуться надо
      if (done.looks == looks || (done.left < close && !fresh && loosened == (c.fine ? 0 : LOOSENS))) return done;
      if (done.left < close) { if (fresh) return done; for (Link* l : links) l->loosen(); loosened++; fresh = true; continue; } fresh = false; // предел трения меняем, только когда низшая точка с прежним найдена: иначе опора и трение гоняют друг друга без конца
      D first = rz, stop = std::max(first * std::min(0.01, 100 * done.left * done.left * 0.01), close * close * whole / 4); std::fill(go.begin(), go.end(), Six{}); p = z; std::vector<Six> pull0 = r;
      for (int k = 0; k < most && rz > stop; k++, done.rounds++) {
        q.assign(n, {}); q4.assign(n, {}); for (Link* l : links) l->resist(p, late(l) ? q4 : q);
        for (size_t i = 0; i < n; i++) if (u[i].held) q[i] = {}; else { q[i] = q[i] + q4[i] * LAST; q[i].go += p[i].go * (u[i].mass * heavy); if (u[i].stiff) q[i].spin += mul(about[i], p[i].spin) * heavy; else q[i].spin = {}; }
        D a = rz / sum(p, q); for (size_t i = 0; i < n; i++) if (!u[i].held) go[i] = go[i] + p[i] * a, r[i] = r[i] + q[i] * -a, z[i] = solve(own[i], r[i]);
        if (!c.fine) flocks.add(u, r, z); D next = sum(r, z); for (size_t i = 0; i < n; i++) p[i] = z[i] + p[i] * (next / rz); rz = next;
      }
      // Касание то есть, то нет, поэтому полный сдвиг может проскочить: идём по нему, пока силы ещё толкают вперёд.
      std::vector<Unknown> from = u; auto walk = [&](D a) {
        for (size_t i = 0; i < n; i++) if (!u[i].held) { u[i].at = from[i].at + go[i].go * a; if (u[i].stiff) u[i].turn = unit(turnBy(go[i].spin * a) * from[i].turn); }
        even.assign(n, {}); last.assign(n, {}); for (Link* l : links) l->look(u), l->force(late(l) ? last : even); D s = 0;
        for (size_t i = 0; i < n; i++) if (!u[i].held) { auto& k = u[i]; Six f = even[i] + last[i] * LAST; f.go += (k.aim - k.at) * (k.mass * heavy); if (k.stiff) f.spin += mul(about[i], turnOf(k.aimTurn * back(k.turn))) * heavy; else f.spin = {}; s += dot(f, go[i]); } return s;
      };
      D full = 0; for (size_t i = 0; i < n; i++) full += dot(go[i], pull0[i]); D lo = 0, hi = 1, flo = full, fhi = walk(1);
      if (fhi < -0.1 * full) for (int k = 0; k < 20; k++) { D a = lo + (hi - lo) * std::clamp(flo / (flo - fhi), 0.1, 0.9), f = walk(a); if (std::fabs(f) < 0.1 * full) break; if (f > 0) lo = a, flo = f; else hi = a, fhi = f; }
    }
  }
};
