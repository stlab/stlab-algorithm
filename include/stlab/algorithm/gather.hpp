/*
    Copyright 2008 Adobe Systems Incorporated
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_GATHER_HPP
#define STLAB_ALGORITHM_GATHER_HPP

/*! @file gather.hpp
 *  @brief Gather matching elements around a pivot.
 */

#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Stably gathers matching elements around pivot and returns their half-open range.
///
/// Pivot is in [first, last]. Uses O(n) predicate calls and O(n log n) swaps,
/// or O(n) swaps with sufficient temporary storage; may allocate O(n) storage.
/// Example: gathering evens around 4 in [0,10) yields `1 3 |0 2 4 6 8| 5 7 9`.
template <std::bidirectional_iterator I, std::sentinel_for<I> S, std::indirect_unary_predicate<I> P>
    requires std::permutable<I>
auto gather(I first, S last, I pivot, P pred) -> std::pair<I, I> {
    auto left = std::stable_partition(first, pivot, [&](auto&& x) -> auto {
        return !std::invoke(pred, std::forward<decltype(x)>(x));
    });
    auto right =
        std::stable_partition(pivot, std::ranges::next(pivot, last), [&](auto&& x) -> auto {
            return std::invoke(pred, std::forward<decltype(x)>(x));
        });
    return {left, right};
}

/// Gathers within a borrowed range; returned positions borrow range.
///
/// Uses the iterator overload's pivot requirement and complexity.
/// Example: `gather(values, pivot, is_even)`.
template <std::ranges::bidirectional_range R, class P>
    requires std::ranges::borrowed_range<R> && std::permutable<std::ranges::iterator_t<R>> &&
             std::indirect_unary_predicate<P, std::ranges::iterator_t<R>>
auto gather(R&& range, std::ranges::iterator_t<R> pivot, P pred) {
    return stlab::gather(std::ranges::begin(range), std::ranges::end(range), pivot,
                         std::move(pred));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
