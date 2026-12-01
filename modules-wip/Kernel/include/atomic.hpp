#pragma once
/**
 * @file
 * @brief Атомарные операции и спинлок без std: обёртки над compiler-atomics
 * (__atomic builtins). Lock-free для типов размером 1/2/4/8 байт —
 * realtime-совместимо (микшер/ринг-буферы Sound). Публичный API — типы
 * ядра, без std::atomic.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel {

  /// Порядки памяти (значения совпадают с __ATOMIC_*).
  enum class MemoryOrder : int {
    Relaxed = __ATOMIC_RELAXED,
    Consume = __ATOMIC_CONSUME,
    Acquire = __ATOMIC_ACQUIRE,
    Release = __ATOMIC_RELEASE,
    AcqRel  = __ATOMIC_ACQ_REL,
    SeqCst  = __ATOMIC_SEQ_CST
  };

  /**
   * @brief Атомарная переменная (lock-free, trivially copyable T, ≤8 байт).
   * Некопируема; Load/Store/Exchange/CompareExchange/FetchAdd/FetchSub.
   */
  template<typename T>
  class Atomic {
    static_assert(sizeof(T) <= 8, "Atomic<T>: T must fit in 8 bytes");
    T value_;

  public:
    Atomic() noexcept : value_{} {}
    explicit Atomic(T v) noexcept : value_(v) {}
    Atomic(const Atomic&) = delete;
    Atomic& operator=(const Atomic&) = delete;

    T Load(MemoryOrder o = MemoryOrder::SeqCst) const noexcept {
      return __atomic_load_n(&value_, static_cast<int>(o));
    }
    void Store(T v, MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      __atomic_store_n(&value_, v, static_cast<int>(o));
    }
    T Exchange(T v, MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      return __atomic_exchange_n(&value_, v, static_cast<int>(o));
    }
    /// CAS: при успехе пишет desired; при неудаче — фактическое в expected.
    bool CompareExchange(T& expected, T desired,
                         MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      return __atomic_compare_exchange_n(&value_, &expected, desired,
        false, static_cast<int>(o), static_cast<int>(o));
    }
    T FetchAdd(T v, MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      return __atomic_fetch_add(&value_, v, static_cast<int>(o));
    }
    T FetchSub(T v, MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      return __atomic_fetch_sub(&value_, v, static_cast<int>(o));
    }
    T AddFetch(T v, MemoryOrder o = MemoryOrder::SeqCst) noexcept {
      return __atomic_add_fetch(&value_, v, static_cast<int>(o));
    }

    operator T() const noexcept { return Load(); }
    T operator=(T v) noexcept { Store(v); return v; }
  };

  /// Спинлок на __atomic_test_and_set (без std, realtime-совместим).
  class SpinLock {
    volatile unsigned char flag_ = 0;

  public:
    SpinLock() = default;
    SpinLock(const SpinLock&) = delete;
    SpinLock& operator=(const SpinLock&) = delete;

    void Lock() noexcept {
      while (__atomic_test_and_set(&flag_, __ATOMIC_ACQUIRE)) {}
    }
    bool TryLock() noexcept {
      return !__atomic_test_and_set(&flag_, __ATOMIC_ACQUIRE);
    }
    void Unlock() noexcept { __atomic_clear(&flag_, __ATOMIC_RELEASE); }
  };

  /// RAII-захват спинлока.
  class SpinGuard {
    SpinLock& lock_;

  public:
    explicit SpinGuard(SpinLock& l) noexcept : lock_(l) { lock_.Lock(); }
    ~SpinGuard() { lock_.Unlock(); }
    SpinGuard(const SpinGuard&) = delete;
    SpinGuard& operator=(const SpinGuard&) = delete;
  };

} // namespace Rinegine::Kernel