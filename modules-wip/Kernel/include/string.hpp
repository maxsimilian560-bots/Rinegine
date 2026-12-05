#pragma once
/**
 * @file
 * @brief Implementation of String and Base_String
 * @author Maximilian Panteleev
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */





namespace Rinegine {
  namespace Kernel {

    /// SSO-буфер строки: короткие строки хранятся inline (без аллокации),
    /// длинные — в куче. Branchless-представление: единый указатель m_data
    /// (на m_inline или кучу), m_size/m_cap без ветвлений в горячем пути
    /// (append/construct/copy), поэтому производительность не хуже Array.
    /// Интерфейс повторяет используемый String'ом интерфейс Array.
    /// Inline-бюджет 128 байт.
    template <class type>
    class SSO_Buffer {
      static constexpr size_t InlineN = 128 / sizeof(type);
      // Горячие поля первыми (одна cache-line, как у Array), inline-буфер следом.
      type* m_data;
      size_t m_size;
      size_t m_cap;
      type m_inline[InlineN];

      inline bool is_inline() const { return m_data == m_inline; }

      void grow(size_t n) {
        // Рост как у Array::reserve: геометрический + cache-line +
        // try_extend (рост последнего блока аллокатора на месте, без memcpy).
        size_t need = n * sizeof(type);
        size_t grown = m_cap * sizeof(type) * 2;
        size_t newbytes = low_level::align_to_cache_line(need > grown ? need : grown);
        size_t newcap = newbytes / sizeof(type);
        if (!is_inline() &&
            Allocator::GetDefault().try_extend(m_data, m_cap * sizeof(type), newbytes)) {
          m_cap = newcap;
          return;
        }
        type* nb = reinterpret_cast<type*>(Allocator::GetDefault().allocate(newbytes));
        if (m_size > 0) CharTraits<type>::copy(nb, m_data, m_size);
        if (!is_inline()) Allocator::GetDefault().deallocate(m_data);
        m_data = nb;
        m_cap = newcap;
      }
      void copy_from(const SSO_Buffer& o) {
        m_size = o.m_size;
        if (o.is_inline()) {
          m_data = m_inline;
          m_cap = InlineN;
          CharTraits<type>::copy(m_inline, o.m_inline, o.m_size + 1);
        }
        else {
          m_cap = o.m_cap;
          m_data = reinterpret_cast<type*>(Allocator::GetDefault().allocate(m_cap * sizeof(type)));
          CharTraits<type>::copy(m_data, o.m_data, o.m_size + 1);
        }
      }
      void move_from(SSO_Buffer&& o) {
        m_size = o.m_size;
        if (o.is_inline()) {
          m_data = m_inline;
          m_cap = InlineN;
          CharTraits<type>::copy(m_inline, o.m_inline, o.m_size + 1);
        }
        else {
          m_data = o.m_data;
          m_cap = o.m_cap;
        }
        o.m_data = o.m_inline;
        o.m_size = 0;
        o.m_cap = InlineN;
        o.m_inline[0] = 0;
      }
      void release() {
        if (!is_inline()) Allocator::GetDefault().deallocate(m_data);
      }

    public:
      SSO_Buffer() : m_data(m_inline), m_size(0), m_cap(InlineN) { m_inline[0] = 0; }
      SSO_Buffer(const SSO_Buffer& o) { copy_from(o); }
      SSO_Buffer(SSO_Buffer&& o) noexcept { move_from(Util::move(o)); }
      SSO_Buffer& operator=(const SSO_Buffer& o) {
        if (this != &o) [[likely]] { release(); copy_from(o); }
        return *this;
      }
      SSO_Buffer& operator=(SSO_Buffer&& o) noexcept {
        if (this != &o) [[likely]] { release(); move_from(Util::move(o)); }
        return *this;
      }
      ~SSO_Buffer() { release(); }

      inline size_t size() const { return m_size; }
      inline bool empty() const { return m_size == 0; }
      inline type* data() { return m_data; }
      inline const type* data() const { return m_data; }
      inline size_t capacity() const { return m_cap; }
      inline type& operator[](size_t i) { return m_data[i]; }
      inline type operator[](size_t i) const { return m_data[i]; }
      inline type* begin() { return m_data; }
      inline type* end() { return m_data + m_size; }
      inline const type* begin() const { return m_data; }
      inline const type* end() const { return m_data + m_size; }

      inline void reserve(size_t n) {
        if (n > m_cap) [[unlikely]] grow(n);
      }
      inline void set_size_uninit(size_t n) { m_size = n; }
      void resize_uninit(size_t n) {
        if (n > m_size) {
          if (n > m_cap) grow(n);
          m_size = n;
        }
        else {
          resize(n);
        }
      }
      void resize(size_t n) {
        if (n > m_cap) grow(n);
        for (size_t i = m_size; i < n; ++i) m_data[i] = type{};
        m_size = n;
      }
      void clear() {
        release();
        m_data = m_inline;
        m_size = 0;
        m_cap = InlineN;
        m_inline[0] = 0;
      }
    };

    template <class type = char>
    class Base_String {
      private:
      Rinegine::Kernel::SSO_Buffer<type> m_buffer;

      /// Быстрый путь append: reserve (геометрический рост) + рост
      /// логического размера без zero-fill + одна копия + NUL.
      void append_raw(const type* src, size_t len) {
        size_t old_size = m_buffer.size();
        if (old_size + len + 1 > m_buffer.capacity()) [[unlikely]]
          m_buffer.reserve(old_size + len + 1);
        m_buffer.set_size_uninit(old_size + len);
        CharTraits<type>::copy(m_buffer.data() + old_size, src, len);
        m_buffer.data()[old_size + len] = 0;
      }
      public:
      using value_type = type;

      Base_String() {};
      Base_String(const type* str) {
        if (str != nullptr) {
          size_t len = CharTraits<type>::length(str);
          m_buffer.reserve(len + 1);
          m_buffer.set_size_uninit(len);
          CharTraits<type>::copy(m_buffer.data(), str, len + 1);
        }
      }
      Base_String(type* str) {
        if (str != nullptr) {
          size_t len = CharTraits<type>::length(str);
          m_buffer.reserve(len + 1);
          m_buffer.set_size_uninit(len);
          CharTraits<type>::copy(m_buffer.data(), str, len + 1);
        }
      }
      Base_String(size_t count) {
        m_buffer.reserve(count);
        if (m_buffer.data() != nullptr) m_buffer.data()[0] = 0;
      }
      Base_String(size_t count, type chr) {
        if (count > 0) {
          m_buffer.reserve(count + 1);
          m_buffer.resize_uninit(count);
          CharTraits<type>::assign(m_buffer.data(), count, chr);
          m_buffer[m_buffer.size()] = 0;
        }
      }
      template <typename Iterator>
        requires (!Util::is_integral_v<Iterator>)
      Base_String(Iterator first, Iterator last) {
        if (first != last && first < last) {
          size_t count = static_cast<size_t>(last - first);
          m_buffer.reserve(count + 1);
          m_buffer.resize_uninit(count);
          if constexpr (requires { CharTraits<type>::copy(m_buffer.data(), &(*first), count); }) {
            CharTraits<type>::copy(m_buffer.data(), &(*first), count);
          }
          else {
            // Иная ширина символа (char -> wchar_t): посимвольное расширение.
            for (size_t i = 0; i < count; ++i)
              m_buffer[i] = static_cast<type>(*(first + i));
          }
          m_buffer[m_buffer.size()] = 0;
        }
      }
      // requires std_string_exist<S>
      template <std_string_like S>
      Base_String(S in) {
        if (!in.empty()) {
          size_t count = in.size();
          m_buffer.reserve(count + 1);
          m_buffer.resize_uninit(count);
          CharTraits<type>::copy(m_buffer.data(), &(*in.c_str()), count);
          m_buffer[m_buffer.size()] = 0;
        }
      }
      Base_String(StdStringViewLike in) {
        if (!in._empty) {
          m_buffer.reserve(in._size + 1);
          m_buffer.resize(in._size);
          memcpy(m_buffer.data(), in._c_str, in._size);
        }
      }
      /// Копия напрямую из буфера источника: без повторного strlen
      /// (горячий путь копирования строк).
      Base_String(const Base_String& in) {
        const size_t n = in.size();
        if (n > 0) {
          m_buffer.reserve(n + 1);
          m_buffer.set_size_uninit(n);
          CharTraits<type>::copy(m_buffer.data(), in.c_str(), n + 1);
        }
      }
      Base_String(Base_String&& in) noexcept : m_buffer(Util::move(in.m_buffer)) {}

      type* begin() noexcept { return m_buffer.begin(); }
      const type* begin() const noexcept { return m_buffer.begin(); }

      type* end() noexcept { return m_buffer.end(); }
      const type* end() const noexcept { return m_buffer.end(); }


      int compare(size_t pos, size_t count, const Base_String& other) const {
        size_t this_size = size();

        if (pos > this_size) {
          return 1;
        }
        size_t lhs_len = this_size - pos;
        if (lhs_len > count) {
          lhs_len = count;
        }
        size_t rhs_len = other.size();
        size_t min_len = (lhs_len < rhs_len) ? lhs_len : rhs_len;
        int result = CharTraits<type>::compare(c_str() + pos, other.c_str(), min_len);
        if (result != 0) {
          return result;
        }
        if (lhs_len < rhs_len) return -1;
        if (lhs_len > rhs_len) return 1;
        return 0;
      }

      Base_String& erase(size_t index, size_t count) {
        size_t current_size = m_buffer.size();
        if (index >= current_size || count == 0) {
          return *this;
        }
        if (index + count > current_size) {
          count = current_size - index;
        }
        size_t new_size = current_size - count;
        if (index < new_size) {
          memmove(
            m_buffer.data() + index,
            m_buffer.data() + index + count,
            (new_size - index) * sizeof(type)
          );
        }
        m_buffer.resize(new_size);
        m_buffer[new_size] = '\0';
        return *this;
      }





      const type* c_str() const { static const type empty[1] = {0}; return m_buffer.data() ? m_buffer.data() : empty; }
      type* data() { return m_buffer.data(); }
      const type* data() const { return m_buffer.data(); }

      size_t size() const { return m_buffer.size(); }
      size_t length() const noexcept {
        if constexpr (__is_same(type, char)) {
          // UTF-8: считаем символы, пропуская continuation-байты.
          size_t char_count = 0;
          unsigned char* mm_buffer = (unsigned char*)m_buffer.data();
          for (size_t i = 0; i < m_buffer.size() && mm_buffer[i] != '\0'; ++i) {
            if ((static_cast<unsigned char>(mm_buffer[i]) & 0xC0) != 0x80) {
              char_count++;
            }
          }
          return char_count;
        }
        else {
          return m_buffer.size();
        }
      }
      Base_String& operator+=(const type* str) {
        if (str != nullptr) {
          // for (size_t i = 0; str[i] != '\0'; ++i) {
          //   m_buffer.push_back(str[i]);
          // }
          // size_t len = strlen(str);
          // m_buffer.reserve(len + 1);
          // memcpy(m_buffer.data(), str, len + 1);
          // m_buffer[m_buffer.size()] = '\0';
          size_t len = CharTraits<type>::length(str);
          if (len > 0) append_raw(str, len);
        }
        return *this;
      }
      Base_String& operator+=(type ch) {
        size_t old_size = m_buffer.size();
        if (old_size + 2 > m_buffer.capacity()) [[unlikely]]
          m_buffer.reserve(old_size + 2);
        m_buffer.set_size_uninit(old_size + 1);
        type* d = m_buffer.data();
        d[old_size] = ch;
        d[old_size + 1] = 0;
        return *this;
      }

      Base_String& operator+=(const Base_String& other) {
        // m_buffer.reserve(m_buffer.size() + other.size() + 1);
        // type* e = m_buffer.end();
        // m_buffer.resize(m_buffer.size() + other.size());
        // memcpy(e, other.c_str(), other.size() + 1);
        // return *this;
        size_t other_size = other.size();
        if (other_size > 0) append_raw(other.c_str(), other_size);
        return *this;
      }

      type operator[](size_t index) const { return m_buffer[index]; }
      type& operator[](size_t index) { return m_buffer[index]; }

      bool operator==(const Base_String& other) const {
        if (size() != other.size())
          return false;
        return __builtin_memcmp(c_str(), other.c_str(), size() * sizeof(type)) == 0;
      }

      bool operator==(const type* str) const {
        if (str == nullptr)
          return false;
        size_t i = 0;
        for (; i < size(); ++i)
          if (str[i] == 0 || c_str()[i] != str[i]) return false;
        return str[i] == 0;
      }

      bool operator<(const Base_String& other) const {
        size_t n = size() < other.size() ? size() : other.size();
        int c = CharTraits<type>::compare(c_str(), other.c_str(), n);
        if (c != 0) return c < 0;
        return size() < other.size();
      }
      bool operator!=(const Base_String& other) const { return !(*this == other); }
      bool operator!=(const type* str) const { return !(*this == str); }

      static constexpr size_t npos = static_cast<size_t>(-1);

      size_t find(const Base_String& needle, size_t pos = 0) const {
        return find(needle.c_str(), pos);
      }
      /// Поиск подстроки: скачок по первому символу через CharTraits::find
      /// (memchr для char) + сравнение хвоста — вместо наивного O(n*m).
      size_t find(const type* needle, size_t pos = 0) const {
        if (needle == nullptr) return npos;
        const size_t nlen = CharTraits<type>::length(needle);
        const size_t sz = size();
        if (nlen == 0) return pos <= sz ? pos : npos;
        if (pos + nlen > sz) return npos;
        const type* base = c_str();
        const type* p = base + pos;
        size_t remain = sz - pos;
        const type first = needle[0];
        while (remain >= nlen) {
          const type* hit = CharTraits<type>::find(p, remain - nlen + 1, first);
          if (hit == nullptr) return npos;
          if (CharTraits<type>::compare(hit, needle, nlen) == 0)
            return static_cast<size_t>(hit - base);
          remain -= static_cast<size_t>(hit - p) + 1;
          p = hit + 1;
        }
        return npos;
      }
      size_t find(type ch, size_t pos = 0) const {
        if (pos >= size()) return npos;
        const type* hit = Algo::find(m_buffer.data() + pos, m_buffer.data() + size(), ch);
        return hit == m_buffer.data() + size() ? npos : static_cast<size_t>(hit - m_buffer.data());
      }
      Base_String substr(size_t pos = 0, size_t count = npos) const {
        if (pos >= size()) return Base_String();
        size_t avail = size() - pos;
        size_t len = (count < avail) ? count : avail;
        return Base_String(c_str() + pos, c_str() + pos + len);
      }
      bool starts_with(const Base_String& prefix) const {
        return prefix.size() <= size() &&
          __builtin_memcmp(c_str(), prefix.c_str(), prefix.size() * sizeof(type)) == 0;
      }
      bool starts_with(const type* prefix) const {
        if (prefix == nullptr) return false;
        size_t nlen = CharTraits<type>::length(prefix);
        return nlen <= size() &&
          __builtin_memcmp(c_str(), prefix, nlen * sizeof(type)) == 0;
      }
      bool contains(const Base_String& needle) const { return find(needle) != npos; }
      bool contains(const type* needle) const { return find(needle) != npos; }

      // --- convenience utilities (no std; CharTraits/Algo based) ---

      /**
       * @brief Single-character string. Named factory because
       * Base_String(type) would resolve to the reserve-capacity
       * Base_String(size_t) constructor.
       */
      static Base_String from_char(type ch) {
        Base_String result;
        result += ch;
        return result;
      }

      /// ASCII whitespace test used by the trim family.
      static bool is_space(type ch) {
        return ch == ' ' || ch == '\t' || ch == '\n' ||
               ch == '\r' || ch == '\v' || ch == '\f';
      }

      /// Copy without leading ASCII whitespace.
      Base_String trim_left() const {
        size_t b = 0;
        while (b < size() && is_space(m_buffer[b])) ++b;
        return substr(b);
      }
      /// Copy without trailing ASCII whitespace.
      Base_String trim_right() const {
        size_t e = size();
        while (e > 0 && is_space(m_buffer[e - 1])) --e;
        return substr(0, e);
      }
      /// Copy without leading and trailing ASCII whitespace.
      Base_String trim() const {
        size_t b = 0, e = size();
        while (b < e && is_space(m_buffer[b])) ++b;
        while (e > b && is_space(m_buffer[e - 1])) --e;
        return substr(b, e - b);
      }

      /**
       * @brief Splits by a delimiter string into parts (empty parts
       * kept, including a trailing one after a final delimiter).
       * An empty delimiter splits into single characters.
       */
      Array<Base_String> split(const type* delim) const {
        Array<Base_String> parts;
        size_t dlen = delim ? CharTraits<type>::length(delim) : 0;
        if (dlen == 0) {
          for (size_t i = 0; i < size(); ++i)
            parts.push_back(from_char(m_buffer[i]));
          return parts;
        }
        size_t start = 0;
        for (;;) {
          size_t hit = find(delim, start);
          if (hit == npos) {
            parts.push_back(substr(start));
            return parts;
          }
          parts.push_back(substr(start, hit - start));
          start = hit + dlen;
        }
      }
      Array<Base_String> split(const Base_String& delim) const {
        return split(delim.c_str());
      }

      /**
       * @brief Replaces every non-overlapping occurrence of @p from
       * with @p to. An empty @p from returns a copy unchanged.
       */
      Base_String replace(const type* from, const type* to) const {
        size_t flen = from ? CharTraits<type>::length(from) : 0;
        if (flen == 0) return *this;
        Base_String result;
        size_t start = 0;
        for (;;) {
          size_t hit = find(from, start);
          if (hit == npos) {
            result += substr(start);
            return result;
          }
          result += substr(start, hit - start);
          if (to) result += to;
          start = hit + flen;
        }
      }
      Base_String replace(const Base_String& from, const Base_String& to) const {
        return replace(from.c_str(), to.c_str());
      }

      /// ASCII-lowercased copy (non-ASCII bytes, e.g. UTF-8, untouched).
      Base_String to_lower() const {
        Base_String result;
        for (size_t i = 0; i < size(); ++i) {
          type ch = m_buffer[i];
          result += (ch >= 'A' && ch <= 'Z') ? static_cast<type>(ch - 'A' + 'a') : ch;
        }
        return result;
      }
      /// ASCII-uppercased copy (non-ASCII bytes, e.g. UTF-8, untouched).
      Base_String to_upper() const {
        Base_String result;
        for (size_t i = 0; i < size(); ++i) {
          type ch = m_buffer[i];
          result += (ch >= 'a' && ch <= 'z') ? static_cast<type>(ch - 'a' + 'A') : ch;
        }
        return result;
      }

      Base_String& operator=(const Base_String& in) {
        if (this == &in) [[unlikely]] return *this;
        m_buffer.clear();
        if (!in.empty()) append_raw(in.c_str(), in.size());
        else if (m_buffer.data() != nullptr) m_buffer.data()[0] = 0;
        return *this;
      }
      Base_String& operator=(Base_String&& in) noexcept {
        if (this == &in) [[unlikely]] return *this;
        m_buffer = Util::move(in.m_buffer);
        return *this;
      }
      operator Base_String() const {
        return Base_String(m_buffer.data(), m_buffer.size());
      }
      bool empty() const { return m_buffer.empty(); }
      void reserve(size_t new_capacity) {
        if (new_capacity <= m_buffer.capacity()) {
          return;
        }
        m_buffer.reserve(new_capacity + 1);
        if (m_buffer.data() != nullptr) {
          m_buffer.data()[m_buffer.size()] = 0;
        }
      }
      void resize(size_t new_size) {
        m_buffer.reserve(new_size + 1);
        m_buffer.resize(new_size);
        m_buffer.data()[new_size] = 0;
      }
      void clear() {
        m_buffer.clear();
        if (m_buffer.data() != nullptr) m_buffer.data()[0] = 0;
      }
    };

    // Symmetric free operators: "abc" == String and "abc" + String now work
    // the same way as String == "abc" and String + "abc".
    template <class type>
    inline bool operator==(const type* lhs, const Base_String<type>& rhs) {
      return rhs == lhs;
    }
    template <class type>
    inline bool operator!=(const type* lhs, const Base_String<type>& rhs) {
      return !(rhs == lhs);
    }
    template <class type>
    inline Base_String<type> operator+(const type* lhs, const Base_String<type>& rhs) {
      Base_String<type> result(lhs);
      result += rhs;
      return result;
    }

















    template <typename T>
    concept Base_String_Compare_Add = requires(T t, Base_String<char> str) {
      { t += str } -> Util::convertible_to<Base_String<char>>;
    };
    template <typename T>
    concept Base_String_Compare_Convert = Util::convertible_to<T, Base_String<char>>;

    template <class type = char, Base_String_Compare_Add in1, class in2>
    inline Base_String<type> operator+(in1 lhs, in2 rhs) {
      lhs += rhs;
      return lhs;
    }

    template <class type = char, Base_String_Compare_Convert in1, class in2>
      requires (!Base_String_Compare_Add<in1> && !Util::is_enum_v<in1> && !Util::is_integral_v<in1>)
    inline Base_String<type> operator+(in1 lhs, in2 rhs) {
      Base_String<type> result(lhs);
      result += rhs;
      return result;
    }

    template <class type = char, typename IntegerType>
      requires Util::is_integral_v<IntegerType>
    inline Base_String<type> to_string(IntegerType value) {
      if (value == 0) {
        return Base_String<type>("0");
      }

      Base_String<type> result;
      bool is_negative = false;
      uint64_t absolute_value = 0;

      if constexpr (Util::is_signed_v<IntegerType>) {
        if (value < 0) {
          is_negative = true;
          absolute_value = static_cast<uint64_t>(-(value + 1)) + 1;
        }
        else {
          absolute_value = static_cast<uint64_t>(value);
        }
      }
      else {
        absolute_value = static_cast<uint64_t>(value);
      }

      type buffer[32];
      size_t count = 0;

      while (absolute_value > 0) {
        buffer[count++] = static_cast<type>('0' + (absolute_value % 10));
        absolute_value /= 10;
      }

      if (is_negative) {
        buffer[count++] = static_cast<type>('-');
      }

      Algo::reverse(buffer, buffer + count);
      for (size_t i = 0; i < count; ++i) {
        result += buffer[i];
      }

      return result;
    }

    // Floating-point overloads (shortest round-trip representation).
    template <typename FloatType>
      requires Util::is_floating_point_v<FloatType>
    inline Base_String<char> to_string(FloatType value) {
      return Base_String<char>(Buffer<256>("{}", value).c_str());
    }

    // typedef Base_String<char> String;




  } // namespace Kernel
} // namespace Rinegine