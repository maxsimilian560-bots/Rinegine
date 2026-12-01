#pragma once
/**
 * @file
 * @brief Мьютекс без std: pthread_mutex (Linux/Android) / CRITICAL_SECTION
 * (Windows). RAII LockGuard. Публичный API — типы ядра, без std::mutex.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#if defined(RG_SYS_LINUX)
  #include <pthread.h>
#endif

namespace Rinegine::Kernel {

  /// Невзаимный мьютекс (platform-native). Некопируемый.
  class Mutex {
#if defined(RG_SYS_WINDOWS)
    CRITICAL_SECTION cs_;
#else
    pthread_mutex_t m_;
#endif

  public:
    Mutex() noexcept {
#if defined(RG_SYS_WINDOWS)
      InitializeCriticalSection(&cs_);
#else
      pthread_mutex_init(&m_, nullptr);
#endif
    }
    ~Mutex() {
#if defined(RG_SYS_WINDOWS)
      DeleteCriticalSection(&cs_);
#else
      pthread_mutex_destroy(&m_);
#endif
    }
    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;

    void Lock() noexcept {
#if defined(RG_SYS_WINDOWS)
      EnterCriticalSection(&cs_);
#else
      pthread_mutex_lock(&m_);
#endif
    }
    void Unlock() noexcept {
#if defined(RG_SYS_WINDOWS)
      LeaveCriticalSection(&cs_);
#else
      pthread_mutex_unlock(&m_);
#endif
    }
    bool TryLock() noexcept {
#if defined(RG_SYS_WINDOWS)
      return TryEnterCriticalSection(&cs_) != 0;
#else
      return pthread_mutex_trylock(&m_) == 0;
#endif
    }
  };

  /// RAII-захват мьютекса.
  class LockGuard {
    Mutex& m_;

  public:
    explicit LockGuard(Mutex& m) noexcept : m_(m) { m_.Lock(); }
    ~LockGuard() { m_.Unlock(); }
    LockGuard(const LockGuard&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
  };

} // namespace Rinegine::Kernel