#pragma once
/**
 * @file
 * @brief Tests for SafeAllocator — the slow-but-safe head+tail canary
 * allocator (include/safe_allocator.hpp). Verifies allocation, reallocation,
 * and detection of buffer overrun past the head AND the tail canaries.
 */

RGT_CASE(safe_allocator, default_allocate_deallocate) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  RGT_CHECK(&a == &SafeAllocator::GetDefault());   // singleton
  RGT_CHECK(&a == &SafeAllocator::get_default()); // snake_case alias

  BYTE* p = a.allocate(128);
  RGT_REQUIRE(p != nullptr);
  RGT_CHECK(a.check(p));
  for (size_t i = 0; i < 128; ++i) p[i] = static_cast<BYTE>(i);
  for (size_t i = 0; i < 128; ++i)
    RGT_CHECK(p[i] == static_cast<BYTE>(i));
  RGT_CHECK(a.check(p)); // запись внутри границ не портит канарейки
  a.deallocate(p);
  a.deallocate(nullptr); // безопасный no-op
}

RGT_CASE(safe_allocator, head_tail_integrity) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  RGT_CHECK(a.head_ok(p));
  RGT_CHECK(a.tail_ok(p));
  RGT_CHECK(a.check(p));
  RGT_CHECK(a.data_size(p) >= 64);
  RGT_CHECK((a.data_size(p) & 63) == 0); // выровнено по cache-line
  a.deallocate(p);
}

RGT_CASE(safe_allocator, detect_tail_overrun) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  RGT_CHECK(a.check(p));
  // Запись ЗА пределы данных — прямо в хвостовую канарейку.
  const size_t cap = a.data_size(p);
  p[cap] = 0xFF;
  RGT_CHECK(a.head_ok(p));   // голова цела
  RGT_CHECK(!a.tail_ok(p));  // хвост повреждён
  RGT_CHECK(!a.check(p));    // блок распознан как испорченный
  a.deallocate(p);           // логирует порчу, но освобождает
}

RGT_CASE(safe_allocator, detect_head_corruption) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  // Портим magic головы (байт перед данными, начало MEM_HEAD).
  BYTE* head = p - sizeof(MEM_HEAD);
  head[0] = 0x00;
  RGT_CHECK(!a.head_ok(p));
  RGT_CHECK(!a.check(p));
  a.deallocate(p);
}

RGT_CASE(safe_allocator, reallocate_preserves) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  BYTE* p = a.allocate(64);
  RGT_REQUIRE(p != nullptr);
  for (size_t i = 0; i < 64; ++i) p[i] = static_cast<BYTE>(i + 1);
  BYTE* q = a.reallocate(p, 256);
  RGT_REQUIRE(q != nullptr);
  RGT_CHECK(a.check(q));
  RGT_CHECK(a.data_size(q) >= 256);
  for (size_t i = 0; i < 64; ++i)
    RGT_CHECK(q[i] == static_cast<BYTE>(i + 1)); // данные сохранены
  a.deallocate(q);
}

RGT_CASE(safe_allocator, reallocate_null_and_zero) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  BYTE* p = a.reallocate(nullptr, 32); // как allocate
  RGT_REQUIRE(p != nullptr);
  RGT_CHECK(a.check(p));
  BYTE* q = a.reallocate(p, 0); // как free
  RGT_CHECK(q == nullptr);
}

RGT_CASE(safe_allocator, many_blocks_isolated) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  Array<BYTE*> ptrs;
  for (int i = 0; i < 128; ++i) {
    BYTE* p = a.allocate(64);
    RGT_REQUIRE(p != nullptr);
    RGT_CHECK(a.check(p));
    p[0] = static_cast<BYTE>(i);
    p[63] = static_cast<BYTE>(255 - i);
    ptrs.push_back(p);
  }
  for (int i = 0; i < 128; ++i) {
    RGT_CHECK(ptrs[i][0] == static_cast<BYTE>(i));
    RGT_CHECK(ptrs[i][63] == static_cast<BYTE>(255 - i));
    RGT_CHECK(a.check(ptrs[i]));
  }
  for (size_t i = 0; i < ptrs.size(); ++i)
    a.deallocate(ptrs[i]);
}

RGT_CASE(safe_allocator, zero_alloc) {
  SafeAllocator& a = SafeAllocator::GetDefault();
  RGT_CHECK(a.allocate(0) == nullptr);
  RGT_CHECK(!a.check(nullptr));
  RGT_CHECK(a.data_size(nullptr) == 0);
}