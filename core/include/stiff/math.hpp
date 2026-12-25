// Vectors and matrices. No physics here.
#pragma once

namespace stiff {

using real = float;

inline real sqrt(real x) { return __builtin_sqrtf(x); }
inline real abs(real x) { return __builtin_fabsf(x); }
inline real min(real a, real b) { return a < b ? a : b; }
inline real max(real a, real b) { return a > b ? a : b; }
inline real clamp(real x, real lo, real hi) { return x < lo ? lo : x > hi ? hi : x; }

// exp and natural log without libm, relative error below 1e-4.
inline real exp(real x) {
  x = clamp(x, -80, 80) * real(1.44269504);  // 2^x now
  int whole = static_cast<int>(x) - (x < 0);
  real f = x - static_cast<real>(whole);
  real p = 1 + f * (real(0.6931472) + f * (real(0.2402265) + f * (real(0.0555041) + f * (real(0.0096181) + f * real(0.0013333)))));
  return p * __builtin_bit_cast(real, (whole + 127) << 23);
}
inline real log(real x) {
  int bits = __builtin_bit_cast(int, x);
  int power = ((bits >> 23) & 255) - 127;
  real m = __builtin_bit_cast(real, (bits & 0x7fffff) | 0x3f800000), z = (m - 1) / (m + 1), z2 = z * z;
  return static_cast<real>(power) * real(0.6931472) + 2 * z * (1 + z2 * (real(1.0 / 3) + z2 * (real(0.2) + z2 * real(1.0 / 7))));
}

// x^(-1/3) for x near 1: Newton iterations, no libm needed.
inline real inverseCubeRoot(real x) {
  real y = 1 - (x - 1) / 3;
  for (int i = 0; i < 3; i++) y = y * (4 - x * y * y * y) / 3;
  return y;
}

struct Vec3 {
  real x = 0, y = 0, z = 0;
  real& operator[](int i) { return (&x)[i]; }
  real operator[](int i) const { return (&x)[i]; }
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, real s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3& operator+=(Vec3& a, Vec3 b) { return a = a + b; }
inline real dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline real length(Vec3 a) { return sqrt(dot(a, a)); }

// Column-major 3x3 matrix.
struct Mat3 {
  Vec3 column[3];
  static Mat3 identity() { return {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}; }
  real operator()(int row, int col) const { return column[col][row]; }
  real trace() const { return column[0].x + column[1].y + column[2].z; }
};

inline Mat3 operator*(const Mat3& m, real s) {
  return {{m.column[0] * s, m.column[1] * s, m.column[2] * s}};
}
inline Vec3 operator*(const Mat3& m, Vec3 v) {
  return m.column[0] * v.x + m.column[1] * v.y + m.column[2] * v.z;
}
inline Mat3 operator+(const Mat3& a, const Mat3& b) {
  return {{a.column[0] + b.column[0], a.column[1] + b.column[1], a.column[2] + b.column[2]}};
}
inline Mat3 operator*(const Mat3& a, const Mat3& b) {
  return {{a * b.column[0], a * b.column[1], a * b.column[2]}};
}
inline real determinant(const Mat3& m) { return dot(m.column[0], cross(m.column[1], m.column[2])); }

// Symmetric 3x3 matrix.
struct Sym3 {
  real xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
  static Sym3 identity(real s = 1) { return {s, s, s, 0, 0, 0}; }
  real trace() const { return xx + yy + zz; }
  Mat3 full() const { return {{{xx, xy, xz}, {xy, yy, yz}, {xz, yz, zz}}}; }
};

inline Sym3 operator+(Sym3 a, Sym3 b) {
  return {a.xx + b.xx, a.yy + b.yy, a.zz + b.zz, a.xy + b.xy, a.xz + b.xz, a.yz + b.yz};
}
inline Sym3 operator*(Sym3 a, real s) {
  return {a.xx * s, a.yy * s, a.zz * s, a.xy * s, a.xz * s, a.yz * s};
}
inline Sym3 deviator(Sym3 a) { return a + Sym3::identity(-a.trace() / 3); }
inline real normSquared(Sym3 a) {
  return a.xx * a.xx + a.yy * a.yy + a.zz * a.zz + 2 * (a.xy * a.xy + a.xz * a.xz + a.yz * a.yz);
}
inline real determinant(Sym3 a) {
  return a.xx * (a.yy * a.zz - a.yz * a.yz) - a.xy * (a.xy * a.zz - a.yz * a.xz) +
         a.xz * (a.xy * a.yz - a.yy * a.xz);
}
inline Sym3 symmetric(const Mat3& m) {
  return {m(0, 0), m(1, 1), m(2, 2), (m(0, 1) + m(1, 0)) / 2, (m(0, 2) + m(2, 0)) / 2, (m(1, 2) + m(2, 1)) / 2};
}
// x such that a x = b
inline Vec3 solve(Sym3 a, Vec3 b) {
  Vec3 p = {a.xx, a.xy, a.xz}, q = {a.xy, a.yy, a.yz}, r = {a.xz, a.yz, a.zz};
  real d = dot(p, cross(q, r));
  if (abs(d) < 1e-30f) return {};
  return Vec3{dot(b, cross(q, r)), dot(p, cross(b, r)), dot(p, cross(q, b))} * (1 / d);
}
// f * a * transpose(f)
inline Sym3 congruent(const Mat3& f, Sym3 a) {
  Mat3 g = f * a.full();
  auto entry = [&](int i, int j) {
    return g(i, 0) * f(j, 0) + g(i, 1) * f(j, 1) + g(i, 2) * f(j, 2);
  };
  return {entry(0, 0), entry(1, 1), entry(2, 2), entry(0, 1), entry(0, 2), entry(1, 2)};
}
// Largest eigenvalue. Newton descends monotonically from an upper bound, so no trigonometry is needed.
inline real largestEigenvalue(Sym3 a) {
  Sym3 s = deviator(a);
  real j2 = normSquared(s) / 2;
  if (j2 <= 0) return a.trace() / 3;
  real j3 = determinant(s), x = 2 * sqrt(j2 / 3);
  for (int i = 0; i < 4; i++) {
    real slope = 3 * x * x - j2;
    if (slope <= 1e-6f * j2) break;
    x -= (x * x * x - j2 * x - j3) / slope;
  }
  return x + a.trace() / 3;
}

inline real cosine(real a) {
  a = a / real(6.2831853);
  a -= real(int(a)); if (a < 0) a += 1;
  if (a > real(0.5)) a = 1 - a;
  a = real(0.25) - a;  // cos(2 pi t) = sin(2 pi (1/4 - t))
  const real x = a * real(6.2831853), q = x * x;
  return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42)));
}

}  // namespace stiff
