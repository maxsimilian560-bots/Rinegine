#pragma once
/**
 * @brief Тесты мьютекса (Kernel::Mutex/LockGuard), включая конкурентный
 * счётчик под защитой мьютекса.
 */

RGT_CASE(mutex, lock_unlock) {
  Mutex m;
  m.Lock();
  m.Unlock();
  RGT_CHECK(m.TryLock());
  m.Unlock();
}

RGT_CASE(mutex, guard) {
  Mutex m;
  {
    LockGuard g(m);
    RGT_CHECK(!m.TryLock()); // захвачен стражем
  }
  RGT_CHECK(m.TryLock());
  m.Unlock();
}

RGT_CASE(mutex, concurrent_counter) {
  Mutex m;
  long long counter = 0;
  const int N = 4, M = 20000;
  Array<Thread> threads;
  threads.resize(N);
  for (int i = 0; i < N; ++i) {
    threads[i] = Thread([&m, &counter, M] {
      for (int k = 0; k < M; ++k) {
        LockGuard g(m);
        ++counter;
      }
    });
  }
  for (int i = 0; i < N; ++i) threads[i].Join();
  RGT_CHECK(counter == static_cast<long long>(N) * M);
}