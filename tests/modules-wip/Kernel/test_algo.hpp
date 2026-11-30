#pragma once
/**
 * @file
 * @brief Tests for the kernel algorithm library (Kernel::Algo):
 * algo_copy, algo_search, algo_sort, algo_hash suites.
 */

namespace Rinegine::Kernel::Tests {

  // ---- algo_copy -------------------------------------------------------

  RGT_CASE(algo_copy, swap_move) {
    int a = 1, b = 2;
    Algo::swap(a, b);
    RGT_CHECK(a == 2 && b == 1);
    String s = "hello";
    String t = Algo::move(s);
    RGT_CHECK(t == "hello");
    static_assert([] { int x = 3, y = 4; Algo::swap(x, y); return x == 4; }());
  }

  RGT_CASE(algo_copy, copy_forward) {
    int src[5] = { 1, 2, 3, 4, 5 };
    int dst[5] = { 0, 0, 0, 0, 0 };
    int* end = Algo::copy(src, src + 5, dst);
    RGT_CHECK(end == dst + 5);
    RGT_CHECK(Algo::equal(src, src + 5, dst));
    // overlapping forward copy (dst ahead of src) must stay correct
    int buf[6] = { 1, 2, 3, 4, 5, 0 };
    Algo::copy(buf, buf + 5, buf + 1);
    RGT_CHECK(buf[1] == 1 && buf[5] == 5);
  }

  RGT_CASE(algo_copy, copy_backward) {
    int src[4] = { 7, 8, 9, 10 };
    int dst[4] = { 0, 0, 0, 0 };
    int* first = Algo::copy_backward(src, src + 4, dst + 4);
    RGT_CHECK(first == dst);
    RGT_CHECK(Algo::equal(src, src + 4, dst));
    int buf[6] = { 1, 2, 3, 4, 5, 0 };
    Algo::copy_backward(buf + 1, buf + 6, buf + 5);
    RGT_CHECK(buf[0] == 2 && buf[4] == 0);
  }

  RGT_CASE(algo_copy, move_ranges) {
    String src[3] = { "aa", "bb", "cc" };
    String dst[3];
    Algo::move(src, src + 3, dst);
    RGT_CHECK(dst[0] == "aa" && dst[2] == "cc");
    String buf[4] = { "a", "b", "c", "" };
    Algo::move_backward(buf, buf + 3, buf + 4);
    RGT_CHECK(buf[1] == "a" && buf[3] == "c");
  }

  RGT_CASE(algo_copy, fill_reverse) {
    int a[5];
    Algo::fill(a, a + 5, 7);
    RGT_CHECK(Algo::count(a, a + 5, 7) == 5);
    int* end = Algo::fill_n(a, 3, 2);
    RGT_CHECK(end == a + 3 && a[2] == 2 && a[3] == 7);
    Algo::reverse(a, a + 5);
    RGT_CHECK(a[0] == 7 && a[2] == 2 && a[4] == 2);
    int odd[3] = { 1, 2, 3 };
    Algo::reverse(odd, odd + 3);
    RGT_CHECK(odd[0] == 3 && odd[1] == 2 && odd[2] == 1);
    Algo::reverse(a, a); // empty range: no-op
  }

  RGT_CASE(algo_copy, equal_destroy) {
    int a[3] = { 1, 2, 3 };
    int b[3] = { 1, 2, 3 };
    int c[3] = { 1, 2, 4 };
    RGT_CHECK(Algo::equal(a, a + 3, b));
    RGT_CHECK(!Algo::equal(a, a + 3, c));
    RGT_CHECK(Algo::equal(a, a, c)); // empty ranges are equal
    static int destroyed = 0;
    struct Tracked { ~Tracked() { ++destroyed; } };
    Tracked items[2];
    Algo::destroy(items, items + 2);
    RGT_CHECK(destroyed == 2);
    int trivial[2] = { 0, 0 };
    Algo::destroy(trivial, trivial + 2); // compile-time no-op path
  }

  RGT_CASE(algo_copy, constexpr_paths) {
    constexpr int result = [] {
      int a[4] = { 4, 3, 2, 1 };
      Algo::reverse(a, a + 4);
      int b[4] = {};
      Algo::copy(a, a + 4, b);
      return b[0] * 1000 + b[1] * 100 + b[2] * 10 + b[3];
    }();
    static_assert(result == 1234);
    RGT_CHECK(result == 1234);
  }

  // ---- algo_search -----------------------------------------------------

  RGT_CASE(algo_search, find_find_if) {
    int a[5] = { 10, 20, 30, 20, 50 };
    RGT_CHECK(Algo::find(a, a + 5, 30) == a + 2);
    RGT_CHECK(Algo::find(a, a + 5, 20) == a + 1); // first match
    RGT_CHECK(Algo::find(a, a + 5, 99) == a + 5);
    RGT_CHECK(Algo::find_if(a, a + 5, [](int v) { return v > 25; }) == a + 2);
    RGT_CHECK(Algo::find(a, a, 10) == a);
  }

  RGT_CASE(algo_search, count_count_if) {
    int a[6] = { 1, 2, 2, 3, 2, 4 };
    RGT_CHECK(Algo::count(a, a + 6, 2) == 3);
    RGT_CHECK(Algo::count(a, a + 6, 9) == 0);
    RGT_CHECK(Algo::count_if(a, a + 6, [](int v) { return v % 2 == 0; }) == 4);
    RGT_CHECK(Algo::count(a, a, 1) == 0);
  }

  RGT_CASE(algo_search, search_subrange) {
    const char hay[] = "hello world";
    const char needle[] = "world";
    const char* hit = Algo::search(hay, hay + 11, needle, needle + 5);
    RGT_CHECK(hit == hay + 6);
    const char missing[] = "planet";
    RGT_CHECK(Algo::search(hay, hay + 11, missing, missing + 6) == hay + 11);
    RGT_CHECK(Algo::search(hay, hay + 11, hay, hay) == hay); // empty needle
    const char tail[] = "hello world!";
    RGT_CHECK(Algo::search(hay, hay + 11, tail, tail + 12) == hay + 11);
  }

  RGT_CASE(algo_search, lower_bound) {
    int a[7] = { 1, 2, 4, 4, 4, 7, 9 };
    RGT_CHECK(Algo::lower_bound(a, a + 7, 4) == a + 2);
    RGT_CHECK(Algo::lower_bound(a, a + 7, 5) == a + 5);
    RGT_CHECK(Algo::lower_bound(a, a + 7, 0) == a);
    RGT_CHECK(Algo::lower_bound(a, a + 7, 10) == a + 7);
    RGT_CHECK(Algo::lower_bound(a, a, 3) == a);
  }

  RGT_CASE(algo_search, binary_search) {
    int a[7] = { 1, 2, 4, 4, 4, 7, 9 };
    RGT_CHECK(Algo::binary_search(a, a + 7, 4));
    RGT_CHECK(Algo::binary_search(a, a + 7, 1));
    RGT_CHECK(Algo::binary_search(a, a + 7, 9));
    RGT_CHECK(!Algo::binary_search(a, a + 7, 5));
    RGT_CHECK(!Algo::binary_search(a, a + 7, 0));
    RGT_CHECK(!Algo::binary_search(a, a, 1));
  }

  RGT_CASE(algo_search, string_find_uses_algo) {
    String s = "abcabc";
    RGT_CHECK(s.find("cab") == 2);
    RGT_CHECK(s.find('b') == 1);
    RGT_CHECK(s.find('b', 2) == 4);
    RGT_CHECK(s.find("abcabcabc") == String::npos);
    RGT_CHECK(s.find('z') == String::npos);
    RGT_CHECK(String("").find('a') == String::npos);
  }

  // ---- algo_sort -------------------------------------------------------

  RGT_CASE(algo_sort, small_and_empty) {
    int a[5] = { 5, 3, 1, 4, 2 };
    Algo::sort(a, a + 5);
    RGT_CHECK(Algo::is_sorted(a, a + 5));
    RGT_CHECK(a[0] == 1 && a[4] == 5);
    Algo::sort(a, a); // empty
    int one[1] = { 42 };
    Algo::sort(one, one + 1);
    RGT_CHECK(one[0] == 42);
  }

  RGT_CASE(algo_sort, large_random) {
    int a[512];
    unsigned state = 12345;
    for (size_t i = 0; i < 512; ++i) {
      state = state * 1103515245u + 12345u;
      a[i] = static_cast<int>(state % 1000);
    }
    Algo::sort(a, a + 512);
    RGT_CHECK(Algo::is_sorted(a, a + 512));
    RGT_CHECK(Algo::count(a, a + 512, a[0]) >= 1);
  }

  RGT_CASE(algo_sort, duplicates_and_sorted) {
    int same[64];
    Algo::fill(same, same + 64, 7);
    Algo::sort(same, same + 64);
    RGT_CHECK(Algo::is_sorted(same, same + 64));
    int asc[100];
    for (size_t i = 0; i < 100; ++i) asc[i] = static_cast<int>(i);
    Algo::sort(asc, asc + 100);
    RGT_CHECK(asc[0] == 0 && asc[99] == 99);
    int desc[100];
    for (size_t i = 0; i < 100; ++i) desc[i] = 99 - static_cast<int>(i);
    Algo::sort(desc, desc + 100);
    RGT_CHECK(Algo::is_sorted(desc, desc + 100));
  }

  RGT_CASE(algo_sort, custom_comparator) {
    int a[6] = { 1, 2, 3, 4, 5, 6 };
    Algo::sort(a, a + 6, [](int x, int y) { return x > y; });
    RGT_CHECK(a[0] == 6 && a[5] == 1);
    RGT_CHECK(Algo::is_sorted(a, a + 6, [](int x, int y) { return x > y; }));
    RGT_CHECK(!Algo::is_sorted(a, a + 6));
  }

  RGT_CASE(algo_sort, strings) {
    String a[4] = { "pear", "apple", "fig", "banana" };
    Algo::sort(a, a + 4);
    RGT_CHECK(a[0] == "apple" && a[1] == "banana" && a[2] == "fig" && a[3] == "pear");
  }

  RGT_CASE(algo_sort, constexpr_sort) {
    constexpr int sorted_first = [] {
      int a[8] = { 8, 6, 7, 5, 3, 1, 2, 4 };
      Algo::sort(a, a + 8);
      return a[0] * 10 + a[7];
    }();
    static_assert(sorted_first == 18);
    RGT_CHECK(sorted_first == 18);
  }

  // ---- algo_hash -------------------------------------------------------

  RGT_CASE(algo_hash, fnv1a_known_vectors) {
    // Standard FNV-1a 64 test vectors.
    RGT_CHECK(Algo::fnv1a("") == 0xcbf29ce484222325ULL);
    RGT_CHECK(Algo::fnv1a("a") == 0xaf63dc4c8601ec8cULL);
    RGT_CHECK(Algo::fnv1a("hello") == 0xa430d84680aabd0bULL);
    RGT_CHECK(Algo::fnv1a(nullptr) == 0xcbf29ce484222325ULL);
  }

  RGT_CASE(algo_hash, bytes_match_range) {
    const char data[] = "some bytes";
    RGT_CHECK(Algo::fnv1a_bytes(data, 10) == Algo::fnv1a(data));
    RGT_CHECK(Algo::fnv1a_range(data, data + 10) == Algo::fnv1a(data));
    RGT_CHECK(Algo::fnv1a_bytes(nullptr, 0) == Algo::fnv1a(""));
  }

  RGT_CASE(algo_hash, util_hash_specializations) {
    Util::Hash<std::string_view> h;
    RGT_CHECK(h(std::string_view("hello")) == static_cast<size_t>(Algo::fnv1a("hello")));
    Util::Hash<std::u32string_view> h32;
    const char32_t wide[] = { U'Д', U'Ж', U'Я' };
    unsigned long long expect = Algo::fnv_offset_basis;
    for (char32_t cp : wide) { expect ^= cp; expect *= Algo::fnv_prime; }
    RGT_CHECK(h32(std::u32string_view(wide, 3)) == static_cast<size_t>(expect));
    // negative char values hash as their byte pattern
    const char neg[] = { '\x80', '\xff', '\0' };
    RGT_CHECK(h(std::string_view(neg, 2)) ==
              static_cast<size_t>(Algo::fnv1a_bytes(neg, 2)));
  }

  RGT_CASE(algo_hash, constexpr_hash) {
    constexpr unsigned long long h = Algo::fnv1a("compile-time");
    static_assert(h == Algo::fnv1a("compile-time"));
    RGT_CHECK(h != Algo::fnv1a("compile-timE"));
    RGT_CHECK(h != Algo::fnv_offset_basis);
  }

} // namespace Rinegine::Kernel::Tests