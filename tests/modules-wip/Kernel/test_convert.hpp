#pragma once
/**
 * @file
 * @brief Tests for Converter UTF-8 <-> UTF-16 primitives
 * (include/convert.hpp).
 *
 * On Linux the Win32-named wrappers (utf8_to_utf16 / utf16_to_utf8) call
 * MultiByteToWideChar / WideCharToMultiByte, which do not exist here, so
 * the tests drive the actual Linux implementations directly:
 * Converter::multi_byte_to_wide_char / wide_char_to_multi_byte.
 */

RGT_CASE(convert, ascii) {
  char16_t wide[8] = {};
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, "Hi", 2, wide, 8);
  RGT_CHECK(n == 2);
  RGT_CHECK(wide[0] == u'H');
  RGT_CHECK(wide[1] == u'i');

  char back[8] = {};
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, wide, 2, back, 8, nullptr, nullptr);
  RGT_CHECK(m == 2);
  RGT_CHECK(std::strncmp(back, "Hi", 2) == 0);
}

RGT_CASE(convert, cyrillic_2byte) {
  // "привет" = D0 BF D1 80 D0 B8 D0 B2 D0 B5 D1 82
  const char* src = "\xd0\xbf\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82";
  char16_t wide[16] = {};
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, src, 12, wide, 16);
  RGT_REQUIRE(n == 6);
  RGT_CHECK(wide[0] == 0x043F); // п
  RGT_CHECK(wide[1] == 0x0440); // р
  RGT_CHECK(wide[2] == 0x0438); // и
  RGT_CHECK(wide[3] == 0x0432); // в
  RGT_CHECK(wide[4] == 0x0435); // е
  RGT_CHECK(wide[5] == 0x0442); // т

  char back[16] = {};
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, wide, 6, back, 16, nullptr, nullptr);
  RGT_CHECK(m == 12);
  RGT_CHECK(std::memcmp(back, src, 12) == 0);
}

RGT_CASE(convert, cjk_3byte) {
  const char* src = "\xe6\xbc\xa2"; // 漢 U+6F22
  char16_t wide[4] = {};
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, src, 3, wide, 4);
  RGT_CHECK(n == 1);
  RGT_CHECK(wide[0] == 0x6F22);

  char back[8] = {};
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, wide, 1, back, 8, nullptr, nullptr);
  RGT_CHECK(m == 3);
  RGT_CHECK(std::memcmp(back, src, 3) == 0);
}

RGT_CASE(convert, emoji_surrogates) {
  const char* src = "\xf0\x9f\x91\x89"; // 👉 U+1F449
  char16_t wide[4] = {};
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, src, 4, wide, 4);
  RGT_REQUIRE(n == 2);
  RGT_CHECK(wide[0] == 0xD83D);
  RGT_CHECK(wide[1] == 0xDC49);

  char back[8] = {};
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, wide, 2, back, 8, nullptr, nullptr);
  RGT_CHECK(m == 4);
  RGT_CHECK(std::memcmp(back, src, 4) == 0);
}

RGT_CASE(convert, count_only_mode) {
  // null output buffer: return the required size without writing
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, "abc", 3, nullptr, 0);
  RGT_CHECK(n == 3);
  const char16_t wide[] = { 0x043F, 0x0440 };
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, wide, 2, nullptr, 0, nullptr, nullptr);
  RGT_CHECK(m == 4);
}

RGT_CASE(convert, null_terminated_mode) {
  char16_t wide[8] = {};
  int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, "ab", -1, wide, 8);
  RGT_CHECK(n == 3); // includes the terminator
  RGT_CHECK(wide[2] == 0);

  const char16_t src[] = { u'a', u'b', 0 };
  char back[8] = {};
  int m = Converter::wide_char_to_multi_byte(CP_UTF8, 0, src, -1, back, 8, nullptr, nullptr);
  RGT_CHECK(m == 3);
  RGT_CHECK(back[2] == '\0');
}

RGT_CASE(convert, invalid_codepage) {
  char16_t wide[4] = {};
  RGT_CHECK(Converter::multi_byte_to_wide_char(1251, 0, "abc", 3, wide, 4) == 0);
  char back[4] = {};
  RGT_CHECK(Converter::wide_char_to_multi_byte(1251, 0, u"abc", 3, back, 4, nullptr, nullptr) == 0);
}

RGT_CASE(convert, small_buffer) {
  char16_t wide[1] = {};
  RGT_CHECK(Converter::multi_byte_to_wide_char(CP_UTF8, 0, "abc", 3, wide, 1) == 0);
  char back[1] = {};
  RGT_CHECK(Converter::wide_char_to_multi_byte(CP_UTF8, 0, u"abc", 3, back, 1, nullptr, nullptr) == 0);
}

RGT_CASE(convert, default_char_rejected) {
  char back[8] = {};
  int used = 0;
  RGT_CHECK(Converter::wide_char_to_multi_byte(CP_UTF8, 0, u"abc", 3, back, 8, "?", &used) == 0);
}
