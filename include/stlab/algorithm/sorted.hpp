/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_SORTED_HPP
#define STLAB_ALGORITHM_SORTED_HPP

/*! @file sorted.hpp
 *  @brief Check ranges for strict sortedness.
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

/// Returns the second position of the first nonincreasing adjacent pair, or the end.
///
/// Comp is a strict weak ordering after proj; adjacent equivalence fails strictness.
/// Uses O(n) comparisons. Example: `[1,2,2,3]` returns the second 2.
template <std::forward_iterator I,
          std::sentinel_for<I> S,
          class C = std::less<>,
          class P = std::identity>
    requires std::indirect_strict_weak_order<C, std::projected<I, P>>
constexpr auto strictly_sorted_until(I first, S last, C comp = {}, P proj = {}) -> I {
    auto result = std::ranges::adjacent_find(first, last, [&](auto&& a, auto&& b) -> auto {
        return !std::invoke(comp, std::invoke(proj, std::forward<decltype(a)>(a)),
                            std::invoke(proj, std::forward<decltype(b)>(b)));
    });
    if (result != last) ++result;
    return result;
}

/// Returns a borrowed position using the iterator overload's strict-order contract.
///
/// Example: `strictly_sorted_until(values)` locates the first strict-order failure.
template <std::ranges::forward_range R, class C = std::less<>, class P = std::identity>
    requires std::ranges::borrowed_range<R> &&
             std::indirect_strict_weak_order<C, std::projected<std::ranges::iterator_t<R>, P>>
constexpr auto strictly_sorted_until(R&& range, C comp = {}, P proj = {}) {
    return stlab::strictly_sorted_until(std::ranges::begin(range), std::ranges::end(range),
                                        std::move(comp), std::move(proj));
}

/// Tests strict increase, rejecting adjacent equivalents; empty/singleton ranges pass.
///
/// Comp is a strict weak ordering after proj. Uses O(n) comparisons.
/// Example: `is_strictly_sorted([1,2,2])` is false, unlike std::ranges::is_sorted.
template <std::forward_iterator I,
          std::sentinel_for<I> S,
          class C = std::less<>,
          class P = std::identity>
    requires std::indirect_strict_weak_order<C, std::projected<I, P>>
constexpr auto is_strictly_sorted(I first, S last, C comp = {}, P proj = {}) -> bool {
    return stlab::strictly_sorted_until(first, last, std::move(comp), std::move(proj)) == last;
}

/// Tests a range using the iterator overload's linear contract; no borrow escapes.
///
/// Example: `is_strictly_sorted(values, std::greater<>{})` tests strict decrease.
template <std::ranges::forward_range R, class C = std::less<>, class P = std::identity>
    requires std::indirect_strict_weak_order<C, std::projected<std::ranges::iterator_t<R>, P>>
constexpr auto is_strictly_sorted(R&& range, C comp = {}, P proj = {}) -> bool {
    return stlab::is_strictly_sorted(std::ranges::begin(range), std::ranges::end(range),
                                     std::move(comp), std::move(proj));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
