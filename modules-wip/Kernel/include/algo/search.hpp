#pragma once
/**
 * @file
 * @brief Search algorithms: find, find_if, count, count_if, search,
 * lower_bound, binary_search (no std).
 *
 * Replaces the hand-written scan loops in String::find and friends.
 * All functions are constexpr and work on half-open iterator ranges.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel::Algo {

  /**
   * @brief First element equal to value, or last.
   */
  template <class It, class T>
  constexpr It find(It first, It last, const T& value) {
    for (; first != last; ++first)
      if (*first == value)
        return first;
    return last;
  }

  /**
   * @brief First element satisfying pred, or last.
   */
  template <class It, class Pred>
  constexpr It find_if(It first, It last, Pred pred) {
    for (; first != last; ++first)
      if (pred(*first))
        return first;
    return last;
  }

  /**
   * @brief Number of elements equal to value.
   */
  template <class It, class T>
  constexpr decltype(sizeof(0)) count(It first, It last, const T& value) {
    decltype(sizeof(0)) n = 0;
    for (; first != last; ++first)
      if (*first == value)
        ++n;
    return n;
  }

  /**
   * @brief Number of elements satisfying pred.
   */
  template <class It, class Pred>
  constexpr decltype(sizeof(0)) count_if(It first, It last, Pred pred) {
    decltype(sizeof(0)) n = 0;
    for (; first != last; ++first)
      if (pred(*first))
        ++n;
    return n;
  }

  /**
   * @brief First occurrence of the subrange [s_first, s_last) inside
   * [first, last); last when absent, first when the needle is empty.
   * Naive O(n*m) scan — the pattern sizes the framework deals with are
   * small.
   */
  template <class It, class NeedleIt>
  constexpr It search(It first, It last, NeedleIt s_first, NeedleIt s_last) {
    if (s_first == s_last)
      return first;
    for (; first != last; ++first) {
      It it = first;
      NeedleIt nit = s_first;
      while (it != last && nit != s_last && *it == *nit) {
        ++it;
        ++nit;
      }
      if (nit == s_last)
        return first;
    }
    return last;
  }

  /**
   * @brief Default strict-weak ordering for the algorithms below.
   */
  struct Less {
    template <class T, class U>
    constexpr bool operator()(const T& a, const U& b) const {
      return a < b;
    }
  };

  /**
   * @brief First position in the sorted range [first, last) where value
   * could be inserted without breaking the order (comp(value, *it) is
   * false).
   */
  template <class It, class T, class Comp = Less>
  constexpr It lower_bound(It first, It last, const T& value, Comp comp = Comp{}) {
    auto len = last - first;
    while (len > 0) {
      auto half = len / 2;
      It mid = first + half;
      if (comp(*mid, value)) {
        first = mid + 1;
        len -= half + 1;
      }
      else {
        len = half;
      }
    }
    return first;
  }

  /**
   * @brief Whether the sorted range [first, last) contains value.
   */
  template <class It, class T, class Comp = Less>
  constexpr bool binary_search(It first, It last, const T& value, Comp comp = Comp{}) {
    It it = Algo::lower_bound(first, last, value, comp);
    return it != last && !comp(value, *it) && !comp(*it, value);
  }

} // namespace Rinegine::Kernel::Algo