// Один закон на всё твёрдое: пружинит, а дойдя до предела, течёт. Разрыв – в joint.hpp, теми же числами. О блоках и о том, кто давит, не знает.
#pragma once
#include "matter.hpp"
namespace law {
struct M3 { D a[3][3] = {}; };
inline M3 one() { M3 m; m.a[0][0] = m.a[1][1] = m.a[2][2] = 1; return m; }
inline M3 operator*(const M3& x, const M3& y) { M3 z; for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) z.a[i][j] += x.a[i][k] * y.a[k][j]; return z; }
inline M3 operator*(M3 x, D by) { for (auto& row : x.a) for (D& v : row) v *= by; return x; }
inline M3 operator-(M3 x, const M3& y) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) x.a[i][j] -= y.a[i][j]; return x; }
inline M3 flip(const M3& x) { M3 z; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) z.a[i][j] = x.a[j][i]; return z; }
inline V operator*(const M3& m, V v) { return {m.a[0][0] * v.x + m.a[0][1] * v.y + m.a[0][2] * v.z, m.a[1][0] * v.x + m.a[1][1] * v.y + m.a[1][2] * v.z, m.a[2][0] * v.x + m.a[2][1] * v.y + m.a[2][2] * v.z}; }
inline D det(const M3& m) { return m.a[0][0] * (m.a[1][1] * m.a[2][2] - m.a[1][2] * m.a[2][1]) - m.a[0][1] * (m.a[1][0] * m.a[2][2] - m.a[1][2] * m.a[2][0]) + m.a[0][2] * (m.a[1][0] * m.a[2][1] - m.a[1][1] * m.a[2][0]); }
inline M3 inverse(const M3& m, D d) {
  M3 r;
  for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { const int a = (j + 1) % 3, b = (j + 2) % 3, c = (i + 1) % 3, e = (i + 2) % 3; r.a[i][j] = (m.a[a][c] * m.a[b][e] - m.a[a][e] * m.a[b][c]) / d; }
  return r;
}
D power(D x, D y);  // степень; даёт тот, кто собирает

struct Inside { M3 slack = one(); D flowed = 0; };  // что вещество помнит: обратная мера того, как утекла его форма; сколько всего утекло
struct Reply { M3 stress; D energy = 0, lost = 0, stiffer = 1; bool flows = false; };  // Kirchhoff, Па; Дж/м³ запасено; Дж/м³ ушло в тепло

inline D worked(const Matter& m, D flowed) { return m.firm * power(1 + flowed * m.hardens, m.power); }  // предел без давления, упрочнённый течением
inline D holds(const Matter& m, D flowed, D press) { return most(worked(m, flowed) + m.leans * press, 0.05 * m.firm); }

// Запас упругости формы, Дж/м³ (Gent). Для цепей, далёких от предела, ln берётся рядом: иначе теряются знаки.
inline D stored(const Matter& m, D sum) { const D x = least((sum - 3) / m.reach, 0.999); return m.shear / 2 * (sum - 3) * (x < 1e-4 ? 1 + x / 2 : -__builtin_log(1 - x) / x); }

// f – как растянут и повёрнут блок. Упругость – Gent (у малых растяжений – обычный закон Гука), течение – Simo, 1988: форма упругой части сжимается к предельной.
inline Reply ask(const Matter& m, const M3& f, Inside& in) {
  Reply r;
  const D j = det(f);
  M3 b = f * in.slack * flip(f);
  const D even = 1 / power(j, D(2) / 3);
  D sum = 0, size = 0;
  for (auto& row : b.a) for (D& x : row) x *= even;
  for (int i = 0; i < 3; i++) sum += b.a[i][i];
  M3 dev = b;
  for (int i = 0; i < 3; i++) dev.a[i][i] -= sum / 3;
  for (auto& row : dev.a) for (D x : row) size += x * x;
  size = root(size);
  const D mu = m.shear * m.reach / most(m.reach - (sum - 3), 1e-3 * m.reach), press = -m.bulk * (j * j - 1) / 2;
  r.stiffer = mu / m.shear;  // цепи у предела
  const D limit = root(D(2) / 3) * holds(m, in.flowed, press);
  if (mu * size > limit) {
    // Предел растёт с течением: два шага Newton по утёкшему.
    const D stiff = 2 * mu * sum / 3;
    D slip = (mu * size - limit) / stiff;
    for (int k = 0; k < 3; k++) {
      const D now = root(D(2) / 3) * holds(m, in.flowed + root(D(2) / 3) * slip, press), more = root(D(2) / 3) * holds(m, in.flowed + root(D(2) / 3) * slip * 1.001 + 1e-9, press);
      const D wrong = mu * size - stiff * slip - now, slope = stiff + (more - now) / (slip * 0.001 + 1e-9);
      slip = most(slip + wrong / slope, 0);
    }
    const D keep = most(1 - stiff * slip / (mu * size), 0);
    in.flowed += root(D(2) / 3) * slip;
    for (auto& row : dev.a) for (D& x : row) x *= keep;
    // Течение не меняет объёма: средняя часть такая, чтобы определитель остался единицей. Без этого запас упругости не убывал бы.
    const D bent = keep * size * keep * size / 2, last = det(dev);
    D mean = 1;
    for (int k = 0; k < 4; k++) mean -= (mean * mean * mean - bent * mean + last - 1) / (3 * mean * mean - bent);
    sum = 3 * mean;
    r.lost = holds(m, in.flowed, press) * root(D(2) / 3) * slip; r.flows = true;  // работа течения: предел на утёкшее. Не весь перескок за предел: он зависит от шага
    M3 now;
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) now.a[i][k] = (dev.a[i][k] + (i == k ? mean : 0)) / even;
    const M3 back = inverse(f, j);
    in.slack = back * now * flip(back);
  }
  for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) r.stress.a[i][k] = mu * dev.a[i][k] - (i == k ? press : 0);
  r.energy = stored(m, sum) + m.bulk / 2 * ((j * j - 1) / 2 - __builtin_log(j));
  return r;
}
}
