#pragma once
/**
 * @file
 * @brief Собственные потоки консоли (замена std::cout/std::cin/Rinegine::Kernel::endl).
 * OutStream/InStream поверх C stdio (::fwrite/::fread), без std, без locale
 * и без потокобезопасности — быстрее std::iostream. rg_cout/rg_cin указывают
 * на эти экземпляры. operator<< для целых/float/строк/указателей/bool/char
 * и манипулятор endl. Подключается рано (после format.hpp), чтобы rg_cout
 * был доступен во всех заголовках ядра.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel {

  class OutStream {
    void* file_;  // FILE* (::stdout/::stderr)

  public:
    explicit OutStream(void* f) : file_(f) {}

    void write(const char* s, size_t n) {
      ::fwrite(s, 1, n, static_cast<::FILE*>(file_));
    }
    void flush() { ::fflush(static_cast<::FILE*>(file_)); }

    template<class T>
    OutStream& operator<<(const T& v) {
      using T0 = typename Util::remove_reference<T>::type;
      if constexpr (__is_same(T0, const char*) || __is_same(T0, char*)) {
        const char* s = v ? v : "(null)";
        write(s, __builtin_strlen(s));
      }
      else if constexpr (__is_array(T0)) {
        const char* s = v;
        write(s, __builtin_strlen(s));
      }
      else if constexpr (__is_same(T0, char)) {
        write(&v, 1);
      }
      else if constexpr (__is_same(T0, bool)) {
        const char* s = v ? "true" : "false";
        write(s, __builtin_strlen(s));
      }
      else if constexpr (__is_integral(T0)) {
        char b[32];
        const size_t n = FormatToN(b, sizeof(b), "{}", v);
        write(b, n);
      }
      else if constexpr (Util::is_floating_point_v<T0>) {
        char b[64];
        const int n = ::snprintf(b, sizeof(b), "%g", static_cast<double>(v));
        write(b, static_cast<size_t>(n > 0 ? n : 0));
      }
      else if constexpr (__is_pointer(T0)) {
        char b[32];
        const size_t n = FormatToN(b, sizeof(b), "{}",
          reinterpret_cast<uint64_t>(v));
        write(b, n);
      }
      else {
        // Base_String и подобное
        write(v.c_str(), v.size());
      }
      return *this;
    }

    OutStream& operator<<(OutStream& (*manip)(OutStream&)) {
      return manip(*this);
    }
  };

  /// Манипулятор конца строки (замена Rinegine::Kernel::endl): '\n' + flush.
  inline OutStream& endl(OutStream& os) {
    os.write("\n", 1);
    os.flush();
    return os;
  }

  class InStream {
    void* file_;  // FILE* (::stdin)

  public:
    explicit InStream(void* f) : file_(f) {}

    template<class T>
    InStream& operator>>(T& v) {
      using T0 = typename Util::remove_reference<T>::type;
      char tok[256];
      size_t n = 0;
      int c;
      do { c = ::fgetc(static_cast<::FILE*>(file_)); }
      while (c == ' ' || c == '\n' || c == '\t' || c == '\r');
      while (c != EOF && c != ' ' && c != '\n' && c != '\t' && c != '\r' &&
             n < sizeof(tok) - 1) {
        tok[n++] = static_cast<char>(c);
        c = ::fgetc(static_cast<::FILE*>(file_));
      }
      tok[n] = 0;
      if constexpr (__is_integral(T0)) {
        v = static_cast<T>(::strtoll(tok, nullptr, 10));
      }
      else if constexpr (Util::is_floating_point_v<T0>) {
        v = static_cast<T>(::strtod(tok, nullptr));
      }
      else {
        v.clear();
        for (size_t i = 0; i < n; ++i) v += tok[i];
      }
      return *this;
    }
  };

  inline OutStream g_cout(static_cast<void*>(stdout));
  inline OutStream g_cerr(static_cast<void*>(stderr));
  inline InStream g_cin(static_cast<void*>(stdin));

} // namespace Rinegine::Kernel