#pragma once
/**
 * @file
 * @brief Tests for the OWN std::initializer_list replacement (root header
 * <initializer_list>, shadows the system one via -I./): brace-init feeds
 * Array/RawArray, layout, private ctor, range-for. Referenced through the
 * Kernel::initializer_list alias (no std:: spelling in test code).
 */

// Layout: Itanium ABI — const T* + size_t.
static_assert(sizeof(Kernel::initializer_list<int>) ==
  sizeof(const int*) + sizeof(size_t));

// The (ptr, size) ctor is private: only the compiler may call it.
template <class T>
concept IlCtorAccessible = requires(const T* p, size_t n) {
  Kernel::initializer_list<T>(p, n);
};
static_assert(!IlCtorAccessible<int>);

RGT_CASE(initializer_list, array_brace_init) {
  Array<int> a{ 1, 2, 3 };
  RGT_CHECK(a.size() == 3);
  RGT_CHECK(a[0] == 1);
  RGT_CHECK(a[2] == 3);
}

RGT_CASE(initializer_list, array_brace_assign) {
  Array<int> a{ 1, 2, 3 };
  a = { 4, 5 };
  RGT_CHECK(a.size() == 2);
  RGT_CHECK(a[0] == 4);
  RGT_CHECK(a[1] == 5);
}

RGT_CASE(initializer_list, rawarray_brace_assign) {
  RawArray r;
  r = { 10, 20, 30 };
  RGT_CHECK(r.size == 3);
  RGT_CHECK(r[0] == 10);
  RGT_CHECK(r[2] == 30);
}

RGT_CASE(initializer_list, empty_list) {
  Array<int> e{};
  RGT_CHECK(e.empty());
  Kernel::initializer_list<int> il;
  RGT_CHECK(il.size() == 0);
  RGT_CHECK(il.begin() == il.end());
}

RGT_CASE(initializer_list, nontrivial_elements) {
  Array<String> s{ String("a"), String("b") };
  RGT_CHECK(s.size() == 2);
  RGT_CHECK(s[0] == "a");
  RGT_CHECK(s[1] == "b");
}

RGT_CASE(initializer_list, range_for_and_free_begin_end) {
  Kernel::initializer_list<int> il = { 7, 8, 9 };
  int sum = 0;
  for (int v : il) sum += v;
  RGT_CHECK(sum == 24);
  RGT_CHECK(begin(il) == il.begin());
  RGT_CHECK(end(il) == il.end());
  RGT_CHECK(static_cast<size_t>(end(il) - begin(il)) == il.size());
}

RGT_CASE(initializer_list, compiler_brace_init_direct) {
  // The compiler itself constructs std::initializer_list for {a,b,c}
  // and our header is the one in use (Kernel alias exists only there).
  struct Sink {
    size_t n;
    int first;
    Sink(Kernel::initializer_list<int> il)
      : n(il.size()), first(il.size() ? *il.begin() : -1) {}
  };
  Sink s{ 10, 20, 30 };
  RGT_CHECK(s.n == 3);
  RGT_CHECK(s.first == 10);
}
