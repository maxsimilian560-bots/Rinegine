#pragma once
/**
 * @file
 * @brief Regression suite: one case per historical bug fixed in the wip
 * fork (see CHANGELOG-AI.md FIX sections). Cases that duplicate coverage
 * elsewhere are intentional — this suite is the explicit audit trail.
 */

namespace Rinegine::Kernel::Tests {

  // FIX [0.3.0/tests]: Array::end()/back() used byte offsets instead of
  // element counts (const back() returned a reference to a temporary).
  RGT_CASE(regressions, array_end_back_element_offsets) {
    Array<uint64_t> a;
    a.push_back(10);
    a.push_back(20);
    a.push_back(30);
    RGT_CHECK(a.end() - a.begin() == 3);
    RGT_CHECK(a.back() == 30);
    const Array<uint64_t>& ca = a;
    RGT_CHECK(ca.back() == 30);
    RGT_CHECK(&ca.back() == &a[2]); // not a temporary
  }

  // FIX [0.3.0/tests]: LIST::emplace used an invalid static_cast from
  // BYTE* instead of reinterpret_cast.
  RGT_CASE(regressions, list_emplace_cast) {
    LIST<String> l;
    l.emplace("one");
    l.emplace("two");
    RGT_CHECK(l.count == 2);
    RGT_CHECK(*l.front() == "one" && *l.back() == "two");
  }

  // FIX [0.3.0/tests]: itows reversed with buf[size-1] instead of
  // buf[size-1-i] (all digits came out identical).
  RGT_CASE(regressions, itows_reverse_index) {
    std::wstring w = itows(static_cast<size_t>(12345));
    RGT_CHECK(w == L"12345");
    RGT_CHECK(itows(static_cast<size_t>(1000000)) == L"1000000");
    RGT_CHECK(itos(255, 16) == "ff");
    RGT_CHECK(itos(0) == "0");
  }

  // FIX [0.3.0/tests]: utf8d DFA table was missing 144 transition bytes;
  // every non-ASCII UTF-8 sequence read out of bounds.
  RGT_CASE(regressions, utf8d_dfa_table_complete) {
    // 2/3/4-byte sequences must all decode (кириллица, CJK, emoji).
    const char* two = "\xD0\x96";       // Ж
    const char* three = "\xE4\xB8\xAD"; // 中
    const char* four = "\xF0\x9F\x98\x80"; // 😀
    char16_t out[8] = {};
    int n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, two, 2, out, 8);
    RGT_CHECK(n >= 1 && out[0] == 0x0416);
    n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, three, 3, out, 8);
    RGT_CHECK(n >= 1 && out[0] == 0x4E2D);
    n = Converter::multi_byte_to_wide_char(CP_UTF8, 0, four, 4, out, 8);
    RGT_CHECK(n >= 2 && out[0] == 0xD83D && out[1] == 0xDE00);
  }

  // FIX [0.3.0/frontend]: integer to_string accepted any type (Error
  // silently converted); now constrained to integrals.
  RGT_CASE(regressions, to_string_integral_extremes) {
    RGT_CHECK(to_string(static_cast<int64_t>(-9221111111111175807LL - 1)) ==
              "-9221111111111175808");
    RGT_CHECK(to_string(static_cast<uint64_t>(18411111111111551615ULL)) ==
              "18411111111111551615");
    RGT_CHECK(to_string(0) == "0");
    RGT_CHECK(to_string(-42) == "-42");
  }

  // FIX [0.3.0/kernel-algo-mods]: FNV-1a over chars must widen through
  // unsigned char (negative char values hash as their byte pattern).
  RGT_CASE(regressions, fnv1a_negative_char_bytes) {
    const char neg[] = { '\x80', '\xff' };
    unsigned long long expect = Algo::fnv_offset_basis;
    expect ^= 0x80; expect *= Algo::fnv_prime;
    expect ^= 0xff; expect *= Algo::fnv_prime;
    RGT_CHECK(Algo::fnv1a_range(neg, neg + 2) == expect);
    Util::Hash<std::string_view> h;
    RGT_CHECK(h(std::string_view(neg, 2)) == static_cast<size_t>(expect));
  }

  // FIX [0.3.0/graphics]: TextureData reset the binding to 0; the kernel
  // analogue covered here is String::find boundary behaviour after the
  // Algo rewrite (pos == size, empty needle, null needle).
  RGT_CASE(regressions, string_find_boundaries) {
    String s = "abc";
    RGT_CHECK(s.find("", 3) == 3);
    RGT_CHECK(s.find("", 4) == String::npos);
    RGT_CHECK(s.find(static_cast<const char*>(nullptr)) == String::npos);
    RGT_CHECK(s.find('c', 2) == 2);
    RGT_CHECK(s.find('c', 3) == String::npos);
    RGT_CHECK(String("").find("") == 0);
  }

  // FIX [0.3.0/kernel-algo-mods]: Array insert/erase shifts rewritten on
  // Algo::move_backward/move — verify non-trivial elements survive.
  RGT_CASE(regressions, array_insert_erase_moves) {
    Array<String> a;
    a.push_back("a");
    a.push_back("c");
    a.insert(1, "b");
    RGT_CHECK(a[0] == "a" && a[1] == "b" && a[2] == "c");
    a.erase(0);
    RGT_CHECK(a[0] == "b" && a[1] == "c");
    a.insert(0, "z");
    RGT_CHECK(a[0] == "z" && a.size() == 3);
  }

  // Session finding (2026-11-30): Base_String(type) resolves to the
  // reserve-capacity Base_String(size_t) ctor — String('x') is NOT a
  // one-character string. from_char() is the safe factory.
  RGT_CASE(regressions, string_char_ctor_trap) {
    String s = String::from_char('x');
    RGT_CHECK(s == "x");
    RGT_CHECK(s.size() == 1);
    String joined = String::from_char('a') + String::from_char('b');
    RGT_CHECK(joined == "ab");
  }

  // FIX [0.3.0/logpost]: CRITICAL must not terminate the process (the
  // old Debug-based path did); LogPost buffers survive clear().
  RGT_CASE(regressions, logpost_critical_non_terminating) {
    LogPost post;
    post.log(Log::CRITICAL, "regression-probe", false);
    RGT_CHECK(String(post.c_str()).contains("regression-probe"));
    post.clear();
    RGT_CHECK(post.empty());
    post.log(Log::INFO, "after-clear", false);
    RGT_CHECK(String(post.c_str()).contains("after-clear"));
  }

} // namespace Rinegine::Kernel::Tests