#pragma once
/**
 * @file
 * @brief Tests for integer decoding helpers itos / itoa / itows
 * (src/decode.hpp, declared in include/kernel.hpp).
 */

RGT_CASE(decode, itos_bases) {
  RGT_CHECK(itos(0) == "0");
  RGT_CHECK(itos(42) == "42");
  RGT_CHECK(itos(255, 16) == "ff");
  RGT_CHECK(itos(10, 2) == "1010");
  RGT_CHECK(itos(35, 36) == "z");
  RGT_CHECK(itos(100, 8) == "144");
  RGT_CHECK(itos(123456789) == "123456789");
}

RGT_CASE(decode, itos_invalid_base) {
  RGT_CHECK(itos(5, 1).empty());
  RGT_CHECK(itos(5, 37).empty());
  RGT_CHECK(itos(5, 0).empty());
}

RGT_CASE(decode, itoa_with_buffer) {
  char buf[64];
  RGT_CHECK(std::strcmp(itoa(123, 10, buf), "123") == 0);
  RGT_CHECK(std::strcmp(itoa(-45, 10, buf), "-45") == 0);
  RGT_CHECK(std::strcmp(itoa(0, 10, buf), "0") == 0);
  RGT_CHECK(std::strcmp(itoa(255, 16, buf), "ff") == 0);
  RGT_CHECK(std::strcmp(itoa(-255, 16, buf), "-ff") == 0);
  RGT_CHECK(std::strcmp(itoa(10, 2, buf), "1010") == 0);
}

RGT_CASE(decode, itoa_invalid_base) {
  char buf[8] = "x";
  itoa(5, 1, buf);
  RGT_CHECK(buf[0] == '\0');
  itoa(5, 37, buf);
  RGT_CHECK(buf[0] == '\0');
}

RGT_CASE(decode, itows_basic) {
  RGT_CHECK(itows(static_cast<size_t>(0)) == L"0");
  RGT_CHECK(itows(static_cast<size_t>(255), 16) == L"ff");
  RGT_CHECK(itows(static_cast<size_t>(10), 2) == L"1010");
  RGT_CHECK(itows(static_cast<size_t>(5), 1).empty());
}
