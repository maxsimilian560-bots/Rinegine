#pragma once
/**
 * @file
 * @brief Собственный формат-движок ядра (замена std-format). Поддерживает
 * поля `{}` / `{:d}` / `{:#x}` и escape `{{` `}}`. Без locale, без аллокаций,
 * без потокобезопасности — быстрее std-format на целых/строках. Аргументы:
 * целые (знаковые/беззнаковые), bool, char, указатели, C-строки,
 * Base_String, float/double.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel {

  namespace Fmt {

    /// Записать беззнаковое целое в base 10/16; вернуть новый out.
    inline char* WriteUInt(char* out, char* end, uint64_t v, unsigned base,
                           bool prefix) {
      if (prefix && base == 16) {
        if (end - out >= 2) { out[0] = '0'; out[1] = 'x'; out += 2; }
      }
      char tmp[32];
      unsigned n = 0;
      do {
        const unsigned d = static_cast<unsigned>(v % base);
        tmp[n++] = static_cast<char>(d < 10 ? ('0' + d) : ('a' + d - 10));
        v /= base;
      } while (v && n < sizeof(tmp));
      while (n && out < end) *out++ = tmp[--n];
      return out;
    }

    /// Записать знаковое целое (десятичное или hex по модулю).
    inline char* WriteInt(char* out, char* end, int64_t v, unsigned base,
                          bool prefix) {
      if (base == 10 && v < 0) {
        if (out < end) *out++ = '-';
        return WriteUInt(out, end, static_cast<uint64_t>(-(v + 1)) + 1, 10, false);
      }
      return WriteUInt(out, end, static_cast<uint64_t>(v), base, prefix);
    }

    /// Спецификатор поля: base (10/16) и флаг '#'.
    struct Spec { unsigned base = 10; bool prefix = false; };

    inline Spec ParseSpec(const char* s, const char* e) {
      Spec sp;
      for (const char* p = s; p < e; ++p) {
        if (*p == '#') sp.prefix = true;
        else if (*p == 'x' || *p == 'X') sp.base = 16;
        else if (*p == 'd') sp.base = 10;
      }
      return sp;
    }

    /// Форматировать один аргумент в [out, end).
    template<class T>
    inline char* Arg(char* out, char* end, const T& v, Spec sp) {
      using T0 = typename Util::remove_reference<T>::type;
      if constexpr (__is_same(T0, bool)) {
        const char* s = v ? "true" : "false";
        while (*s && out < end) *out++ = *s++;
        return out;
      }
      else if constexpr (__is_same(T0, char)) {
        if (out < end) *out++ = v;
        return out;
      }
      else if constexpr (__is_integral(T0)) {
        if constexpr (Util::is_signed_v<T0>)
          return WriteInt(out, end, static_cast<int64_t>(v), sp.base, sp.prefix);
        else
          return WriteUInt(out, end, static_cast<uint64_t>(v), sp.base, sp.prefix);
      }
      else if constexpr (Util::is_floating_point_v<T0>) {
        // C-библиотека (не std): %g компактно и точно.
        char tmp[64];
        const int n = ::snprintf(tmp, sizeof(tmp), "%g", static_cast<double>(v));
        for (int i = 0; i < n && out < end; ++i) *out++ = tmp[i];
        return out;
      }
      else if constexpr (__is_same(T0, const char*) || __is_same(T0, char*)) {
        // строковые указатели — раньше __is_pointer, иначе печатался бы адрес
        const char* s = v ? v : "(null)";
        while (*s && out < end) *out++ = *s++;
        return out;
      }
      else if constexpr (__is_pointer(T0)) {
        return WriteUInt(out, end, reinterpret_cast<uint64_t>(v), 16, true);
      }
      else if constexpr (__is_array(T0)) {
        // строковый литерал const char[N] → распад в указатель
        const char* s = v;
        while (*s && out < end) *out++ = *s++;
        return out;
      }
      else {
        // Base_String и подобное: c_str()/data()+size().
        const char* s = v.c_str();
        while (*s && out < end) *out++ = *s++;
        return out;
      }
    }

    /// Форматировать fmt с аргументами в [out, end). Рекурсивный variadic.
    inline char* Emit(char* out, char* end, const char* fmt) {
      while (*fmt && out < end) {
        if (fmt[0] == '{' && fmt[1] == '{') { *out++ = '{'; fmt += 2; }
        else if (fmt[0] == '}' && fmt[1] == '}') { *out++ = '}'; fmt += 2; }
        else *out++ = *fmt++;
      }
      return out;
    }

    template<class T, class... Rest>
    inline char* Emit(char* out, char* end, const char* fmt, const T& v,
                      const Rest&... rest) {
      while (*fmt) {
        if (fmt[0] == '{' && fmt[1] == '{') { if (out < end) *out++ = '{'; fmt += 2; continue; }
        if (fmt[0] == '}' && fmt[1] == '}') { if (out < end) *out++ = '}'; fmt += 2; continue; }
        if (fmt[0] == '{') {
          const char* close = fmt + 1;
          while (*close && *close != '}') ++close;
          Spec sp;
          if (*close == '}') {
            const char* colon = fmt + 1;
            for (const char* p = fmt + 1; p < close; ++p)
              if (*p == ':') { colon = p + 1; break; }
            sp = ParseSpec(colon, close);
            out = Arg(out, end, v, sp);
            fmt = close + 1;
          } else {
            // незакрытое поле — копируем как есть
            if (out < end) *out++ = *fmt++;
            continue;
          }
          return Emit(out, end, fmt, rest...);
        }
        if (out < end) *out++ = *fmt;
        ++fmt;
      }
      return out;
    }

  } // namespace Fmt

  /// Форматировать в буфер [out, out+cap); вернуть число записанных байт
  /// (без NUL). Аналог std-format_to_n, но без std.
  template<class... Args>
  inline size_t FormatToN(char* out, size_t cap, const char* fmt,
                          const Args&... args) {
    if (cap == 0) return 0;
    char* end = out + cap;
    char* p = Fmt::Emit(out, end, fmt, args...);
    return static_cast<size_t>(p - out);
  }

} // namespace Rinegine::Kernel