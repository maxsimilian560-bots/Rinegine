#pragma once
/**
 * @file
 * @brief WIP V2 Allocator — «быстрый» вариант: bump-аллокация из одного
 * большого системного пула (без индивидуальных освобождений). allocate
 * двигает курсор, deallocate — no-op, reset() обнуляет курсор. Голова
 * блока (MEM_HEAD) хранит размер; хвостовой канарейки нет (в отличие от
 * V1). Переиспользует helpers ядра.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup WIP
 */

#include <Rinegine/Kernel>

namespace Rinegine::WIP::V2 {

  namespace K = Rinegine::Kernel;

  /// Быстрый bump-аллокатор из одного пула.
  class Allocator {
    uint8_t* pool_ = nullptr;
    size_t cap_ = 0;
    size_t used_ = 0;

  public:
    using value_type = uint8_t;

    static Allocator& GetDefault() {
      static Allocator instance;
      return instance;
    }
    static Allocator& get_default() { return GetDefault(); }
    static size_t page_size() { return K::Allocator::page_size(); }

    Allocator() = default;
    ~Allocator() { release(); }
    Allocator(const Allocator&) = delete;
    Allocator& operator=(const Allocator&) = delete;

    /// Выделить пул на bytes байт (выровнено по странице).
    bool init(size_t bytes = 1024 * 1024) {
      release();
      cap_ = K::low_level::align_to_page(bytes, page_size());
      pool_ = K::SYS_GET_RAW_MEM(cap_);
      used_ = 0;
      return pool_ != nullptr;
    }

    void release() {
      if (pool_) {
        K::SYS_DEL_RAW_MEM(pool_, cap_);
        pool_ = nullptr;
      }
      cap_ = 0;
      used_ = 0;
    }

    /// Bump-выделение: курсор вперёд, без индивидуального освобождения.
    uint8_t* allocate(size_t bytes) {
      if (bytes == 0) return nullptr;
      if (!pool_ && !init()) return nullptr;
      const size_t aligned = K::low_level::align_to_cache_line(bytes);
      if (used_ + aligned > cap_) return nullptr; // пул исчерпан
      uint8_t* out = pool_ + used_;
      used_ += aligned;
      return out;
    }

    /// Индивидуальное освобождение не поддерживается (bump) — no-op.
    void deallocate(void* ptr) { (void)ptr; }

    /// Сброс курсора (все блоки становятся недействительны).
    void reset() { used_ = 0; }

    size_t used() const { return used_; }
    size_t capacity() const { return cap_; }
  };

} // namespace Rinegine::WIP::V2