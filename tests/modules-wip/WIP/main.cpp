/**
 * @file
 * @brief Test driver for the WIP sandbox (modules-wip/WIP): V1/V2
 * allocator + array, stream layer. Build: tests/modules-wip/WIP/build.sh
 * Run without arguments for every test; pass suite/case names to filter.
 * Exit codes: 0 all passed, 1 failures, 2 bad usage.
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/Kernel>
#include <Rinegine/Shorts>

#include "modules-wip/WIP/include/set.h"
#include "modules-wip/WIP/include/V1/set.hpp"
#include "modules-wip/WIP/include/V2/set.hpp"

#include "harness.hpp"

using namespace Rinegine::Kernel;
namespace Kernel = Rinegine::Kernel;

#include "test_wip.hpp"

namespace {
  struct QuietAllocatorBoot {
    QuietAllocatorBoot() {
      std::fflush(stdout);
      int saved = dup(1);
      int nullfd = open("/dev/null", O_WRONLY);
      if (nullfd >= 0) { dup2(nullfd, 1); close(nullfd); }
      Allocator::GetDefault().init();
      std::fflush(stdout);
      if (saved >= 0) { dup2(saved, 1); close(saved); }
    }
  };
  QuietAllocatorBoot quiet_boot;
}

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;
  using namespace Rinegine::WIP::Tests;

  Debug::no_close();
  Debug::open_shell(false);

  Array<String> filters;
  bool want_list = false;
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& arg = Main::Arguments[i];
    if (arg == "--list") want_list = true;
    else filters.push_back(arg);
  }

  Entry* all = CaseStorage();
  size_t all_count = CaseCount();

  if (want_list) {
    for (size_t i = 0; i < all_count; ++i)
      rg_cout << (String(all[i].suite) + "." + all[i].name).c_str() << "\n";
    return 0;
  }

  Array<bool> selected;
  selected.resize(all_count);
  for (size_t i = 0; i < all_count; ++i) {
    String full = String(all[i].suite) + "." + all[i].name;
    selected[i] = filters.empty();
    for (size_t f = 0; f < filters.size(); ++f)
      if (filters[f] == all[i].suite || filters[f] == full) selected[i] = true;
  }
  for (size_t f = 0; f < filters.size(); ++f) {
    bool matched = false;
    for (size_t i = 0; i < all_count; ++i) {
      String full = String(all[i].suite) + "." + all[i].name;
      if (filters[f] == all[i].suite || filters[f] == full) matched = true;
    }
    if (!matched) {
      rg_cout << "Unknown filter: " << filters[f].c_str() << "\n";
      return 2;
    }
  }

  size_t total = 0;
  for (size_t i = 0; i < all_count; ++i) if (selected[i]) ++total;
  rg_cout << "[==========] Rinegine WIP tests: " << to_string(total).c_str()
    << " case(s) selected\n";

  size_t passed = 0;
  Array<String> failed;
  for (size_t i = 0; i < all_count; ++i) {
    if (!selected[i]) continue;
    const Entry& e = all[i];
    String full = String(e.suite) + "." + e.name;
    rg_cout << "[ RUN      ] " << full.c_str() << "\n";
    rg_cout.flush();
    CurrentFailures() = 0;
    CurrentFailLog().clear();
    try {
      e.fn();
    }
    catch (Abort&) {}
    catch (std::exception& ex) {
      ++CurrentFailures();
      CurrentFailLog() += String("    unexpected std::exception: ") + ex.what() + "\n";
    }
    catch (...) {
      ++CurrentFailures();
      CurrentFailLog() += "    unexpected unknown exception\n";
    }
    if (CurrentFailures() == 0) {
      ++passed;
      rg_cout << "[       OK ] " << full.c_str() << "\n";
    }
    else {
      failed.push_back(full);
      rg_cout << CurrentFailLog().c_str();
      rg_cout << "[  FAILED  ] " << full.c_str() << "\n";
    }
    rg_cout.flush();
  }

  rg_cout << "[==========] " << to_string(total).c_str() << " case(s) ran\n";
  rg_cout << "[  PASSED  ] " << to_string(passed).c_str() << "\n";
  if (!failed.empty()) {
    rg_cout << "[  FAILED  ] " << to_string(failed.size()).c_str() << " case(s):\n";
    for (size_t i = 0; i < failed.size(); ++i)
      rg_cout << "  " << failed[i].c_str() << "\n";
  }
  rg_cout.flush();
  return failed.empty() ? 0 : 1;
}