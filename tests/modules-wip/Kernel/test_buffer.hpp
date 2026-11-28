#pragma once
/**
 * @file
 * @brief Tests for Buffer<MAX_CAPACITY> (include/buffer.hpp).
 */

RGT_CASE(buffer, default_empty) {
  Buffer<64> b;
  RGT_CHECK(b.empty());
  RGT_CHECK(b.size() == 0);
  RGT_CHECK(std::strcmp(b.c_str(), "") == 0);
  RGT_CHECK(b.data() != nullptr);
}

RGT_CASE(buffer, format_ctor) {
  Buffer<64> b("x={}", 42);
  RGT_CHECK(b.size() == 4);
  RGT_CHECK(std::strcmp(b.c_str(), "x=42") == 0);
  RGT_CHECK(!b.empty());

  Buffer<128> multi("{}-{}-{}", 1, 2, 3);
  RGT_CHECK(std::strcmp(multi.c_str(), "1-2-3") == 0);
  RGT_CHECK(multi.size() == 5);
}

RGT_CASE(buffer, format_truncation) {
  Buffer<8> b("{}", 123456789);
  RGT_CHECK(b.size() == 7); // capacity minus terminator
  RGT_CHECK(std::strcmp(b.c_str(), "1234567") == 0);
}

RGT_CASE(buffer, resize) {
  Buffer<64> b("abcd");
  RGT_CHECK(b.size() == 4);
  b.resize(2);
  RGT_CHECK(b.size() == 2);
  RGT_CHECK(std::strcmp(b.c_str(), "ab") == 0);
  b.resize(0);
  RGT_CHECK(b.empty());
}

RGT_CASE(buffer, raw_access) {
  Buffer<16> b;
  b.resize(4);
  b.data()[0] = 'a';
  b.data()[1] = 'b';
  b.data()[2] = 'c';
  b.data()[3] = 'd';
  RGT_CHECK(std::strcmp(b.c_str(), "abcd") == 0);
  RGT_CHECK(b.data()[3] == 'd');
}

RGT_CASE(buffer, conversions) {
  Buffer<32> b("conv");
  const char* cs = b;
  RGT_CHECK(std::strcmp(cs, "conv") == 0);
  char* ms = b;
  ms[0] = 'C';
  RGT_CHECK(std::strcmp(b.c_str(), "Conv") == 0);
  const BYTE* bytes = b;
  RGT_CHECK(bytes[0] == static_cast<BYTE>('C'));
  void* vp = b;
  RGT_CHECK(vp == b.data());
}
