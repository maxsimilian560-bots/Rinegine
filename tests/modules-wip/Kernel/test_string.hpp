#pragma once
/**
 * @file
 * @brief Tests for Base_String<char> / String and to_string
 * (include/string.hpp).
 */

RGT_CASE(string, ctor_cstr) {
  String s("Hello");
  RGT_CHECK(s.size() == 5);
  RGT_CHECK(s == "Hello");
  RGT_CHECK(std::strcmp(s.c_str(), "Hello") == 0);

  String empty;
  RGT_CHECK(empty.empty());
  RGT_CHECK(empty.size() == 0);
  RGT_CHECK(empty.c_str() != nullptr);
  RGT_CHECK(empty == "");

  String from_null(static_cast<const char*>(nullptr));
  RGT_CHECK(from_null.empty());
}

RGT_CASE(string, ctor_fill) {
  String s(5, 'x');
  RGT_REQUIRE(s.size() == 5);
  RGT_CHECK(s == "xxxxx");
  String zero(0, 'y');
  RGT_CHECK(zero.empty());
}

RGT_CASE(string, ctor_iterators) {
  const char raw[] = "abcdef";
  String s(raw + 1, raw + 4);
  RGT_CHECK(s == "bcd");
  RGT_CHECK(s.size() == 3);
}

RGT_CASE(string, ctor_std_string) {
  std::string src = "from std";
  String s(src);
  RGT_CHECK(s == "from std");
  RGT_CHECK(s.size() == 8);

  std::string empty_src;
  String empty(empty_src);
  RGT_CHECK(empty.empty());
}

RGT_CASE(string, copy_assign) {
  String a("original");
  String b(a);
  RGT_CHECK(b == "original");
  b[0] = 'O';
  RGT_CHECK(a == "original"); // deep copy

  String c;
  c = a;
  RGT_CHECK(c == "original");
  c = "replaced";
  RGT_CHECK(c == "replaced");
  c = String("again");
  RGT_CHECK(c == "again");
}

RGT_CASE(string, concat) {
  String s = "Hello";
  s += ", ";
  s += String("World");
  RGT_CHECK(s == "Hello, World");
  RGT_CHECK(s.size() == 12);

  s += '!';
  RGT_CHECK(s == "Hello, World!");

  String sum = String("ab") + "cd";
  RGT_CHECK(sum == "abcd");
  String sum2 = String("ab") + String("cd");
  RGT_CHECK(sum2 == "abcd");

  String empty;
  empty += String("");
  RGT_CHECK(empty.empty());
}

RGT_CASE(string, indexing) {
  String s("abc");
  RGT_CHECK(s[0] == 'a');
  RGT_CHECK(s[2] == 'c');
  s[0] = 'z';
  RGT_CHECK(s == "zbc");
  const String& cs = s;
  RGT_CHECK(cs[1] == 'b');
}

RGT_CASE(string, compare) {
  String s("hello");
  RGT_CHECK(s.compare(0, 3, String("hel")) == 0);
  RGT_CHECK(s.compare(1, 3, String("ell")) == 0);
  RGT_CHECK(s.compare(0, 5, String("hello")) == 0);
  RGT_CHECK(s.compare(0, 3, String("abc")) > 0);
  RGT_CHECK(s.compare(0, 3, String("zzz")) < 0);
  RGT_CHECK(s.compare(0, 2, String("he")) == 0);
  RGT_CHECK(s.compare(0, 2, String("hello")) < 0); // shorter prefix
  RGT_CHECK(s.compare(99, 1, String("x")) > 0);    // pos past end
}

RGT_CASE(string, erase) {
  String s("Hello, World");
  String& r = s.erase(5, 7);
  RGT_CHECK(&r == &s); // in-place, returns *this
  RGT_CHECK(s == "Hello");
  s.erase(0, 0); // zero count: no-op
  RGT_CHECK(s == "Hello");
  s.erase(99, 1); // past end: no-op
  RGT_CHECK(s == "Hello");
  s.erase(3, 100); // clamped count
  RGT_CHECK(s == "Hel");
}

RGT_CASE(string, equality_order) {
  String a("abc"), b("abc"), c("abd"), d("ab");
  RGT_CHECK(a == b);
  RGT_CHECK(!(a == c));
  RGT_CHECK(!(a == d));
  RGT_CHECK(a == "abc");
  RGT_CHECK(!(a == static_cast<const char*>(nullptr)));
  RGT_CHECK(a < c);
  RGT_CHECK(!(c < a));
  RGT_CHECK(d < a);
}

RGT_CASE(string, utf8_length) {
  // size() counts bytes, length() counts UTF-8 code points
  String ascii("hello");
  RGT_CHECK(ascii.size() == 5);
  RGT_CHECK(ascii.length() == 5);

  String cyr("привет"); // 6 code points, 12 bytes
  RGT_CHECK(cyr.size() == 12);
  RGT_CHECK(cyr.length() == 6);

  String mixed("a\xd0\xb1\xf0\x9f\x91\x89z"); // a + б + 👉 + z
  RGT_CHECK(mixed.length() == 4);
}

RGT_CASE(string, reserve_resize_clear) {
  String s("abc");
  s.reserve(128);
  RGT_CHECK(s == "abc");
  RGT_CHECK(s.size() == 3);
  s.resize(5);
  RGT_CHECK(s.size() == 5);
  s.clear();
  RGT_CHECK(s.empty());
  s += "new";
  RGT_CHECK(s == "new");
}

RGT_CASE(string, to_string_int) {
  RGT_CHECK(to_string(0) == "0");
  RGT_CHECK(to_string(42) == "42");
  RGT_CHECK(to_string(-7) == "-7");
  RGT_CHECK(to_string(1000000) == "1000000");
  RGT_CHECK(to_string(255u) == "255");
  RGT_CHECK(to_string(static_cast<long long>(1234567890123LL)) == "1234567890123");
}

RGT_CASE(string, to_string_extremes) {
  RGT_CHECK(to_string(std::numeric_limits<int>::max()) == "2147483647");
  RGT_CHECK(to_string(std::numeric_limits<int>::min()) == "-2147483648");
  RGT_CHECK(to_string(std::numeric_limits<long long>::min()) == "-9223372036854775808");
  RGT_CHECK(to_string(std::numeric_limits<long long>::max()) == "9223372036854775807");
  RGT_CHECK(to_string(std::numeric_limits<unsigned long long>::max()) == "18446744073709551615");
}

RGT_CASE(string, empty_const) {
  const String empty;
  RGT_CHECK(empty.empty()); // empty() must be callable on const String
  const String full("x");
  RGT_CHECK(!full.empty());
}

RGT_CASE(string, find) {
  String s("hello world hello");
  RGT_CHECK(s.find("world") == 6);
  RGT_CHECK(s.find(String("hello")) == 0);
  RGT_CHECK(s.find("hello", 1) == 12);
  RGT_CHECK(s.find('w') == 6);
  RGT_CHECK(s.find('z') == String::npos);
  RGT_CHECK(s.find("missing") == String::npos);
  RGT_CHECK(s.find("") == 0);
  RGT_CHECK(s.find("hello", 99) == String::npos);
  RGT_CHECK(s.find(static_cast<const char*>(nullptr)) == String::npos);
}

RGT_CASE(string, substr) {
  String s("abcdef");
  RGT_CHECK(s.substr(2) == "cdef");
  RGT_CHECK(s.substr(2, 2) == "cd");
  RGT_CHECK(s.substr(4, 100) == "ef"); // clamped
  RGT_CHECK(s.substr(99).empty());     // past end
  RGT_CHECK(s.substr() == "abcdef");
}

RGT_CASE(string, starts_with_contains) {
  String s("hello world");
  RGT_CHECK(s.starts_with("hello"));
  RGT_CHECK(s.starts_with(String("hello world")));
  RGT_CHECK(s.starts_with(""));
  RGT_CHECK(!s.starts_with("world"));
  RGT_CHECK(!s.starts_with("hello world!"));
  RGT_CHECK(!s.starts_with(static_cast<const char*>(nullptr)));
  RGT_CHECK(s.contains("lo w"));
  RGT_CHECK(s.contains(String("world")));
  RGT_CHECK(!s.contains("xyz"));
}

RGT_CASE(string, symmetric_operators) {
  String s("abc");
  RGT_CHECK("abc" == s);
  RGT_CHECK(!("xyz" == s));
  RGT_CHECK("xyz" != s);
  RGT_CHECK(!("abc" != s));
  String sum = "pre-" + s;
  RGT_CHECK(sum == "pre-abc");
  String sum2 = "a" + String("b") + "c";
  RGT_CHECK(sum2 == "abc");
}

RGT_CASE(string, not_equal) {
  String a("abc"), b("abd");
  RGT_CHECK(a != b);
  RGT_CHECK(!(a != String("abc")));
  RGT_CHECK(a != "abd");
  RGT_CHECK(!(a != "abc"));
}

RGT_CASE(string, to_string_float) {
  RGT_CHECK(to_string(2.5) == "2.5");
  RGT_CHECK(to_string(-0.5) == "-0.5");
  RGT_CHECK(to_string(0.0) == "0");
  RGT_CHECK(to_string(2.5f) == "2.5");
  RGT_CHECK(to_string(100.0) == "100");
}
