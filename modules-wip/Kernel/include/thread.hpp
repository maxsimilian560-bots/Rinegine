#pragma once
/**
 * @file
 * @brief Поток без std: pthread (Linux/Android) / CreateThread (Windows).
 * Принимает callable (лямбда/функтор/указатель на функцию) через
 * type-erasure на Allocator (без std::function). Владение callable
 * передаётся потоку: трассампинг освобождает его после Invoke — Join и
 * Detach безопасны без гонок. Некопируемый, move-only.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#if defined(RG_SYS_LINUX)
  #include <pthread.h>
#endif

namespace Rinegine::Kernel {

  class Thread {
    struct CallBase {
      virtual void Invoke() = 0;
      virtual void Destroy() = 0;
      virtual ~CallBase() = default;
    };
    template<class F>
    struct CallImpl final : CallBase {
      F fn;
      size_t sz;
      CallImpl(F&& f, size_t s) : fn(static_cast<F&&>(f)), sz(s) {}
      void Invoke() override { fn(); }
      void Destroy() override {
        this->~CallImpl();
        Allocator::GetDefault().deallocate(this, sz);
      }
    };
    struct StartArg { CallBase* call; };

#if defined(RG_SYS_WINDOWS)
    HANDLE handle_ = nullptr;
    static DWORD WINAPI Entry(LPVOID p) {
      StartArg* a = static_cast<StartArg*>(p);
      CallBase* c = a->call;
      Allocator::GetDefault().deallocate(a, sizeof(StartArg));
      c->Invoke();
      c->Destroy();
      return 0;
    }
#else
    pthread_t handle_{};
    static void* Entry(void* p) {
      StartArg* a = static_cast<StartArg*>(p);
      CallBase* c = a->call;
      Allocator::GetDefault().deallocate(a, sizeof(StartArg));
      c->Invoke();
      c->Destroy();
      return nullptr;
    }
#endif
    bool joinable_ = false;

  public:
    Thread() = default;
    ~Thread() { if (joinable_) Join(); }
    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;

    Thread(Thread&& o) noexcept
      : handle_(o.handle_), joinable_(o.joinable_) {
      o.joinable_ = false;
      o.handle_ = decltype(handle_){};
    }
    Thread& operator=(Thread&& o) noexcept {
      if (this != &o) {
        if (joinable_) Join();
        handle_ = o.handle_;
        joinable_ = o.joinable_;
        o.joinable_ = false;
        o.handle_ = decltype(handle_){};
      }
      return *this;
    }

    /// Запустить callable в новом потоке. F по значению (decayed-тип).
    template<class F>
    explicit Thread(F fn) {
      using Impl = CallImpl<F>;
      void* mem = Allocator::GetDefault().allocate(sizeof(Impl));
      CallBase* c = new (mem) Impl(static_cast<F&&>(fn), sizeof(Impl));
      StartArg* a = reinterpret_cast<StartArg*>(
        Allocator::GetDefault().allocate(sizeof(StartArg)));
      a->call = c;
#if defined(RG_SYS_WINDOWS)
      handle_ = CreateThread(nullptr, 0, Entry, a, 0, nullptr);
      if (!handle_) {
        c->Destroy();
        Allocator::GetDefault().deallocate(a, sizeof(StartArg));
        return;
      }
#else
      if (pthread_create(&handle_, nullptr, Entry, a) != 0) {
        c->Destroy();
        Allocator::GetDefault().deallocate(a, sizeof(StartArg));
        handle_ = pthread_t{};
        return;
      }
#endif
      joinable_ = true;
    }

    /// Дождаться завершения ( callable уже освобождён потоком).
    void Join() {
      if (!joinable_) return;
#if defined(RG_SYS_WINDOWS)
      WaitForSingleObject(handle_, INFINITE);
      CloseHandle(handle_);
      handle_ = nullptr;
#else
      pthread_join(handle_, nullptr);
      handle_ = pthread_t{};
#endif
      joinable_ = false;
    }

    /// Отсоединить поток (callable освободится по завершении сам).
    void Detach() {
      if (!joinable_) return;
#if defined(RG_SYS_WINDOWS)
      CloseHandle(handle_);
      handle_ = nullptr;
#else
      pthread_detach(handle_);
      handle_ = pthread_t{};
#endif
      joinable_ = false;
    }

    bool Joinable() const noexcept { return joinable_; }
  };

} // namespace Rinegine::Kernel