#pragma once
/**
 * @file
 * @brief Tests for Allocator, low_level alignment helpers, system memory
 * wrappers and MEM_FLAG (include/allocator.hpp, src/allocator.hpp).
 */

RGT_CASE(allocator, default_allocate_deallocate) {
  Allocator& a = Allocator::GetDefault();
  RGT_CHECK(&a == &Allocator::GetDefault()); // singleton
  RGT_CHECK(&a == &Allocator::get_default()); // snake_case alias

  BYTE* p = a.allocate(128);
  RGT_REQUIRE(p != nullptr);
  for (size_t i = 0; i < 128; ++i) p[i] = static_cast<BYTE>(i);
  for (size_t i = 0; i < 128; ++i)
    RGT_CHECK(p[i] == static_cast<BYTE>(i));
  a.deallocate(p, 128);
  a.deallocate(nullptr); // must be a safe no-op
}

RGT_CASE(allocator, many_allocations) {
  Allocator& a = Allocator::GetDefault();
  Array<BYTE*> ptrs;
  for (int i = 0; i < 256; ++i) {
    BYTE* p = a.allocate(64);
    RGT_REQUIRE(p != nullptr);
    p[0] = static_cast<BYTE>(i);
    p[63] = static_cast<BYTE>(255 - i);
    ptrs.push_back(p);
  }
  for (int i = 0; i < 256; ++i) {
    RGT_CHECK(ptrs[i][0] == static_cast<BYTE>(i));
    RGT_CHECK(ptrs[i][63] == static_cast<BYTE>(255 - i));
  }
  for (size_t i = 0; i < ptrs.size(); ++i)
    a.deallocate(ptrs[i], 64);
}

RGT_CASE(allocator, large_allocation) {
  Allocator& a = Allocator::GetDefault();
  size_t big = 4 * 1024 * 1024; // forces a fresh pool
  BYTE* p = a.allocate(big);
  RGT_REQUIRE(p != nullptr);
  p[0] = 1;
  p[big - 1] = 2;
  RGT_CHECK(p[0] == 1);
  RGT_CHECK(p[big - 1] == 2);
  a.deallocate(p, big);
}

RGT_CASE(allocator, page_size) {
  size_t ps = Allocator::page_size();
  RGT_CHECK(ps > 0);
  RGT_CHECK((ps & (ps - 1)) == 0); // power of two
  RGT_CHECK(ps == low_level::get_page_size());
}

RGT_CASE(allocator, alignment_helpers) {
  RGT_CHECK(low_level::align_to_page(1, 4096) == 4096);
  RGT_CHECK(low_level::align_to_page(4096, 4096) == 4096);
  RGT_CHECK(low_level::align_to_page(4097, 4096) == 8192);
  RGT_CHECK(low_level::align_to_page(0, 4096) == 0);

  RGT_CHECK(low_level::align_to_cache_line(1) == low_level::CACHE_LINE_SIZE);
  RGT_CHECK(low_level::align_to_cache_line(64) == 64);
  RGT_CHECK(low_level::align_to_cache_line(65) == 128);
  RGT_CHECK(low_level::is_cache_aligned(128));
  RGT_CHECK(!low_level::is_cache_aligned(129));

  RGT_CHECK(low_level::align_to(13, 8) == 16);
  RGT_CHECK(low_level::align_to(16, 8) == 16);
  RGT_CHECK(low_level::align_to<double>(1) == 8);

  alignas(64) BYTE buf[128];
  BYTE* aligned = low_level::align_ptr_to_cache_line(buf + 1);
  RGT_CHECK(low_level::is_cache_aligned(reinterpret_cast<size_t>(aligned)));
  BYTE* a16 = low_level::align_ptr_to(buf + 3, 16);
  RGT_CHECK(reinterpret_cast<size_t>(a16) % 16 == 0);
}

RGT_CASE(allocator, sys_raw_mem) {
  size_t ps = Allocator::page_size();
  BYTE* p = SYS_GET_RAW_MEM(10);
  RGT_REQUIRE(p != nullptr);
  p[0] = 0xAB;
  p[ps - 1] = 0xCD; // whole page is usable
  RGT_CHECK(p[0] == 0xAB);
  RGT_CHECK(p[ps - 1] == 0xCD);
  SYS_DEL_RAW_MEM(p, low_level::align_to_page(10, ps));
  RGT_CHECK(p == nullptr);
  RGT_CHECK(SYS_GET_RAW_MEM(0) == nullptr);
}

RGT_CASE(allocator, sys_mem_head) {
  size_t ps = Allocator::page_size();
  MEM_HEAD* head = SYS_GET_MEM(100);
  RGT_REQUIRE(head != nullptr);
  RGT_CHECK(head->magic == RG_MAG_NUM);
  RGT_CHECK(head->size == low_level::align_to_page(100, ps));
  RGT_CHECK(Flags::has(head->flags, MEM_FLAG::IS_USED));
  RGT_CHECK(Flags::has(head->flags, MEM_FLAG::IS_POOL));

  void* cell = head + 1;
  RGT_CHECK(MEM_RAW_CELL_TEST(head) == 0);
  RGT_CHECK(MEM_CELL_TEST(cell) == 0);
  RGT_CHECK(MEM_CELL_SIZE(cell) == head->size);

  SYS_DEL_MEM(head);
  RGT_CHECK(head == nullptr);
}

RGT_CASE(allocator, mem_test_negative) {
  // negative paths log errors; capture stdout to keep test output clean
  Tests::StdoutCapture cap(String(".rgk_tmp/alloc_neg.txt"));
  int not_rg = 0;
  RGT_CHECK(MEM_CELL_TEST(&not_rg) == 1);
  RGT_CHECK(MEM_CELL_TEST(nullptr) == 1);
  RGT_CHECK(MEM_RAW_CELL_TEST(nullptr) == 1);
  MEM_HEAD fake{};
  fake.magic = 0;
  RGT_CHECK(MEM_RAW_CELL_TEST(&fake) == 1);
  String out = cap.finish();
  RGT_CHECK(out.size() > 0); // errors were reported
}

RGT_CASE(allocator, mem_flag_ops) {
  // MEM_FLAG's own operators (Flags::set/has/clear do not accept MEM_FLAG:
  // the concept requires (val & flag) != 0, and enum class has no != int).
  MEM_FLAG f = MEM_FLAG::INIT | MEM_FLAG::IS_USED;
  RGT_CHECK((f & MEM_FLAG::INIT) == MEM_FLAG::INIT);
  RGT_CHECK((f & MEM_FLAG::IS_USED) == MEM_FLAG::IS_USED);
  RGT_CHECK((f & MEM_FLAG::LOCKED) == static_cast<MEM_FLAG>(0));

  f |= MEM_FLAG::LOCKED;
  RGT_CHECK((f & MEM_FLAG::LOCKED) == MEM_FLAG::LOCKED);
  f &= ~MEM_FLAG::INIT;
  RGT_CHECK((f & MEM_FLAG::INIT) == static_cast<MEM_FLAG>(0));
  f &= ~MEM_FLAG::IS_USED;
  RGT_CHECK((f & MEM_FLAG::IS_USED) == static_cast<MEM_FLAG>(0));
  f |= MEM_FLAG::READ_ONLY;
  RGT_CHECK((f & MEM_FLAG::READ_ONLY) == MEM_FLAG::READ_ONLY);

  RGT_CHECK(static_cast<uint32_t>(~MEM_FLAG::INIT) ==
    ~static_cast<uint32_t>(MEM_FLAG::INIT));

  // Flags:: helpers work on the raw underlying integer
  uint32_t raw = static_cast<uint32_t>(MEM_FLAG::INIT);
  Flags::set(raw, MEM_FLAG::IS_USED);
  RGT_CHECK(Flags::has(raw, MEM_FLAG::IS_USED));
  Flags::clear(raw, MEM_FLAG::INIT);
  RGT_CHECK(!Flags::has(raw, MEM_FLAG::INIT));
}

RGT_CASE(allocator, try_extend_last_block) {
  Allocator& a = Allocator::GetDefault();
  BYTE* p = a.allocate(64);
  p[0] = 1; p[63] = 2;
  // p is the last block: extends in place, data preserved
  RGT_CHECK(a.try_extend(p, 64, 128));
  RGT_CHECK(p[0] == 1 && p[63] == 2);
  p[127] = 3;
  RGT_CHECK(p[127] == 3);
  // a newer allocation makes p no longer the last block
  BYTE* q = a.allocate(64);
  RGT_CHECK(!a.try_extend(p, 128, 256));
  // q is last: extend works
  RGT_CHECK(a.try_extend(q, 64, 128));
  a.deallocate(q);
  a.deallocate(p);
}

RGT_CASE(allocator, try_extend_invalid) {
  Allocator& a = Allocator::GetDefault();
  RGT_CHECK(!a.try_extend(nullptr, 64, 128));
  BYTE* p = a.allocate(64);
  RGT_CHECK(!a.try_extend(p, 64, 64)); // new <= old
  RGT_CHECK(!a.try_extend(p, 64, 32));
  a.deallocate(p);
}

RGT_CASE(allocator, free_empty_old_page) {
  // Регрессия: когда пустеет СТАРАЯ страница, deallocate обязан освобождать
  // её (head), а не текущую (heap.ptr). Иначе активная страница munmap-ится,
  // heap.ptr обнуляется и следующий allocate пишет в unmapped-память.
  Allocator a;
  BYTE* small = a.allocate(64);            // страница 1 (16 МБ)
  RGT_CHECK(small != nullptr);
  small[0] = 7;
  BYTE* big = a.allocate(17 * 1024 * 1024); // > 16 МБ → страница 2
  RGT_CHECK(big != nullptr);
  big[0] = 9;
  a.deallocate(big);   // страница 2 (текущая) пустеет — rewind bump
  a.deallocate(small); // страница 1 (старая) пустеет — освободить именно её
  BYTE* p = a.allocate(64); // должна вернуться валидная память
  RGT_CHECK(p != nullptr);
  p[0] = 42; p[63] = 43;
  RGT_CHECK(p[0] == 42 && p[63] == 43);
  a.deallocate(p);
}

RGT_CASE(allocator, init_banner_gated) {
  // Баннер «Allocator is init!» идёт в MEM-канал (RG_LOG_MEM): при
  // default Log_Level (4=DEBUG) MEM=5 отфильтрован — тихо; при
  // Log_Level=5 (mem-отладка) строка видна в консоли (RG_DEBUG).
  CreateFolder(String(".rgk_tmp"));
  const uint8_t saved_level = Debug::Log_Level;
  {
    Tests::StdoutCapture cap(String(".rgk_tmp/alloc_banner_default.txt"));
    Allocator a; // ctor → init() → путь баннера
    String out = cap.finish();
    RGT_CHECK(out.find("Allocator is init") == String::npos);
  }
  {
    Debug::Log_Level = 5; // MEM
    Tests::StdoutCapture cap(String(".rgk_tmp/alloc_banner_mem.txt"));
    Allocator a;
    Debug::Log_Level = saved_level; // восстановить до проверок
    String out = cap.finish();
    RGT_CHECK(out.find("Allocator is init") != String::npos);
  }
  RGT_CHECK(Debug::Log_Level == saved_level);
}
