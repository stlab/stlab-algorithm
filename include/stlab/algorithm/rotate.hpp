/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_ROTATE_HPP
#define STLAB_ALGORITHM_ROTATE_HPP

#include <algorithm>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Rotates at middle and returns old/new middle positions in sequence order.
///
/// Middle is in [first, last]. Both results borrow the permuted sequence; positions
/// coincide for equal-size halves. Uses O(n) increments and swaps, O(1) auxiliary space.
/// Example: rotating five elements at index 2 returns positions at indices 2 and 3.
template <std::forward_iterator I, std::sentinel_for<I> S>
    requires std::permutable<I>
constexpr std::pair<I, I> rotate(I first, I middle, S last) {
    auto left_size = std::ranges::distance(first, middle);
    auto right_size = std::ranges::distance(middle, last);
    auto new_middle = std::ranges::rotate(first, middle, last).begin();
    return left_size <= right_size ? std::pair{middle, new_middle} : std::pair{new_middle, middle};
}

/// Rotates a borrowed range using the iterator overload's contract.
///
/// Example: `auto [earlier, later] = rotate(values, pivot);`.
template <std::ranges::forward_range R>
    requires std::ranges::borrowed_range<R> && std::permutable<std::ranges::iterator_t<R>>
constexpr auto rotate(R&& range, std::ranges::iterator_t<R> middle) {
    return stlab::rotate(std::ranges::begin(range), middle, std::ranges::end(range));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
