#pragma once
/**
 * @file
 * @brief Минимальный тест-harness модуля Entity (образец Graphics harness).
 *
 * POD-реестр без аллокатора на static-init; namespace Rinegine::Entity::Tests.
 * ENT_CASE(suite, name) { ... } объявляет и регистрирует кейс.
 * ENT_CHECK(expr) фиксирует провал и продолжает; ENT_REQUIRE(expr)
 * прерывает кейс. std используется только для захвата stdout (dup/freopen).
 */

#include <cstdio>

namespace Rinegine::Entity::Tests {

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
  inline bool Near(float a, float b, float eps = 1e-4f) {
    const float d = a - b;
    return (d < 0 ? -d : d) <= eps;
  }
  inline bool Near3(Kernel::vec3<float> a, Kernel::vec3<float> b, float eps = 1e-4f) {
    return Near(a.x, b.x, eps) && Near(a.y, b.y, eps) && Near(a.z, b.z, eps);
  }

} // namespace Rinegine::Entity::Tests

#define ENT_CHECK(expr) \
  ::Rinegine::Entity::Tests::Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define ENT_REQUIRE(expr) \
  do { \
    if (!ENT_CHECK(expr)) [[unlikely]] \
      throw ::Rinegine::Entity::Tests::Abort{}; \
  } while (0)

#define ENT_CASE(suite_name, case_name) \
  static void suite_name##_##case_name(); \
  static const bool ent_reg_##suite_name##_##case_name = \
    ::Rinegine::Entity::Tests::Add(#suite_name, #case_name, &suite_name##_##case_name); \
  static void suite_name##_##case_name()