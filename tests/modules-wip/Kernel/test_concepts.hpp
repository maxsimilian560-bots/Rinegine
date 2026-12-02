#pragma once
/**
 * @file
 * @brief Compile-time тесты концептов ядра: Util::convertible_to /
 * HasInternalHash, Base_String_Compare_Add / Convert, Converter::con_string /
 * con_wstring / con_any_string, Stream::Convertible. Без std.
 */

namespace RGT_Concepts {
  struct Hashable { size_t hash() const { return 7; } };
  struct NotHashable { int x; };
  struct Opaque {};
}

// Util::convertible_to
static_assert(Util::convertible_to<int, double>);
static_assert(!Util::convertible_to<RGT_Concepts::Opaque, int>);

// Util::HasInternalHash
static_assert(Util::HasInternalHash<RGT_Concepts::Hashable>);
static_assert(!Util::HasInternalHash<RGT_Concepts::NotHashable>);
static_assert(!Util::HasInternalHash<int>);

// Base_String concepts
static_assert(Base_String_Compare_Add<String>);
static_assert(!Base_String_Compare_Add<int>);
static_assert(Base_String_Compare_Convert<String>);
static_assert(Base_String_Compare_Convert<const char*>);
static_assert(!Base_String_Compare_Convert<RGT_Concepts::Opaque>);

// Converter concepts (Kernel namespace; String/WString имеют value_type + const data())
static_assert(con_any_string<String>);
static_assert(con_string<String>);
static_assert(!con_wstring<String>);
static_assert(con_wstring<WString>);
static_assert(!con_string<WString>);

// Kernel::Convertible (stream.hpp)
static_assert(Convertible<int, long>);
static_assert(!Convertible<RGT_Concepts::Opaque, int>);

// Трейты-структуры (value/type) — прямые static_assert.
static_assert(Util::is_same<int, int>::value);
static_assert(!Util::is_same<int, long>::value);
static_assert(Util::is_integral<int>::value);
static_assert(Util::is_floating_point<double>::value);
static_assert(!Util::is_floating_point<int>::value);
static_assert(Util::is_trivial<int>::value);
static_assert(Util::is_trivially_copyable<int>::value);
static_assert(Util::is_trivially_constructible<int>::value);
static_assert(Util::is_lvalue_reference<int&>::value);
static_assert(!Util::is_lvalue_reference<int>::value);
static_assert(Util::is_same<Util::remove_reference<int&>::type, int>::value);
static_assert(Util::same_as<int, int>);

RGT_CASE(concepts, runtime_hash_dispatch) {
  // Util::Hash выбирает внутреннюю hash()-специализацию через HasInternalHash
  RGT_Concepts::Hashable h;
  RGT_CHECK(Util::Hash<RGT_Concepts::Hashable>{}(h) == 7);
  RGT_CHECK(Util::Hash<int>{}(42) == 42);
}

RGT_CASE(concepts, string_value_type) {
  static_assert(Util::is_same_v<String::value_type, char>);
  static_assert(Util::is_same_v<WString::value_type, wchar_t>);
  const String s("abc");
  RGT_CHECK(s.data() != nullptr);
  RGT_CHECK(s.data()[0] == 'a');
  RGT_CHECK(s.size() == 3);
}
