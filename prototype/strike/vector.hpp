// Векторы двойной точности: у камня жёсткость на растяжение и поворот блока различается в тысячи раз.
#pragma once
namespace strike {
using D = double;
struct V { D x = 0, y = 0, z = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, D s) { return {a.x * s, a.y * s, a.z * s}; }
inline V& operator+=(V& a, V b) { return a = a + b; }
inline V& operator-=(V& a, V b) { return a = a - b; }
inline D dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline D root(D x) { return __builtin_sqrt(x); }
inline D len(V a) { return root(dot(a, a)); }
inline D most(D a, D b) { return a > b ? a : b; }
inline D least(D a, D b) { return a < b ? a : b; }
struct Pair { V move, turn; };  // сдвиг и поворот блока или сила и момент на нём
inline D dot(const Pair& a, const Pair& b) { return dot(a.move, b.move) + dot(a.turn, b.turn); }
}
