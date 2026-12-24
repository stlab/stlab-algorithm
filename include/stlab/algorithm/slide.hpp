/*
    Copyright 2026 Sean Parent
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_SLIDE_HPP
#define STLAB_ALGORITHM_SLIDE_HPP

/*! @file slide.hpp
 *  @brief Move a subrange to a position.
 */

#include <algorithm>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/advance_to_first_position.hpp>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Moves `[first, last)` to `position` and returns its new subrange.
///
/// The three positions belong to the same sequence and `first` precedes or equals `last`.
/// If `position` is in `[first, last]`, the sequence is unchanged.
/// Uses O(n) swaps and iterator operations for the moved span, with constant auxiliary space.
/// Example: sliding `[2, 3]` to the front of `[0, 1, 2, 3]` yields `[2, 3, 0, 1]`.
template <std::random_access_iterator I>
    requires std::permutable<I>
constexpr auto slide(I first, I last, I position) {
    if (position < first)
        return std::ranges::subrange(position, std::ranges::rotate(position, first, last).begin());
    if (last < position)
        return std::ranges::subrange(std::ranges::rotate(first, last, position).begin(), position);
    return std::ranges::subrange(first, last);
}

/// Moves a borrowed random-access subrange to `position` and returns its new subrange.
///
/// The subrange bounds and position belong to the same sequence. Uses O(n) swaps and iterator
/// operations for the span containing both, with constant auxiliary space. An unsized range
/// may require a linear traversal to obtain its end.
/// Example: `slide(std::ranges::subrange(first, last), position)`.
template <std::ranges::random_access_range R>
    requires std::ranges::borrowed_range<R> && std::permutable<std::ranges::iterator_t<R>>
constexpr auto slide(R&& subrange, std::ranges::iterator_t<R> position) {
    auto first = std::ranges::begin(subrange);
    if constexpr (std::assignable_from<std::ranges::iterator_t<R>&, std::ranges::sentinel_t<R>>)
        return stlab::slide(first, std::ranges::next(first, std::ranges::end(subrange)), position);
    else
        return stlab::slide(first, std::ranges::next(first, std::ranges::distance(subrange)),
                            position);
}

/// Moves `subrange` within a borrowed `range` and returns its new subrange.
///
/// The subrange and position belong to range; position may be its end. Uses O(n) iterator
/// operations and swaps for a range of n elements, with constant auxiliary space.
/// Example: `slide(values, std::ranges::subrange(first, last), values.begin())`.
template <std::ranges::forward_range R, std::ranges::common_range Sub>
    requires std::ranges::forward_range<Sub> && std::ranges::borrowed_range<R> &&
             std::same_as<std::ranges::iterator_t<R>, std::ranges::iterator_t<Sub>> &&
             std::permutable<std::ranges::iterator_t<R>>
constexpr auto slide(R&& range, Sub&& subrange, std::ranges::iterator_t<R> position) {
    auto first = std::ranges::begin(subrange);
    auto last = std::ranges::end(subrange);
    if constexpr (std::ranges::random_access_range<R>) {
        return stlab::slide(first, last, position);
    } else {
        auto current = stlab::advance_to_first_position(std::ranges::begin(range), first, position);
        if (current == position && position != first)
            return std::ranges::subrange(position,
                                         std::ranges::rotate(position, first, last).begin());
        current = stlab::advance_to_first_position(current, last, position);
        if (current == position) return std::ranges::subrange(first, last);
        return std::ranges::subrange(std::ranges::rotate(first, last, position).begin(), position);
    }
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
