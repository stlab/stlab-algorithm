/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_FILTER_HPP
#define STLAB_ALGORITHM_FILTER_HPP

/*! @file filter.hpp
 *  @brief Transform input elements while threading an output state.
 */

#include <concepts>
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

/// Threads an output state through `op(element, state)` in input order.
///
/// Calls op exactly n times; op may emit zero or more elements per call.
/// Returns the final state, or the initial state for empty input. Op does not
/// invalidate unvisited input. Example: see the filter expansion test in
/// algorithm_families_test.cpp.
template <std::input_iterator I, std::sentinel_for<I> S, class O, class F>
    requires std::invocable<F&, std::iter_reference_t<I>, O> &&
             std::assignable_from<O&, std::invoke_result_t<F&, std::iter_reference_t<I>, O>>
constexpr auto filter(I first, S last, O output, F op) -> O {
    // Each invocation chooses how far to advance the output state.
    for (; first != last; ++first)
        output = std::invoke(op, *first, std::move(output));
    return output;
}

/// Filters a range using the iterator overload's contract; no input borrow escapes.
///
/// Example: `filter(values, std::back_inserter(result), expand)`.
template <std::ranges::input_range R, class O, class F>
    requires std::invocable<F&, std::ranges::range_reference_t<R>, O> &&
             std::assignable_from<O&,
                                  std::invoke_result_t<F&, std::ranges::range_reference_t<R>, O>>
constexpr auto filter(R&& range, O output, F op) -> O {
    return stlab::filter(std::ranges::begin(range), std::ranges::end(range), std::move(output),
                         std::move(op));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
