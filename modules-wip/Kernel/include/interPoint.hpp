#pragma once
/**
 * @file
 * @brief Framework entry point function and library checks
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

/** @cond INTERNAL_LINK_CHECKS */

#include "other-include.hpp"

namespace Rinegine::LinkTest::Kernel {

#if defined(_WIN32) && (defined(_MSC_VER) || (defined(__clang__) && !defined(__MINGW32__)))
#pragma comment(linker, "/FAILIFMISMATCH:RINEGINE_KERNEL_LINKED=1")
  void ERROR_likely_you_forgot_to_link_lrg_kernel();
#elif defined(__clang__)
  // Clang's integrated assembler accepts decorative symbol names; the
  // message is printed by the linker when the kernel library is missing.
  void ERROR_likely_you_forgot_to_link_lrg_kernel() __asm__(
    "\n\n\033[1;31m============================================================\n"
    "❌ RINEGINE LINK ERROR:\n"
    "👉 \033[1;4mYou forgot to link the kernel library: -lrg-kernel\033[0m\033[1;31m 👈\n"
    "============================================================\033[0m\n\n"
  );
#else
  // GNU as rejects ANSI escape sequences in symbol names, so GCC/MinGW
  // get a plain symbol (the link error is still reported, just without
  // the decorative banner).
  void ERROR_likely_you_forgot_to_link_lrg_kernel();
#endif

  struct LinkChecker {
    inline LinkChecker() {
      ERROR_likely_you_forgot_to_link_lrg_kernel();
    }
  };
}


/** @endcond */
#ifndef RinegineLib
namespace Rinegine::Kernel {}
int rg_main();
int main(int argc, char* argv[]) {
  [[maybe_unused]] Rinegine::LinkTest::Kernel::LinkChecker __link_check;
  return Rinegine::Kernel::EntryPoint(argc, argv, Rinegine::Kernel::rg_main);
}
#endif

// Convenience entry spellings (additive; defining rg_main() directly keeps
// working). RG_MAIN() { ... } is sugar for int Rinegine::Kernel::rg_main().
#define RG_MAIN() int Rinegine::Kernel::rg_main()

namespace Rinegine::Kernel {
  int EntryPoint(int argc, char* argv[], int (*own_main)());
  // Run the framework entry point with an explicit user function, for
  // users who prefer to write their own main().
  inline int Run(int argc, char* argv[], int (*user_main)()) {
    return EntryPoint(argc, argv, user_main);
  }
}

