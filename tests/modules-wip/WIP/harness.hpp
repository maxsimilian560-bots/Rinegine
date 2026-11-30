#pragma once
/**
 * @file
 * @brief Minimal test harness for the WIP sandbox tests (V1/V2/stream).
 * Same pattern as the Kernel tests; namespace Rinegine::WIP::Tests.
 * RWT_CASE(suite,name) registers a case; RWT_CHECK records a failure and
 * keeps going; RWT_REQUIRE aborts the case on failure.
 */

#include <cstdio>

namespace Rinegine::WIP::Tests {

  struct Abort {};

  struct Entry {
    const char* suite;
    const char* name;
    void (*fn)();
  };

  inline constexpr size_t MaxCases = 256;

  inline Entry* CaseStorage() {
    static Entry storage[MaxCases];
    return storage;
  }
  inline size_t& CaseCount() {
    static size_t count = 0;
    return count;
  }
  inline bool Add(const char* suite, const char* name, void (*fn)()) {
    if (CaseCount() < MaxCases)
      CaseStorage()[CaseCount()++] = Entry{ suite, name, fn };
    return true;
  }
  inline int& CurrentFailures() {
    static int failures = 0;
    return failures;
  }
  inline Kernel::String& CurrentFailLog() {
    static Kernel::String* log = new Kernel::String();
    return *log;
  }
  inline bool Check(bool ok, const char* expr, const char* file, int line) {
    if (!ok) {
      ++CurrentFailures();
      CurrentFailLog() += Kernel::String("    ") + file + ":" +
        Kernel::to_string(line) + ": check failed: " + expr + "\n";
    }
    return ok;
  }

} // namespace Rinegine::WIP::Tests

#define RWT_CHECK(expr) \
  ::Rinegine::WIP::Tests::Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define RWT_REQUIRE(expr) \
  do { \
    if (!RWT_CHECK(expr)) [[unlikely]] \
      throw ::Rinegine::WIP::Tests::Abort{}; \
  } while (0)

#define RWT_CASE(suite_name, case_name) \
  static void suite_name##_##case_name(); \
  static const bool rwt_reg_##suite_name##_##case_name = \
    ::Rinegine::WIP::Tests::Add(#suite_name, #case_name, &suite_name##_##case_name); \
  static void suite_name##_##case_name()