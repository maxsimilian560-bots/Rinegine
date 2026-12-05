#pragma once
/**
 * @file
 * @brief Реализация аллокатора (страницы, пул, MEM_HEAD).
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine::Kernel {
#ifndef CACHE_LINE_SIZE_BYTE
#define CACHE_LINE_SIZE_BYTE 64
#endif




  const size_t low_level::CACHE_LINE_SIZE = CACHE_LINE_SIZE_BYTE;

  static_assert((low_level::CACHE_LINE_SIZE& (low_level::CACHE_LINE_SIZE - 1)) == 0, "CACHE_LINE_SIZE must be a power of 2");


  struct Allocator::ChainNode {
    BYTE* prev = nullptr;
    BYTE* next = nullptr;
    BYTE* end = nullptr;
    size_t cell_used = 0;
  };





  size_t Allocator::allocator_count = 0;

  Allocator::Allocator() {
    allocator_count++;
    heap.ptr = nullptr;
    heap.end = nullptr;
    heap.owns = nullptr;
    init();
  }
  Allocator::Allocator(const Allocator& in) {
    allocator_count++;
    heap.ptr = in.heap.ptr ;
    heap.end = in.heap.end ;    
    
  }
  bool Allocator::init() {
    if (heap.ptr != nullptr)return 1;
    size_of_allocate = Min(Allocator::max_alloc_page_size, Allocator::page_size() * Allocator::base_alloc_page_count * ((size_of_allocate / 2) + 1));
    heap.ptr = SYS_GET_RAW_MEM(size_of_allocate);
    ((ChainNode*)heap.ptr)->next = nullptr;
    ((ChainNode*)heap.ptr)->prev = nullptr;
    ((ChainNode*)heap.ptr)->cell_used = 0;
    ((ChainNode*)heap.ptr)->end = heap.ptr + size_of_allocate;
    heap.end = ((ChainNode*)heap.ptr)->end;
    heap.next = Rinegine::Kernel::low_level::align_ptr_to_cache_line(heap.ptr + sizeof(ChainNode));
    // Баннер инициализации — в MEM-канал отладки (RG_LOG_MEM): тихо в
    // релизе и при обычном debug (Log_Level=4), виден только при
    // mem-отладке (Log_Level>=5). Безусловный rg_cout-вывод убран.
    RG_LOG_MEM("Allocator is init!");
    return 1;
  }
  // bool Allocator::is_init(){
  //   return (heap.ptr!=nullptr);
  // }
  // Compile-time safe-режим: RG_ALLOCATOR_SAFE добавляет per-block
  // head+tail канарейки (как SafeAllocator) прямо в пул Allocator —
  // Array/String получают защиту без отдельного класса. По умолчанию
  // (макрос не определён) — быстрый bump-путь без накладных расходов.
#ifdef RG_ALLOCATOR_SAFE
  // Регион хвоста выровнен до 16, чтобы шаг блока сохранял 16-байтное
  // выравнивание данных (data = block + sizeof(MEM_HEAD)).
  static constexpr size_t SAFE_TAIL_REGION = 16;
#endif

  BYTE* Allocator::allocate(size_t in) {
#ifdef RG_ALLOCATOR_SAFE
    if (in == 0) [[unlikely]] return nullptr;
    const size_t data_cap = low_level::align_to_cache_line(in);
    const size_t total = sizeof(MEM_HEAD) + data_cap + SAFE_TAIL_REGION;
#else
    // Шаг bump-а кратен выравниванию max_align_t: иначе произвольные
    // размеры (логи, Console) сдвигают пул и следующие массивы/wchar-буферы
    // оказываются невыровненными (wcslen/SSE читают мусор).
    const size_t total = low_level::align_to(in, alignof(max_align_t));
#endif
    if (heap.next + total >= heap.end) [[unlikely]] {
      size_of_allocate = Max(Min(Allocator::max_alloc_page_size, Allocator::page_size() * Allocator::base_alloc_page_count * ((size_of_allocate / 2) + 1)), total + low_level::CACHE_LINE_SIZE);
      BYTE* next_pool = SYS_GET_RAW_MEM(size_of_allocate);
      ((ChainNode*)heap.ptr)->next = next_pool;
      ((ChainNode*)next_pool)->next = nullptr;
      ((ChainNode*)next_pool)->prev = heap.ptr;
      ((ChainNode*)next_pool)->cell_used = 0;
      ((ChainNode*)next_pool)->end = next_pool + size_of_allocate;
      heap.end = ((ChainNode*)next_pool)->end;
      heap.ptr = next_pool;
      heap.next = Rinegine::Kernel::low_level::align_ptr_to_cache_line(heap.ptr + sizeof(ChainNode));

    }
    ((ChainNode*)heap.ptr)->cell_used++;
    BYTE* out = heap.next;
    heap.next += total;
#ifdef RG_ALLOCATOR_SAFE
    MEM_HEAD* head = reinterpret_cast<MEM_HEAD*>(out);
    head->magic = RG_MAG_NUM;
    head->flags = static_cast<uint32_t>(MEM_FLAG::IS_USED);
    head->size = total;
    SafeMemTail* tail = reinterpret_cast<SafeMemTail*>(out + total - sizeof(SafeMemTail));
    tail->magic1 = RG_MAG_NUM;
    tail->magic2 = RG_MAG_NUM;
    return out + sizeof(MEM_HEAD);
#else
    return out;
#endif
  }

  bool Allocator::try_extend(void* ptr, size_t old_bytes, size_t new_bytes) {
    if (ptr == nullptr || heap.ptr == nullptr || new_bytes <= old_bytes) return false;
#ifdef RG_ALLOCATOR_SAFE
    BYTE* block = reinterpret_cast<BYTE*>(ptr) - sizeof(MEM_HEAD);
    MEM_HEAD* head = reinterpret_cast<MEM_HEAD*>(block);
    if (head->magic != RG_MAG_NUM) return false;
    const size_t old_total = head->size;
    const size_t new_total = sizeof(MEM_HEAD) +
      low_level::align_to_cache_line(new_bytes) + SAFE_TAIL_REGION;
    if (block + old_total != heap.next) return false;
    const size_t delta = new_total - old_total;
    if (heap.next + delta >= heap.end) return false;
    heap.next += delta;
    head->size = new_total;
    SafeMemTail* tail = reinterpret_cast<SafeMemTail*>(block + new_total - sizeof(SafeMemTail));
    tail->magic1 = RG_MAG_NUM;
    tail->magic2 = RG_MAG_NUM;
    return true;
#else
    BYTE* p = reinterpret_cast<BYTE*>(ptr);
    if (p + old_bytes != heap.next) return false;
    const size_t delta = low_level::align_to(new_bytes, alignof(max_align_t)) -
      low_level::align_to(old_bytes, alignof(max_align_t));
    if (heap.next + delta >= heap.end) return false;
    heap.next += delta;
    return true;
#endif
  }

  bool Allocator::check(const void* ptr) const {
#ifdef RG_ALLOCATOR_SAFE
    if (!ptr) return false;
    const MEM_HEAD* head = reinterpret_cast<const MEM_HEAD*>(ptr) - 1;
    if (head->magic != RG_MAG_NUM) return false;
    const SafeMemTail* tail = reinterpret_cast<const SafeMemTail*>(
      reinterpret_cast<const BYTE*>(head) + head->size - sizeof(SafeMemTail));
    return tail->magic1 == RG_MAG_NUM && tail->magic2 == RG_MAG_NUM;
#else
    (void)ptr;
    return true;
#endif
  }
  void Allocator::deallocate(void* ptr, size_t) {
    if (heap.ptr == nullptr) { RG_LOG_LOCK_ERROR("Deallocation of a memory cell from an already deallocated pool");return; }
    if (ptr == nullptr)return;
#ifdef RG_ALLOCATOR_SAFE
    if (!check(ptr)) [[unlikely]] {
      const MEM_HEAD* h = reinterpret_cast<const MEM_HEAD*>(ptr) - 1;
      const SafeMemTail* t = reinterpret_cast<const SafeMemTail*>(
        reinterpret_cast<const BYTE*>(h) + h->size - sizeof(SafeMemTail));
      RG_LOG_LOCK_ERROR(Buffer<160>(
        "Allocator(safe): corruption at {:#x} (head={:d} tail={:d}/{:d}) — buffer overrun",
        (long long)ptr, (int)(h->magic == RG_MAG_NUM),
        (int)(t->magic1 == RG_MAG_NUM), (int)(t->magic2 == RG_MAG_NUM)));
    }
#endif
    BYTE* head = heap.ptr;
    while (!(ptr > head && ptr < ((ChainNode*)head)->end)) {
      head = ((ChainNode*)head)->prev;
      if (head == nullptr) [[unlikely]] {
        RG_LOG_LOCK_WARN(Buffer<256>("deallocate get a ptr, but this allocator hasn't this"));
        return;
      }
    }
    ((ChainNode*)head)->cell_used--;
    if (((ChainNode*)head)->cell_used == 0) [[unlikely]] {
      if (head != heap.ptr) [[unlikely]] {
        if (((ChainNode*)head)->prev)
          ((ChainNode*)(((ChainNode*)head)->prev))->next = ((ChainNode*)head)->next;
        if (((ChainNode*)head)->next)
          ((ChainNode*)(((ChainNode*)head)->next))->prev = ((ChainNode*)head)->prev;
        // Освобождаем именно опустевшую СТАРУЮ страницу (head), а не
        // текущую (heap.ptr): иначе активная страница munmap-ится,
        // heap.ptr обнуляется и следующие allocate пишут в unmapped.
        Rinegine::Kernel::SYS_DEL_RAW_MEM(head, size_t(((ChainNode*)head)->end - head));
      }
      else {
        heap.next = Rinegine::Kernel::low_level::align_ptr_to_cache_line(heap.ptr + sizeof(ChainNode));
      }
    }


  }
  Allocator::~Allocator() {
    allocator_count--;
    if (allocator_count == 0) [[unlikely]] {
      while (heap.ptr != nullptr) {
        BYTE* head = ((ChainNode*)heap.ptr)->prev;
        Rinegine::Kernel::SYS_DEL_RAW_MEM(heap.ptr, size_t(((ChainNode*)heap.ptr)->end - heap.ptr));
        heap.ptr = head;
      }
    }
  }





}
