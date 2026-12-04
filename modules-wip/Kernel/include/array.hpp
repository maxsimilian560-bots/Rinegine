#pragma once
/**
 * @file
 * @brief Implementation of Array and RawArray
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */



namespace Rinegine {
  namespace Kernel {
    // initializer_list — собственная реализация (корневой <initializer_list>,
    // затеняет системный); алиас Kernel::initializer_list объявлен там.
    struct RawArray {
      BYTE* data;
      size_t real_size;
      size_t size;
      RawArray();

      RawArray(const RawArray& other);

      RawArray(RawArray&& other) noexcept;
      RawArray& operator=(const RawArray& other);
      RawArray& operator=(initializer_list<BYTE> ilist);
      RawArray& operator=(RawArray&& other) noexcept;
      void resize(size_t nsize);
      void reserve(size_t nsize);
      // BYTE& operator[](size_t i);
      // const BYTE& operator[](size_t i) const;
      [[nodiscard]] inline BYTE& operator[](size_t index) {
#ifdef RG_DEBUG
        if (index >= real_size) [[unlikely]] {
          RG_LOG_FATAL(Buffer<256>("RawArray Out-of-Bounds: Index {:d} exceeds physical capacity {:d}!", index, real_size));
          __builtin_trap();
        }
        else if (index > size) [[unlikely]] {
          RG_LOG_WARN(Buffer<256>("RawArray Bounds Warning: Index {:d} exceeds logical size {:d} (physical capacity is {:d}).", index, size, real_size));
        }
#else
        __builtin_assume(index < real_size);
#endif

        return data[index];
      }

      [[nodiscard]] inline const BYTE& operator[](size_t index) const {
#ifdef RG_DEBUG
        if (index >= real_size) [[unlikely]] {
          RG_LOG_FATAL(Buffer<256>("RawArray Out-of-Bounds CRITICAL: Index {:d} exceeds physical capacity {:d}!", index, real_size));
          __builtin_trap();
        }
        else if (index > size) [[unlikely]] {
          RG_LOG_WARN(Buffer<256>("RawArray Bounds Warning: Index {:d} exceeds logical size {:d}.", index, size));
        }
#else
        __builtin_assume(index < real_size);
#endif
        return data[index];
      }
      BYTE* begin() noexcept;
      const BYTE* begin() const noexcept;

      BYTE* end() noexcept;
      const BYTE* end() const noexcept;

      BYTE& back() noexcept;
      const BYTE& back() const noexcept;

      void push_back(BYTE value);
      BYTE pop_back();

      bool empty() const;
      ~RawArray();
    };

    // Tag for the reserve-only constructor: Array<T>(array_reserve, n)
    // allocates capacity for n elements but keeps size() == 0 (unlike
    // Array<T>(n), which value-initializes n elements).
    struct array_reserve_t { explicit array_reserve_t() = default; };
    inline constexpr array_reserve_t array_reserve{};

    template <class type> class Array : protected RawArray {
      public:
      //[CONSTRUCT]
      Array() = default;

      Array(size_t nsize, type in) {
        resize(nsize);
        for (size_t i = 0; i < size(); ++i) {
          new (Rinegine::Kernel::Util::addressof(data()[i])) type(in);
        }
      }

      /// Копия: reserve + размер без zero-fill + одна копия
      /// (resize value-инициализировал бы элементы впустую перед memcpy).
      Array(const Array& other) {
        const size_t n = other.size();
        if (n > 0) [[likely]] {
          reserve(n);
          RawArray::size = other.RawArray::size;
          if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
            __builtin_memcpy(data(), other.data(), RawArray::size);
          }
          else {
            for (size_t i = 0; i < n; ++i) {
              new (Rinegine::Kernel::Util::addressof(data()[i]))
                type(other.data()[i]);
            }
          }
        }
      }

      Array(Array&& other) noexcept : RawArray(Util::move(other)) {}

      Array(initializer_list<type> ilist) {
        reserve(ilist.size());
        RawArray::size = ilist.size() * sizeof(type);
        if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
          __builtin_memcpy(data(), ilist.begin(), RawArray::size);
        }
        else {
          size_t i = 0;
          for (const type& item : ilist) {
            new (Rinegine::Kernel::Util::addressof(data()[i++])) type(item);
          }
        }
      }
      Array& operator=(initializer_list<type> ilist) {
        clear();
        reserve(ilist.size());
        RawArray::size = ilist.size() * sizeof(type);
        if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
          __builtin_memcpy(data(), ilist.begin(), RawArray::size);
        }
        else {
          size_t i = 0;
          for (const type& item : ilist) {
            new (Rinegine::Kernel::Util::addressof(data()[i++])) type(item);
          }
        }
        return *this;
      }
      explicit Array(size_t capacity) { resize(capacity); }
      Array(array_reserve_t, size_t n) { reserve(n); }
      //[operators]
      Array& operator=(const Array& other) {
        if (this == &other) [[unlikely]]
          return *this;
        clear();
        resize(other.size());
        if (size() > 0) [[likely]] {
          if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
            __builtin_memcpy(data(), other.data(), RawArray::size);
          }
          else {
            for (size_t i = 0; i < size(); ++i) {
              new (Rinegine::Kernel::Util::addressof(data()[i]))
                type(other.data()[i]);
            }
          }
        }
        return *this;
      }

      Array& operator=(Array&& other) noexcept {
        if (this == &other) [[unlikely]]
          return *this;
        clear();
        RawArray::operator=(Util::move(other));
        return *this;
      }
      inline constexpr bool empty() const { return RawArray::empty(); }
      //[main ptr]
      type* data() noexcept { return reinterpret_cast<type*>(RawArray::data); }

      inline const type* data() const noexcept {
        return reinterpret_cast<const type*>(RawArray::data);
      }

      //[capacity]
      size_t size() const noexcept { return RawArray::size / sizeof(type); }

      size_t capacity() const noexcept {
        return RawArray::real_size / sizeof(type);
      }

      //[iterator]
      type& operator[](size_t i) {
        return *reinterpret_cast<type*>(RawArray::data + (i * sizeof(type)));
      }

      const type& operator[](size_t i) const {
        return *reinterpret_cast<const type*>(RawArray::data + (i * sizeof(type)));
      }

      //[useful ptr]
      type* begin() noexcept { return reinterpret_cast<type*>(RawArray::data); }
      const type* begin() const noexcept {
        return reinterpret_cast<const type*>(RawArray::data);
      }

      type* end() noexcept {
        return data() + size();
      }
      const type* end() const noexcept {
        return data() + size();
      }

      type& back() noexcept { return data()[size() - 1]; }
      const type& back() const noexcept {
        return data()[size() - 1];
      }

      void insert(size_t pos, const type& value) {
        if (pos > size()) pos = size();
        resize(size() + 1);
        Algo::move_backward(data() + pos, data() + size() - 1, data() + size());
        data()[pos] = value;
      }
      void erase(size_t pos) {
        if (pos >= size()) return;
        Algo::move(data() + pos + 1, data() + size(), data() + pos);
        resize(size() - 1);
      }
      bool operator==(const Array& other) const {
        if (size() != other.size()) return false;
        return Algo::equal(data(), data() + size(), other.data());
      }
      bool operator!=(const Array& other) const { return !(*this == other); }

      /// Sorts the elements in place (Algo::sort, default operator<).
      template <class Comp = Algo::Less>
      void sort(Comp comp = Comp{}) {
        Algo::sort(begin(), end(), comp);
      }

      //[resize]
      void reserve(size_t n_elements) {
        size_t nreal_size =
          low_level::align_to_cache_line(n_elements * sizeof(type));
        if (RawArray::real_size >= nreal_size) [[unlikely]]
          return;

        if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
          RawArray::reserve(n_elements * sizeof(type));
        }
        else {
          BYTE* ndata = Kernel::Allocator::GetDefault().allocate(nreal_size);
          type* new_objects = reinterpret_cast<type*>(ndata);
          size_t current_size = size();

          if (RawArray::data != nullptr) [[unlikely]] {
            for (size_t i = 0; i < current_size; ++i) {
              new (Rinegine::Kernel::Util::addressof(new_objects[i]))
                type(Util::move(data()[i]));
              data()[i].~type();
            }
            Kernel::Allocator::GetDefault().deallocate(RawArray::data);
          }
          RawArray::data = ndata;
          RawArray::real_size = nreal_size;

        }
      }

      void resize(size_t n_elements) {
        size_t prevsize = size();
        size_t nsize = n_elements;

        if (nsize < prevsize) {
          if constexpr (!Rinegine::Kernel::Util::has_trivial_destructor_v<type>) {
            for (size_t i = nsize; i < prevsize; ++i) {
              data()[i].~type();
            }
          }

        }
        else if (nsize > prevsize) {
          reserve(nsize);
          for (size_t i = prevsize; i < nsize; ++i) {
            new (Rinegine::Kernel::Util::addressof(data()[i])) type();
          }

        }
        RawArray::size = nsize * sizeof(type);
      }
      /// Рост без инициализации новых элементов: вызывающий сразу их
      /// заполняет (быстрый путь append). Уменьшение делегируется resize.
      void resize_uninit(size_t n_elements) {
        if (n_elements > size()) {
          if (n_elements > capacity()) reserve(n_elements);
          RawArray::size = n_elements * sizeof(type);
        }
        else {
          resize(n_elements);
        }
      }
      /// Установить логический размер без инициализации. Предусловие:
      /// capacity() >= n_elements; вызывающий сам заполняет элементы
      /// (горячий путь посимвольного append).
      void set_size_uninit(size_t n_elements) {
        RawArray::size = n_elements * sizeof(type);
      }
      /// Заполнить все текущие элементы значением.
      void fill(type value) {
        size_t n = size();
        for (size_t i = 0; i < n; ++i) data()[i] = value;
      }
      /// Изменить размер до n элементов и заполнить значением.
      void fillfull(size_t n, type value) {
        resize(n);
        for (size_t i = 0; i < n; ++i) data()[i] = value;
      }
      /// Изменить размер до n элементов и скопировать из arr.
      void fill(size_t n, const type* arr) {
        resize(n);
        if constexpr (Rinegine::Kernel::Util::is_trivial_v<type>) {
          if (n > 0) __builtin_memcpy(data(), arr, n * sizeof(type));
        }
        else {
          for (size_t i = 0; i < n; ++i) data()[i] = arr[i];
        }
      }
      void resize(size_t n_elements, const type& in) {
        size_t prevsize = size();
        size_t nsize = n_elements;

        if (nsize < prevsize) {
          if constexpr (!Rinegine::Kernel::Util::has_trivial_destructor_v<type>) {
            for (size_t i = nsize; i < prevsize; ++i) {
              data()[i].~type();
            }
          }

        }
        else if (nsize > prevsize) {
          reserve(nsize);

          type* begin = reinterpret_cast<type*>(RawArray::data) + prevsize;
          type* end = reinterpret_cast<type*>(RawArray::data) + nsize;

          if constexpr (Rinegine::Kernel::Util::is_trivially_copyable_v<type>) {
            for (type* p = begin; p != end; ++p) *p = in;
          }
          else {
            for (type* p = begin; p != end; ++p) new (p) type(in);
          }
        }
        RawArray::size = nsize * sizeof(type);
      }
      //[som back]
      /// Горячий путь: адресация в байтах, для тривиальных типов — memcpy
      /// вместо placement new. Условие роста — «следующий элемент не
      /// влезает»: real_size выровнен до 64 и может НЕ делиться на
      /// sizeof(type) (напр. vec3=12), поэтому size>=real_size неверно.
      void push_back() {
        if (RawArray::size + sizeof(type) > RawArray::real_size) [[unlikely]] {
          const size_t n = size();
          reserve(n == 0 ? 1 : n * 2);
        }
        if constexpr (Rinegine::Kernel::Util::is_trivially_copyable_v<type>) {
          // Прямое присваивание из регистра: без &tmp и spill на стек.
          *reinterpret_cast<type*>(RawArray::data + RawArray::size) = type{};
        }
        else {
          new (static_cast<void*>(RawArray::data + RawArray::size))
            type(Util::move(type()));
        }
        RawArray::size += sizeof(type);
      }

      void push_back(type value) {
        if (RawArray::size + sizeof(type) > RawArray::real_size) [[unlikely]] {
          const size_t n = size();
          reserve(n == 0 ? 1 : n * 2);
        }
        if constexpr (Rinegine::Kernel::Util::is_trivially_copyable_v<type>) {
          *reinterpret_cast<type*>(RawArray::data + RawArray::size) = value;
        }
        else {
          new (static_cast<void*>(RawArray::data + RawArray::size))
            type(Util::move(value));
        }
        RawArray::size += sizeof(type);
      }

      template <typename... Args> type& emplace_back(Args &&...args) {
        size_t current_size = size();
        if (current_size >= capacity()) [[unlikely]] {
          reserve(current_size == 0 ? 1 : current_size * 2);
        }
        type* placed_object = ::new (static_cast<void*>(
          Rinegine::Kernel::Util::addressof(data()[current_size])))
          type(Rinegine::Kernel::Util::forward<Args>(args)...);
        RawArray::size += sizeof(type);
        return *placed_object;
      }

      type pop_back() {
        size_t current_size = size();
        type out = data()[current_size - 1];
        if (current_size == 0) [[unlikely]] {
          RG_LOG_CRITICAL("RG::K::Array pop_back error: array is empty");
          return ((type*)(RawArray::data))[0];
        }

        if constexpr (!Rinegine::Kernel::Util::has_trivial_destructor_v<type>) {
          data()[current_size - 1].~type();
        }

        RawArray::size -= sizeof(type);
        return out;
      }

      //[[DESTRUCT]]
      void clear() noexcept {
        if constexpr (!Rinegine::Kernel::Util::has_trivial_destructor_v<type>) {
          size_t current_size = size();
          for (size_t i = 0; i < current_size; ++i) {
            data()[i].~type();
          }
        }
        RawArray::size = 0;
      }
      ~Array() {
        if constexpr (!Rinegine::Kernel::Util::has_trivial_destructor_v<type>) {
          size_t current_size = size();
          for (size_t i = 0; i < current_size; ++i) {
            data()[i].~type();
          }
        }
      }
    };
  } // namespace Kernel
} // namespace Rinegine