#pragma once
/**
 * @file
 * @brief WIP V1 Allocator — «медленный, но безопасный» вариант: каждый
 * блок — отдельная системная страница с канарейкой-головой (MEM_HEAD) и
 * канарейкой-хвостом (Tail, два magic-слова). check() обнаруживает выход
 * за границы блока с обеих сторон. Переиспользует helpers ядра
 * (SYS_GET_RAW_MEM / MEM_HEAD / RG_MAG_NUM / low_level).
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup WIP
 */

#include <Rinegine/Kernel>

namespace Rinegine::WIP::V1 {

  namespace K = Rinegine::Kernel;

  /// Канарейка-хвост блока (порча любого слова = выход за границы).
  struct Tail {
    uint32_t magic1;
    uint32_t magic2;
  };

  /// Безопасный аллокатор с head+tail-канарейками (без пула).
  class Allocator {
  public:
    using value_type = uint8_t;

    static Allocator& GetDefault() {
      static Allocator instance;
      return instance;
    }
    static Allocator& get_default() { return GetDefault(); }
    static size_t page_size() { return K::Allocator::page_size(); }

    bool operator==(const Allocator&) const noexcept { return true; }

    /// Выделить блок под bytes байт (данные выровнены по cache-line).
    uint8_t* allocate(size_t bytes) {
      if (bytes == 0) return nullptr;
      const size_t cap = K::low_level::align_to_cache_line(bytes);
      const size_t total = sizeof(K::MEM_HEAD) + cap + sizeof(Tail);
      uint8_t* raw = K::SYS_GET_RAW_MEM(total);
      if (!raw) return nullptr;
      auto* head = reinterpret_cast<K::MEM_HEAD*>(raw);
      head->magic = K::RG_MAG_NUM;
      head->flags = static_cast<uint32_t>(K::MEM_FLAG::IS_USED);
      head->size = total;
      auto* tail = reinterpret_cast<Tail*>(raw + total - sizeof(Tail));
      tail->magic1 = K::RG_MAG_NUM;
      tail->magic2 = K::RG_MAG_NUM;
      return raw + sizeof(K::MEM_HEAD);
    }

    bool head_ok(const void* ptr) const {
      if (!ptr) return false;
      const auto* head = reinterpret_cast<const K::MEM_HEAD*>(ptr) - 1;
      return head->magic == K::RG_MAG_NUM;
    }

    bool tail_ok(const void* ptr) const {
      if (!ptr) return false;
      const auto* head = reinterpret_cast<const K::MEM_HEAD*>(ptr) - 1;
      if (head->magic != K::RG_MAG_NUM) return false;
      const auto* tail = reinterpret_cast<const Tail*>(
        reinterpret_cast<const uint8_t*>(head) + head->size - sizeof(Tail));
      return tail->magic1 == K::RG_MAG_NUM && tail->magic2 == K::RG_MAG_NUM &&
             tail->magic1 == tail->magic2;
    }

    /// Полная проверка: голова И хвост целы.
    bool check(const void* ptr) const { return head_ok(ptr) && tail_ok(ptr); }

    size_t data_size(const void* ptr) const {
      if (!ptr) return 0;
      const auto* head = reinterpret_cast<const K::MEM_HEAD*>(ptr) - 1;
      return head->size - sizeof(K::MEM_HEAD) - sizeof(Tail);
    }

    void deallocate(void* ptr) {
      if (!ptr) return;
      auto* head = reinterpret_cast<K::MEM_HEAD*>(ptr) - 1;
      const size_t total = head->size;
      head->magic = 0;
      head->flags = 0;
      head->size = 0;
      uint8_t* raw = reinterpret_cast<uint8_t*>(head);
      K::SYS_DEL_RAW_MEM(raw, total);
    }

    uint8_t* reallocate(void* ptr, size_t new_bytes) {
      if (!ptr) return allocate(new_bytes);
      if (new_bytes == 0) { deallocate(ptr); return nullptr; }
      uint8_t* out = allocate(new_bytes);
      if (!out) return nullptr;
      const size_t old_cap = data_size(ptr);
      const size_t copy = old_cap < new_bytes ? old_cap : new_bytes;
      __builtin_memcpy(out, ptr, copy);
      deallocate(ptr);
      return out;
    }
  };

} // namespace Rinegine::WIP::V1