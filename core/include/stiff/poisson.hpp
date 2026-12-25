// Pressure-like quantity p that balances flows between cells: for every cell, sum over its faces of c (p - p beyond) = given.
// Conjugate gradients with one multigrid V-cycle as the preconditioner (McAdams, Sifakis and Teran 2010).
// Coarse cells are sums of eight fine ones with half their conductance, so faces may conduct differently:
// that is how partly covered faces, heavy bodies and the exact place of the free surface enter.
#pragma once
#include "body.hpp"

namespace stiff {

class Poisson {
 public:
  static constexpr int maxCells = 190000, maxLevels = 7;

  // Finest level, filled by the owner. Cells are addressed by at(i, j, k).
  void open(const int* size) {
    int first = 0;
    levels = 0;
    int m[3] = {size[0], size[1], size[2]};
    for (;;) {
      Level& l = level[levels++];
      for (int a = 0; a < 3; a++) l.n[a] = m[a];
      l.first = first;
      l.y = m[0] + 2;
      l.z = l.y * (m[1] + 2);
      l.total = l.z * (m[2] + 2);
      first += l.total;
      if (levels == maxLevels || max(m[0], max(m[1], m[2])) <= 4) break;
      for (int a = 0; a < 3; a++) m[a] = (m[a] + 1) / 2;
    }
  }
  static int needed(const int* size) { return (size[0] + 2) * (size[1] + 2) * (size[2] + 2) * 8 / 7 + 6000; }
  int at(int i, int j, int k) const { return i + 1 + (j + 1) * level[0].y + (k + 1) * level[0].z; }
  void clear() {
    const int n = level[0].total;
    for (int i = 0; i < n; i++) side[0][i] = side[1][i] = side[2][i] = leak[i] = given[i] = 0, live[i] = 0;
  }
  // Conductance of the lower face of a cell along each axis (both cells must be live), and the sum of those that lead to zero.
  real side[3][maxCells], leak[maxCells], given[maxCells], answer[maxCells];
  unsigned char live[maxCells];
  int sweeps = 0;  // of the last solve, for tests

  // Until the largest imbalance is `least`, but no more than `most` rounds. The old answer is the first guess.
  void solve(real least, int most) {
    coarsen();
    const Level& f = level[0];
    const int* cells = list + f.from;
    sweeps = 0;
    for (int q = 0; q < f.count; q++) { int e = cells[q]; rest[e] = given[e] - applied(f, answer, e); }
    real worst = largest(f, cells);
    if (worst <= least) return;
    precondition();
    real rho = 0;
    for (int q = 0; q < f.count; q++) { int e = cells[q]; way[e] = guess[e]; rho += guess[e] * rest[e]; }
    for (int round = 0; round < most; round++) {
      sweeps++;
      real sigma = 0;
      for (int q = 0; q < f.count; q++) { int e = cells[q]; image[e] = applied(f, way, e); sigma += way[e] * image[e]; }
      if (!(sigma > 0)) return;
      real alpha = rho / sigma;
      for (int q = 0; q < f.count; q++) { int e = cells[q]; answer[e] += alpha * way[e]; rest[e] -= alpha * image[e]; }
      if (largest(f, cells) <= least || round == most - 1) return;
      precondition();
      real next = 0;
      for (int q = 0; q < f.count; q++) { int e = cells[q]; next += guess[e] * rest[e]; }
      real beta = next / rho;
      rho = next;
      for (int q = 0; q < f.count; q++) { int e = cells[q]; way[e] = guess[e] + beta * way[e]; }
    }
  }

 private:
  struct Level { int n[3], y, z, first, total, from, count, reds; };

  real applied(const Level& l, const real* p, int e) const {
    return p[e] / inverse[e] - neighbours(l, p, e);
  }
  real neighbours(const Level& l, const real* p, int e) const {
    return side[0][e] * p[e - 1] + side[0][e + 1] * p[e + 1] + side[1][e] * p[e - l.y] + side[1][e + l.y] * p[e + l.y] + side[2][e] * p[e - l.z] + side[2][e + l.z] * p[e + l.z];
  }
  real largest(const Level& l, const int* cells) const {
    real m = 0;
    for (int q = 0; q < l.count; q++) m = max(m, abs(rest[cells[q]]));
    return m;
  }
  void coarsen() {
    for (int v = 1; v < levels; v++) {
      Level &f = level[v - 1], &c = level[v];
      for (int e = c.first; e < c.first + c.total; e++) side[0][e] = side[1][e] = side[2][e] = leak[e] = 0, live[e] = 0;
      for (int k = 0; k < f.n[2]; k++) for (int j = 0; j < f.n[1]; j++) for (int i = 0; i < f.n[0]; i++) {
        int e = f.first + i + 1 + (j + 1) * f.y + (k + 1) * f.z;
        if (!live[e]) continue;
        int o = c.first + i / 2 + 1 + (j / 2 + 1) * c.y + (k / 2 + 1) * c.z;
        live[o] = 1;
        leak[o] += leak[e] * real(0.5);
        if (!(i & 1)) side[0][o] += side[0][e] * real(0.5);
        if (!(j & 1)) side[1][o] += side[1][e] * real(0.5);
        if (!(k & 1)) side[2][o] += side[2][e] * real(0.5);
      }
    }
    int put = 0;
    for (int v = 0; v < levels; v++) {
      Level& l = level[v];
      l.from = put;
      for (int half = 0; half < 2; half++) {
        for (int k = 0; k < l.n[2]; k++) for (int j = 0; j < l.n[1]; j++) for (int i = (j + k + half) & 1; i < l.n[0]; i += 2) {
          int e = l.first + i + 1 + (j + 1) * l.y + (k + 1) * l.z;
          real sum = leak[e] + side[0][e] + side[0][e + 1] + side[1][e] + side[1][e + l.y] + side[2][e] + side[2][e + l.z];
          if (!live[e] || sum < real(1e-6)) { guess[e] = way[e] = inverse[e] = 0; if (!v) answer[e] = 0; continue; }
          inverse[e] = 1 / (sum * real(1.000001));  // a full closed vessel has no zero of its own
          if (v + 1 < levels) { const Level& c = level[v + 1]; above[put] = c.first + i / 2 + 1 + (j / 2 + 1) * c.y + (k / 2 + 1) * c.z; }
          list[put++] = e;
        }
        if (!half) l.reds = put - l.from;
      }
      l.count = put - l.from;
    }
  }
  // guess = V-cycle(rest), starting from zero.
  void precondition() {
    for (int v = 0; v < levels; v++) {
      const Level& l = level[v];
      const int* cells = list + l.from;
      const bool last = v == levels - 1;
      for (int q = 0; q < l.reds; q++) { int e = cells[q]; guess[e] = rest[e] * inverse[e]; }
      for (int q = l.reds; q < l.count; q++) guess[cells[q]] = 0;
      for (int q = l.reds; q < l.count; q++) { int e = cells[q]; guess[e] = (rest[e] + neighbours(l, guess, e)) * inverse[e]; }
      for (int pass = 1; pass < (last ? 12 : 2); pass++) sweep(l, 0, l.count);
      if (last) { for (int pass = 0; pass < 12; pass++) back(l); break; }
      const Level& c = level[v + 1];
      for (int q = 0; q < c.count; q++) rest[list[c.from + q]] = 0;
      for (int q = 0; q < l.count; q++) { int e = cells[q]; rest[above[l.from + q]] += rest[e] - applied(l, guess, e); }
    }
    for (int v = levels - 2; v >= 0; v--) {
      const Level& l = level[v];
      const int* cells = list + l.from;
      for (int q = 0; q < l.count; q++) { int e = cells[q]; guess[e] += guess[above[l.from + q]]; }
      back(l);
      back(l);
    }
  }
  void sweep(const Level& l, int from, int to) {
    const int* cells = list + l.from;
    for (int q = from; q < to; q++) { int e = cells[q]; guess[e] = (rest[e] + neighbours(l, guess, e)) * inverse[e]; }
  }
  void back(const Level& l) {  // the same in the opposite order, which keeps the whole cycle symmetric
    sweep(l, l.reds, l.count);
    sweep(l, 0, l.reds);
  }
  Level level[maxLevels];
  int levels = 0;
  int list[maxCells], above[maxCells];  // live cells, red ones first; the coarser cell of each
  real rest[maxCells], guess[maxCells], way[maxCells], image[maxCells], inverse[maxCells];
};

}  // namespace stiff
