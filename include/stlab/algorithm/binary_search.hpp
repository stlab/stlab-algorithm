/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_BINARY_SEARCH_HPP
#define STLAB_ALGORITHM_BINARY_SEARCH_HPP

/*! @file binary_search.hpp
 *  @brief Find equivalent elements in sorted ranges.
 */

#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_sorting_algorithms
 *  @{
 */

/// Returns the first comparator-equivalent element, or the end iterator.
///
/// The range is sorted under the strict weak ordering `comp` after `proj`.
/// Uses O(log n) comparisons and O(n) iterator steps, O(log n) for random access
/// with a sized sentinel.
/// Example: `binary_find(values, 42)` borrows the first matching position.
template <std::forward_iterator I,
          std::sentinel_for<I> S,
          class T,
          class C = std::less<>,
          class P = std::identity>
    requires std::indirect_strict_weak_order<C, const T*, std::projected<I, P>>
constexpr auto binary_find(I first, S last, const T& value, C comp = {}, P proj = {}) -> I {
    if constexpr (std::assignable_from<I&, S> || std::sized_sentinel_for<S, I>) {
        auto result = std::ranges::lower_bound(first, last, value, comp, proj);
        if (result != last && !std::invoke(comp, value, std::invoke(proj, *result))) return result;
        return std::ranges::next(result, last);
    } else {
        auto end = first;
        std::iter_difference_t<I> count = 0;
        for (; end != last; ++end)
            ++count;
        auto result = std::ranges::lower_bound(std::counted_iterator(first, count),
                                               std::default_sentinel, value, comp, proj)
                          .base();
        if (result != end && !std::invoke(comp, value, std::invoke(proj, *result))) return result;
        return end;
    }
}

/// Searches a borrowed range with the iterator overload's ordering and complexity.
///
/// Example: `binary_find(values, 42)` returns an iterator into `values`.
template <std::ranges::forward_range R, class T, class C = std::less<>, class P = std::identity>
    requires std::ranges::borrowed_range<R> &&
             std::indirect_strict_weak_order<C,
                                             const T*,
                                             std::projected<std::ranges::iterator_t<R>, P>>
constexpr auto binary_find(R&& range, const T& value, C comp = {}, P proj = {})
    -> std::ranges::iterator_t<R> {
    return stlab::binary_find(std::ranges::begin(range), std::ranges::end(range), value,
                              std::move(comp), std::move(proj));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
