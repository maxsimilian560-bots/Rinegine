#pragma once
/**
 * @file
 * @brief Tests for LIST<T> doubly linked list (include/list.hpp).
 */

RGT_CASE(list, push_iterate) {
  LIST<int> list;
  RGT_CHECK(list.count == 0);
  RGT_CHECK(list.head == nullptr);
  list.push(1);
  list.push(2);
  list.push(3);
  RGT_REQUIRE(list.count == 3);

  int sum = 0, n = 0, last = 0;
  for (auto it = list.begin(); it != list.end(); ++it) {
    sum += *it;
    last = *it;
    ++n;
  }
  RGT_CHECK(n == 3);
  RGT_CHECK(sum == 6);
  RGT_CHECK(last == 3); // push appends to the tail
}

RGT_CASE(list, push_front) {
  LIST<int> list;
  list.push(2);
  list.push_front(1);
  list.push_front(0);
  RGT_REQUIRE(list.count == 3);
  RGT_REQUIRE(list.front() != nullptr);
  RGT_CHECK(*list.front() == 0);
  RGT_REQUIRE(list.back() != nullptr);
  RGT_CHECK(*list.back() == 2);
}

RGT_CASE(list, front_back_empty) {
  LIST<int> list;
  RGT_CHECK(list.front() == nullptr);
  RGT_CHECK(list.back() == nullptr);
  list.push(42);
  RGT_REQUIRE(list.front() != nullptr);
  RGT_CHECK(*list.front() == 42);
  RGT_CHECK(*list.back() == 42);
}

RGT_CASE(list, insert_before) {
  LIST<int> list;
  list.push(1);
  NODE<int>* third = list.push(3);
  list.insert_before(third, 2);
  RGT_REQUIRE(list.count == 3);

  int expected[] = { 1, 2, 3 };
  int i = 0;
  for (auto it = list.begin(); it != list.end(); ++it, ++i)
    RGT_CHECK(*it == expected[i]);

  // insert before head becomes the new head
  list.insert_before(list.head, 0);
  RGT_CHECK(*list.front() == 0);
  // insert before nullptr appends
  list.insert_before(nullptr, 4);
  RGT_CHECK(*list.back() == 4);
  RGT_CHECK(list.count == 5);
}

RGT_CASE(list, erase) {
  LIST<int> list;
  list.push(1);
  NODE<int>* second = list.push(2);
  list.push(3);

  NODE<int>* next = list.erase(second);
  RGT_CHECK(list.count == 2);
  RGT_REQUIRE(next != nullptr);
  RGT_CHECK(next->data == 3);

  // erase head
  list.erase(list.head);
  RGT_REQUIRE(list.count == 1);
  RGT_CHECK(*list.front() == 3);
  // erase tail
  list.erase(list.head);
  RGT_CHECK(list.count == 0);
  RGT_CHECK(list.head == nullptr);
  RGT_CHECK(list.back() == nullptr);
  RGT_CHECK(list.erase(nullptr) == nullptr);
}

RGT_CASE(list, clear_init) {
  LIST<int> list;
  list.push(1);
  list.push(2);
  list.clear();
  RGT_CHECK(list.count == 0);
  RGT_CHECK(list.head == nullptr);
  RGT_CHECK(!(list.begin() != list.end()));

  list.push(9);
  RGT_CHECK(list.count == 1);
  list.init();
  RGT_CHECK(list.count == 0);
}

RGT_CASE(list, emplace) {
  LIST<int> list;
  list.emplace(5);
  list.emplace(6);
  RGT_REQUIRE(list.count == 2);
  RGT_CHECK(*list.front() == 5);
  RGT_CHECK(*list.back() == 6);
}

RGT_CASE(list, nontrivial_type) {
  LIST<String> list;
  list.push(String("one"));
  list.push_front(String("zero"));
  list.emplace("two");
  RGT_REQUIRE(list.count == 3);
  RGT_CHECK(*list.front() == "zero");
  RGT_CHECK(*list.back() == "two");

  NODE<String>* mid = list.head->next;
  RGT_CHECK(mid->data == "one");
  list.erase(mid);
  RGT_CHECK(list.count == 2);
  list.clear();
  RGT_CHECK(list.count == 0);
}

RGT_CASE(list, large_trivial) {
  // sizeof(T) > 8 exercises the const-ref push overload
  struct Big { long long a, b; };
  LIST<Big> list;
  Big v{ 1, 2 };
  list.push(v);
  list.push(Big{ 3, 4 });
  RGT_REQUIRE(list.count == 2);
  RGT_CHECK(list.front()->a == 1);
  RGT_CHECK(list.back()->b == 4);
}

RGT_CASE(list, const_front_back) {
  LIST<int> list;
  const LIST<int>& empty = list;
  RGT_CHECK(empty.front() == nullptr);
  RGT_CHECK(empty.back() == nullptr);
  list.push(1);
  list.push(2);
  RGT_CHECK(*empty.front() == 1);
  RGT_CHECK(*empty.back() == 2);
}

RGT_CASE(list, list_alias) {
  List<int> list; // canonical PascalCase alias of LIST
  list.push(5);
  RGT_REQUIRE(list.count == 1);
  RGT_CHECK(*list.front() == 5);
}

RGT_CASE(list, node_pool) {
  // Пул узлов: несколько чанков (>64), freelist после erase, clear+refill.
  LIST<int> list;
  for (int i = 0; i < 300; ++i) list.push(i);
  RGT_REQUIRE(list.count == 300);
  int sum = 0;
  for (auto it = list.begin(); it != list.end(); ++it) sum += *it;
  RGT_CHECK(sum == 300 * 299 / 2);

  // erase из середины → узлы в freelist; повторные push переиспользуют их
  auto* mid = list.head;
  for (int k = 0; k < 150; ++k) mid = mid->next;
  for (int k = 0; k < 50; ++k) mid = list.erase(mid);
  RGT_CHECK(list.count == 250);
  for (int i = 0; i < 50; ++i) list.push(1000 + i);
  RGT_CHECK(list.count == 300);
  RGT_CHECK(*list.back() == 1049);

  list.clear();
  RGT_CHECK(list.count == 0);
  RGT_CHECK(list.head == nullptr);
  for (int i = 0; i < 10; ++i) list.push_front(i);
  RGT_CHECK(list.count == 10);
  RGT_CHECK(*list.front() == 9);
}

RGT_CASE(list, node_pool_nontrivial) {
  // Нетривиальный T: деструкторы вызываются ровно один раз при clear/erase.
  static int dtor_count = 0;
  struct Item {
    int v;
    Item(int x) : v(x) {}
    ~Item() { ++dtor_count; }
  };
  dtor_count = 0;
  {
    LIST<Item> list;
    // emplace строит на месте (без временных объектов и их деструкторов)
    for (int i = 0; i < 100; ++i) list.emplace(i);
    RGT_CHECK(dtor_count == 0);
    auto* n = list.head->next;
    list.erase(n); // один деструктор
    RGT_CHECK(dtor_count == 1);
    list.clear(); // остальные 99
    RGT_CHECK(dtor_count == 100);
    list.emplace(7);
  } // деструктор списка: ещё один
  RGT_CHECK(dtor_count == 101);
}
