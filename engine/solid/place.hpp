// Где тело в мире. Само тело живёт в своих осях: там сдвиги малы, и обычной точности хватает, как бы далеко оно ни улетело.
#pragma once
#include "vector.hpp"
namespace law {
struct Place {
  M3 turn = one(); V at;
  V out(V x) const { return turn * x + at; }
  V in(V x) const { return flip(turn) * (x - at); }
};
inline M3 spinning(V w) { M3 s; s.a[0][1] = -w.z; s.a[0][2] = w.y; s.a[1][0] = w.z; s.a[1][2] = -w.x; s.a[2][0] = -w.y; s.a[2][1] = w.x; return s; }
// Поворот, спрятанный в деформации (Higham: среднее матрицы и её перевёрнутой обратной).
inline M3 rotation(M3 f) { for (int k = 0; k < 12; k++) f = (f + upturned(f)) * D(0.5); return f; }
}
