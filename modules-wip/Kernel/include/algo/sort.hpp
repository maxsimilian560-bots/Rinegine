#pragma once
/**
 * @file
 * @brief Sorting algorithms: sort, is_sorted (no std).
 *
 * sort is a quicksort with median-of-three pivot selection and an
 * insertion-sort cutoff for small partitions (the common case for the
 * framework's short arrays). Requires random-access iterators.
 *
 * @author qwen4-max
 * @copyright Managed under the Rinemest License (see LICENSE file).
 * @ingroup Kernel
 */

namespace Rinegine::Kernel::Algo {

  /// Partitions at or below this size are insertion-sorted.
  inline constexpr decltype(sizeof(0)) sort_insertion_cutoff = 16;

  /**
   * @brief Insertion sort of [first, last) under comp.
   */
  template <class It, class Comp>
  constexpr void insertion_sort(It first, It last, Comp comp) {
    for (It it = first; it != last; ++it) {
      auto value = Algo::move(*it);
      It pos = it;
      while (pos != first && comp(value, *(pos - 1))) {
        *pos = Algo::move(*(pos - 1));
        --pos;
      }
      *pos = Algo::move(value);
    }
  }

  namespace detail {
    template <class It, class Comp>
    constexpr void quick_sort(It first, It last, Comp comp) {
      while (last - first > static_cast<decltype(last - first)>(sort_insertion_cutoff)) {
        // Median-of-three pivot, parked at first.
        It mid = first + (last - first) / 2;
        It back = last - 1;
        if (comp(*mid, *first)) Algo::swap(*mid, *first);
        if (comp(*back, *mid)) {
          Algo::swap(*back, *mid);
          if (comp(*mid, *first)) Algo::swap(*mid, *first);
        }
        // Hoare-style partition around the pivot value.
        auto pivot = *mid;
        It lo = first;
        It hi = back;
        for (;;) {
          while (comp(*lo, pivot)) ++lo;
          while (comp(pivot, *hi)) --hi;
          if (lo >= hi) break;
          Algo::swap(*lo, *hi);
          ++lo;
          --hi;
        }
        // Recurse into the smaller half, loop on the larger one.
        if (hi - first < last - (hi + 1)) {
          detail::quick_sort(first, hi + 1, comp);
          first = hi + 1;
        }
        else {
          detail::quick_sort(hi + 1, last, comp);
          last = hi + 1;
        }
      }
      Algo::insertion_sort(first, last, comp);
    }
  } // namespace detail

  /**
   * @brief Sorts [first, last) in ascending order under comp
   * (default: operator<). Not stable.
   */
  template <class It, class Comp = Less>
  constexpr void sort(It first, It last, Comp comp = Comp{}) {
    if (first == last)
      return;
    detail::quick_sort(first, last, comp);
  }

  /**
   * @brief Whether [first, last) is sorted under comp.
   */
  template <class It, class Comp = Less>
  constexpr bool is_sorted(It first, It last, Comp comp = Comp{}) {
    if (first == last)
      return true;
    It prev = first;
    for (It it = first + 1; it != last; ++it) {
      if (comp(*it, *prev))
        return false;
      prev = it;
    }
    return true;
  }

} // namespace Rinegine::Kernel::Algo