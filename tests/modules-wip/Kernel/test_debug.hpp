#pragma once
/**
 * @file
 * @brief Tests for the Debug logging subsystem (include/debug-reserve.hpp,
 * src/debug.hpp).
 *
 * Console output is verified by redirecting stdout into a file and reading
 * it back with FileLoad. Note: Debug::add never accumulates textErr in the
 * current WIP sources, so file logging via update() is inert; that is
 * documented in README.md and update() is only checked for safety here.
 */

RGT_CASE(debug, console_output) {
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_out.txt"));
  Debug::addl(String("debug-marker-xyz"), Log::INFO, true, "testfile", 123);
  String out = cap.finish();
  RGT_CHECK(out.size() > 0);
  RGT_CHECK(Tests::Contains(out, String("debug-marker-xyz")));
  RGT_CHECK(Tests::Contains(out, String("Info")));
  RGT_CHECK(Tests::Contains(out, String("testfile:123")));
}

RGT_CASE(debug, all_levels_print) {
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_levels.txt"));
  uint8_t saved_level = Debug::Log_Level;
  Debug::Log_Level = 5;
  Debug::addl(String("m-critical"), Log::CRITICAL, true, "f", 1);
  Debug::addl(String("m-error"), Log::ERR, true, "f", 2);
  Debug::addl(String("m-warning"), Log::WARNING, true, "f", 3);
  Debug::addl(String("m-info"), Log::INFO, true, "f", 4);
  Debug::addl(String("m-debug"), Log::DEBUG, true, "f", 5);
  Debug::addl(String("m-memory"), Log::MEM, true, "f", 6);
  Debug::Log_Level = saved_level;
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("m-critical")));
  RGT_CHECK(Tests::Contains(out, String("m-error")));
  RGT_CHECK(Tests::Contains(out, String("m-warning")));
  RGT_CHECK(Tests::Contains(out, String("m-info")));
  RGT_CHECK(Tests::Contains(out, String("m-debug")));
  RGT_CHECK(Tests::Contains(out, String("m-memory")));
  RGT_CHECK(Tests::Contains(out, String("Critical Error")));
  RGT_CHECK(Tests::Contains(out, String("Memory")));
}

RGT_CASE(debug, level_filtering) {
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_filter.txt"));
  uint8_t saved_level = Debug::Log_Level;
  Debug::Log_Level = Log::ERR; // only CRITICAL and ERR pass
  Debug::addl(String("filtered-debug"), Log::DEBUG, true, "f", 1);
  Debug::addl(String("filtered-info"), Log::INFO, true, "f", 2);
  Debug::addl(String("passed-error"), Log::ERR, true, "f", 3);
  Debug::Log_Level = saved_level;
  String out = cap.finish();
  RGT_CHECK(!Tests::Contains(out, String("filtered-debug")));
  RGT_CHECK(!Tests::Contains(out, String("filtered-info")));
  RGT_CHECK(Tests::Contains(out, String("passed-error")));
}

RGT_CASE(debug, no_print_option) {
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_noprint.txt"));
  Debug::addl(String("silent-marker"), Log::INFO, false, "f", 1);
  String out = cap.finish();
  RGT_CHECK(!Tests::Contains(out, String("silent-marker")));
}

RGT_CASE(debug, log_path_format) {
  Debug::init();
  String path = Debug::log_path();
  RGT_CHECK(!path.empty());
  RGT_CHECK(Tests::Contains(path, String("log_")));
  RGT_CHECK(Tests::Contains(path, String(".txt")));
}

RGT_CASE(debug, critical_no_close) {
  // no_close() is set by the driver; a CRITICAL record must not terminate
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_critical.txt"));
  Debug::addl(String("critical-marker"), Log::CRITICAL, true, "f", 1);
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("critical-marker")));
  // still alive: logging continues to work after a CRITICAL record
  Tests::StdoutCapture cap2(String(".rgk_tmp/debug_after_critical.txt"));
  Debug::addl(String("after-critical"), Log::INFO, true, "f", 2);
  RGT_CHECK(Tests::Contains(cap2.finish(), String("after-critical")));
}

RGT_CASE(debug, null_text) {
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_null.txt"));
  Debug::addl(static_cast<const char*>(nullptr), Log::INFO, true, nullptr, -1);
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("No text entered")));
}

RGT_CASE(debug, std_string_overload) {
  // exercises the std_string_like template -> StdStringViewLike path
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_stdstring.txt"));
  Debug::addl(std::string("std-string-marker"), Log::INFO, true, "f", 7);
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("std-string-marker")));
  RGT_CHECK(Tests::Contains(out, String("f:7")));
}

RGT_CASE(debug, update_safe) {
  Debug::init();
  Debug::update(); // textErr is empty in current sources: must be a no-op
  Debug::update(); // repeated call is safe too
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_after_update.txt"));
  Debug::addl(String("after-update"), Log::INFO, true, "f", 3);
  RGT_CHECK(Tests::Contains(cap.finish(), String("after-update")));
}

RGT_CASE(debug, open_shell_flag) {
  Debug::open_shell(false);
  Debug::open_log_after_error(false);
  Debug::open_shell(true);
  Debug::open_log_after_error(true);
  Debug::open_shell(false); // leave disabled for the rest of the run
  // logging still works after toggling the shell/log flags
  Tests::StdoutCapture cap(String(".rgk_tmp/debug_after_flags.txt"));
  Debug::addl(String("after-flags"), Log::INFO, true, "f", 4);
  RGT_CHECK(Tests::Contains(cap.finish(), String("after-flags")));
}
