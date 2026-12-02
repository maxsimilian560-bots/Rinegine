#pragma once
/**
 * @file
 * @brief Element movement algorithms: swap, move, copy, fill, reverse,
 * equal, destroy (no std).
 *
 * Replaces the hand-written shift/copy/reverse loops scattered through
 * Array, String and the conversion tools. All functions are constexpr;
 * trivially-copyable block copies take the __builtin_memmove path at
 * runtime.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel::Algo {

  /**
   * @brief Exchanges two values.
   */
  template <class T>
  constexpr void swap(T& a, T& b) noexcept {
    T tmp = static_cast<T&&>(a);
    a = static_cast<T&&>(b);
    b = static_cast<T&&>(tmp);
  }

  /**
   * @brief Casts a value to an rvalue reference (Util::move equivalent).
   */
  template <class T>
  constexpr Util::remove_reference_t<T>&& move(T&& t) noexcept {
    return static_cast<Util::remove_reference_t<T>&&>(t);
  }

  /**
   * @brief Copies [first, last) to out (front to back).
   * @return iterator past the last copied destination element
   */
  template <class It, class Out>
  constexpr Out copy(It first, It last, Out out) {
    if constexpr (__is_pointer(It) && __is_pointer(Out) &&
                  Util::is_trivially_copyable_v<Util::remove_reference_t<decltype(*first)>>) {
      if (!__builtin_is_constant_evaluated()) {
        const auto n = static_cast<decltype(sizeof(0))>(last - first);
        if (n != 0)
          __builtin_memmove(out, first, n * sizeof(*first));
        return out + n;
      }
    }
    for (; first != last; ++first, ++out)
      *out = *first;
    return out;
  }

  /**
   * @brief Copies [first, last) to the block ending at out_end (back to
   * front); safe when source and destination overlap.
   * @return iterator to the first copied destination element
   */
  template <class It, class Out>
  constexpr Out copy_backward(It first, It last, Out out_end) {
    if constexpr (__is_pointer(It) && __is_pointer(Out) &&
                  Util::is_trivially_copyable_v<Util::remove_reference_t<decltype(*first)>>) {
      if (!__builtin_is_constant_evaluated()) {
        const auto n = static_cast<decltype(sizeof(0))>(last - first);
        if (n != 0)
          __builtin_memmove(out_end - n, first, n * sizeof(*first));
        return out_end - n;
      }
    }
    while (first != last)
      *--out_end = *--last;
    return out_end;
  }

  /**
   * @brief Moves [first, last) to out (front to back).
   * @return iterator past the last moved destination element
   */
  template <class It, class Out>
  constexpr Out move(It first, It last, Out out) {
    for (; first != last; ++first, ++out)
      *out = Algo::move(*first);
    return out;
  }

  /**
   * @brief Moves [first, last) to the block ending at out_end (back to
   * front); safe when source and destination overlap. Used for insert
   * shifts.
   * @return iterator to the first moved destination element
   */
  template <class It, class Out>
  constexpr Out move_backward(It first, It last, Out out_end) {
    while (first != last)
      *--out_end = Algo::move(*--last);
    return out_end;
  }

  /**
   * @brief Assigns value to every element of [first, last).
   */
  template <class It, class T>
  constexpr void fill(It first, It last, const T& value) {
    for (; first != last; ++first)
      *first = value;
  }

  /**
   * @brief Assigns value to the first n elements starting at first.
   * @return iterator past the last filled element
   */
  template <class Out, class T>
  constexpr Out fill_n(Out first, decltype(sizeof(0)) n, const T& value) {
    for (decltype(sizeof(0)) i = 0; i < n; ++i, ++first)
      *first = value;
    return first;
  }

  /**
   * @brief Reverses [first, last) in place.
   */
  template <class It>
  constexpr void reverse(It first, It last) {
    while (first != last) {
      --last;
      if (first == last)
        break;
      Algo::swap(*first, *last);
      ++first;
    }
  }

  /**
   * @brief Element-wise equality of [a_first, a_last) against the range
   * starting at b_first (which must be at least as long).
   */
  template <class ItA, class ItB>
  constexpr bool equal(ItA a_first, ItA a_last, ItB b_first) {
    for (; a_first != a_last; ++a_first, ++b_first)
      if (!(*a_first == *b_first))
        return false;
    return true;
  }

  /**
   * @brief Destroys every element of [first, last); no-op for trivially
   * destructible types.
   */
  template <class It>
  constexpr void destroy(It first, It last) noexcept {
    using T = Util::remove_reference_t<decltype(*first)>;
    if constexpr (!Util::has_trivial_destructor_v<T>) {
      for (; first != last; ++first)
        (*first).~T();
    }
  }

} // namespace Rinegine::Kernel::Algo