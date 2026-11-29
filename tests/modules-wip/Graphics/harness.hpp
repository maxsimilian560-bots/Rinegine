#pragma once
/**
 * @file
 * @brief Minimal test harness for the WIP Graphics module tests.
 *
 * Same pattern as tests/modules-wip/Kernel/harness.hpp (POD registry, no
 * allocator at static init); namespace Rinegine::Graphics::Tests. std is
 * used only for stdout capture (dup/freopen), which the kernel does not
 * provide.
 *
 * RGT_CASE(suite, name) { ... } declares and registers a case.
 * RGT_CHECK(expr) records a failure and keeps going; RGT_REQUIRE(expr)
 * aborts the current case on failure.
 */

#include <cstdio>

namespace Rinegine::Graphics::Tests {

  struct Abort {};

  struct Entry {
    const char* suite;
    const char* name;
    void (*fn)();
  };

  inline constexpr size_t MaxCases = 512;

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

  /// Сравнение float с допуском (для SIMD/скалярных расхождений).
  inline bool Near(float a, float b, float eps = 1e-4f) {
    const float d = a - b;
    return (d < 0 ? -d : d) <= eps;
  }

  /// Сравнение vec3 с допуском.
  inline bool Near3(Kernel::vec3<float> a, Kernel::vec3<float> b, float eps = 1e-4f) {
    return Near(a.x, b.x, eps) && Near(a.y, b.y, eps) && Near(a.z, b.z, eps);
  }

  /// Сравнение vec4 с допуском.
  inline bool Near4(Kernel::vec4<float> a, Kernel::vec4<float> b, float eps = 1e-4f) {
    return Near(a.x, b.x, eps) && Near(a.y, b.y, eps) && Near(a.z, b.z, eps) &&
      Near(a.w, b.w, eps);
  }

  /// Сравнение mat4 с допуском.
  inline bool NearM(const Graphics::mat4& a, const Graphics::mat4& b, float eps = 1e-4f) {
    for (int c = 0; c < 4; ++c)
      for (int r = 0; r < 4; ++r)
        if (!Near(a.m[c][r], b.m[c][r], eps)) return false;
    return true;
  }

} // namespace Rinegine::Graphics::Tests

#define RGT_CHECK(expr) \
  ::Rinegine::Graphics::Tests::Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define RGT_REQUIRE(expr) \
  do { \
    if (!RGT_CHECK(expr)) [[unlikely]] \
      throw ::Rinegine::Graphics::Tests::Abort{}; \
  } while (0)

#define RGT_CASE(suite_name, case_name) \
  static void suite_name##_##case_name(); \
  static const bool rgt_reg_##suite_name##_##case_name = \
    ::Rinegine::Graphics::Tests::Add(#suite_name, #case_name, &suite_name##_##case_name); \
  static void suite_name##_##case_name()