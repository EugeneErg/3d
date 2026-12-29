// Касания порвавшегося: раздробленное и осколки толкают друг друга и целое (связка конечных и отдельных элементов, Munjiza, 2004, по памяти). О трещинах и опытах не знает.
#pragma once
#include <unordered_map>
#include "matter.h"
struct Grain { V at, speed, rest; D round, mass; int many = 0; }; // середина части, её скорость, место в покое, радиус шара того же объёма, масса, скольких касается
class Touch {
 public:
  std::vector<std::array<int, 2>> pairs;
  // Кого с кем проверять: частей много, а рядом единицы. slack – на сколько они могут сблизиться до следующего поиска. joined – пару ещё держит граница.
  void seek(const std::vector<Grain>& all, const std::vector<int>& bare, D slack, const std::function<bool(int, int)>& joined) {
    pairs.clear(); D wide = 0; for (int i : bare) wide = std::max(wide, all[i].round); wide = 2 * wide + slack; std::unordered_map<long long, std::vector<int>> cell; auto of = [&](D v) { return (long long)std::floor(v / wide) + (1 << 19); }; auto key = [&](long long x, long long y, long long z) { return x << 40 | y << 20 | z; };
    for (int i : bare) cell[key(of(all[i].at.x), of(all[i].at.y), of(all[i].at.z))].push_back(i);
    for (int i : bare) for (int x = -1; x < 2; x++) for (int y = -1; y < 2; y++) for (int z = -1; z < 2; z++) { auto c = cell.find(key(of(all[i].at.x) + x, of(all[i].at.y) + y, of(all[i].at.z) + z)); if (c == cell.end()) continue; for (int j : c->second) if (j > i && len(all[i].at - all[j].at) < all[i].round + all[j].round + slack && !joined(i, j)) pairs.push_back({i, j}); }
  }
};
// Сила на первого. Ближе, чем шары одного объёма, нельзя; кто и в покое лежал ближе – не ближе, чем лежал. Сильнее твёрдости не нажать: зерно крошится дальше.
// Трение останавливает, но назад не гонит: за шаг оно гасит не больше доли скольжения, приходящейся на одно касание.
inline V shoves(const Matter& m, const Grain& a, const Grain& b, D dt) {
  V d = a.at - b.at; D l = len(d), r = a.round * b.round / (a.round + b.round) * 2, near = std::min(a.round + b.round, len(a.rest - b.rest)), deep = near - l; if (deep <= 0 || l == 0) return {};
  V n = d * (1 / l), slip = a.speed - b.speed; slip = slip - n * dot(slip, n); D push = std::min(m.young * r * deep, m.dents * M_PI * r * r), v = len(slip); V f = n * push; if (v > 0) f += slip * -std::min(m.rubs * push / v, a.mass * b.mass / (a.mass + b.mass) / dt / std::max(a.many, b.many)); return f;
}
