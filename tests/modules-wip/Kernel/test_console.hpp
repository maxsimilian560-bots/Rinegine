#pragma once
/**
 * @file
 * @brief Tests for Console and color helpers (include/console.hpp,
 * src/console.hpp, src/defined.hpp).
 */

RGT_CASE(console, init) {
  RGT_CHECK(Console::Init() == 0);
}

RGT_CASE(console, write) {
  Tests::StdoutCapture cap(String(".rgk_tmp/console_write.txt"));
  RGT_CHECK(Console::Write(String("console-marker")) == 0);
  String out = cap.finish();
  RGT_CHECK(out == "console-marker");
}

RGT_CASE(console, writeline) {
  Tests::StdoutCapture cap(String(".rgk_tmp/console_writeline.txt"));
  RGT_CHECK(Console::WriteLine(String("line-marker")) == 0);
  String out = cap.finish();
  RGT_CHECK(out == "line-marker\n");
}

RGT_CASE(console, color_supported_query) {
  // when stdout is a file (captured), color must be reported unsupported
  Tests::StdoutCapture cap(String(".rgk_tmp/console_color.txt"));
  bool supported = IsColorSupported();
  cap.finish();
  RGT_CHECK(supported == false);
}

RGT_CASE(console, set_color_console) {
  Tests::StdoutCapture cap(String(".rgk_tmp/console_setcolor.txt"));
  SetColorConsole(31);
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("\x1b[31m")));
}

RGT_CASE(console, set_true_color_console) {
  Tests::StdoutCapture cap(String(".rgk_tmp/console_truecolor.txt"));
  SetTrueColorConsole(Kernel::vec3<uint8_t>{ 10, 20, 30 }, C_TEXT);
  SetTrueColorConsole(Kernel::vec3<uint8_t>{ 40, 50, 60 }, C_BACKGROUND);
  SetColorConsole(0);
  String out = cap.finish();
  RGT_CHECK(Tests::Contains(out, String("38;2;10;20;30")));
  RGT_CHECK(Tests::Contains(out, String("48;2;40;50;60")));
}

RGT_CASE(console, snake_aliases) {
  Tests::StdoutCapture cap(String(".rgk_tmp/console_snake.txt"));
  RGT_CHECK(Console::write(String("w")) == 0);
  RGT_CHECK(Console::write_line(String("l")) == 0);
  bool supported = is_color_supported();
  String out = cap.finish();
  RGT_CHECK(out == "wl\n"); // write() adds no newline, write_line() does
  RGT_CHECK(supported == false); // stdout is a file during capture
}
