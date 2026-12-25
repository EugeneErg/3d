// A tiny test harness: named cases, comparison with theory, exit code.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "matter/diagnostics.hpp"
#include "matter/world.hpp"

namespace test {

struct Case { std::string name; std::function<void()> run; };
inline std::vector<Case>& cases() { static std::vector<Case> all; return all; }
inline int& failures() { static int n = 0; return n; }

struct Register {
  Register(const char* name, std::function<void()> run) { cases().push_back({name, std::move(run)}); }
};
#define TEST(id, title) \
  static void id();     \
  static test::Register register_##id(title, id); \
  static void id()

// Measured value must be within `tolerance` (a fraction) of theory.
inline void near(const char* what, double measured, double theory, double tolerance) {
  bool ok = std::fabs(measured - theory) <= tolerance * std::fabs(theory);
  std::printf("    %s %-46s %10.4g   theory %10.4g   off by %+.1f %%\n", ok ? "ok  " : "FAIL", what, measured, theory,
              100 * (measured / theory - 1));
  failures() += !ok;
}
inline void holds(const char* what, bool ok, double value) {
  std::printf("    %s %-46s %10.4g\n", ok ? "ok  " : "FAIL", what, value);
  failures() += !ok;
}

using TestWorld = matter::World<120000, 400000>;

// Gravity g pointing to -y near the vessel, made by a planet of Earth's size.
inline void earth(TestWorld& w, float g = 9.81f) {
  const float r = 6.371e6f;
  w.gravity.add(matter::Vec3{0, -r, 0}, g * r * r);
}
inline std::unique_ptr<TestWorld> vessel(matter::Vec3 interior, float spacing) {
  auto w = std::make_unique<TestWorld>();
  if (!w->open(interior, spacing)) { std::printf("vessel does not fit\n"); std::exit(2); }
  return w;
}
inline void run(TestWorld& w, double time) { w.advance(float(time), 1 << 30); }

inline int main_(int argc, char** argv) {
  for (auto& c : cases()) {
    if (argc > 1 && c.name.find(argv[1]) == std::string::npos) continue;
    std::printf("%s\n", c.name.c_str());
    c.run();
  }
  std::printf(failures() ? "\n%d checks FAILED\n" : "\nall checks passed\n", failures());
  return failures() ? 1 : 0;
}

}  // namespace test
