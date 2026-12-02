#pragma once
/**
 * @file
 * @brief Tests for the own console streams OutStream/InStream
 * (include/console_stream.hpp): g_cout/g_cerr/g_cin, operator<</>>,
 * endl manipulator. No std: capture via the harness, input via C tmpfile.
 */

RGT_CASE(console_stream, out_types) {
  Tests::StdoutCapture cap(String(".rgk_tmp/cs_out.txt"));
  g_cout << "s=" << 42 << " c=" << 'x' << " b=" << true << " f=" << 2.5;
  String out = cap.finish();
  RGT_CHECK(out == "s=42 c=x b=true f=2.5");
}

RGT_CASE(console_stream, out_string_and_null) {
  Tests::StdoutCapture cap(String(".rgk_tmp/cs_str.txt"));
  g_cout << String("own-string") << "|";
  g_cout << static_cast<const char*>(nullptr);
  String out = cap.finish();
  RGT_CHECK(out == "own-string|(null)");
}

RGT_CASE(console_stream, out_endl_flush) {
  Tests::StdoutCapture cap(String(".rgk_tmp/cs_endl.txt"));
  g_cout << "line" << endl;
  String out = cap.finish();
  RGT_CHECK(out == "line\n");
}

RGT_CASE(console_stream, out_raw_write) {
  Tests::StdoutCapture cap(String(".rgk_tmp/cs_raw.txt"));
  g_cout.write("raw", 3);
  g_cout.flush();
  String out = cap.finish();
  RGT_CHECK(out == "raw");
}

RGT_CASE(console_stream, out_on_file) {
  // OutStream over an arbitrary FILE* (not only stdout).
  ::FILE* f = ::tmpfile();
  RGT_REQUIRE(f != nullptr);
  OutStream os(static_cast<void*>(f));
  os << "n=" << 7 << endl;
  ::rewind(f);
  char buf[16] = { 0 };
  size_t n = ::fread(buf, 1, sizeof(buf) - 1, f);
  ::fclose(f);
  RGT_CHECK(n == 4);
  RGT_CHECK(strcmp(buf, "n=7\n") == 0);
}

RGT_CASE(console_stream, in_tokens) {
  ::FILE* f = ::tmpfile();
  RGT_REQUIRE(f != nullptr);
  ::fputs("42 -7 3.5 hello\n", f);
  ::rewind(f);
  InStream in(static_cast<void*>(f));
  int a = 0, b = 0;
  double d = 0;
  String s;
  in >> a >> b >> d >> s;
  ::fclose(f);
  RGT_CHECK(a == 42);
  RGT_CHECK(b == -7);
  RGT_CHECK(d == 3.5);
  RGT_CHECK(s == "hello");
}

RGT_CASE(console_stream, in_wstring_token) {
  ::FILE* f = ::tmpfile();
  RGT_REQUIRE(f != nullptr);
  ::fputs("wide\n", f);
  ::rewind(f);
  InStream in(static_cast<void*>(f));
  WString w;
  in >> w;
  ::fclose(f);
  RGT_CHECK(w == L"wide");
}

RGT_CASE(console_stream, in_skips_whitespace) {
  ::FILE* f = ::tmpfile();
  RGT_REQUIRE(f != nullptr);
  ::fputs(" \t\n  13 \n", f);
  ::rewind(f);
  InStream in(static_cast<void*>(f));
  int v = 0;
  in >> v;
  ::fclose(f);
  RGT_CHECK(v == 13);
}
