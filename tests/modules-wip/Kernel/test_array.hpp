#pragma once
/**
 * @file
 * @brief Tests for RawArray and Array<T> (include/array.hpp, src/array.hpp).
 */

RGT_CASE(array, raw_array_default) {
  RawArray a;
  RGT_CHECK(a.data == nullptr);
  RGT_CHECK(a.size == 0);
  RGT_CHECK(a.real_size == 0);
  RGT_CHECK(a.empty());
}

RGT_CASE(array, raw_array_resize_reserve) {
  RawArray a;
  a.resize(8);
  RGT_REQUIRE(a.size == 8);
  RGT_CHECK(a.real_size >= 8);
  RGT_CHECK(!a.empty());
  a[0] = 0xDE;
  a[7] = 0xAD;
  RGT_CHECK(a[0] == 0xDE);
  RGT_CHECK(a[7] == 0xAD);

  size_t old_real = a.real_size;
  a.reserve(4096);
  RGT_CHECK(a.real_size >= 4096);
  RGT_CHECK(a.real_size >= old_real);
  RGT_CHECK(a.size == 8);
  RGT_CHECK(a[0] == 0xDE);
  RGT_CHECK(a[7] == 0xAD);

  a.resize(4);
  RGT_CHECK(a.size == 4);
  RGT_CHECK(a[0] == 0xDE);
}

RGT_CASE(array, raw_array_push_pop) {
  RawArray a;
  a.push_back(1);
  a.push_back(2);
  a.push_back(3);
  RGT_REQUIRE(a.size == 3);
  RGT_CHECK(a.back() == 3);
  RGT_CHECK(a.pop_back() == 3);
  RGT_CHECK(a.pop_back() == 2);
  RGT_CHECK(a.size == 1);
  RGT_CHECK(a.pop_back() == 1);
  RGT_CHECK(a.empty());
}

RGT_CASE(array, raw_array_copy_move) {
  RawArray a;
  a.resize(4);
  a[0] = 10; a[1] = 20; a[2] = 30; a[3] = 40;

  RawArray copy(a);
  RGT_REQUIRE(copy.size == 4);
  RGT_CHECK(copy[3] == 40);
  copy[0] = 99;
  RGT_CHECK(a[0] == 10); // deep copy

  RawArray moved(Util::move(copy));
  RGT_CHECK(moved.size == 4);
  RGT_CHECK(moved[0] == 99);
  RGT_CHECK(copy.data == nullptr);
  RGT_CHECK(copy.size == 0);

  RawArray assigned;
  assigned = a;
  RGT_REQUIRE(assigned.size == 4);
  RGT_CHECK(assigned[2] == 30);

  RawArray init_list;
  init_list = { 5, 6, 7 };
  RGT_REQUIRE(init_list.size == 3);
  RGT_CHECK(init_list[1] == 6);
}

RGT_CASE(array, raw_array_iterators) {
  RawArray a;
  a.push_back(1);
  a.push_back(2);
  a.push_back(3);
  RGT_REQUIRE(a.end() - a.begin() == 3);
  int sum = 0;
  for (BYTE* it = a.begin(); it != a.end(); ++it) sum += *it;
  RGT_CHECK(sum == 6);
}

RGT_CASE(array, array_init_list) {
  Array<int> a{ 1, 2, 3, 4 };
  RGT_REQUIRE(a.size() == 4);
  RGT_CHECK(a.capacity() >= 4);
  RGT_CHECK(a[0] == 1);
  RGT_CHECK(a[3] == 4);
  RGT_CHECK(!a.empty());
  RGT_CHECK(a.data() != nullptr);
}

RGT_CASE(array, array_sized_ctors) {
  Array<int> filled(5, 7);
  RGT_REQUIRE(filled.size() == 5);
  for (size_t i = 0; i < filled.size(); ++i)
    RGT_CHECK(filled[i] == 7);

  Array<int> sized(4);
  RGT_REQUIRE(sized.size() == 4);
  for (size_t i = 0; i < sized.size(); ++i)
    RGT_CHECK(sized[i] == 0); // value-initialized

  Array<int> empty;
  RGT_CHECK(empty.empty());
  RGT_CHECK(empty.size() == 0);
}

RGT_CASE(array, array_push_emplace_pop) {
  Array<int> a;
  a.push_back(10);
  a.push_back(20);
  a.emplace_back(30);
  RGT_REQUIRE(a.size() == 3);
  RGT_CHECK(a[0] == 10);
  RGT_CHECK(a[1] == 20);
  RGT_CHECK(a[2] == 30);
  RGT_CHECK(a.pop_back() == 30);
  RGT_CHECK(a.size() == 2);

  // growth across many reallocations
  for (int i = 0; i < 1000; ++i) a.push_back(i);
  RGT_REQUIRE(a.size() == 1002);
  RGT_CHECK(a[1001] == 999);
  RGT_CHECK(a[2] == 0);
}

RGT_CASE(array, array_resize) {
  Array<int> a{ 1, 2, 3 };
  a.resize(6);
  RGT_REQUIRE(a.size() == 6);
  RGT_CHECK(a[0] == 1);
  RGT_CHECK(a[3] == 0); // new elements value-initialized
  a.resize(8, 42);
  RGT_REQUIRE(a.size() == 8);
  RGT_CHECK(a[6] == 42);
  RGT_CHECK(a[7] == 42);
  a.resize(2);
  RGT_REQUIRE(a.size() == 2);
  RGT_CHECK(a[1] == 2);
}

RGT_CASE(array, array_copy_move_assign) {
  Array<int> a{ 1, 2, 3 };
  Array<int> copy(a);
  RGT_REQUIRE(copy.size() == 3);
  RGT_CHECK(copy[2] == 3);
  copy[0] = 9;
  RGT_CHECK(a[0] == 1);

  Array<int> moved(Util::move(copy));
  RGT_CHECK(moved.size() == 3);
  RGT_CHECK(moved[0] == 9);

  Array<int> assigned;
  assigned = a;
  RGT_REQUIRE(assigned.size() == 3);
  RGT_CHECK(assigned[1] == 2);

  assigned = { 7, 8 };
  RGT_REQUIRE(assigned.size() == 2);
  RGT_CHECK(assigned[0] == 7);

  Array<int> move_assigned;
  move_assigned = Util::move(assigned);
  RGT_CHECK(move_assigned.size() == 2);
  RGT_CHECK(move_assigned[1] == 8);
}

RGT_CASE(array, array_end_back) {
  // end()/back() must operate in elements, not bytes (regression test for
  // the byte-offset bug found while writing these tests).
  Array<int> a{ 10, 20, 30 };
  RGT_CHECK(a.end() - a.begin() == 3);
  RGT_CHECK(a.back() == 30);
  const Array<int>& ca = a;
  RGT_CHECK(ca.end() - ca.begin() == 3);
  RGT_CHECK(ca.back() == 30);

  int sum = 0;
  for (int v : a) sum += v;
  RGT_CHECK(sum == 60);

  Array<double> d{ 1.5, 2.5 };
  RGT_CHECK(d.end() - d.begin() == 2);
  RGT_CHECK(d.back() == 2.5);
}

RGT_CASE(array, array_clear) {
  Array<int> a{ 1, 2, 3 };
  a.clear();
  RGT_CHECK(a.empty());
  RGT_CHECK(a.size() == 0);
  a.push_back(5);
  RGT_REQUIRE(a.size() == 1);
  RGT_CHECK(a[0] == 5);
}

RGT_CASE(array, array_nontrivial_type) {
  Array<String> a;
  a.push_back(String("hello"));
  a.emplace_back("world");
  RGT_REQUIRE(a.size() == 2);
  RGT_CHECK(a[0] == "hello");
  RGT_CHECK(a[1] == "world");

  Array<String> copy(a);
  RGT_REQUIRE(copy.size() == 2);
  RGT_CHECK(copy[1] == "world");

  a.resize(4);
  RGT_REQUIRE(a.size() == 4);
  RGT_CHECK(a[2].empty());
  a.resize(1);
  RGT_CHECK(a[0] == "hello");
  a.clear();
  RGT_CHECK(a.empty());
}

RGT_CASE(array, reserve_ctor) {
  Array<int> a(array_reserve, 100);
  RGT_CHECK(a.size() == 0); // reserve-only: no elements created
  RGT_CHECK(a.empty());
  RGT_CHECK(a.capacity() >= 100);
  a.push_back(1);
  RGT_CHECK(a.size() == 1);
}

RGT_CASE(array, insert_erase) {
  Array<int> a{ 1, 2, 3 };
  a.insert(1, 9);
  RGT_REQUIRE(a.size() == 4);
  RGT_CHECK(a[0] == 1);
  RGT_CHECK(a[1] == 9);
  RGT_CHECK(a[2] == 2);
  RGT_CHECK(a[3] == 3);
  a.insert(0, 0);
  RGT_CHECK(a[0] == 0);
  a.insert(99, 7); // clamped to end
  RGT_CHECK(a.back() == 7);

  a.erase(0);
  RGT_CHECK(a[0] == 1);
  a.erase(1);
  RGT_REQUIRE(a.size() == 4);
  RGT_CHECK(a[1] == 2);
  a.erase(99); // out of range: no-op
  RGT_CHECK(a.size() == 4);

  Array<String> s{ String("a"), String("c") };
  s.insert(1, String("b"));
  RGT_CHECK(s[1] == "b");
  s.erase(0);
  RGT_CHECK(s[0] == "b");
  RGT_CHECK(s[1] == "c");
}

RGT_CASE(array, equality) {
  Array<int> a{ 1, 2, 3 }, b{ 1, 2, 3 }, c{ 1, 2, 4 }, d{ 1, 2 };
  RGT_CHECK(a == b);
  RGT_CHECK(!(a == c));
  RGT_CHECK(!(a == d));
  RGT_CHECK(a != c);
  RGT_CHECK(!(a != b));
  Array<String> sa{ String("x") }, sb{ String("x") }, sc{ String("y") };
  RGT_CHECK(sa == sb);
  RGT_CHECK(sa != sc);
}

RGT_CASE(array, fill_value) {
  Array<int> a{ 1, 2, 3 };
  a.fill(9);
  RGT_CHECK(a[0] == 9 && a[1] == 9 && a[2] == 9);
  RGT_CHECK(a.size() == 3);
}

RGT_CASE(array, fillfull_resize) {
  Array<int> a;
  a.fillfull(5, 4);
  RGT_CHECK(a.size() == 5);
  for (size_t i = 0; i < 5; ++i) RGT_CHECK(a[i] == 4);
  a.fillfull(2, 7); // shrink + refill
  RGT_CHECK(a.size() == 2);
  RGT_CHECK(a[0] == 7 && a[1] == 7);
}

RGT_CASE(array, fill_from_ptr) {
  const int src[4] = { 10, 20, 30, 40 };
  Array<int> a;
  a.fill(4, src);
  RGT_CHECK(a.size() == 4);
  RGT_CHECK(a[0] == 10 && a[3] == 40);
  Array<String> s;
  const String ss[2] = { String("p"), String("q") };
  s.fill(2, ss);
  RGT_CHECK(s[0] == "p" && s[1] == "q");
}

RGT_CASE(array, resize_uninit_set_size) {
  Array<int> a;
  a.reserve(8);
  a.set_size_uninit(3); // только размер, ёмкость достаточна
  RGT_CHECK(a.size() == 3);
  a[0] = 1; a[1] = 2; a[2] = 3;
  a.resize_uninit(6); // рост без инициализации
  RGT_CHECK(a.size() == 6);
  RGT_CHECK(a[0] == 1 && a[2] == 3); // старые данные сохранены
  a[5] = 6;
  RGT_CHECK(a[5] == 6);
  a.resize_uninit(2); // уменьшение делегируется resize
  RGT_CHECK(a.size() == 2);
}

RGT_CASE(array, push_back_fast_path) {
  // Байтовый fast-path push_back: с резервом и с геометрическим ростом.
  Array<int> a;
  a.reserve(1000);
  for (int i = 0; i < 1000; ++i) a.push_back(i * 2);
  RGT_REQUIRE(a.size() == 1000);
  RGT_CHECK(a[0] == 0 && a[999] == 1998);
  long long sum = 0;
  for (int v : a) sum += v;
  RGT_CHECK(sum == 1000LL * 999);

  Array<int> g; // без резерва: рост через удвоение
  for (int i = 0; i < 5000; ++i) g.push_back(i);
  RGT_REQUIRE(g.size() == 5000);
  RGT_CHECK(g[4999] == 4999);

  Array<double> d; // нетривиальный размер элемента (8 байт)
  d.reserve(4);
  d.push_back(1.5);
  d.push_back(2.5);
  RGT_CHECK(d.size() == 2 && d[1] == 2.5);
}

RGT_CASE(array, push_back_odd_sizeof) {
  // Регрессия: sizeof=12 не делит выровненную ёмкость 64 — рост должен
  // срабатывать до записи за границу блока (байтовое условие роста).
  struct Tri { float a, b, c; };
  Array<Tri> a;
  for (int i = 0; i < 200; ++i) {
    Tri t{ float(i), float(i + 1), float(i + 2) };
    a.push_back(t);
  }
  RGT_REQUIRE(a.size() == 200);
  RGT_CHECK(a[5].a == 5 && a[5].c == 7);   // элемент на смещении 60
  RGT_CHECK(a[6].b == 7);                  // первый за границей 64
  RGT_CHECK(a[199].c == 201);
}

RGT_CASE(array, copy_no_zero_fill) {
  // Копия без предварительного zero-fill: данные и независимость.
  Array<int> src;
  for (int i = 0; i < 300; ++i) src.push_back(i + 1);
  Array<int> copy(src);
  RGT_REQUIRE(copy.size() == 300);
  RGT_CHECK(copy[0] == 1 && copy[299] == 300);
  copy[0] = 99;
  RGT_CHECK(src[0] == 1);
  Array<int> empty_src;
  Array<int> empty_copy(empty_src);
  RGT_CHECK(empty_copy.empty());
  Array<String> ss;
  ss.push_back(String("x"));
  ss.push_back(String("yy"));
  Array<String> sc(ss); // нетривиальный тип: copy-конструкторы элементов
  RGT_REQUIRE(sc.size() == 2);
  RGT_CHECK(sc[1] == "yy");
}
