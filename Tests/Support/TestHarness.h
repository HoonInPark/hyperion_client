#pragma once

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace hyperion::test {

struct TestFailureState {
  int failed_checks = 0;
};

struct TestCase {
  std::string name;
  void (*fn)(TestFailureState&);
};

inline auto Registry() -> std::vector<TestCase>& {
  static std::vector<TestCase> cases;
  return cases;
}

struct TestRegistrar {
  TestRegistrar(const char* name,
                void (*fn)(TestFailureState&)) {
    Registry().push_back(TestCase{name, fn});
  }
};

inline auto RunAllTests() -> int {
  int                          failed_tests = 0;
  const std::vector<TestCase>& cases        = Registry();
  for (const TestCase& tc : cases) {
    TestFailureState state{};
    tc.fn(state);
    if (state.failed_checks == 0) {
      std::cout << "[PASS] " << tc.name << '\n';
    } else {
      std::cout << "[FAIL] " << tc.name << " (" << state.failed_checks << " failed checks)\n";
      ++failed_tests;
    }
  }
  std::cout << "Summary: " << (cases.size() - failed_tests) << "/" << cases.size() << " passed.\n";
  return failed_tests == 0 ? 0 : 1;
}

} // namespace hyperion::test

#define HYPERION_TEST(name)                                                                             \
  static void                          TestFn_##name(hyperion::test::TestFailureState& hyperion_state); \
  static hyperion::test::TestRegistrar kRegistrar_##name(#name, &TestFn_##name);                        \
  static void                          TestFn_##name(hyperion::test::TestFailureState& hyperion_state)

#define EXPECT_TRUE(expr)                                                                \
  do {                                                                                   \
    if (!(expr)) {                                                                       \
      std::cerr << __FILE__ << ":" << __LINE__ << " EXPECT_TRUE failed: " #expr << '\n'; \
      ++hyperion_state.failed_checks;                                                    \
    }                                                                                    \
  } while (false)

#define EXPECT_FALSE(expr) EXPECT_TRUE(!(expr))

#define EXPECT_EQ(actual, expected)                                                                       \
  do {                                                                                                    \
    if (!((actual) == (expected))) {                                                                      \
      std::cerr << __FILE__ << ":" << __LINE__ << " EXPECT_EQ failed: " #actual " == " #expected << '\n'; \
      ++hyperion_state.failed_checks;                                                                     \
    }                                                                                                     \
  } while (false)

#define EXPECT_NEAR(actual, expected, eps)                                                                                            \
  do {                                                                                                                                \
    const double diff_val = std::fabs(static_cast<double>(actual) - static_cast<double>(expected));                                   \
    if (diff_val > static_cast<double>(eps)) {                                                                                        \
      std::cerr << __FILE__ << ":" << __LINE__ << " EXPECT_NEAR failed: " #actual " ~= " #expected << " (diff=" << diff_val << ")\n"; \
      ++hyperion_state.failed_checks;                                                                                                 \
    }                                                                                                                                 \
  } while (false)
