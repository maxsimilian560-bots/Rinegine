#pragma once
/**
 * @file
 * @brief Tests for WString = Base_String<wchar_t> (include/string.hpp):
 * wide literals, append/compare/find, itows, wide folder API. No std.
 */

RGT_CASE(wstring, ctor_literal) {
  WString s(L"Привет");
  RGT_CHECK(s.size() == 6);
  RGT_CHECK(s[0] == L'П');
  RGT_CHECK(s == L"Привет");
}

RGT_CASE(wstring, empty_c_str) {
  WString e;
  RGT_CHECK(e.empty());
  RGT_CHECK(e.c_str()[0] == 0);
}

RGT_CASE(wstring, ctor_count_char) {
  WString s(4, L'x');
  RGT_CHECK(s.size() == 4);
  RGT_CHECK(s == L"xxxx");
}

RGT_CASE(wstring, ctor_iterators) {
  const wchar_t raw[] = L"abcdef";
  WString s(raw + 1, raw + 4);
  RGT_CHECK(s == L"bcd");
}

RGT_CASE(wstring, append) {
  WString s(L"Привет");
  s += L", мир";
  RGT_CHECK(s.size() == 11);
  RGT_CHECK(s == L"Привет, мир");
  s += L'!';
  RGT_CHECK(s == L"Привет, мир!");
  WString other(L" ok");
  s += other;
  RGT_CHECK(s == L"Привет, мир! ok");
}

RGT_CASE(wstring, compare_and_find) {
  WString a(L"abc");
  WString b(L"abd");
  RGT_CHECK(a != b);
  RGT_CHECK(a < b);
  RGT_CHECK(a.find(L"bc") == 1);
  RGT_CHECK(a.find(L'c') == 2);
  RGT_CHECK(a.starts_with(L"ab"));
  RGT_CHECK(a.substr(1) == L"bc");
}

RGT_CASE(wstring, copy_assign) {
  WString a(L"original");
  WString b(a);
  RGT_CHECK(b == L"original");
  b[0] = L'O';
  RGT_CHECK(a == L"original"); // deep copy
  WString c;
  c = a;
  RGT_CHECK(c == L"original");
}

RGT_CASE(wstring, itows_returns_wstring) {
  // itows(size_t) — реализованная перегрузка (long long объявлен, но не
  // определён; задокументированный пробел ядра).
  WString w = itows(static_cast<size_t>(123));
  RGT_CHECK(w == L"123");
  WString hex = itows(static_cast<size_t>(255), 16);
  RGT_CHECK(hex == L"ff");
}

RGT_CASE(wstring, folder_wide_api) {
  CreateFolder(String(".rgk_tmp"));
  WString dir(L".rgk_tmp/wide_dir");
  RGT_CHECK(CreateFolder(dir));
  RGT_CHECK(isDirectory(dir));
  RGT_CHECK(RemoveFolder(dir));
  RGT_CHECK(!isDirectory(dir));
}

RGT_CASE(wstring, length_counts_wchars) {
  WString s(L"абв");
  RGT_CHECK(s.length() == 3);
  RGT_CHECK(s.size() == 3);
}
