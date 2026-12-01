#pragma once
/**
 * @brief Тесты атомарных операций и спинлока (Kernel::Atomic/SpinLock).
 */

RGT_CASE(atomic, load_store) {
  Atomic<int> a{ 5 };
  RGT_CHECK(a.Load() == 5);
  a.Store(10);
  RGT_CHECK(a.Load() == 10);
  RGT_CHECK(static_cast<int>(a) == 10);
  a = 42;
  RGT_CHECK(a.Load() == 42);
}

RGT_CASE(atomic, exchange) {
  Atomic<int> a{ 1 };
  RGT_CHECK(a.Exchange(2) == 1);
  RGT_CHECK(a.Load() == 2);
}

RGT_CASE(atomic, compare_exchange) {
  Atomic<int> a{ 1 };
  int expected = 1;
  RGT_CHECK(a.CompareExchange(expected, 3));
  RGT_CHECK(a.Load() == 3);
  expected = 1; // неверное ожидание
  RGT_CHECK(!a.CompareExchange(expected, 9));
  RGT_CHECK(expected == 3); // обновлено фактическим
  RGT_CHECK(a.Load() == 3);
}

RGT_CASE(atomic, fetch_add_sub) {
  Atomic<int> a{ 10 };
  RGT_CHECK(a.FetchAdd(5) == 10);
  RGT_CHECK(a.Load() == 15);
  RGT_CHECK(a.AddFetch(5) == 20);
  RGT_CHECK(a.FetchSub(2) == 20);
  RGT_CHECK(a.Load() == 18);
}

RGT_CASE(atomic, bool_and_pointer) {
  Atomic<bool> b{ false };
  RGT_CHECK(!b.Load());
  b.Store(true);
  RGT_CHECK(b.Load());
  int x = 7;
  Atomic<int*> p{ nullptr };
  RGT_CHECK(p.Load() == nullptr);
  p.Store(&x);
  RGT_CHECK(p.Load() == &x);
  RGT_CHECK(*p.Load() == 7);
}

RGT_CASE(atomic, memory_orders) {
  Atomic<size_t> a{ 0 };
  a.Store(1, MemoryOrder::Relaxed);
  RGT_CHECK(a.Load(MemoryOrder::Relaxed) == 1);
  a.Store(2, MemoryOrder::Release);
  RGT_CHECK(a.Load(MemoryOrder::Acquire) == 2);
  RGT_CHECK(a.Exchange(3, MemoryOrder::AcqRel) == 2);
  RGT_CHECK(a.Load(MemoryOrder::SeqCst) == 3);
}

RGT_CASE(atomic, spinlock) {
  SpinLock l;
  RGT_CHECK(l.TryLock());
  l.Unlock();
  l.Lock();
  l.Unlock();
  {
    SpinGuard g(l);
    RGT_CHECK(!l.TryLock()); // уже захвачен
  }
  RGT_CHECK(l.TryLock()); // освободился после стража
  l.Unlock();
}