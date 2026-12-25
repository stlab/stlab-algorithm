/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_COPY_HPP
#define STLAB_ALGORITHM_COPY_HPP

/*! @file copy.hpp
 *  @brief Copy bounded ranges or sentinel-terminated sequences.
 */

#include <concepts>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Copies until either range ends and returns the two stopping positions.
///
/// The destination does not overlap unread source elements. Performs O(min(n, m))
/// assignments for source and destination sizes n and m.
/// Example: `copy_bounded(input, output)` fills at most `output.size()` elements.
template <std::input_iterator I,
          std::sentinel_for<I> S,
          std::weakly_incrementable O,
          std::sentinel_for<O> OS>
    requires std::indirectly_copyable<I, O>
constexpr auto copy_bounded(I first, S last, O output, OS output_last) -> std::pair<I, O> {
    // Copy only the common prefix, without assuming matching difference types.
    while (first != last && output != output_last) {
        *output = *first;
        ++first;
        ++output;
    }
    return {std::move(first), std::move(output)};
}

/// Copies between borrowed ranges; both returned positions borrow their respective ranges.
///
/// Uses the iterator overload's overlap requirement and complexity.
/// Example: `auto [in, out] = copy_bounded(input, output);`.
template <std::ranges::input_range R, std::ranges::range Out>
    requires std::ranges::borrowed_range<R> && std::ranges::borrowed_range<Out> &&
             std::weakly_incrementable<std::ranges::iterator_t<Out>> &&
             std::indirectly_copyable<std::ranges::iterator_t<R>, std::ranges::iterator_t<Out>>
constexpr auto copy_bounded(R&& range, Out&& output) {
    return stlab::copy_bounded(std::ranges::begin(range), std::ranges::end(range),
                               std::ranges::begin(output), std::ranges::end(output));
}

/// Copies up to, but not including, a value sentinel and returns both stopping positions.
///
/// A matching element is reachable from first; the output has sufficient nonoverlapping
/// storage. Uses O(n) assignments for n preceding elements.
/// Example: `copy_sentinel("abc", std::back_inserter(text))` appends `"abc"`.
template <std::input_iterator I, std::weakly_incrementable O, class T = std::iter_value_t<I>>
    requires std::indirectly_copyable<I, O> && requires(I i, const T& value) {
        { *i == value } -> std::convertible_to<bool>;
    }
constexpr auto copy_sentinel(I first, O output, const T& value = T{}) -> std::pair<I, O> {
    // The value sentinel marks the end of the source.
    while (!(*first == value)) {
        *output = *first;
        ++first;
        ++output;
    }
    return {std::move(first), std::move(output)};
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
