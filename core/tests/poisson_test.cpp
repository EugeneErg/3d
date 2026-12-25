// The solver of pressure and density against a known answer.
#include "harness.hpp"
#include "stiff/poisson.hpp"
using namespace test;

TEST(poisson, "the multigrid solver finds the exact answer in a few rounds, whatever the size of the grid") {
  auto p = std::make_unique<stiff::Poisson>();
  for (int side : {16, 32, 48}) {
    const int n[3] = {side, side, side};
    p->open(n);
    p->clear();
    // A tank two thirds full, with a lump of matter that conducts eight times worse inside.
    auto wet = [&](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < side && k < side && j < side * 2 / 3; };
    auto known = [&](int i, int j, int k) { return std::sin(i * 0.31f) + std::cos(k * 0.17f) + (side - j) * 0.05f; };
    const int step[3] = {p->at(1, 0, 0) - p->at(0, 0, 0), p->at(0, 1, 0) - p->at(0, 0, 0), p->at(0, 0, 1) - p->at(0, 0, 0)};
    auto through = [&](int i, int j, int k) { return i > side / 3 && i < side / 2 && j > side / 4 && j < side / 2 && k > side / 3 ? 0.125f : 1.f; };
    for (int k = 0; k < side; k++) for (int j = 0; j < side; j++) for (int i = 0; i < side; i++) {
      if (!wet(i, j, k)) continue;
      const int e = p->at(i, j, k);
      p->live[e] = 1;
      p->answer[e] = 0;
      if (wet(i - 1, j, k)) p->side[0][e] = through(i, j, k);
      if (wet(i, j - 1, k)) p->side[1][e] = through(i, j, k);
      if (wet(i, j, k - 1)) p->side[2][e] = through(i, j, k);
      if (!wet(i, j + 1, k)) p->leak[e] = 1;
    }
    for (int k = 0; k < side; k++) for (int j = 0; j < side; j++) for (int i = 0; i < side; i++) {
      if (!wet(i, j, k)) continue;
      const int e = p->at(i, j, k);
      const float own = known(i, j, k);
      float sum = p->leak[e] * own;
      const int d[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
      for (int a = 0; a < 3; a++) {
        if (wet(i - d[a][0], j - d[a][1], k - d[a][2])) sum += p->side[a][e] * (own - known(i - d[a][0], j - d[a][1], k - d[a][2]));
        if (wet(i + d[a][0], j + d[a][1], k + d[a][2])) sum += p->side[a][e + step[a]] * (own - known(i + d[a][0], j + d[a][1], k + d[a][2]));
      }
      p->given[e] = sum;
    }
    p->solve(1e-4f, 40);
    float worst = 0;
    for (int k = 0; k < side; k++) for (int j = 0; j < side; j++) for (int i = 0; i < side; i++) if (wet(i, j, k)) worst = std::max(worst, std::abs(p->answer[p->at(i, j, k)] - known(i, j, k)));
    holds(("rounds at " + std::to_string(side) + " cells a side").c_str(), p->sweeps <= 14, p->sweeps);
    holds("largest error of an answer of about 3", worst < 0.01f, worst);
  }
}
