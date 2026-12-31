// Разрез бруска на неровные блоки: мельче там, куда ударят. Размер – точность счёта, о веществе не знает.
#pragma once
#include "block.hpp"
namespace law {
// Напряжение под точкой удара меняется на расстоянии порядка самого расстояния, поэтому и блок растёт вместе с ним.
struct Grain {
  Vec3 hit; stiff::real least = 0.016f, most = 0.016f;  // м
  Vec3 across;                                           // мельчить не у точки, а у всей плоскости через неё (срез): её нормаль, единица; ноль – у точки
  static constexpr stiff::real grows = 0.45f;            // м размера на метр расстояния. Точность
  stiff::real far(Vec3 x) const { const Vec3 d = x - hit; return dot(across, across) > 0 ? stiff::abs(dot(d, across)) : length(d); }
  stiff::real at(Vec3 x) const { return stiff::min(most, stiff::max(least, grows * far(x))); }
};
class Cells {
 public:
  static constexpr int most = 420, rounds = 3;  // rounds – сколько раз подвинуть зерно в середину своего блока (Lloyd): ровные блоки дрожат медленнее
  int count = 0; Vec3 seed[most];
  // Вдоль волокон блок длиннее. В веществе, которое по одной оси жёстче в k раз, напряжение устроено как в обычном, если сжать эту ось в k^¼ раз (Suo, 1990, по памяти): в том пространстве блоки и круглые.
  Vec3 along[families]; stiff::real squeezed[families] = {};  // куда и какую долю квадрата длины убрать: 1 – k^–½
  Vec3 seen(Vec3 d) const { Vec3 r = d; for (int f = 0; f < families; f++) r = r - along[f] * (squeezed[f] * dot(d, along[f])); return r; }
  stiff::real waist = 0;  // на какую долю концы бруска (по y) шире середины: так точат образцы на растяжение
  void scatter(Vec3 half, const Grain& grain, unsigned dice) {
    count = 0;
    auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return stiff::real(dice & 0xffffff) / 16777216; };
    for (int missed = 0; missed < 20000 && count < most;) {
      Vec3 s;
      for (int a = 0; a < 3; a++) s[a] = (chance() * 2 - 1) * half[a];
      const stiff::real h = grain.at(s);
      bool good = true;
      for (int a = 0; a < 3 && good; a++) good = stiff::abs(s[a]) < half[a] - h * 0.3f;
      for (int o = 0; o < count && good; o++) { const Vec3 d = seed[o] - s; const stiff::real apart = (h + grain.at(seed[o])) / 2; good = dot(d, seen(d)) > apart * apart; }
      if (good) seed[count++] = s, missed = 0; else missed++;
    }
    static Vec3 middle[most];
    for (int r = 0; r < rounds; r++) {
      for (int k = 0; k < count; k++) { stiff::Moments m; m.add(cell(k, half)); middle[k] = m.centre(); }
      for (int k = 0; k < count; k++) seed[k] = middle[k];
    }
  }
  // Камни: чей каждый блок, 0 – основы. Случайный блок – середина камня, к нему все свободные не дальше половины поперечника; пока не наберётся доля объёма.
  void strew(stiff::real share, stiff::real size, Vec3 half, unsigned dice, int* stone) const {
    static stiff::real big[most]; stiff::real all = 0, laid = 0;
    for (int k = 0; k < count; k++) { stone[k] = 0; if (share > 0) { stiff::Moments m; m.add(cell(k, half)); all += big[k] = m.volume; } }
    for (int n = 1; laid < share * all;) {
      dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; const int c = int(dice % unsigned(count));
      if (stone[c]) continue;
      for (int k = 0; k < count; k++) if (!stone[k] && (k == c || length(seed[k] - seed[c]) < size / 2)) stone[k] = n, laid += big[k];
      n++;
    }
  }
  Polyhedron cell(int k, Vec3 half) const {
    Polyhedron p = Polyhedron::box({half.x * (1 + waist), half.y, half.z * (1 + waist)});
    if (waist > 0) for (int a = 0; a < 3; a += 2) for (int side = -1; side < 2; side += 2) {
      Vec3 n{}; n[a] = stiff::real(side); n.y = (seed[k].y > 0 ? -1 : 1) * waist * half[a] / half.y; const stiff::real l = length(n); p.cut(n * (1 / l), half[a] / l, -1, false);
    }
    for (int o = 0; o < count; o++) if (o != k) { const Vec3 d = seen(seed[o] - seed[k]); const stiff::real l = length(d); if (!p.cut(d * (1 / l), dot(d, (seed[o] + seed[k]) * 0.5f) / l, o, true)) break; }
    return p;
  }
};
// Раскладывает грань на точки с площадью: треугольники веером, каждый делится на cuts².
template <class Put> void sow(const Polyhedron& s, const stiff::Face& a, D fine, Put put) {
  V mid; for (int c = 0; c < a.count; c++) mid += wide(s.vertex[s.loop[a.first + c]]) * (D(1) / a.count);
  for (int c = 0; c < a.count; c++) {
    const V u = wide(s.vertex[s.loop[a.first + c]]) - mid, w = wide(s.vertex[s.loop[a.first + (c + 1) % a.count]]) - mid;
    const D area = len(cross(u, w)) / 2;
    if (area < 1e-10) continue;
    const int cuts = 1 + int(root(area) / fine);
    for (int i = 0; i < cuts; i++) for (int j = 0; j < cuts - i; j++) {
      put(mid + u * ((i + D(1) / 3) / cuts) + w * ((j + D(1) / 3) / cuts), area / (cuts * cuts));
      if (j < cuts - i - 1) put(mid + u * ((i + D(2) / 3) / cuts) + w * ((j + D(2) / 3) / cuts), area / (cuts * cuts));
    }
  }
}
inline D sizeOf(const Polyhedron& s, const stiff::Face& a) {
  D whole = 0; sow(s, a, 1, [&](V, D part) { whole += part; }); return whole;
}
}
