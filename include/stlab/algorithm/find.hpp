/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_FIND_HPP
#define STLAB_ALGORITHM_FIND_HPP

/*! @file find.hpp
 *  @brief Find unequal elements and matching runs.
 */

#include <algorithm>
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

/// Returns the first element unequal to value, or the end iterator, in O(n) comparisons.
///
/// Example: `find_not(values, 0)` skips an initial run of zeros.
template <std::input_iterator I, std::sentinel_for<I> S, class T>
    requires requires(I i, const T& value) {
        { *i == value } -> std::convertible_to<bool>;
    }
constexpr auto find_not(I first, S last, const T& value) -> I {
    return std::ranges::find_if_not(std::move(first), last, [&](auto&& x) -> auto {
        return std::forward<decltype(x)>(x) == value;
    });
}

/// Returns a position borrowed from range; uses the iterator overload's linear contract.
///
/// Example: `find_not(values, 0)`.
template <std::ranges::input_range R, class T>
    requires std::ranges::borrowed_range<R> &&
             requires(std::ranges::iterator_t<R> i, const T& value) {
                 { *i == value } -> std::convertible_to<bool>;
             }
constexpr auto find_not(R&& range, const T& value) -> std::ranges::iterator_t<R> {
    return stlab::find_not(std::ranges::begin(range), std::ranges::end(range), value);
}

/// Returns the first maximal consecutive run satisfying pred, or {end, end}.
///
/// Uses O(n) predicate calls. Example: `find_range_if(values, is_even)`.
template <std::forward_iterator I, std::sentinel_for<I> S, std::indirect_unary_predicate<I> P>
constexpr auto find_range_if(I first, S last, P pred) -> std::pair<I, I> {
    first = std::ranges::find_if(first, last, std::ref(pred));
    if (first == last) return {first, first};
    auto end = std::ranges::find_if_not(std::ranges::next(first), last, std::ref(pred));
    return {first, end};
}

/// Returns a matching run borrowed from range; uses the iterator overload's linear contract.
///
/// Example: `auto [first, last] = find_range_if(values, is_even);`.
template <std::ranges::forward_range R, class P>
    requires std::ranges::borrowed_range<R> &&
             std::indirect_unary_predicate<P, std::ranges::iterator_t<R>>
constexpr auto find_range_if(R&& range, P pred) {
    return stlab::find_range_if(std::ranges::begin(range), std::ranges::end(range),
                                std::move(pred));
}

/// Returns the first maximal consecutive run equal to value, or {end, end}.
///
/// Uses O(n) comparisons. Example: `find_range(values, 2)` finds the first run of twos.
template <std::forward_iterator I, std::sentinel_for<I> S, class T>
    requires requires(I i, const T& value) {
        { *i == value } -> std::convertible_to<bool>;
    }
constexpr auto find_range(I first, S last, const T& value) -> std::pair<I, I> {
    return stlab::find_range_if(
        first, last, [&](auto&& x) -> auto { return std::forward<decltype(x)>(x) == value; });
}

/// Returns an equal run borrowed from range; uses the iterator overload's linear contract.
///
/// Example: `auto [first, last] = find_range(values, 2);`.
template <std::ranges::forward_range R, class T>
    requires std::ranges::borrowed_range<R> &&
             requires(std::ranges::iterator_t<R> i, const T& value) {
                 { *i == value } -> std::convertible_to<bool>;
             }
constexpr auto find_range(R&& range, const T& value) {
    return stlab::find_range(std::ranges::begin(range), std::ranges::end(range), value);
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
