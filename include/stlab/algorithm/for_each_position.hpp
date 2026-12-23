/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_FOR_EACH_POSITION_HPP
#define STLAB_ALGORITHM_FOR_EACH_POSITION_HPP

/*! @file for_each_position.hpp
 *  @brief Apply a function to each iterator position.
 */

#include <concepts>
#include <functional>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_nonmutating_algorithms
 *  @{
 */

/// Calls f with each iterator in input order, exactly n times.
///
/// F does not change the iterator or invalidate the current or unvisited positions.
/// Example: `for_each_position(values, [](auto i) { *i *= 2; })`.
template <std::input_or_output_iterator I, std::sentinel_for<I> S, class F>
    requires std::invocable<F&, I&>
constexpr void for_each_position(I first, S last, F f) {
    // Visit positions rather than their dereferenced values.
    for (; first != last; ++first)
        std::invoke(f, first);
}

/// Visits a range's positions using the iterator overload's contract.
///
/// No borrow escapes unless f retains it. Example: `for_each_position(values, visit)`.
template <std::ranges::range R, class F>
    requires std::invocable<F&, std::ranges::iterator_t<R>&>
constexpr void for_each_position(R&& range, F f) {
    stlab::for_each_position(std::ranges::begin(range), std::ranges::end(range), std::move(f));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
