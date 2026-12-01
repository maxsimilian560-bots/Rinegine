#pragma once
/**
 * @file
 * @brief Тесты compile-time safe-режима Allocator (RG_ALLOCATOR_SAFE):
 * head+tail канарейки в пуле, обнаружение порчи границ. Компилируются
 * только в safe-сборке (-DRG_ALLOCATOR_SAFE); в быстром режиме отсутствуют.
 */

#ifdef RG_ALLOCATOR_SAFE

RGT_CASE(allocator_safe, check_ok) {
  Allocator& a = Allocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  RGT_CHECK(a.check(p));
  for (int i = 0; i < 64; ++i) p[i] = static_cast<BYTE>(i);
  RGT_CHECK(a.check(p)); // запись в пределах не портит канарейки
  a.deallocate(p, 64);
}

RGT_CASE(allocator_safe, tail_corruption) {
  Allocator& a = Allocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  MEM_HEAD* h = reinterpret_cast<MEM_HEAD*>(p) - 1;
  SafeMemTail* t = reinterpret_cast<SafeMemTail*>(
    reinterpret_cast<BYTE*>(h) + h->size - sizeof(SafeMemTail));
  RGT_CHECK(a.check(p));
  const uint32_t saved = t->magic1;
  t->magic1 = 0xDEAD; // имитация выхода за границы (порча хвоста)
  RGT_CHECK(!a.check(p));
  t->magic1 = saved; // восстановить, чтобы deallocate не логировал ошибку
  RGT_CHECK(a.check(p));
  a.deallocate(p, 64);
}

RGT_CASE(allocator_safe, head_corruption) {
  Allocator& a = Allocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  MEM_HEAD* h = reinterpret_cast<MEM_HEAD*>(p) - 1;
  RGT_CHECK(a.check(p));
  const uint32_t saved = h->magic;
  h->magic = 0; // порча головы
  RGT_CHECK(!a.check(p));
  h->magic = saved;
  RGT_CHECK(a.check(p));
  a.deallocate(p, 64);
}

RGT_CASE(allocator_safe, overrun_detected) {
  Allocator& a = Allocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  MEM_HEAD* h = reinterpret_cast<MEM_HEAD*>(p) - 1;
  SafeMemTail* t = reinterpret_cast<SafeMemTail*>(
    reinterpret_cast<BYTE*>(h) + h->size - sizeof(SafeMemTail));
  // Запись за пределами данных (buffer overrun) задевает хвост.
  BYTE* tail_bytes = reinterpret_cast<BYTE*>(t);
  const BYTE saved = tail_bytes[0];
  tail_bytes[0] = 0xFF;
  RGT_CHECK(!a.check(p));
  tail_bytes[0] = saved;
  a.deallocate(p, 64);
}

RGT_CASE(allocator_safe, array_works) {
  // Array/String используют Allocator → в safe-режиме защищены канарейками.
  Array<int> arr;
  arr.resize(256);
  for (int i = 0; i < 256; ++i) arr[i] = i * 3;
  RGT_CHECK(arr[255] == 255 * 3);
  RGT_CHECK(Allocator::GetDefault().check(arr.data()));
  arr.resize(1024);
  RGT_CHECK(arr[255] == 255 * 3); // realloc сохранил данные
  arr[1023] = 7;
  RGT_CHECK(arr[1023] == 7);
  RGT_CHECK(Allocator::GetDefault().check(arr.data()));
}

#endif // RG_ALLOCATOR_SAFE