#pragma once
// Compatibility shim for building the Rinegine WIP Kernel with GCC.
// The framework targets clang (see linux-wkernel.rgset) and uses a few
// clang-only type-trait builtins. This header is force-included (-include)
// by the test build scripts only; the framework sources are not modified.
// No std: __is_integral is emulated with own specializations (cv/ref
// stripped, matching clang's builtin semantics).
#ifndef __clang__
#ifndef __is_integral
namespace RgCompat {
  template <class T> struct IsIntegral { static constexpr bool value = false; };
  template <> struct IsIntegral<bool> { static constexpr bool value = true; };
  template <> struct IsIntegral<char> { static constexpr bool value = true; };
  template <> struct IsIntegral<signed char> { static constexpr bool value = true; };
  template <> struct IsIntegral<unsigned char> { static constexpr bool value = true; };
  template <> struct IsIntegral<wchar_t> { static constexpr bool value = true; };
  template <> struct IsIntegral<char16_t> { static constexpr bool value = true; };
  template <> struct IsIntegral<char32_t> { static constexpr bool value = true; };
#ifdef __cpp_char8_t
  template <> struct IsIntegral<char8_t> { static constexpr bool value = true; };
#endif
  template <> struct IsIntegral<short> { static constexpr bool value = true; };
  template <> struct IsIntegral<unsigned short> { static constexpr bool value = true; };
  template <> struct IsIntegral<int> { static constexpr bool value = true; };
  template <> struct IsIntegral<unsigned int> { static constexpr bool value = true; };
  template <> struct IsIntegral<long> { static constexpr bool value = true; };
  template <> struct IsIntegral<unsigned long> { static constexpr bool value = true; };
  template <> struct IsIntegral<long long> { static constexpr bool value = true; };
  template <> struct IsIntegral<unsigned long long> { static constexpr bool value = true; };
  template <class T> struct IsIntegral<const T> : IsIntegral<T> {};
  template <class T> struct IsIntegral<volatile T> : IsIntegral<T> {};
  template <class T> struct IsIntegral<const volatile T> : IsIntegral<T> {};
  template <class T> struct IsIntegral<T&> : IsIntegral<T> {};
  template <class T> struct IsIntegral<T&&> : IsIntegral<T> {};
}
#define __is_integral(T) (::RgCompat::IsIntegral<T>::value)
#endif
#endif
