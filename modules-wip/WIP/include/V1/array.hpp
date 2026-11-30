#pragma once
/**
 * @file
 * @brief WIP V1 Array — динамический массив поверх V1::Allocator
 * (безопасный аллокатор с head+tail-канарейками). push_back/operator[]/
 * size/resize/clear; рост удвоением ёмкости.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup WIP
 */

#include "allocator.hpp"

namespace Rinegine::WIP::V1 {

  /// Динамический массив (владеет памятью через V1::Allocator).
  template<class T>
  class Array {
    T* data_ = nullptr;
    size_t size_ = 0;
    size_t cap_ = 0;
    Allocator* alloc_;

    void grow(size_t need) {
      if (need <= cap_) return;
      size_t nc = cap_ ? cap_ : 8;
      while (nc < need) nc *= 2;
      T* nd = reinterpret_cast<T*>(alloc_->allocate(nc * sizeof(T)));
      if (data_) {
        __builtin_memcpy(nd, data_, size_ * sizeof(T));
        alloc_->deallocate(data_);
      }
      data_ = nd;
      cap_ = nc;
    }

  public:
    explicit Array(Allocator& a = Allocator::GetDefault()) : alloc_(&a) {}
    ~Array() { clear(); }

    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;

    void push_back(const T& value) {
      grow(size_ + 1);
      data_[size_++] = value;
    }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    T* data() { return data_; }

    void resize(size_t n) {
      grow(n);
      for (size_t i = size_; i < n; ++i) data_[i] = T{};
      size_ = n;
    }

    void clear() {
      if (data_) alloc_->deallocate(data_);
      data_ = nullptr;
      size_ = 0;
      cap_ = 0;
    }
  };

} // namespace Rinegine::WIP::V1