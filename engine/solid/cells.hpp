// Разрез бруска на неровные блоки: мельче там, куда ударят. Размер – точность счёта, о веществе не знает.
#pragma once
#include "block.hpp"
#include "cage.hpp"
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
  static constexpr int most = 420, rounds = 3; static constexpr stiff::real coarser = 1.1f;  // rounds – сколько раз подвинуть зерно в середину своего блока (Lloyd): ровные блоки дрожат медленнее
  int count = 0; Vec3 seed[most];
  // Вдоль волокон блок длиннее. В веществе, которое по одной оси жёстче в k раз, напряжение устроено как в обычном, если сжать эту ось в k^¼ раз (Suo, 1990, по памяти): в том пространстве блоки и круглые.
  Vec3 along[families]; stiff::real squeezed[families] = {};  // куда и какую долю квадрата длины убрать: 1 – k^–½
  Vec3 seen(Vec3 d) const { Vec3 r = d; for (int f = 0; f < families; f++) r = r - along[f] * (squeezed[f] * dot(d, along[f])); return r; }
  stiff::real waist = 0;  // на какую долю концы бруска (по y) шире середины: так точат образцы на растяжение
  // Прутья: зёрна на оси и кольцо вокруг на двойном радиусе. Ячейка между ними – столбик в sides граней; площадь сечения – как у круглого прута. Эти зёрна стоят, остальные обходят.
  static constexpr int sides = 8;  // граней у прута
  int fixed = 0, post[most] = {};  // сколько зёрен стоит; чьё зерно: −1, −2 … – прут, 0 – нет
  static constexpr stiff::real snug = 0.9737f;  // √(π / (8·tg 22,5°)): до грани ближе, чем радиус круга.
  static constexpr stiff::real near_ = 2.3f;  // угол прута – в 1,054 радиуса от оси, грань к чужому зерну идёт посередине: ближе 2,11 радиуса нельзя, и немного с запасом
  static stiff::real aside(Vec3 x, const Rod& r) { const Vec3 d = x - r.at; return length(d - r.way * dot(d, r.way)); }
  // Одна из восьми сторон вокруг оси; p и q – поперёк неё.
  static Vec3 around(Vec3 p, Vec3 q, int k) {
    constexpr stiff::real slant = 0.70710678f; const Vec3 v = k % 2 ? (p + q) * slant : p, s = k % 2 ? (q - p) * slant : q;
    const Vec3 all[4] = {v, s, v * -1, s * -1}; return all[k / 2];
  }
  void plant(Vec3 half, const Cage& cage) {
    for (int n = 0; n < cage.rods; n++) {
      const Rod& r = cage.rod[n]; const stiff::real wide_ = r.radius * snug, far = length(half) + length(r.at); stiff::real low = -far, high = far;  // дальше угла бруска прут не нужен
      for (int a = 0; a < 3; a++) if (r.way[a] != 0) { const stiff::real x = (-half[a] - r.at[a]) / r.way[a], y = (half[a] - r.at[a]) / r.way[a]; low = stiff::max(low, stiff::min(x, y)); high = stiff::min(high, stiff::max(x, y)); }
      const int steps = stiff::max(1, int((high - low) / (cage.step > 0 ? cage.step : 2 * wide_) + 0.5f));
      Vec3 p = cross(r.way, stiff::abs(r.way.x) < 0.5f ? Vec3{1, 0, 0} : Vec3{0, 1, 0}); p = p * (1 / length(p)); const Vec3 q = cross(r.way, p);
      for (int i = 0; i < steps && count + sides < most; i++) {
        const Vec3 c = r.at + r.way * (low + (high - low) * (i + 0.5f) / steps); post[count] = -1 - n; seed[count++] = c;
        for (int k = 0; k < sides; k++) { seed[count++] = c + around(p, q, k) * (2 * wide_); }
      }
    }
    fixed = count;
  }
  // fits – столько блоков помещается в теле.
  void scatter(Vec3 half, const Grain& grain, unsigned dice, const Cage& cage, int fits) {
    auto chance = [&] { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return stiff::real(dice & 0xffffff) / 16777216; };
    // Зёрен больше, чем помещается, – берём всё тело крупнее: иначе засеялся бы только край, а остальное досталось бы одному блоку.
    for (stiff::real scale = 1;; scale *= coarser) {
      count = 0; for (int& p : post) p = 0;
      plant(half, cage);
      for (int missed = 0; missed < 20000 && count < fits;) {
        Vec3 s;
        for (int a = 0; a < 3; a++) s[a] = (chance() * 2 - 1) * half[a];
        const stiff::real h = grain.at(s) * scale;
        bool good = true;
        for (int a = 0; a < 3 && good; a++) good = stiff::abs(s[a]) < half[a] - h * 0.3f;
        for (int n = 0; n < cage.rods && good; n++) good = aside(s, cage.rod[n]) > near_ * cage.rod[n].radius;  // ближе – срезало бы прут
        for (int o = 0; o < count && good; o++) { const Vec3 d = seed[o] - s; const stiff::real apart = (h + grain.at(seed[o]) * scale) / 2; good = dot(d, seen(d)) > apart * apart; }
        if (good) seed[count++] = s, missed = 0; else missed++;
      }
      if (count < fits) break;
    }
    static Vec3 middle[most];
    for (int r = 0; r < rounds; r++) {
      for (int k = fixed; k < count; k++) { stiff::Moments m; m.add(cell(k, half)); middle[k] = m.centre(); }
      for (int k = fixed; k < count; k++) seed[k] = middle[k];
    }
  }
  // Камни: чей каждый блок, 0 – основы. Случайный блок – середина камня, к нему все свободные не дальше половины поперечника; пока не наберётся доля объёма.
  void strew(stiff::real share, stiff::real size, Vec3 half, unsigned dice, int* stone) const {
    static stiff::real big[most]; stiff::real all = 0, laid = 0;
    for (int k = 0; k < count; k++) { stone[k] = post[k]; if (share > 0 && !post[k]) { stiff::Moments m; m.add(cell(k, half)); all += big[k] = m.volume; } }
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
