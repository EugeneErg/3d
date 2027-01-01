// Что странице нужно от машины: степень, логарифм и память. Своей библиотеки в WebAssembly нет.
#pragma once
#define EXPORT extern "C" __attribute__((visibility("default")))
namespace law {
using D = float; D power(D x, D y);
// Сколько в сцене того, что едет целиком, и того, из чего оно сложено: блоков тел и отдельных крупинок. Целый шар – один блок.
struct Crowd { int objects = 0, particles = 0; };
}
extern "C" double log(double x) {  // натуральный логарифм: своя библиотека не подключена
  union { double d; unsigned long long u; } v = {x};
  if (!(x > 0)) return -1e300;
  int e = int(v.u >> 52 & 2047) - 1023;
  v.u = (v.u & 0xfffffffffffffull) | 0x3ff0000000000000ull;
  double m = v.d;
  if (m > 1.4142135623730951) m /= 2, e++;
  const double t = (m - 1) / (m + 1), q = t * t;
  double s = 0;
  for (int k = 21; k > 0; k -= 2) s = s * q + 1. / k;
  return 2 * t * s + e * 0.6931471805599453;
}
extern "C" __attribute__((no_builtin("memset"))) void* memset(void* to, int c, unsigned long n) { char* p = static_cast<char*>(to); while (n--) *p++ = static_cast<char>(c); return to; }
extern "C" __attribute__((no_builtin("memcpy"))) void* memcpy(void* to, const void* from, unsigned long n) { char* p = static_cast<char*>(to); const char* q = static_cast<const char*>(from); while (n--) *p++ = *q++; return to; }
extern "C" double exp(double x);
static double grow(double x) {  // e^x
  const double n = __builtin_floor(x * 1.4426950408889634 + 0.5), r = x - n * 0.6931471805599453;
  double s = 1;
  for (int k = 14; k > 0; k--) s = 1 + s * r / k;
  if (n < -1000) return 0;
  union { unsigned long long u; double d; } v = {(unsigned long long)(int(n) + 1023) << 52};
  return s * v.d;
}
extern "C" double exp(double x) { return grow(x); }
namespace law { D power(D x, D y) { return y == 0 ? 1 : grow(y * log(x)); } }
