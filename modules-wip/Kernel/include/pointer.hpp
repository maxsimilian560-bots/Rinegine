#pragma once
/**
 * @file
 * @brief Умные указатели: UniquePtr/SharedPtr (RAII, на Allocator) и
 * Raw_Pointer (лёгкая обёртка void*).
 *
 * UniquePtr<T> — единоличное владение (move-only); SharedPtr<T> —
 * разделяемое владение со счётчиком ссылок. Память выделяется через
 * Kernel::Allocator (placement new), освобождение — деструктор +
 * deallocate. MakeUnique/MakeShared конструируют объект на месте.
 * Raw_Pointer — нетипизированная обёртка void* (наблюдение/владение).
 *
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine {
  namespace Kernel {

    /// Единоличное владение объектом T (move-only RAII).
    template <class T>
    class UniquePtr {
      T* ptr_ = nullptr;

    public:
      UniquePtr() = default;
      explicit UniquePtr(T* p) : ptr_(p) {}
      UniquePtr(UniquePtr&& o) noexcept : ptr_(o.ptr_) { o.ptr_ = nullptr; }
      UniquePtr& operator=(UniquePtr&& o) noexcept {
        if (this != &o) { Reset(); ptr_ = o.ptr_; o.ptr_ = nullptr; }
        return *this;
      }
      UniquePtr(const UniquePtr&) = delete;
      UniquePtr& operator=(const UniquePtr&) = delete;
      ~UniquePtr() { Reset(); }

      /// Сырой указатель (не передавая владение).
      T* Get() const { return ptr_; }
      /// Освободить владение (вернуть указатель, не удаляя).
      T* Release() { T* p = ptr_; ptr_ = nullptr; return p; }
      /// Удалить текущий объект и принять новый (по умолчанию nullptr).
      void Reset(T* p = nullptr) {
        if (ptr_) { ptr_->~T(); Allocator::GetDefault().deallocate(ptr_); }
        ptr_ = p;
      }
      /// Заменить владение (старый удаляется).
      UniquePtr& operator=(T* p) { Reset(p); return *this; }

      T& operator*() const { return *ptr_; }
      T* operator->() const { return ptr_; }
      explicit operator bool() const { return ptr_ != nullptr; }
      bool IsValid() const { return ptr_ != nullptr; }
    };

    /// Создать UniquePtr<T>, конструируя T на месте (Allocator).
    template <class T, class... Args>
    UniquePtr<T> MakeUnique(Args&&... args) {
      void* mem = Allocator::GetDefault().allocate(sizeof(T));
      T* obj = new (mem) T(static_cast<Args&&>(args)...);
      return UniquePtr<T>(obj);
    }

    /// Разделяемое владение объектом T (счётчик ссылок).
    template <class T>
    class SharedPtr {
      struct Control {
        T* obj;
        size_t refs;
      };
      Control* ctrl_ = nullptr;

      void DecRef() {
        if (!ctrl_) return;
        if (--ctrl_->refs == 0) {
          if (ctrl_->obj) {
            ctrl_->obj->~T();
            Allocator::GetDefault().deallocate(ctrl_->obj);
          }
          Allocator::GetDefault().deallocate(ctrl_);
        }
        ctrl_ = nullptr;
      }

    public:
      SharedPtr() = default;
      explicit SharedPtr(T* p) {
        if (p) {
          ctrl_ = new (Allocator::GetDefault().allocate(sizeof(Control))) Control{ p, 1 };
        }
      }
      SharedPtr(const SharedPtr& o) : ctrl_(o.ctrl_) { if (ctrl_) ++ctrl_->refs; }
      SharedPtr(SharedPtr&& o) noexcept : ctrl_(o.ctrl_) { o.ctrl_ = nullptr; }
      SharedPtr& operator=(const SharedPtr& o) {
        if (this != &o) { DecRef(); ctrl_ = o.ctrl_; if (ctrl_) ++ctrl_->refs; }
        return *this;
      }
      SharedPtr& operator=(SharedPtr&& o) noexcept {
        if (this != &o) { DecRef(); ctrl_ = o.ctrl_; o.ctrl_ = nullptr; }
        return *this;
      }
      ~SharedPtr() { DecRef(); }

      /// Сырой указатель.
      T* Get() const { return ctrl_ ? ctrl_->obj : nullptr; }
      /// Число ссылок (0 если пусто).
      size_t UseCount() const { return ctrl_ ? ctrl_->refs : 0; }
      /// Сбросить (уменьшить счётчик).
      void Reset() { DecRef(); }
      /// Принять новый объект.
      void Reset(T* p) { DecRef(); if (p) ctrl_ = new (Allocator::GetDefault().allocate(sizeof(Control))) Control{ p, 1 }; }

      T& operator*() const { return *ctrl_->obj; }
      T* operator->() const { return ctrl_->obj; }
      explicit operator bool() const { return ctrl_ != nullptr && ctrl_->obj != nullptr; }
      bool IsValid() const { return ctrl_ != nullptr && ctrl_->obj != nullptr; }
    };

    /// Создать SharedPtr<T> (объект и control-блок — раздельные аллокации).
    template <class T, class... Args>
    SharedPtr<T> MakeShared(Args&&... args) {
      void* mem = Allocator::GetDefault().allocate(sizeof(T));
      T* obj = new (mem) T(static_cast<Args&&>(args)...);
      return SharedPtr<T>(obj);
    }

    /// Нетипизированная обёртка void* (владеет памятью Allocator).
    struct Raw_Pointer {
      void* ptr = nullptr;
      size_t typesize = 0;
      size_t arrsize = 0;

      Raw_Pointer() = default;
      explicit Raw_Pointer(void* in) : ptr(in) {}
      Raw_Pointer(const Raw_Pointer&) = default;
      Raw_Pointer& operator=(const Raw_Pointer&) = default;
      Raw_Pointer(Raw_Pointer&& o) noexcept : ptr(o.ptr), typesize(o.typesize), arrsize(o.arrsize) { o.ptr = nullptr; }
      Raw_Pointer& operator=(Raw_Pointer&& o) noexcept {
        if (this != &o) { clear(); ptr = o.ptr; typesize = o.typesize; arrsize = o.arrsize; o.ptr = nullptr; }
        return *this;
      }

      /// Инициализирован.
      bool is_init() const { return ptr != nullptr; }
      /// Сырой указатель.
      void* get() const { return ptr; }
      /// Выделить typesize байт.
      void init() { clear(); if (typesize) ptr = Allocator::GetDefault().allocate(typesize); }
      /// Принять указатель.
      void init(void* in) { clear(); ptr = in; }
      /// Принять указатель.
      Raw_Pointer& operator=(void* in) { clear(); ptr = in; return *this; }
      /// Доступ (void*).
      void* operator->() { return ptr; }
      /// Освободить память.
      void clear() {
        if (ptr) { Allocator::GetDefault().deallocate(ptr); ptr = nullptr; }
      }
      operator void* () const { return ptr; }
      ~Raw_Pointer() { clear(); }
    };

  }
} // namespace Rinegine