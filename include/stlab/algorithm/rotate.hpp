/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_ROTATE_HPP
#define STLAB_ALGORITHM_ROTATE_HPP

/*! @file rotate.hpp
 *  @brief Rotate a range and return both boundaries.
 */

#include <algorithm>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <stlab/algorithm/reverse_until.hpp>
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
constexpr auto rotate(I first, I middle, S last) -> std::pair<I, I> {
    if (first == middle) return {first, std::ranges::next(first, last)};
    if (middle == last) return {first, middle};

    if constexpr (std::bidirectional_iterator<I> && std::same_as<I, S>) {
        std::ranges::reverse(first, middle);
        std::ranges::reverse(middle, last);
        auto result = stlab::reverse_until(first, middle, last);
        std::ranges::reverse(result.first, result.second);
        return result;
    } else {
        auto old_middle = middle;
        auto next = middle;
        bool passed_old_middle = false;
        do {
            std::ranges::iter_swap(first, next);
            ++first;
            ++next;
            if (first == old_middle) passed_old_middle = true;
            if (first == middle) middle = next;
        } while (next != last);

        auto new_middle = first;
        next = middle;
        while (next != last) {
            std::ranges::iter_swap(first, next);
            ++first;
            ++next;
            if (first == middle)
                middle = next;
            else if (next == last)
                next = middle;
        }
        return passed_old_middle ? std::pair{old_middle, new_middle} :
                                   std::pair{new_middle, old_middle};
    }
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
