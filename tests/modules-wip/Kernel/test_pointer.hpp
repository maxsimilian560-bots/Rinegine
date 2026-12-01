#pragma once
/**
 * @brief Тесты умных указателей (UniquePtr/SharedPtr/Raw_Pointer).
 */

RGT_CASE(pointer, unique_basic) {
  auto p = MakeUnique<int>(42);
  RGT_CHECK(p.IsValid());
  RGT_CHECK(*p == 42);
  RGT_CHECK(p.Get() != nullptr);
}

RGT_CASE(pointer, unique_move) {
  auto a = MakeUnique<int>(7);
  int* raw = a.Get();
  UniquePtr<int> b(static_cast<UniquePtr<int>&&>(a));
  RGT_CHECK(!a.IsValid());
  RGT_CHECK(b.Get() == raw);
  RGT_CHECK(*b == 7);
}

RGT_CASE(pointer, unique_reset_release) {
  auto p = MakeUnique<int>(1);
  int* raw = p.Release();
  RGT_CHECK(!p.IsValid());
  RGT_CHECK(raw != nullptr);
  UniquePtr<int> q(raw); // вернуть владение, чтобы освободить
  q.Reset();
  RGT_CHECK(!q.IsValid());
}

RGT_CASE(pointer, unique_struct) {
  struct P { int x; int y; };
  auto p = MakeUnique<P>(P{ 3, 4 });
  RGT_CHECK(p->x == 3);
  RGT_CHECK(p->y == 4);
}

RGT_CASE(pointer, shared_count) {
  auto a = MakeShared<int>(5);
  RGT_CHECK(a.UseCount() == 1);
  {
    auto b = a;
    RGT_CHECK(a.UseCount() == 2);
    RGT_CHECK(*b == 5);
  }
  RGT_CHECK(a.UseCount() == 1);
}

RGT_CASE(pointer, shared_move) {
  auto a = MakeShared<int>(9);
  SharedPtr<int> b(static_cast<SharedPtr<int>&&>(a));
  RGT_CHECK(!a.IsValid());
  RGT_CHECK(b.UseCount() == 1);
  RGT_CHECK(*b == 9);
}

RGT_CASE(pointer, shared_reset) {
  auto a = MakeShared<int>(1);
  auto b = a;
  a.Reset();
  RGT_CHECK(!a.IsValid());
  RGT_CHECK(b.UseCount() == 1);
}

RGT_CASE(pointer, raw_pointer) {
  Raw_Pointer rp;
  rp.typesize = sizeof(int);
  rp.init();
  RGT_CHECK(rp.is_init());
  RGT_CHECK(rp.get() != nullptr);
  rp.clear();
  RGT_CHECK(!rp.is_init());
}