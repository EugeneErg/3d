// Кто с кем рядом. О силах и веществе не знает.
#pragma once
#include <unordered_map>
#include "turn.h"
struct Box { V lo{1e30, 1e30, 1e30}, hi{-1e30, -1e30, -1e30};
  void take(V p) { for (int k = 0; k < 3; k++) at(lo, k) = std::min(at(lo, k), at(p, k)), at(hi, k) = std::max(at(hi, k), at(p, k)); }
  void widen(D r) { lo = lo - V{r, r, r}; hi += V{r, r, r}; }
  D wide() const { V d = hi - lo; return std::max({d.x, d.y, d.z}); }
};
inline bool overlap(const Box& a, const Box& b) { for (int k = 0; k < 3; k++) if (at(a.lo, k) > at(b.hi, k) || at(b.lo, k) > at(a.hi, k)) return false; return true; }
using Pair = std::array<int, 2>;
// who – кого сравнивать. Мелких раскладываем по клеткам, крупных сверяем со всеми. Порядок пар не зависит от случая.
inline std::vector<Pair> neighbours(const std::vector<Box>& box, const std::vector<int>& who) {
  std::vector<Pair> pairs; if (who.empty()) return pairs;
  std::vector<D> wide; for (int i : who) wide.push_back(box[i].wide()); std::nth_element(wide.begin(), wide.begin() + wide.size() / 2, wide.end()); const D cell = 2 * wide[wide.size() / 2];
  std::vector<int> small, big; for (int i : who) (box[i].wide() > cell ? big : small).push_back(i);
  auto of = [&](D v) { return (long long)std::floor(v / cell) + (1 << 19); }; auto key = [](long long x, long long y, long long z) { return x << 40 | y << 20 | z; };
  std::unordered_map<long long, std::vector<int>> grid; for (int i : small) grid[key(of(box[i].lo.x), of(box[i].lo.y), of(box[i].lo.z))].push_back(i);
  auto add = [&](int i, int j) { if (overlap(box[i], box[j])) pairs.push_back({std::min(i, j), std::max(i, j)}); };
  for (int i : small) for (int x = -1; x < 2; x++) for (int y = -1; y < 2; y++) for (int z = -1; z < 2; z++) {
    auto c = grid.find(key(of(box[i].lo.x) + x, of(box[i].lo.y) + y, of(box[i].lo.z) + z)); if (c != grid.end()) for (int j : c->second) if (j > i) add(i, j);
  }
  for (size_t a = 0; a < big.size(); a++) { for (int j : small) add(big[a], j); for (size_t b = a + 1; b < big.size(); b++) add(big[a], big[b]); }
  std::sort(pairs.begin(), pairs.end()); return pairs;
}
