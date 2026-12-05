/**
 * @file
 * @brief Test driver for the Rinegine WIP Sound module (modules-wip/Sound).
 *
 * Build (clang, see build.sh): ./tests/modules-wip/Sound/build.sh
 *
 * Run without arguments to execute every test; pass suite names ("dsp_math",
 * ...) or full case names ("dsp_math.pan_equal_power") to run a subset.
 * --list prints all registered cases, --help prints usage.
 *
 * Exit codes: 0 all passed, 1 failures, 2 bad usage / unknown filter.
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/Kernel>

// Модуль целиком: DSP + форматы + бэкенды + микшер + сущности.
#include <Rinegine/WIP/Sound>

// Shorts подключается ПОСЛЕ модулей: гарды RINEGINE_W* включают алиасы K/S.
#include <Rinegine/Shorts>

// Алиас S из Shorts указывает именно на Sound (compile-time проверка).
static_assert(Rinegine::Kernel::Util::is_same_v<rg::S::AudioScene, Rinegine::Sound::AudioScene>);

#include "harness.hpp"

using namespace Rinegine::Kernel;
using namespace Rinegine::Sound;
using namespace Rinegine::Sound::Tests;
using Rinegine::BYTE;
namespace Kernel = Rinegine::Kernel;
namespace Sound = Rinegine::Sound;

#include "test_dsp_math.hpp"
#include "test_dsp_filter.hpp"
#include "test_dsp_reverb.hpp"
#include "test_dsp_hrtf.hpp"
#include "test_dsp_delay.hpp"
#include "test_dsp_compressor.hpp"
#include "test_hrtf_dataset.hpp"
#include "test_formats.hpp"
#include "test_midi.hpp"
#include "test_soundfont.hpp"
#include "test_synth.hpp"
#include "test_mixer.hpp"
#include "test_effects.hpp"
#include "test_entities.hpp"
#include "test_backend_alsa.hpp"

// Initialize the kernel Allocator before main() with stdout muted (same
// pattern as the Kernel/Graphics tests).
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
  using namespace Rinegine::Sound::Tests;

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
      "Usage: sound_tests [suite|suite.case ...] [--list] [--help]\n"
      "  no arguments      run every test\n"
      "  suite             run all cases of a suite (e.g. dsp_math)\n"
      "  suite.case        run a single case (e.g. dsp_math.pan_equal_power)\n"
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

  rg_cout << "[==========] Rinegine WIP Sound tests: " << to_string(total).c_str()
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
      // failure already recorded by RST_REQUIRE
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

  return failed.empty() ? 0 : 1;
}