#pragma once
/**
 * @file
 * @brief Implementation of basic types
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



#define RG_FORCEINLINE inline __attribute__((always_inline)) 
namespace Rinegine::Kernel {

  
  
  template<class T>
  struct NODE {
    T data;
    NODE* next = nullptr;
    NODE* prev = nullptr;
  };

  
  template <class T>
  struct LIST {
    NODE<T>* head = nullptr;
    NODE<T>* _end = nullptr;
    size_t count = 0;

  private:
    /// Пул узлов: чанки по ChunkNodes узлов одним вызовом аллокатора,
    /// bump-курсор внутри чанка + freelist освобождённых узлов.
    /// Убирает per-node allocate/deallocate из горячего пути push/erase.
    struct Chunk { Chunk* next; };
    static constexpr size_t ChunkNodes = 64;
    static constexpr size_t NodeOffset =
      (sizeof(Chunk) + alignof(NODE<T>) - 1) & ~(alignof(NODE<T>) - 1);
    Chunk* chunks_ = nullptr;
    NODE<T>* free_ = nullptr;
    NODE<T>* bump_ = nullptr;
    NODE<T>* bump_end_ = nullptr;

    RG_FORCEINLINE NODE<T>* alloc_node() {
      if (free_ != nullptr) {
        NODE<T>* n = free_;
        free_ = reinterpret_cast<NODE<T>*>(n->next);
        return n;
      }
      if (bump_ == bump_end_) {
        BYTE* raw = Rinegine::Kernel::Allocator::GetDefault().allocate(
          NodeOffset + ChunkNodes * sizeof(NODE<T>));
        Chunk* c = reinterpret_cast<Chunk*>(raw);
        c->next = chunks_;
        chunks_ = c;
        bump_ = reinterpret_cast<NODE<T>*>(raw + NodeOffset);
        bump_end_ = bump_ + ChunkNodes;
      }
      return bump_++;
    }

    RG_FORCEINLINE void release_node(NODE<T>* n) {
      n->next = free_;
      free_ = n;
    }

    void free_pool() {
      Chunk* c = chunks_;
      while (c != nullptr) {
        Chunk* nx = c->next;
        Rinegine::Kernel::Allocator::GetDefault().deallocate(reinterpret_cast<BYTE*>(c));
        c = nx;
      }
      chunks_ = nullptr;
      free_ = nullptr;
      bump_ = nullptr;
      bump_end_ = nullptr;
    }

  public:
    class Iterator {
      NODE<T>* current;
    public:
      RG_FORCEINLINE explicit Iterator(NODE<T>* node) noexcept : current(node) {}

      RG_FORCEINLINE Iterator& operator++() noexcept {
        current = current->next;
        return *this;
      }

      RG_FORCEINLINE T& operator*() const noexcept {
        return current->data;
      }

      RG_FORCEINLINE bool operator!=(const Iterator& other) const noexcept {
        return current != other.current;
      }
    };

    RG_FORCEINLINE Iterator begin() noexcept {
      return Iterator(head);
    }

    RG_FORCEINLINE Iterator end() noexcept {
      return Iterator(nullptr);
    }
    //[INIT]
    LIST() {
      init();
    }
    int init() {
      clear();
      return 0;
    }
    //[DESTROY]
    ~LIST() {
      clear();
    }
    template <typename U = T>
    int clear() requires Util::has_trivial_destructor_v<U> {
      free_pool();
      head = nullptr;
      _end = nullptr;
      count = 0;
      return 0;
    }
    template <typename U = T>
    int clear() requires (!Util::has_trivial_destructor_v<U>) {
      NODE<T>* tmp = head;
      while (tmp != nullptr) {
        NODE<T>* next = tmp->next;
        tmp->data.~T();
        tmp = next;
      }
      free_pool();
      head = nullptr;
      _end = nullptr;
      count = 0;
      return 0;
    }
    //[PUSH]
    RG_FORCEINLINE NODE<T>* push() {
      NODE<T>* node = alloc_node();

      node->next = nullptr;
      node->prev = _end;
      if (_end) _end->next = node;
      else head = node; 
      
      _end = node;
      ++count;
      return node;
    }

    RG_FORCEINLINE NODE<T>* push(T in) requires (sizeof(T) <= 8 && Rinegine::Kernel::Util::is_trivially_constructible_v<T>) {
      NODE<T>* node = push();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(in);
      return node;
    }

    RG_FORCEINLINE NODE<T>* push(const T& in) requires (sizeof(T) > 8 || !Rinegine::Kernel::Util::is_trivially_constructible_v<T>) {
      NODE<T>* node = push();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(in); 

      return node;
    }

    RG_FORCEINLINE NODE<T>* push(T&& in) requires (sizeof(T) > 8 || !Rinegine::Kernel::Util::is_trivially_constructible_v<T>) {
      NODE<T>* node = push();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(Util::move(in)); 
      return node;
    }

    RG_FORCEINLINE NODE<T>* push_front() {
      NODE<T>* node = alloc_node();

      node->next = head;
      node->prev = nullptr;
      if (head) [[likely]] head->prev = node;
      else _end = node;
      
      head = node;
      ++count;
      return node;
    }

    RG_FORCEINLINE NODE<T>* push_front(const T& in) {
      NODE<T>* node = push_front();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(in);
      return node;
    }

    RG_FORCEINLINE NODE<T>* push_front(T&& in) {
      NODE<T>* node = push_front();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(Util::move(in));
      return node;
    }

    
    
    

    RG_FORCEINLINE NODE<T>* insert_before(NODE<T>* pos, const T& in) {
      if (!pos) return push(in);
      NODE<T>* node = alloc_node();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(in);

      node->prev = pos->prev;
      node->next = pos;
      if (pos->prev) pos->prev->next = node;
      else head = node;
      pos->prev = node;
      ++count;
      return node;
    }

    RG_FORCEINLINE NODE<T>* insert_before(NODE<T>* pos, T&& in) {
      if (!pos) return push(Util::move(in));
      NODE<T>* node = alloc_node();
      ::new (static_cast<void*>(Rinegine::Kernel::Util::addressof(node->data))) T(Util::move(in));

      node->prev = pos->prev;
      node->next = pos;
      if (pos->prev) pos->prev->next = node;
      else head = node;
      pos->prev = node;
      ++count;
      return node;
    }

    RG_FORCEINLINE NODE<T>* erase(NODE<T>* pos) {
      if (!pos) return nullptr;
      NODE<T>* next = pos->next;
      NODE<T>* prev = pos->prev;

      
      if constexpr (!Util::has_trivial_destructor_v<T>) {
        pos->data.~T();
      }
      release_node(pos);

      if (prev) prev->next = next;
      else head = next;
      if (next) next->prev = prev;
      else _end = prev;
      --count;
      return next;
    }

    
    
    
    
    
    
    
    
    

    
    
    
    
    
    
    
    
    
    

    
    RG_FORCEINLINE T* back() {
      return _end ? Util::addressof(_end->data) : nullptr;
    }
    RG_FORCEINLINE const T* back() const {
      return _end ? Util::addressof(_end->data) : nullptr;
    }


    RG_FORCEINLINE T* front() {
      return head ? Util::addressof(head->data) : nullptr;
    }
    RG_FORCEINLINE const T* front() const {
      return head ? Util::addressof(head->data) : nullptr;
    }

    
    template<typename... Args>
    RG_FORCEINLINE  int emplace(Args&&... args) requires Util::is_trivially_constructible_v<T, Args...> {
      NODE<T>* new_node = alloc_node();


      new_node->next = nullptr;
      new_node->prev = _end;


      new_node->data = T(static_cast<Args&&>(args)...);

      if (_end) _end->next = new_node;
      else head = new_node;
      _end = new_node;
      ++count;
      return 0;
    }

    
    template<typename... Args>
    RG_FORCEINLINE  int emplace(Args&&... args) requires (!Util::is_trivially_constructible_v<T, Args...>) {
      NODE<T>* new_node = alloc_node();


      new_node->next = nullptr;
      new_node->prev = _end;


      T* data_ptr = &new_node->data;
      new (data_ptr) T(static_cast<Args&&>(args)...);

      if (_end) _end->next = new_node;
      else head = new_node;
      _end = new_node;
      ++count;
      return 0;
    }

    
    
    
    
    //[POP]

  };

  // Canonical PascalCase alias; LIST stays supported for compatibility.
  template <class T> using List = LIST<T>;

}