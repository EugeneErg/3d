// Кто рядом: точки по клеткам вдвое крупнее шага. Найдёт всех, кто не дальше клетки, и нескольких лишних – расстояние проверяет тот, кто спросил.
#pragma once
#include "folk.hpp"
namespace law {
template <int Most> class Nearby {
 public:
  void clear(D step) { wide = 2 * step; for (int& h : head) h = -1; }
  void add(int r, V at) { int& h = head[key(cell(at.x), cell(at.y), cell(at.z))]; next[r] = h; h = r; }
  template <class Do> void each(V at, Do&& act) const {
    const int x = cell(at.x), y = cell(at.y), z = cell(at.z);
    for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) for (int k = -1; k < 2; k++) for (int r = head[key(x + i, y + j, z + k)]; r >= 0; r = next[r]) act(r);
  }

 private:
  static constexpr int heads = 65536; int head[heads], next[Most]; D wide = 1;
  static unsigned key(int x, int y, int z) { return (unsigned(x) * 73856093u ^ unsigned(y) * 19349663u ^ unsigned(z) * 83492791u) % heads; }
  int cell(D x) const { return int(x / wide + 1000); }
};
}
