#pragma once
/**
 * @brief Тесты потока (Kernel::Thread): Join/Detach/move, лямбды с захватом,
 * конкурентный счётчик на Atomic, стресс создания/освобождения callable.
 */

RGT_CASE(thread, join) {
  Atomic<int> done{ 0 };
  Thread t([&done] { done.Store(1); });
  RGT_CHECK(t.Joinable());
  t.Join();
  RGT_CHECK(!t.Joinable());
  RGT_CHECK(done.Load() == 1);
  t.Join(); // повторный Join безопасен
}

RGT_CASE(thread, lambda_capture_value) {
  Atomic<int> result{ 0 };
  int base = 100;
  Thread t([&result, base] { result.Store(base + 23); });
  t.Join();
  RGT_CHECK(result.Load() == 123);
}

RGT_CASE(thread, detach) {
  Atomic<int> done{ 0 };
  {
    Thread t([&done] { done.Store(1); });
    t.Detach();
    RGT_CHECK(!t.Joinable());
  }
  // bounded spin: detached-поток выставляет флаг
  for (int i = 0; i < 100000000 && !done.Load(); ++i) {}
  RGT_CHECK(done.Load() == 1);
}

RGT_CASE(thread, move) {
  Atomic<int> done{ 0 };
  Thread a([&done] { done.Store(1); });
  Thread b(static_cast<Thread&&>(a));
  RGT_CHECK(!a.Joinable());
  RGT_CHECK(b.Joinable());
  b.Join();
  RGT_CHECK(done.Load() == 1);

  Atomic<int> done2{ 0 };
  Thread c([&done2] { done2.Store(1); });
  Thread d;
  d = static_cast<Thread&&>(c);
  RGT_CHECK(!c.Joinable());
  RGT_CHECK(d.Joinable());
  d.Join();
  RGT_CHECK(done2.Load() == 1);
}

RGT_CASE(thread, concurrent_atomic_counter) {
  Atomic<int> counter{ 0 };
  const int N = 4, M = 20000;
  Array<Thread> threads;
  threads.resize(N);
  for (int i = 0; i < N; ++i)
    threads[i] = Thread([&counter, M] {
      for (int k = 0; k < M; ++k) counter.FetchAdd(1);
    });
  for (int i = 0; i < N; ++i) threads[i].Join();
  RGT_CHECK(counter.Load() == N * M);
}

RGT_CASE(thread, many_sequential) {
  // Стесс type-erasure: много кратких потоков (alloc/free callable).
  Atomic<int> sum{ 0 };
  for (int i = 0; i < 200; ++i) {
    Thread t([&sum, i] { sum.FetchAdd(i); });
    t.Join();
  }
  RGT_CHECK(sum.Load() == 200 * 199 / 2);
}