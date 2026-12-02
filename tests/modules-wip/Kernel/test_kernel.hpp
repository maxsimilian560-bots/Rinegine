#pragma once
/**
 * @file
 * @brief Tests for kernel-level services: EarlyInit, EntryPoint/Main,
 * string helpers, TryCatch, RG_CMD, version, key state, fill/move helpers
 * (src/earlyinit.hpp, src/defined.hpp, src/main.hpp, src/version.hpp,
 * include/kernel.hpp, include/general.hpp).
 */

// Definitions from src/defined.hpp (not declared in the public headers).
namespace Rinegine {
  extern int RG_KEYS[350];
  extern int RG_KEYS_TEST[350];
}
using Rinegine::RG_KEYS;
using Rinegine::RG_KEYS_TEST;

RGT_CASE(kernel, early_init_called) {
  // The library's constructor(101) must have called our strong EarlyInit
  // override before main() started.
  RGT_CHECK(Tests::EarlyInitCalled());
}

RGT_CASE(kernel, entry_point_arguments) {
  RGT_REQUIRE(Main::Arguments.size() >= 1);
  RGT_CHECK(!Main::Arguments[0].empty());
  RGT_CHECK(RG_IsFile(Main::Arguments[0])); // argv[0] is the test binary
}

RGT_CASE(kernel, main_folder) {
  RGT_CHECK(!Main::Folder.empty());
  // Folder — каталог программы с завершающим разделителем.
  const String& exe = Main::Arguments[0];
  size_t last = 0;
  for (size_t i = 0; i < exe.size(); ++i)
    if (exe[i] == '/' || exe[i] == '\\') last = i + 1;
  String expected = (last > 0) ? exe.substr(0, last) : String("./");
  RGT_CHECK(Main::Folder == expected);
}

RGT_CASE(kernel, tolowstr) {
  RGT_CHECK(tolowstr(String("HeLLo")) == "hello");
  RGT_CHECK(tolowstr(String("ABC123")) == "abc123");
  RGT_CHECK(tolowstr(String("")) == "");
}

RGT_CASE(kernel, is_substring_at) {
  // Linux semantics: prefix match
  RGT_CHECK(isSubstringAt(String("hel"), String("hello")) == true);
  RGT_CHECK(isSubstringAt(String("hello"), String("hello")) == true);
  RGT_CHECK(isSubstringAt(String("ell"), String("hello")) == false);
  RGT_CHECK(isSubstringAt(String("hello!"), String("hello")) == false);
  RGT_CHECK(isSubstringAt(String(""), String("hello")) == true);
  RGT_CHECK(isSubstringAt('h', String("hello")) == true);
  RGT_CHECK(isSubstringAt('e', String("hello")) == false);
}

RGT_CASE(kernel, try_catch_success) {
  int ran = 0;
  int rc = TryCatch([&ran]() { ran = 1; });
  RGT_CHECK(rc == 0);
  RGT_CHECK(ran == 1);
}

RGT_CASE(kernel, try_catch_string) {
  // the catch path logs and probes the log via RG_CMD; capture the noise
  Tests::StdoutCapture cap(String(".rgk_tmp/kernel_trycatch.txt"));
  int rc = TryCatch([]() { throw String("test-error"); });
  cap.finish();
  RGT_CHECK(rc == 1);
}

RGT_CASE(kernel, rg_cmd) {
  RGT_CHECK(RG_CMD(String("true"), false) == 0);
  RGT_CHECK(RG_CMD(String("false"), false) != 0);
}

RGT_CASE(kernel, get_version) {
  int major = -1, minor = -1, patch = -1, wip = -1;
  GetVersion(major, minor, patch, wip);
  RGT_CHECK(major == RG_V_MAJOR);
  RGT_CHECK(minor == RG_V_MINOR);
  RGT_CHECK(patch == RG_V_PATCH);
  RGT_CHECK(wip == RG_V_WIP);

  int m2 = -1, n2 = -1, p2 = -1;
  GetVersion(m2, n2, p2);
  RGT_CHECK(m2 == major);
  RGT_CHECK(n2 == minor);
  RGT_CHECK(p2 == patch);

  RGT_CHECK(strcmp(VERSION, "0.3.0") == 0);
  RGT_CHECK(strcmp(EDITION, "Beginning") == 0);
}

RGT_CASE(kernel, key_is_sticky) {
  RG_KEYS[7] = 1;
  RGT_CHECK(KeyIs(7, false) == 1);
  RGT_CHECK(RG_KEYS[7] == 1); // non-sticky keeps state
  RGT_CHECK(KeyIs(7, true) == 1);
  RGT_CHECK(RG_KEYS[7] == 0); // sticky consumes state
  RGT_CHECK(KeyIs(7, true) == 0);

  RG_KEYS[8] = 1;
  RGT_CHECK(KeyIsPress(8, false) == 1);
  RGT_CHECK(KeyIsPress(8, true) == 1);
  RGT_CHECK(KeyIsPress(8, true) == 0);

  RG_KEYS_TEST[9] = 2;
  RGT_CHECK(TestKeyIs(9, true) == 2);
  RGT_CHECK(RG_KEYS_TEST[9] == 1);
}

RGT_CASE(kernel, fill_helpers) {
  int arr[4] = {};
  s_fill(arr, 4, 9);
  for (int i = 0; i < 4; ++i) RGT_CHECK(arr[i] == 9);

  int counter = 0;
  s_fill_func(arr, 4, [&counter]() { return counter++; });
  RGT_CHECK(arr[0] == 0);
  RGT_CHECK(arr[3] == 3);

  int range[3] = {};
  s_fill(range, range + 3, 5);
  RGT_CHECK(range[2] == 5);
}

RGT_CASE(kernel, move_helper) {
  String a("movable");
  String b = s_move(a);
  RGT_CHECK(b == "movable");
  int x = 3;
  int&& rx = s_move(x); // s_move is a static_cast to T&&
  RGT_CHECK(rx == 3);
  RGT_CHECK(&rx == &x);
}

RGT_CASE(kernel, error_struct) {
  Error e(6);
  RGT_CHECK(static_cast<int>(e) == 6);
  RGT_CHECK(strcmp(Error::Code[7], "File not found.") == 0);
  Error own(-1);
  RGT_CHECK(static_cast<int>(own) == Error::RG_OWN_ERROR);
}

RGT_CASE(kernel, nop) {
  // nop() vs nop(...) is ambiguous for a zero-argument call on GCC,
  // so exercise the variadic overload only.
  int x = 5;
  nop(0);
  nop(x);
  nop(1, 2, 3);
  RGT_CHECK(x == 5); // nop must not modify its arguments
}
