#pragma once
/**
 * @file
 * @brief std-free character traits and source location for the kernel.
 *
 * Adapted from the maintainer's LogPost reference: fundamental type
 * aliases, MbState, CharTraits<CharT> (analog of std::char_traits without
 * a std dependency) with specializations for char/wchar_t/char16_t/char32_t,
 * and SourceLocation built on compiler builtins.
 * @ingroup Kernel
 */

#undef RG_HERE_FILE_NAME
#define RG_HERE_FILE_NAME "kernel/char_traits"

namespace Rinegine {
  namespace Kernel {

    // Фундаментальные типы ядра без std
    using size_t = decltype(sizeof(0));
    using streamoff = long long;
    using streampos = unsigned long long;
    using uint8_t = __UINT8_TYPE__;
    using uint16_t = __UINT16_TYPE__;
    using uint32_t = __UINT32_TYPE__;
    using uint64_t = __UINT64_TYPE__;

    struct MbState {
      unsigned int state{ 0 };
    };
    using mbstate = MbState;

    // =========================================================================
    // CharTraits - аналог std::char_traits без зависимости от std
    // =========================================================================

    template<typename CharT>
    struct CharTraits {
      using char_type = CharT;
      using int_type = unsigned int;
      using off_type = streamoff;
      using pos_type = streampos;
      using state_type = mbstate;

      static constexpr void assign(char_type& r, const char_type& a) noexcept {
        r = a;
      }

      static constexpr char_type* assign(char_type* p, size_t count, char_type a) noexcept {
        for (size_t i = 0; i < count; ++i) {
          p[i] = a;
        }
        return p;
      }

      static constexpr bool eq(char_type a, char_type b) noexcept {
        return a == b;
      }

      static constexpr bool lt(char_type a, char_type b) noexcept {
        return a < b;
      }

      static constexpr char_type* move(char_type* dest, const char_type* src, size_t count) noexcept {
        if (dest == src || count == 0) return dest;
        if (dest < src) {
          for (size_t i = 0; i < count; ++i) dest[i] = src[i];
        }
        else {
          for (size_t i = count; i > 0; --i) dest[i - 1] = src[i - 1];
        }
        return dest;
      }

      static constexpr char_type* copy(char_type* dest, const char_type* src, size_t count) noexcept {
        for (size_t i = 0; i < count; ++i) {
          dest[i] = src[i];
        }
        return dest;
      }

      static constexpr int compare(const char_type* s1, const char_type* s2, size_t count) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (lt(s1[i], s2[i])) return -1;
          if (lt(s2[i], s1[i])) return 1;
        }
        return 0;
      }

      static constexpr size_t length(const char_type* s) noexcept {
        size_t len = 0;
        while (!eq(s[len], char_type(0))) {
          ++len;
        }
        return len;
      }

      static constexpr const char_type* find(const char_type* p, size_t count, const char_type& ch) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (eq(p[i], ch)) return p + i;
        }
        return nullptr;
      }

      static constexpr char_type to_char_type(int_type e) noexcept {
        return static_cast<char_type>(e);
      }

      static constexpr int_type to_int_type(char_type c) noexcept {
        return static_cast<int_type>(c);
      }

      static constexpr bool eq_int_type(int_type c1, int_type c2) noexcept {
        return c1 == c2;
      }

      static constexpr int_type eof() noexcept {
        return static_cast<int_type>(-1);
      }

      static constexpr int_type not_eof(int_type e) noexcept {
        return eq_int_type(e, eof()) ? 0 : e;
      }
    };

    template<>
    struct CharTraits<char> {
      using char_type = char;
      using int_type = int;
      using off_type = streamoff;
      using pos_type = streampos;
      using state_type = mbstate;

      static constexpr void assign(char_type& r, const char_type& a) noexcept {
        r = a;
      }

      static constexpr char_type* assign(char_type* p, size_t count, char_type a) noexcept {
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) p[i] = a;
          return p;
        }
#endif
        __builtin_memset(p, static_cast<unsigned char>(a), count);
        return p;
      }

      static constexpr bool eq(char_type a, char_type b) noexcept {
        return static_cast<unsigned char>(a) == static_cast<unsigned char>(b);
      }

      static constexpr bool lt(char_type a, char_type b) noexcept {
        return static_cast<unsigned char>(a) < static_cast<unsigned char>(b);
      }

      static constexpr char_type* move(char_type* dest, const char_type* src, size_t count) noexcept {
        if (count == 0) return dest;
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          if (dest < src) {
            for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          }
          else if (dest > src) {
            for (size_t i = count; i > 0; --i) dest[i - 1] = src[i - 1];
          }
          return dest;
        }
#endif
        __builtin_memmove(dest, src, count);
        return dest;
      }

      static constexpr char_type* copy(char_type* dest, const char_type* src, size_t count) noexcept {
        if (count == 0) return dest;
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          return dest;
        }
#endif
        __builtin_memcpy(dest, src, count);
        return dest;
      }

      static constexpr int compare(const char_type* s1, const char_type* s2, size_t count) noexcept {
        if (count == 0) return 0;
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) {
            if (lt(s1[i], s2[i])) return -1;
            if (lt(s2[i], s1[i])) return 1;
          }
          return 0;
        }
#endif
        return __builtin_memcmp(s1, s2, count);
      }

      static constexpr size_t length(const char_type* s) noexcept {
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          size_t len = 0;
          while (s[len] != '\0') ++len;
          return len;
        }
#endif
        return __builtin_strlen(s);
      }

      static constexpr const char_type* find(const char_type* p, size_t count, const char_type& ch) noexcept {
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) {
            if (eq(p[i], ch)) return p + i;
          }
          return nullptr;
        }
#endif
        return static_cast<const char_type*>(__builtin_memchr(p, static_cast<unsigned char>(ch), count));
      }

      static constexpr char_type to_char_type(int_type e) noexcept {
        return static_cast<char_type>(e);
      }

      static constexpr int_type to_int_type(char_type c) noexcept {
        return static_cast<unsigned char>(c);
      }

      static constexpr bool eq_int_type(int_type c1, int_type c2) noexcept {
        return c1 == c2;
      }

      static constexpr int_type eof() noexcept {
        return static_cast<int_type>(-1);
      }

      static constexpr int_type not_eof(int_type e) noexcept {
        return eq_int_type(e, eof()) ? 0 : e;
      }
    };

    template<>
    struct CharTraits<wchar_t> {
      using char_type = wchar_t;
      using int_type = unsigned int;
      using off_type = streamoff;
      using pos_type = streampos;
      using state_type = mbstate;

      static constexpr void assign(char_type& r, const char_type& a) noexcept {
        r = a;
      }

      static constexpr char_type* assign(char_type* p, size_t count, char_type a) noexcept {
        for (size_t i = 0; i < count; ++i) {
          p[i] = a;
        }
        return p;
      }

      static constexpr bool eq(char_type a, char_type b) noexcept {
        return a == b;
      }

      static constexpr bool lt(char_type a, char_type b) noexcept {
        return a < b;
      }

      static constexpr char_type* move(char_type* dest, const char_type* src, size_t count) noexcept {
        if (dest == src || count == 0) return dest;
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          if (dest < src) {
            for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          }
          else {
            for (size_t i = count; i > 0; --i) dest[i - 1] = src[i - 1];
          }
          return dest;
        }
#endif
        __builtin_memmove(dest, src, count * sizeof(wchar_t));
        return dest;
      }

      static constexpr char_type* copy(char_type* dest, const char_type* src, size_t count) noexcept {
        if (count == 0) return dest;
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          return dest;
        }
#endif
        __builtin_memcpy(dest, src, count * sizeof(wchar_t));
        return dest;
      }

      static constexpr int compare(const char_type* s1, const char_type* s2, size_t count) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (lt(s1[i], s2[i])) return -1;
          if (lt(s2[i], s1[i])) return 1;
        }
        return 0;
      }

      static constexpr size_t length(const char_type* s) noexcept {
#if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          size_t len = 0;
          while (s[len] != L'\0') ++len;
          return len;
        }
#endif
#if __has_builtin(__builtin_wcslen)
        return __builtin_wcslen(s);
#else
        size_t len = 0;
        while (s[len] != L'\0') ++len;
        return len;
#endif
      }

      static constexpr const char_type* find(const char_type* p, size_t count, const char_type& ch) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (eq(p[i], ch)) return p + i;
        }
        return nullptr;
      }

      static constexpr char_type to_char_type(int_type e) noexcept {
        return static_cast<char_type>(e);
      }

      static constexpr int_type to_int_type(char_type c) noexcept {
        return static_cast<int_type>(c);
      }

      static constexpr bool eq_int_type(int_type c1, int_type c2) noexcept {
        return c1 == c2;
      }

      static constexpr int_type eof() noexcept {
        return static_cast<int_type>(-1);
      }

      static constexpr int_type not_eof(int_type e) noexcept {
        return eq_int_type(e, eof()) ? 0 : e;
      }
    };

    template<>
    struct CharTraits<char16_t> {
      using char_type = char16_t;
      using int_type = uint16_t;
      using off_type = streamoff;
      using pos_type = streampos;
      using state_type = mbstate;

      static constexpr void assign(char_type& r, const char_type& a) noexcept {
        r = a;
      }

      static constexpr char_type* assign(char_type* p, size_t count, char_type a) noexcept {
        for (size_t i = 0; i < count; ++i) {
          p[i] = a;
        }
        return p;
      }

      static constexpr bool eq(char_type a, char_type b) noexcept {
        return a == b;
      }

      static constexpr bool lt(char_type a, char_type b) noexcept {
        return a < b;
      }

      static constexpr char_type* move(char_type* dest, const char_type* src, size_t count) noexcept {
        if (dest == src || count == 0) return dest;
#if defined(__has_builtin)
#  if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          if (dest < src) {
            for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          }
          else {
            for (size_t i = count; i > 0; --i) dest[i - 1] = src[i - 1];
          }
          return dest;
        }
#  endif
#endif
        __builtin_memmove(dest, src, count * sizeof(char16_t));
        return dest;
      }

      static constexpr char_type* copy(char_type* dest, const char_type* src, size_t count) noexcept {
        if (count == 0) return dest;
#if defined(__has_builtin)
#  if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          return dest;
        }
#  endif
#endif
        __builtin_memcpy(dest, src, count * sizeof(char16_t));
        return dest;
      }

      static constexpr int compare(const char_type* s1, const char_type* s2, size_t count) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (lt(s1[i], s2[i])) return -1;
          if (lt(s2[i], s1[i])) return 1;
        }
        return 0;
      }

      static constexpr size_t length(const char_type* s) noexcept {
        size_t len = 0;
        while (s[len] != u'\0') ++len;
        return len;
      }

      static constexpr const char_type* find(const char_type* p, size_t count, const char_type& ch) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (eq(p[i], ch)) return p + i;
        }
        return nullptr;
      }

      static constexpr char_type to_char_type(int_type e) noexcept {
        return static_cast<char_type>(e);
      }

      static constexpr int_type to_int_type(char_type c) noexcept {
        return static_cast<int_type>(c);
      }

      static constexpr bool eq_int_type(int_type c1, int_type c2) noexcept {
        return c1 == c2;
      }

      static constexpr int_type eof() noexcept {
        return static_cast<int_type>(0xFFFF);
      }

      static constexpr int_type not_eof(int_type e) noexcept {
        return eq_int_type(e, eof()) ? 0 : e;
      }
    };

    template<>
    struct CharTraits<char32_t> {
      using char_type = char32_t;
      using int_type = uint32_t;
      using off_type = streamoff;
      using pos_type = streampos;
      using state_type = mbstate;

      static constexpr void assign(char_type& r, const char_type& a) noexcept {
        r = a;
      }

      static constexpr char_type* assign(char_type* p, size_t count, char_type a) noexcept {
        for (size_t i = 0; i < count; ++i) {
          p[i] = a;
        }
        return p;
      }

      static constexpr bool eq(char_type a, char_type b) noexcept {
        return a == b;
      }

      static constexpr bool lt(char_type a, char_type b) noexcept {
        return a < b;
      }

      static constexpr char_type* move(char_type* dest, const char_type* src, size_t count) noexcept {
        if (dest == src || count == 0) return dest;
#if defined(__has_builtin)
#  if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          if (dest < src) {
            for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          }
          else {
            for (size_t i = count; i > 0; --i) dest[i - 1] = src[i - 1];
          }
          return dest;
        }
#  endif
#endif
        __builtin_memmove(dest, src, count * sizeof(char32_t));
        return dest;
      }

      static constexpr char_type* copy(char_type* dest, const char_type* src, size_t count) noexcept {
        if (count == 0) return dest;
#if defined(__has_builtin)
#  if __has_builtin(__builtin_is_constant_evaluated)
        if (__builtin_is_constant_evaluated()) {
          for (size_t i = 0; i < count; ++i) dest[i] = src[i];
          return dest;
        }
#  endif
#endif
        __builtin_memcpy(dest, src, count * sizeof(char32_t));
        return dest;
      }

      static constexpr int compare(const char_type* s1, const char_type* s2, size_t count) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (lt(s1[i], s2[i])) return -1;
          if (lt(s2[i], s1[i])) return 1;
        }
        return 0;
      }

      static constexpr size_t length(const char_type* s) noexcept {
        size_t len = 0;
        while (s[len] != U'\0') ++len;
        return len;
      }

      static constexpr const char_type* find(const char_type* p, size_t count, const char_type& ch) noexcept {
        for (size_t i = 0; i < count; ++i) {
          if (eq(p[i], ch)) return p + i;
        }
        return nullptr;
      }

      static constexpr char_type to_char_type(int_type e) noexcept {
        return static_cast<char_type>(e);
      }

      static constexpr int_type to_int_type(char_type c) noexcept {
        return static_cast<int_type>(c);
      }

      static constexpr bool eq_int_type(int_type c1, int_type c2) noexcept {
        return c1 == c2;
      }

      static constexpr int_type eof() noexcept {
        return static_cast<int_type>(0xFFFFFFFF);
      }

      static constexpr int_type not_eof(int_type e) noexcept {
        return eq_int_type(e, eof()) ? 0 : e;
      }
    };


    struct SourceLocation {
      const char* file;
      const char* function;
      uint32_t line;
      uint32_t column;

      static constexpr SourceLocation current(
        const char* file = __builtin_FILE(),
        const char* function = __builtin_FUNCTION(),
        uint32_t line = __builtin_LINE(),
#if defined(__has_builtin) && __has_builtin(__builtin_column)
        uint32_t column = __builtin_column()
#else
        uint32_t column = 0
#endif
      ) noexcept {
        return { file, function, line, column };
      }
    };

  } // namespace Kernel
} // namespace Rinegine
