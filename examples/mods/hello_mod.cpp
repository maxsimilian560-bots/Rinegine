/**
 * @file
 * @brief Example mod for the Kernel mod system.
 *
 * Built as a shared library (libhello_mod.so / hello_mod.dll) and loaded
 * through a Meta config — see tests/modules-wip/Kernel/test_mods.hpp.
 * Exports the mod entry points (extern "C") plus one custom function.
 *
 * Build (Linux):
 *   clang++ -std=c++23 -O2 -shared -fPIC examples/mods/hello_mod.cpp \
 *     -o tests/modules-wip/Kernel/build/libhello_mod.so
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace {
  int g_init_calls = 0;
  int g_shutdown_calls = 0;
}

extern "C" int rg_mod_init() {
  ++g_init_calls;
  return 0;
}

extern "C" const char* rg_mod_name() {
  return "hello_mod";
}

extern "C" void rg_mod_shutdown() {
  ++g_shutdown_calls;
}

/// Custom export resolved through Mod::symbol.
extern "C" int rg_mod_add(int a, int b) {
  return a + b;
}

/// Test observability: how many times init/shutdown ran.
extern "C" int rg_mod_init_calls() {
  return g_init_calls;
}

extern "C" int rg_mod_shutdown_calls() {
  return g_shutdown_calls;
}