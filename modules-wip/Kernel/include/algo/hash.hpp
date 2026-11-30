#pragma once
/**
 * @file
 * @brief FNV-1a hashing algorithms (no std).
 *
 * Single source of the FNV-1a loop that used to be duplicated in the
 * Util::Hash specializations. Self-contained: included by util.hpp before
 * the rest of the kernel, so it must not depend on other kernel headers.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel::Algo {

  /// FNV-1a 64-bit offset basis.
  inline constexpr unsigned long long fnv_offset_basis = 14695981039346656037ULL;
  /// FNV-1a 64-bit prime.
  inline constexpr unsigned long long fnv_prime = 1099511628211ULL;

  /**
   * @brief FNV-1a over a raw byte block.
   * @param data pointer to the bytes (may be null when @p n == 0)
   * @param n number of bytes
   */
  constexpr unsigned long long fnv1a_bytes(const void* data, unsigned long long n) noexcept {
    const unsigned char* p = static_cast<const unsigned char*>(data);
    unsigned long long hash = fnv_offset_basis;
    for (unsigned long long i = 0; i < n; ++i) {
      hash ^= p[i];
      hash *= fnv_prime;
    }
    return hash;
  }

  /**
   * @brief FNV-1a over a half-open iterator range, one element per step.
   *
   * Byte-sized elements are widened through unsigned char (so negative
   * char values hash as their byte pattern); wider elements are widened
   * directly. This matches the historical Util::Hash behaviour for both
   * char and char32_t strings.
   */
  template <class It>
  constexpr unsigned long long fnv1a_range(It first, It last) noexcept {
    unsigned long long hash = fnv_offset_basis;
    for (; first != last; ++first) {
      if constexpr (sizeof(*first) == 1)
        hash ^= static_cast<unsigned char>(*first);
      else
        hash ^= static_cast<unsigned long long>(*first);
      hash *= fnv_prime;
    }
    return hash;
  }

  /**
   * @brief FNV-1a over a NUL-terminated char string (terminator excluded).
   * @param s string; null hashes as the empty range
   */
  constexpr unsigned long long fnv1a(const char* s) noexcept {
    unsigned long long hash = fnv_offset_basis;
    if (s) {
      for (; *s != '\0'; ++s) {
        hash ^= static_cast<unsigned char>(*s);
        hash *= fnv_prime;
      }
    }
    return hash;
  }

} // namespace Rinegine::Kernel::Algo