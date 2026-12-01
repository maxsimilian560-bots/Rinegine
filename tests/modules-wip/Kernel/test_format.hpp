#pragma once
/**
 * @file
 * @brief Тесты собственного формат-движка Kernel::FormatToN/Buffer
 * (замена std::format): {} / {:d} / {:#x}, escape, truncation.
 */

RGT_CASE(format, decimal) {
  Buffer<64> a("{:d}", 42);
  RGT_CHECK(String(a.c_str()) == "42");
  Buffer<64> b("{:d}", -123);
  RGT_CHECK(String(b.c_str()) == "-123");
  Buffer<64> c("{}", 0);
  RGT_CHECK(String(c.c_str()) == "0");
}

RGT_CASE(format, hex) {
  Buffer<64> a("{:#x}", 255);
  RGT_CHECK(String(a.c_str()) == "0xff");
  Buffer<64> b("{:#x}", 0);
  RGT_CHECK(String(b.c_str()) == "0x0");
  Buffer<64> c("{:x}", 4096);
  RGT_CHECK(String(c.c_str()) == "1000");
}

RGT_CASE(format, plain_and_string) {
  Buffer<64> a("{}", 100);
  RGT_CHECK(String(a.c_str()) == "100");
  Buffer<64> b("{}", "hi");
  RGT_CHECK(String(b.c_str()) == "hi");
  Buffer<64> c("{}", String("world"));
  RGT_CHECK(String(c.c_str()) == "world");
}

RGT_CASE(format, mixed) {
  Buffer<128> a("a={:d} b={:#x} c={}", 1, 255, "x");
  RGT_CHECK(String(a.c_str()) == "a=1 b=0xff c=x");
}

RGT_CASE(format, escape) {
  Buffer<64> a("{{}}");
  RGT_CHECK(String(a.c_str()) == "{}");
  Buffer<64> b("{{{}}}", 5);
  RGT_CHECK(String(b.c_str()) == "{5}");
}

RGT_CASE(format, bool_char) {
  Buffer<64> a("{} {}", true, 'A');
  RGT_CHECK(String(a.c_str()) == "true A");
  Buffer<64> b("{}", false);
  RGT_CHECK(String(b.c_str()) == "false");
}

RGT_CASE(format, float) {
  Buffer<64> a("{}", 0.5);
  RGT_CHECK(String(a.c_str()) == "0.5");
}

RGT_CASE(format, large_uint) {
  Buffer<64> a("{}", static_cast<uint64_t>(18446744073709551615ULL));
  RGT_CHECK(String(a.c_str()) == "18446744073709551615");
}

RGT_CASE(format, truncation) {
  Buffer<8> a("{}", "abcdefghij");
  RGT_CHECK(a.size() <= 7);
  RGT_CHECK(a.c_str()[a.size()] == '\0');
  Buffer<8> b("{:d}", 123456789);
  RGT_CHECK(b.size() <= 7);
}

RGT_CASE(format, format_to_n_direct) {
  char buf[32];
  const size_t n = FormatToN(buf, sizeof(buf), "x={:d}", 7);
  buf[n] = 0;
  RGT_CHECK(n == 3);
  RGT_CHECK(String(buf) == "x=7");
}