#pragma once
/**
 * @file
 * @brief Tests for Util traits/Hash (include/util.hpp), Flags
 * (include/general.hpp), rg_min/rg_max and loop macros.
 */

RGT_CASE(util, type_traits) {
  RGT_CHECK((Util::is_same_v<int, int>));
  RGT_CHECK((!Util::is_same_v<int, unsigned>));
  RGT_CHECK(Util::is_trivial_v<int>);
  RGT_CHECK(!Util::is_trivial_v<String>);
  RGT_CHECK(Util::has_trivial_destructor_v<int>);
  RGT_CHECK(!Util::has_trivial_destructor_v<String>);
  RGT_CHECK(Util::is_trivially_copyable_v<int>);
  RGT_CHECK(Util::is_trivially_constructible_v<int>);
  RGT_CHECK(!Util::is_trivially_constructible_v<String>);
  RGT_CHECK(Util::is_enum_v<Log::Types>);
  RGT_CHECK(!Util::is_enum_v<int>);
  RGT_CHECK(Util::is_integral_v<int>);
  RGT_CHECK(Util::is_integral_v<unsigned long long>);
  RGT_CHECK(!Util::is_integral_v<double>);
  RGT_CHECK((Util::is_convertible_v<int, double>));
  RGT_CHECK((!Util::is_convertible_v<int*, double*>));
  RGT_CHECK(Util::is_lvalue_reference_v<int&>);
  RGT_CHECK(!Util::is_lvalue_reference_v<int>);
}

RGT_CASE(util, conditional_enable_if) {
  RGT_CHECK((Util::is_same_v<Util::conditional_t<true, int, double>, int>));
  RGT_CHECK((Util::is_same_v<Util::conditional_t<false, int, double>, double>));
  RGT_CHECK((Util::is_same_v<Util::enable_if_t<true, int>, int>));
  RGT_CHECK((Util::is_same_v<Util::remove_reference_t<int&>, int>));
  RGT_CHECK((Util::is_same_v<Util::remove_reference_t<int&&>, int>));
}

RGT_CASE(util, addressof_forward) {
  int x = 5;
  RGT_CHECK(Util::addressof(x) == &x);
  struct WithOp { int v; int* operator&() { return nullptr; } };
  WithOp w{ 7 };
  RGT_CHECK(Util::addressof(w) != nullptr); // bypasses operator&

  int y = 1;
  int& lr = Util::forward<int&>(y);
  RGT_CHECK(&lr == &y);
  int&& rr = Util::forward<int>(std::move(y));
  RGT_CHECK(&rr == &y);
}

RGT_CASE(util, hash_integers) {
  RGT_CHECK(Util::Hash<int>{}(42) == 42);
  RGT_CHECK(Util::Hash<unsigned int>{}(7u) == 7u);
  RGT_CHECK(Util::Hash<size_t>{}(123) == 123);
  int v = 0;
  RGT_CHECK(Util::Hash<int*>{}(&v) == reinterpret_cast<size_t>(&v));
}

RGT_CASE(util, hash_string_view) {
  // FNV-1a 64 reference vectors
  RGT_CHECK(Util::Hash<std::string_view>{}("") == 14695981039346656037ULL);
  RGT_CHECK(Util::Hash<std::string_view>{}("a") == 0xaf63dc4c8601ec8cULL);
  RGT_CHECK(Util::Hash<std::string_view>{}("foobar") == 0x85944171f73967e8ULL);
  RGT_CHECK(Util::Hash<std::string_view>{}("hello") ==
    Util::Hash<std::string_view>{}("hello"));
  RGT_CHECK(Util::Hash<std::string_view>{}("hello") !=
    Util::Hash<std::string_view>{}("world"));
}

RGT_CASE(util, hash_u32string_view) {
  constexpr size_t basis = 14695981039346656037ULL;
  constexpr size_t prime = 1099511628211ULL;
  RGT_CHECK(Util::Hash<std::u32string_view>{}(U"") == basis);
  RGT_CHECK(Util::Hash<std::u32string_view>{}(U"a") == (basis ^ 97) * prime);
  RGT_CHECK(Util::Hash<std::u32string_view>{}(U"аб") !=
    Util::Hash<std::u32string_view>{}(U"ба"));
}

RGT_CASE(util, hash_internal) {
  struct Hashable {
    size_t hash() const { return 777; }
  };
  RGT_CHECK(Util::Hash<Hashable>{}(Hashable{}) == 777);
}

RGT_CASE(util, flags) {
  uint32_t f = 0;
  Flags::set(f, STREAM_READABLE);
  RGT_CHECK(Flags::has(f, STREAM_READABLE));
  Flags::set(f, STREAM_WRITABLE);
  RGT_CHECK(Flags::has(f, STREAM_WRITABLE));
  Flags::clear(f, STREAM_READABLE);
  RGT_CHECK(!Flags::has(f, STREAM_READABLE));
  RGT_CHECK(Flags::has(f, STREAM_WRITABLE));
}

RGT_CASE(util, min_max) {
  RGT_CHECK(rg_min(3, 7) == 3);
  RGT_CHECK(rg_max(3, 7) == 7);
  RGT_CHECK(rg_min(-5, 2) == -5);
  RGT_CHECK(rg_max(2.5, 1.5) == 2.5);
  RGT_CHECK(rg_min(4, 4) == 4);
}

RGT_CASE(util, loop_macros) {
  int sum = 0;
  RG_FOR_CYCLEi(5) sum += static_cast<int>(i);
  RGT_CHECK(sum == 10);

  sum = 0;
  RG_FOR_CYCLE(k, 4) sum += static_cast<int>(k);
  RGT_CHECK(sum == 6);

  sum = 0;
  RG_RevFOR_CYCLEi(3) sum += static_cast<int>(i); // 2 + 1 + 0
  RGT_CHECK(sum == 3);

  sum = 0;
  RG_FOR_CYCLEty(int, idx, 3) sum += idx;
  RGT_CHECK(sum == 3);
}
