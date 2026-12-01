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