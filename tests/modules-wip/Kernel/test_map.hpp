#pragma once
/**
 * @brief Тесты Map<K,V> (хеш-таблица).
 */

RGT_CASE(map, int_insert_find) {
  Map<int, int> m;
  m.Insert(1, 10);
  m.Insert(2, 20);
  RGT_CHECK(m.Size() == 2);
  RGT_CHECK(m.Contains(1));
  RGT_CHECK(*m.Find(1) == 10);
  RGT_CHECK(m.Find(3) == nullptr);
}

RGT_CASE(map, update_remove) {
  Map<int, int> m;
  m.Insert(1, 10);
  m.Insert(1, 99);
  RGT_CHECK(m.Size() == 1);
  RGT_CHECK(*m.Find(1) == 99);
  RGT_CHECK(m.Remove(1));
  RGT_CHECK(!m.Contains(1));
  RGT_CHECK(m.Size() == 0);
  RGT_CHECK(m.Empty());
}

RGT_CASE(map, operator_subscript) {
  Map<int, int> m;
  m[5] = 50;
  RGT_CHECK(m[5] == 50);
  RGT_CHECK(m.Size() == 1);
}

RGT_CASE(map, rehash_many) {
  Map<int, int> m;
  for (int i = 0; i < 100; ++i) m.Insert(i, i * 2);
  RGT_CHECK(m.Size() == 100);
  RGT_CHECK(*m.Find(50) == 100);
  RGT_CHECK(*m.Find(99) == 198);
}

RGT_CASE(map, string_keys) {
  Map<String, int> m;
  m.Insert("alpha", 1);
  m.Insert("beta", 2);
  RGT_CHECK(m.Contains("alpha"));
  RGT_CHECK(*m.Find("beta") == 2);
  RGT_CHECK(m.Find("gamma") == nullptr);
}

RGT_CASE(map, clear) {
  Map<int, int> m;
  m.Insert(1, 1);
  m.Insert(2, 2);
  m.Clear();
  RGT_CHECK(m.Size() == 0);
  RGT_CHECK(!m.Contains(1));
}

RGT_CASE(map, move_only_values) {
  Map<String, UniquePtr<int>> m;
  m.Insert("a", MakeUnique<int>(1));
  m.Insert("b", MakeUnique<int>(2));
  RGT_CHECK(m.Size() == 2);
  RGT_CHECK(*m.Find("a")->Get() == 1);
  m.Insert("a", MakeUnique<int>(9)); // обновление move-only
  RGT_CHECK(*m.Find("a")->Get() == 9);
  for (int i = 0; i < 40; ++i) m.Insert(to_string(i), MakeUnique<int>(i)); // rehash
  RGT_CHECK(*m.Find("b")->Get() == 2);
  RGT_CHECK(*m.Find("a")->Get() == 9);
  RGT_CHECK(m.Remove("a"));
  RGT_CHECK(!m.Contains("a"));
}

RGT_CASE(map, rehash_direct) {
  Map<int, int> m;
  for (int i = 0; i < 20; ++i) m.Insert(i, i * 3);
  m.Rehash(256); // explicit rehash keeps all elements
  RGT_CHECK(m.BucketCount() == 256);
  RGT_CHECK(m.Size() == 20);
  for (int i = 0; i < 20; ++i) {
    RGT_REQUIRE(m.Contains(i));
    RGT_CHECK(*m.Find(i) == i * 3);
  }
  m.Insert(100, 300); // still usable after rehash
  RGT_CHECK(*m.Find(100) == 300);
  RGT_CHECK(m.Remove(5));
  RGT_CHECK(!m.Contains(5));
}