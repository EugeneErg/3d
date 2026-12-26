// Conjugate gradients for a symmetric matrix that is known only by what it does to a vector.
#pragma once
#include "grid.hpp"

namespace flow {

template <int Size>
class Solver {
 public:
  int rounds = 0;
  // `apply(x, y)`: y = A x; `ease(r, z)`: z is about A^-1 r. Stops when no residual is above `least(e)`-scaled unity given by `worst`.
  template <class Apply, class Ease, class Worst>
  void solve(int size, real* x, const real* b, Apply&& apply, Ease&& ease, Worst&& worst, int most) {
    rounds = 0;
    apply(x, image);
    for (int e = 0; e < size; e++) rest[e] = b[e] - image[e];
    if (worst(rest) <= 1) return;
    ease(rest, guess);
    double rho = 0;
    for (int e = 0; e < size; e++) way[e] = guess[e], rho += double(rest[e]) * guess[e];
    while (rounds < most) {
      rounds++;
      apply(way, image);
      double sigma = 0;
      for (int e = 0; e < size; e++) sigma += double(way[e]) * image[e];
      if (!(sigma > 0)) return;
      const real alpha = real(rho / sigma);
      for (int e = 0; e < size; e++) x[e] += alpha * way[e], rest[e] -= alpha * image[e];
      if (worst(rest) <= 1) return;
      ease(rest, guess);
      double next = 0;
      for (int e = 0; e < size; e++) next += double(rest[e]) * guess[e];
      const real beta = real(next / rho);
      rho = next;
      for (int e = 0; e < size; e++) way[e] = guess[e] + beta * way[e];
    }
  }

 private:
  static constexpr int pad = 8000;  // whoever applies the matrix may look a layer beyond both ends: there is nought
  real r0[pad] = {}, rest[Size], guess0[pad] = {}, guess[Size + pad] = {}, way0[pad] = {}, way[Size + pad] = {}, image[Size];
};

}  // namespace flow
