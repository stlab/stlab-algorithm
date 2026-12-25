/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_NUMERIC_HPP
#define STLAB_ALGORITHM_NUMERIC_HPP

/*! @file numeric.hpp
 *  @brief Find the largest signed adjacent difference.
 */

#include <concepts>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_numeric_algorithms
 *  @{
 */

/// Returns the left position of the first largest signed adjacent difference.
///
/// Returns `first` if fewer than two elements exist. Differences need not have the element type.
/// - Precondition: Subtraction produces assignable difference values ordered by `<`.
/// - Complexity: Linear iterator steps, subtractions and comparisons; constant auxiliary storage.
/// @code
/// int a[]{0, 1, 5, 6};
/// auto gap = stlab::max_adjacent_difference(a, a + 4); // a + 1
/// @endcode
template <std::forward_iterator I, std::sentinel_for<I> S>
    requires requires(I i) {
        { (*i - *i) < (*i - *i) } -> std::convertible_to<bool>;
    }
constexpr auto max_adjacent_difference(I first, S last) -> I {
    if (first == last) return first;
    I current = std::next(first);
    if (current == last) return first;
    I result = first;
    auto maximum = *current - *first;
    first = current++;
    while (current != last) {
        auto difference = *current - *first;
        if (maximum < difference) {
            maximum = std::move(difference);
            result = first;
        }
        first = current++;
    }
    return result;
}

/// Returns the first largest signed adjacent gap in a borrowed range.
///
/// - Complexity: Linear in the range length; see the iterator overload for the operation costs.
/// @see max_adjacent_difference
template <std::ranges::forward_range R>
    requires std::ranges::borrowed_range<R>
constexpr auto max_adjacent_difference(R&& range) -> std::ranges::iterator_t<R> {
    return stlab::max_adjacent_difference(std::ranges::begin(range), std::ranges::end(range));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
