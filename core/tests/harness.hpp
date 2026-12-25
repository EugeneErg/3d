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
