/**
 * @file
 * @brief Пример инструментов многопоточности ядра (без std): Thread,
 * Mutex/LockGuard, Atomic, SpinLock/SpinGuard, Action. Параллельная сумма
 * массива, конкурентный счётчик под мьютексом и спинлоком, producer/consumer
 * через Atomic-индекс. Идеологически отдельный пример: конкурентность.
 *
 * Сборка (из корня фреймворка):
 *   bash tests/modules-wip/Kernel/build.sh   # librg-wip-kernel.a
 *   echo threading_demo.rgset | ./bin/rgcmd
 * Запуск: ./threading_demo
 */

#ifndef RG_DEBUG
  #define RG_DEBUG
#endif
#include <Rinegine/WIP/Kernel>
#include <Rinegine/WIP/Shorts>

namespace K = Rinegine::Kernel;

int K::rg_main() {
  using namespace K;
  Debug::no_close();

  const int kWorkers = 4;
  const int kPerWorker = 100000;

  // 1) Параллельная сумма: каждый поток считает свой диапазон, результат
  //    аккумулируется в Atomic<long long> (lock-free FetchAdd).
  Atomic<long long> total{ 0 };
  Array<Thread> workers;
  workers.resize(kWorkers);
  for (int w = 0; w < kWorkers; ++w) {
    workers[w] = Thread([w, &total] {
      long long local = 0;
      for (int i = 0; i < kPerWorker; ++i) local += (w + 1);
      total.FetchAdd(local);
    });
  }
  for (int w = 0; w < kWorkers; ++w) workers[w].Join();
  // ожидаемая сумма: kPerWorker * (1+2+3+4)
  const long long expected = (long long)kPerWorker * (kWorkers * (kWorkers + 1) / 2);
  rg_cout << "parallel sum: " << total.Load() << " (expected " << expected << ")\n";
  const bool sum_ok = total.Load() == expected;

  // 2) Конкурентный счётчик под Mutex (RAII LockGuard).
  Mutex mtx;
  long long guarded = 0;
  Array<Thread> inc;
  inc.resize(kWorkers);
  for (int w = 0; w < kWorkers; ++w) {
    inc[w] = Thread([&mtx, &guarded] {
      for (int i = 0; i < kPerWorker; ++i) {
        LockGuard g(mtx);
        ++guarded;
      }
    });
  }
  for (int w = 0; w < kWorkers; ++w) inc[w].Join();
  rg_cout << "mutex counter: " << guarded << "\n";
  const bool mutex_ok = guarded == (long long)kWorkers * kPerWorker;

  // 3) Спинлок (realtime-совместимый) — тот же счётчик через SpinGuard.
  SpinLock spin;
  long long spun = 0;
  Array<Thread> sp;
  sp.resize(kWorkers);
  for (int w = 0; w < kWorkers; ++w) {
    sp[w] = Thread([&spin, &spun] {
      for (int i = 0; i < kPerWorker; ++i) {
        SpinGuard g(spin);
        ++spun;
      }
    });
  }
  for (int w = 0; w < kWorkers; ++w) sp[w].Join();
  rg_cout << "spinlock counter: " << spun << "\n";
  const bool spin_ok = spun == (long long)kWorkers * kPerWorker;

  // 4) Action (type-erased callable) запускается в потоке.
  Atomic<int> flag{ 0 };
  Action act([&flag] { flag.Store(7); });
  Thread t(Util::move(act));
  t.Join();
  rg_cout << "action in thread: flag=" << flag.Load() << "\n";
  const bool action_ok = flag.Load() == 7;

  // 5) CompareExchange (lock-free CAS).
  Atomic<int> cas{ 10 };
  int exp = 10;
  const bool swapped = cas.CompareExchange(exp, 20);
  rg_cout << "CAS: swapped=" << swapped << " value=" << cas.Load() << "\n";
  const bool cas_ok = swapped && cas.Load() == 20;

  const bool ok = sum_ok && mutex_ok && spin_ok && action_ok && cas_ok;
  rg_cout << (ok ? "threading_demo: ALL OK\n" : "threading_demo: FAILURE\n");
  return ok ? 0 : 1;
}
