#pragma once
/**
 * @file
 * @brief SafeAllocator — «медленный, но безопасный» аллокатор с проверкой
 * границ каждого блока: канарейка-голова (MEM_HEAD) и канарейка-хвост
 * (SafeMemTail, два magic-слова). Порча головы или хвоста (выход за
 * пределы массива) обнаруживается при check()/deallocate().
 *
 * Перенос head+tail-механики из экспериментальной WIP-песочницы (V1) в
 * ядро; переиспользует helpers быстрого Allocator (SYS_GET_RAW_MEM /
 * MEM_HEAD / RG_MAG_NUM / low_level). В отличие от быстрого Allocator
 * (проверка только головы), SafeAllocator сверяет ОБЕ границы и потому
 * ловит переполнение буфера с обеих сторон. Каждый блок — отдельная
 * системная страница (без пула), поэтому медленнее, но изолирован.
 *
 * Кроссплатформенно: Linux/Android (mmap) и Windows (VirtualAlloc).
 *
 * Связь с Allocator: та же head+tail-механика (общий SafeMemTail) доступна
 * как compile-time режим основного Allocator — макрос RG_ALLOCATOR_SAFE
 * (см. allocator.hpp). В этом режиме Array/String получают защиту границ
 * без отдельного класса и без runtime-накладных расходов в быстром режиме.
 * SafeAllocator остаётся всегда-безопасным изолированным (per-page) вариантом.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/safe_allocator"

namespace Rinegine::Kernel {

  /// Канарейка-хвост блока: два magic-слова (порча любого = выход за границы).
  struct SafeMemTail {
    uint32_t magic1;
    uint32_t magic2;
  };

  /**
   * @brief Безопасный аллокатор с head+tail-канарейками.
   *
   * Раскладка блока: [MEM_HEAD][данные (выровнены)][SafeMemTail].
   * check() сверяет magic головы и обоих слов хвоста; deallocate()
   * логирует порчу перед освобождением. Не пулится (каждый блок —
   * системная страница), поэтому медленнее быстрого Allocator.
   */
  class SafeAllocator {
  public:
    using value_type = BYTE;

    /// Единственный экземпляр (как Allocator::GetDefault).
    static SafeAllocator& GetDefault() {
      static SafeAllocator instance;
      return instance;
    }
    /// Canonical snake_case alias.
    static SafeAllocator& get_default() { return GetDefault(); }

    static size_t page_size() { return Allocator::page_size(); }

    bool operator==(const SafeAllocator&) const noexcept { return true; }
    bool operator!=(const SafeAllocator&) const noexcept { return false; }

    /**
     * @brief Выделить блок под bytes байт (данные выровнены по cache-line).
     * @return указатель на данные (между головой и хвостом) или nullptr.
     */
    BYTE* allocate(size_t bytes) {
      if (bytes == 0) [[unlikely]] return nullptr;
      const size_t data_cap = low_level::align_to_cache_line(bytes);
      const size_t total = sizeof(MEM_HEAD) + data_cap + sizeof(SafeMemTail);
      BYTE* raw = SYS_GET_RAW_MEM(total);
      if (!raw) [[unlikely]] return nullptr;

      MEM_HEAD* head = reinterpret_cast<MEM_HEAD*>(raw);
      head->magic = RG_MAG_NUM;
      head->flags = static_cast<uint32_t>(MEM_FLAG::IS_USED);
      head->size = total;

      BYTE* data = raw + sizeof(MEM_HEAD);
      SafeMemTail* tail =
        reinterpret_cast<SafeMemTail*>(raw + total - sizeof(SafeMemTail));
      tail->magic1 = RG_MAG_NUM;
      tail->magic2 = RG_MAG_NUM;
      return data;
    }

    /// Целостность головы (magic == RG_MAG_NUM).
    bool head_ok(const void* ptr) const {
      if (!ptr) return false;
      const MEM_HEAD* head = reinterpret_cast<const MEM_HEAD*>(ptr) - 1;
      return head->magic == RG_MAG_NUM;
    }

    /// Целостность хвоста (оба magic-слова == RG_MAG_NUM и равны).
    bool tail_ok(const void* ptr) const {
      if (!ptr) return false;
      const MEM_HEAD* head = reinterpret_cast<const MEM_HEAD*>(ptr) - 1;
      if (head->magic != RG_MAG_NUM) return false;
      const SafeMemTail* tail = reinterpret_cast<const SafeMemTail*>(
        reinterpret_cast<const BYTE*>(head) + head->size - sizeof(SafeMemTail));
      return tail->magic1 == RG_MAG_NUM && tail->magic2 == RG_MAG_NUM &&
             tail->magic1 == tail->magic2;
    }

    /// Полная проверка блока: голова И хвост целы.
    bool check(const void* ptr) const { return head_ok(ptr) && tail_ok(ptr); }

    /// Полезная ёмкость данных (выровненная), без головы/хвоста.
    size_t data_size(const void* ptr) const {
      if (!ptr) return 0;
      const MEM_HEAD* head = reinterpret_cast<const MEM_HEAD*>(ptr) - 1;
      return head->size - sizeof(MEM_HEAD) - sizeof(SafeMemTail);
    }

    /**
     * @brief Освободить блок. При порче головы/хвоста логирует ошибку
     * (обнаруженный выход за границы), но память всё равно освобождает.
     */
    void deallocate(void* ptr) {
      if (!ptr) return;
      MEM_HEAD* head = reinterpret_cast<MEM_HEAD*>(ptr) - 1;
      if (!check(ptr)) [[unlikely]] {
        RG_LOG_LOCK_ERROR(Buffer<160>(
          "SafeAllocator: corruption detected at {:#x} (head_ok={:d} tail_ok={:d}) — buffer overrun",
          (long long)ptr, (int)head_ok(ptr), (int)tail_ok(ptr)));
      }
      const size_t total = head->size;
      head->magic = 0;
      head->flags = 0;
      head->size = 0;
      BYTE* raw = reinterpret_cast<BYTE*>(head);
      SYS_DEL_RAW_MEM(raw, total);
    }

    /**
     * @brief Перевыделить блок: новый блок, копирование min(old, new),
     * освобождение старого (с проверкой). nullptr → allocate; 0 → free.
     */
    BYTE* reallocate(void* ptr, size_t new_bytes) {
      if (!ptr) return allocate(new_bytes);
      if (new_bytes == 0) { deallocate(ptr); return nullptr; }
      BYTE* out = allocate(new_bytes);
      if (!out) [[unlikely]] return nullptr;
      const size_t old_cap = data_size(ptr);
      const size_t copy = old_cap < new_bytes ? old_cap : new_bytes;
      __builtin_memcpy(out, ptr, copy);
      deallocate(ptr);
      return out;
    }
  };

} // namespace Rinegine::Kernel