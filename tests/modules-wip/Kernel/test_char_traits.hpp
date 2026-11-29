#pragma once
/**
 * @file
 * @brief Tests for CharTraits<CharT>, fundamental kernel type aliases and
 * SourceLocation (include/char_traits.hpp).
 */

using Rinegine::Kernel::CharTraits;
using Rinegine::Kernel::SourceLocation;

// constexpr-capable operations must work in constant evaluation
namespace RGT_CharTraitsConstexpr {
  constexpr bool AssignWorks() {
    char buf[4] = {};
    CharTraits<char>::assign(buf, 4, 'x');
    return buf[0] == 'x' && buf[3] == 'x';
  }
  constexpr bool CopyMoveWork() {
    char src[4] = { 'a', 'b', 'c', 0 };
    char dst[4] = {};
    CharTraits<char>::copy(dst, src, 4);
    CharTraits<char>::move(dst + 1, dst, 2); // overlapping forward
    return dst[0] == 'a' && dst[1] == 'a' && dst[2] == 'b';
  }
  constexpr bool CompareLengthFind() {
    const char* s = "hello";
    return CharTraits<char>::length(s) == 5 &&
      CharTraits<char>::compare("abc", "abd", 3) < 0 &&
      CharTraits<char>::compare("abc", "abc", 3) == 0 &&
      CharTraits<char>::find(s, 5, 'l') == s + 2 &&
      CharTraits<char>::find(s, 5, 'z') == nullptr;
  }
  static_assert(AssignWorks());
  static_assert(CopyMoveWork());
  static_assert(CompareLengthFind());
  static_assert(CharTraits<char>::eof() == -1);
  static_assert(CharTraits<char>::not_eof(-1) == 0);
  static_assert(CharTraits<char>::not_eof(65) == 65);
  static_assert(CharTraits<char16_t>::eof() == 0xFFFF);
  static_assert(CharTraits<char32_t>::eof() == 0xFFFFFFFF);
}

RGT_CASE(char_traits, aliases) {
  RGT_CHECK((Rinegine::Kernel::Util::is_same_v<Rinegine::Kernel::size_t, decltype(sizeof(0))>));
  RGT_CHECK((Rinegine::Kernel::Util::is_same_v<Rinegine::Kernel::uint8_t, unsigned char>));
  RGT_CHECK(sizeof(Rinegine::Kernel::uint16_t) == 2);
  RGT_CHECK(sizeof(Rinegine::Kernel::uint32_t) == 4);
  RGT_CHECK(sizeof(Rinegine::Kernel::uint64_t) == 8);
  Rinegine::Kernel::MbState st;
  RGT_CHECK(st.state == 0);
}

RGT_CASE(char_traits, char_ops) {
  char buf[8] = {};
  CharTraits<char>::assign(buf, 4, 'q');
  RGT_CHECK(buf[0] == 'q' && buf[3] == 'q' && buf[4] == '\0');

  char a = 'a', b = 'b';
  CharTraits<char>::assign(a, b);
  RGT_CHECK(a == 'b');
  RGT_CHECK(CharTraits<char>::eq('x', 'x'));
  RGT_CHECK(CharTraits<char>::lt('a', 'b'));
  RGT_CHECK(!CharTraits<char>::lt('b', 'a'));
  // unsigned comparison semantics
  RGT_CHECK(CharTraits<char>::lt('\x7f', '\x80'));

  RGT_CHECK(CharTraits<char>::length("hello") == 5);
  RGT_CHECK(CharTraits<char>::length("") == 0);
  RGT_CHECK(CharTraits<char>::compare("abc", "abc", 3) == 0);
  RGT_CHECK(CharTraits<char>::compare("abc", "abd", 3) < 0);
  RGT_CHECK(CharTraits<char>::compare("abd", "abc", 3) > 0);
  RGT_CHECK(CharTraits<char>::compare("abc", "zzz", 0) == 0);

  const char* s = "hello";
  RGT_CHECK(CharTraits<char>::find(s, 5, 'l') == s + 2);
  RGT_CHECK(CharTraits<char>::find(s, 5, 'z') == nullptr);

  char dst[8] = {};
  CharTraits<char>::copy(dst, "abcd", 5);
  RGT_CHECK(std::strcmp(dst, "abcd") == 0);
  CharTraits<char>::move(dst + 1, dst, 3);
  RGT_CHECK(dst[1] == 'a' && dst[2] == 'b' && dst[3] == 'c');

  RGT_CHECK(CharTraits<char>::to_char_type(65) == 'A');
  RGT_CHECK(CharTraits<char>::to_int_type('\xff') == 255);
  RGT_CHECK(CharTraits<char>::eq_int_type(7, 7));
}

RGT_CASE(char_traits, wchar_ops) {
  RGT_CHECK(CharTraits<wchar_t>::length(L"привет") == 6);
  RGT_CHECK(CharTraits<wchar_t>::length(L"") == 0);
  const wchar_t* s = L"abc";
  RGT_CHECK(CharTraits<wchar_t>::find(s, 3, L'b') == s + 1);
  RGT_CHECK(CharTraits<wchar_t>::find(s, 3, L'z') == nullptr);
  RGT_CHECK(CharTraits<wchar_t>::compare(L"abc", L"abc", 3) == 0);
  RGT_CHECK(CharTraits<wchar_t>::compare(L"abc", L"abd", 3) < 0);

  wchar_t dst[8] = {};
  CharTraits<wchar_t>::copy(dst, L"xyz", 4);
  RGT_CHECK(dst[0] == L'x' && dst[2] == L'z');
  CharTraits<wchar_t>::move(dst + 1, dst, 2);
  RGT_CHECK(dst[1] == L'x' && dst[2] == L'y');
  CharTraits<wchar_t>::assign(dst, 3, L'w');
  RGT_CHECK(dst[0] == L'w' && dst[2] == L'w');
}

RGT_CASE(char_traits, char16_ops) {
  RGT_CHECK(CharTraits<char16_t>::length(u"abc") == 3);
  const char16_t* s = u"abc";
  RGT_CHECK(CharTraits<char16_t>::find(s, 3, u'c') == s + 2);
  RGT_CHECK(CharTraits<char16_t>::find(s, 3, u'z') == nullptr);
  RGT_CHECK(CharTraits<char16_t>::compare(u"abc", u"abd", 3) < 0);
  char16_t dst[8] = {};
  CharTraits<char16_t>::copy(dst, u"hi", 3);
  RGT_CHECK(dst[0] == u'h' && dst[1] == u'i');
  CharTraits<char16_t>::move(dst + 1, dst, 2);
  RGT_CHECK(dst[1] == u'h' && dst[2] == u'i');
  RGT_CHECK(CharTraits<char16_t>::to_int_type(u'A') == 65);
}

RGT_CASE(char_traits, char32_ops) {
  RGT_CHECK(CharTraits<char32_t>::length(U"abc") == 3);
  const char32_t* s = U"abc";
  RGT_CHECK(CharTraits<char32_t>::find(s, 3, u'a') == s);
  RGT_CHECK(CharTraits<char32_t>::find(s, 3, U'z') == nullptr);
  RGT_CHECK(CharTraits<char32_t>::compare(U"abc", U"abc", 3) == 0);
  char32_t dst[8] = {};
  CharTraits<char32_t>::copy(dst, U"ok", 3);
  RGT_CHECK(dst[0] == U'o' && dst[1] == U'k');
  CharTraits<char32_t>::assign(dst, 2, U'z');
  RGT_CHECK(dst[0] == U'z' && dst[1] == U'z');
  RGT_CHECK(CharTraits<char32_t>::to_char_type(0x1F449) == U'\U0001F449');
}

RGT_CASE(char_traits, generic_template) {
  // non-specialized CharTraits works for arbitrary char-like types
  using Traits = CharTraits<unsigned char>;
  unsigned char buf[4] = {};
  Traits::assign(buf, 3, 7);
  RGT_CHECK(buf[0] == 7 && buf[2] == 7);
  RGT_CHECK(Traits::length(buf) == 3);
  RGT_CHECK(Traits::compare(buf, buf, 3) == 0);
  RGT_CHECK(Traits::find(buf, 3, 7) == buf);
  unsigned char dst[4] = {};
  Traits::copy(dst, buf, 3);
  RGT_CHECK(dst[1] == 7);
  Traits::move(dst + 1, dst, 2);
  RGT_CHECK(dst[1] == 7 && dst[2] == 7);
}

RGT_CASE(char_traits, source_location) {
  SourceLocation loc = SourceLocation::current();
  RGT_REQUIRE(loc.file != nullptr);
  RGT_REQUIRE(loc.function != nullptr);
  RGT_CHECK(Tests::Contains(String(loc.file), String("test_char_traits.hpp")));
  RGT_CHECK(loc.line > 0);
  RGT_CHECK(CharTraits<char>::length(loc.function) > 0);

  SourceLocation manual = SourceLocation::current("f.cpp", "fn", 42, 7);
  RGT_CHECK(std::strcmp(manual.file, "f.cpp") == 0);
  RGT_CHECK(std::strcmp(manual.function, "fn") == 0);
  RGT_CHECK(manual.line == 42);
  RGT_CHECK(manual.column == 7);
}
