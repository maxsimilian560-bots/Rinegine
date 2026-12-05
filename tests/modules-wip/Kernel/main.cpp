/**
 * @file
 * @brief Test driver for the Rinegine WIP Kernel tools (modules-wip/Kernel).
 *
 * Build (GCC, see build.sh):  ./tests/modules-wip/Kernel/build.sh
 * Build (clang/rgcmd):        echo tests/modules-wip/Kernel/kernel_tests.rgset | ./bin/rgcmd
 *
 * Run without arguments to execute every test; pass suite names ("array",
 * "string", ...) or full case names ("array.array_end_back") to run a
 * subset. --list prints all registered cases, --help prints usage.
 *
 * Exit codes: 0 all passed, 1 failures, 2 bad usage / unknown filter.
 */

#define RG_DEBUG
#include <Rinegine/Kernel>
#include <Rinegine/Shorts>

#include "harness.hpp"

using namespace Rinegine::Kernel;
namespace Kernel = Rinegine::Kernel;
namespace Log = Rinegine::Log;
using Rinegine::BYTE;
using Rinegine::Error;
using Rinegine::TryCatch;
using Rinegine::GetVersion;
using Rinegine::VERSION;
using Rinegine::EDITION;
using Rinegine::C_TEXT;
using Rinegine::C_BACKGROUND;
using Rinegine::nop;
using Rinegine::bvec2;
using Rinegine::bvec3;
using Rinegine::bvec4;

namespace Rinegine::Kernel::Tests {
  inline bool& EarlyInitCalled() {
    static bool called = false;
    return called;
  }
}

#include "test_array.hpp"
#include "test_string.hpp"
#include "test_list.hpp"
#include "test_vec.hpp"
#include "test_matrix.hpp"
#include "test_buffer.hpp"
#include "test_allocator.hpp"
#include "test_safe_allocator.hpp"
#include "test_allocator_safe.hpp"
#include "test_stream.hpp"
#include "test_iostream.hpp"
#include "test_fstream.hpp"
#include "test_files.hpp"
#include "test_folder.hpp"
#include "test_convert.hpp"
#include "test_decode.hpp"
#include "test_debug.hpp"
#include "test_console.hpp"
#include "test_systime.hpp"
#include "test_util.hpp"
#include "test_algo.hpp"
#include "test_kernel.hpp"
#include "test_frontend.hpp"
#include "test_char_traits.hpp"
#include "test_logpost.hpp"
#include "test_meta.hpp"
#include "test_mods.hpp"
#include "test_regressions.hpp"
#include "test_improvements.hpp"
#include "test_pointer.hpp"
#include "test_map.hpp"
#include "test_argreader.hpp"
#include "test_atomic.hpp"
#include "test_mutex.hpp"
#include "test_thread.hpp"
#include "test_format.hpp"
#include "test_console_stream.hpp"
#include "test_action.hpp"
#include "test_wstring.hpp"
#include "test_initializer_list.hpp"
#include "test_concepts.hpp"

// Strong override of the weak EarlyInit() from src/earlyinit.hpp; the
// library's constructor(101) must call it before main() starts.
namespace Rinegine::Kernel {
  void EarlyInit() { Tests::EarlyInitCalled() = true; }
}

// Initialize the kernel Allocator before main() with stdout muted, so early
// framework log output does not pollute test output (EntryPoint's later
// init() call then becomes a no-op). The "Allocator is init!" banner itself
// is gated into the MEM log channel (see allocator.init_banner_gated).
namespace {
  struct QuietAllocatorBoot {
    QuietAllocatorBoot() {
      fflush(stdout);
      int saved = dup(1);
      int nullfd = open("/dev/null", O_WRONLY);
      if (nullfd >= 0) {
        dup2(nullfd, 1);
        close(nullfd);
      }
      Allocator::GetDefault().init();
      fflush(stdout);
      if (saved >= 0) {
        dup2(saved, 1);
        close(saved);
      }
    }
  };
  QuietAllocatorBoot quiet_boot;
}

int Rinegine::Kernel::rg_main() {
  using namespace Rinegine::Kernel;
  using namespace Rinegine::Kernel::Tests;

  Debug::no_close();
  Debug::open_shell(false);

  Array<String> filters;
  bool want_list = false;
  bool want_help = false;
  for (size_t i = 1; i < Main::Arguments.size(); ++i) {
    const String& arg = Main::Arguments[i];
    if (arg == "--list") want_list = true;
    else if (arg == "--help" || arg == "-h") want_help = true;
    else filters.push_back(arg);
  }

  Entry* all = CaseStorage();
  size_t all_count = CaseCount();

  if (want_help) {
    rg_cout <<
      "Usage: kernel_tests [suite|suite.case ...] [--list] [--help]\n"
      "  no arguments      run every test\n"
      "  suite             run all cases of a suite (e.g. array)\n"
      "  suite.case        run a single case (e.g. array.array_end_back)\n"
      "  --list            list all registered cases\n";
    return 0;
  }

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
    for (size_t f = 0; f < filters.size(); ++f) {
      if (filters[f] == all[i].suite || filters[f] == full)
        selected[i] = true;
    }
  }

  for (size_t f = 0; f < filters.size(); ++f) {
    bool matched = false;
    for (size_t i = 0; i < all_count; ++i) {
      String full = String(all[i].suite) + "." + all[i].name;
      if (filters[f] == all[i].suite || filters[f] == full)
        matched = true;
    }
    if (!matched) {
      rg_cout << "Unknown filter: " << filters[f].c_str() << "\n"
        "Run with --list to see available suites and cases.\n";
      return 2;
    }
  }

  size_t total = 0;
  for (size_t i = 0; i < all_count; ++i)
    if (selected[i]) ++total;

  rg_cout << "[==========] Rinegine WIP Kernel tests: " << to_string(total).c_str()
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
    catch (Abort&) {
      // failure already recorded by RGT_REQUIRE
    }
    catch (const String& s) {
      ++CurrentFailures();
      CurrentFailLog() += String("    unexpected String exception: ") + s + "\n";
    }
    catch (const char* s) {
      ++CurrentFailures();
      CurrentFailLog() += String("    unexpected exception: ") + s + "\n";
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

  RemoveFolder(String(".rgk_tmp"));

  return failed.empty() ? 0 : 1;
}
