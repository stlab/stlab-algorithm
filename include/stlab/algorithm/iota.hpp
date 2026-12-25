/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_IOTA_HPP
#define STLAB_ALGORITHM_IOTA_HPP

/*! @file iota.hpp
 *  @brief Fill a range with successive values and return the next value.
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

/// Assigns successive values and returns the next value after n increments.
///
/// All n increments are defined. Uses O(n) assignments and increments.
/// Example: `iota(values, 4)` fills three elements with 4, 5, 6 and returns 7.
template <std::input_or_output_iterator I, std::sentinel_for<I> S, std::move_constructible T>
    requires std::indirectly_writable<I, const T&> && requires(T& value) { ++value; }
constexpr auto iota(I first, S last, T value) -> T {
    // Retain the final value rather than discarding it as std::iota does.
    for (; first != last; ++first, ++value)
        *first = value;
    return value;
}

/// Fills a range using the iterator overload's contract; no range borrow escapes.
///
/// Example: `auto next = iota(values, 4);`.
template <std::ranges::range R, std::move_constructible T>
    requires std::indirectly_writable<std::ranges::iterator_t<R>, const T&> &&
             requires(T& value) { ++value; }
constexpr auto iota(R&& range, T value) -> T {
    return stlab::iota(std::ranges::begin(range), std::ranges::end(range), std::move(value));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
