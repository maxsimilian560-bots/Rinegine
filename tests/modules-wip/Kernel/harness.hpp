#pragma once
/**
 * @file
 * @brief Minimal test harness for the WIP Kernel tool tests.
 *
 * Built on the framework's own tools (String, Array, to_string, FileLoad,
 * CreateFolder); std is used only for stdout capture (dup/freopen) and
 * temporary-directory cleanup, which the kernel does not provide.
 *
 * Each test case is declared with RGT_CASE(suite, name) { ... } which both
 * defines the case function and registers it in the global registry before
 * main() runs. Checks:
 *   RGT_CHECK(expr)   - record failure, keep going;
 *   RGT_REQUIRE(expr) - record failure, abort the current case.
 */

#include <cstdio>

namespace Rinegine::Kernel::Tests {

  struct Abort {};

  // POD entries in a fixed static array: registration must not touch the
  // kernel Allocator (it would print its init banner during static init
  // and create static-destruction-order hazards). Strings are built from
  // these fields only inside rg_main().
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

  inline String& CurrentFailLog() {
    static String* log = new String();
    return *log;
  }

  inline bool Check(bool ok, const char* expr, const char* file, int line) {
    if (!ok) {
      ++CurrentFailures();
      CurrentFailLog() += String("    ") + file + ":" + to_string(line) +
        ": check failed: " + expr + "\n";
    }
    return ok;
  }

  /**
   * @brief Substring search (the kernel's isSubstringAt only checks a
   * prefix, which is not enough for asserting on log output).
   */
  inline bool Contains(const String& hay, const String& needle) {
    return std::string_view(hay.c_str(), hay.size())
      .find(std::string_view(needle.c_str(), needle.size())) != std::string_view::npos;
  }

  /**
   * @brief Redirects stdout (fd 1) into a file so that framework output
   * (Debug logging, Console, IOstream, SetColorConsole, ...) can be read
   * back with FileLoad and asserted. Restores stdout on finish()/destruction.
   */
  struct StdoutCapture {
    int saved = -1;
    String path;

    explicit StdoutCapture(const String& file_path) : path(file_path) {
      CreateFolder(String(".rgk_tmp"));
      rg_cout.flush();
      std::fflush(stdout);
      saved = dup(1);
      std::freopen(path.c_str(), "w", stdout);
    }

    String finish() {
      rg_cout.flush();
      std::fflush(stdout);
      if (saved >= 0) {
        dup2(saved, 1);
        close(saved);
        saved = -1;
      }
      return FileLoad(path);
    }

    ~StdoutCapture() {
      if (saved >= 0) {
        rg_cout.flush();
        std::fflush(stdout);
        dup2(saved, 1);
        close(saved);
      }
    }
  };

} // namespace Rinegine::Kernel::Tests

#define RGT_CHECK(expr) \
  ::Rinegine::Kernel::Tests::Check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define RGT_REQUIRE(expr) \
  do { \
    if (!RGT_CHECK(expr)) [[unlikely]] \
      throw ::Rinegine::Kernel::Tests::Abort{}; \
  } while (0)

#define RGT_CASE(suite_name, case_name) \
  static void suite_name##_##case_name(); \
  static const bool rgt_reg_##suite_name##_##case_name = \
    ::Rinegine::Kernel::Tests::Add(#suite_name, #case_name, &suite_name##_##case_name); \
  static void suite_name##_##case_name()
