/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_REDUCE_HPP
#define STLAB_ALGORITHM_REDUCE_HPP

/*! @file reduce.hpp
 *  @brief Reduce sequences and accumulate values in binary-counter slots.
 */

#include <concepts>
#include <functional>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>
#include <stlab/algorithm/find.hpp>
#include <stlab/algorithm/identity_element.hpp>
#include <utility>
#include <vector>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_numeric_algorithms
 *  @{
 */

/// An equality-comparable value closed under an assignable binary operation.
template <class Op, class T>
concept reduction_operation =
    std::copyable<T> && std::equality_comparable<T> && requires(Op& op, T& a, const T& b) {
        { std::invoke(op, a, b) } -> std::convertible_to<T>;
    };

/// An input whose references support identity comparison and accumulation into its value type.
template <class Op, class I>
concept nonzero_reducible =
    reduction_operation<Op, std::iter_value_t<I>> &&
    std::constructible_from<std::iter_value_t<I>, std::iter_reference_t<I>> &&
    requires(Op& op, I i, std::iter_value_t<I>& result, const std::iter_value_t<I>& zero) {
        { *i == zero } -> std::convertible_to<bool>;
        { std::invoke(op, result, *i) } -> std::convertible_to<std::iter_value_t<I>>;
    };

/// Left-folds nonidentity elements in input order, returning zero for empty/all-zero input.
///
/// Zero is a two-sided identity of op and equality detects it. Uses O(n) equality
/// tests and at most n-1 calls to op. Example: `reduce_nonzeros(values, std::plus<int>{})`.
template <std::input_iterator I, std::sentinel_for<I> S, class Op>
    requires nonzero_reducible<Op, I>
constexpr auto reduce_nonzeros(I first,
                               S last,
                               Op op,
                               std::iter_value_t<I> zero = identity_element<Op>{}())
    -> std::iter_value_t<I> {
    using T = std::iter_value_t<I>;
    first = stlab::find_not(std::move(first), last, zero);
    if (first == last) return zero;
    T result(*first);
    // Skip identities without invoking op on them.
    for (++first; first != last; ++first)
        if (!(*first == zero)) result = std::invoke(op, result, *first);
    return result;
}

/// Reduces a range without retaining a borrow; uses reduce_nonzeros' identity contract.
///
/// Example: `reduce_nonzeros(values, std::plus<>{}, 0)`.
template <std::ranges::input_range R, class Op>
    requires nonzero_reducible<Op, std::ranges::iterator_t<R>>
constexpr auto reduce_nonzeros(R&& range,
                               Op op,
                               std::ranges::range_value_t<R> zero = identity_element<Op>{}()) {
    return stlab::reduce_nonzeros(std::ranges::begin(range), std::ranges::end(range), std::move(op),
                                  std::move(zero));
}

/// Adds x to low-to-high binary-counter slots, returning an unstored carry or zero.
///
/// Zero is op's two-sided identity and marks empty slots. Occupied slots contain
/// earlier operands than x; each carry combines `op(slot, carry)` and clears slot.
/// Uses O(k) comparisons/operations for k slots.
/// Example: empty slots absorb x; a full counter returns the carry.
template <std::input_iterator I, std::sentinel_for<I> S, class Op>
    requires reduction_operation<Op, std::iter_value_t<I>> &&
             std::constructible_from<std::iter_value_t<I>, std::iter_reference_t<I>> &&
             requires(I i, std::iter_value_t<I>& value) {
                 { *i == value } -> std::convertible_to<bool>;
                 *i = value;
             }
constexpr auto add_to_counter(I first,
                              S last,
                              Op op,
                              std::iter_value_t<I> x,
                              std::iter_value_t<I> zero = identity_element<Op>{}())
    -> std::iter_value_t<I> {
    if (x == zero) return zero;
    // Carry older partial reductions into the incoming newer reduction.
    for (; first != last; ++first) {
        if (*first == zero) {
            *first = x;
            return zero;
        }
        if constexpr (std::invocable<Op&, std::iter_reference_t<I>, std::iter_value_t<I>&>) {
            x = std::invoke(op, *first, x);
        } else {
            std::iter_value_t<I> slot(*first);
            x = std::invoke(op, slot, x);
        }
        *first = zero;
    }
    return x;
}

/// Updates range's counter slots using the iterator overload's contract; no borrow escapes.
///
/// Example: `add_to_counter(slots, std::plus<int>{}, 3)`.
template <std::ranges::input_range R, class Op>
    requires reduction_operation<Op, std::ranges::range_value_t<R>> &&
             std::constructible_from<std::ranges::range_value_t<R>,
                                     std::ranges::range_reference_t<R>> &&
             requires(std::ranges::iterator_t<R> i, std::ranges::range_value_t<R>& value) {
                 { *i == value } -> std::convertible_to<bool>;
                 *i = value;
             }
constexpr auto add_to_counter(R&& range,
                              Op op,
                              std::ranges::range_value_t<R> x,
                              std::ranges::range_value_t<R> zero = identity_element<Op>{}()) {
    return stlab::add_to_counter(std::ranges::begin(range), std::ranges::end(range), std::move(op),
                                 std::move(x), std::move(zero));
}

/// Reduces nonidentity elements with binary-counter grouping, preserving operand order.
///
/// Op is associative; zero is its two-sided identity and marks empty slots.
/// Carries combine occupied older slots with newer operands; remaining slots combine
/// right-to-left. Identity inputs and identity-valued carries are omitted.
/// Uses O(n) comparisons/operations and O(log n) auxiliary values.
/// Example: seven inputs group as `op(op(op(a,b),op(c,d)),op(op(e,f),g))`.
template <std::input_iterator I, std::sentinel_for<I> S, class Op>
    requires reduction_operation<Op, std::iter_value_t<I>> &&
             std::constructible_from<std::iter_value_t<I>, std::iter_reference_t<I>>
auto reduce_balanced(I first, S last, Op op, std::iter_value_t<I> zero = identity_element<Op>{}())
    -> std::iter_value_t<I> {
    using T = std::iter_value_t<I>;
    std::vector<T> slots;
    // Each occupied slot holds the next power-of-two block of older operands.
    for (; first != last; ++first) {
        T carry = stlab::add_to_counter(slots.begin(), slots.end(), std::ref(op), T(*first), zero);
        if (carry != zero) slots.push_back(std::move(carry));
    }
    auto first_slot = stlab::find_not(slots.begin(), slots.end(), zero);
    if (first_slot == slots.end()) return zero;
    T result(*first_slot);
    // Combine older blocks on the left of the accumulated newer blocks.
    for (++first_slot; first_slot != slots.end(); ++first_slot) {
        if (*first_slot == zero) continue;
        if constexpr (std::invocable<Op&, decltype(*first_slot), T&>) {
            result = std::invoke(op, *first_slot, result);
        } else {
            T slot(*first_slot);
            result = std::invoke(op, slot, result);
        }
    }
    return result;
}

/// Reduces a range without retaining a borrow; uses reduce_balanced's algebra and grouping.
///
/// Example: `reduce_balanced(values, std::plus<int>{})`.
template <std::ranges::input_range R, class Op>
    requires reduction_operation<Op, std::ranges::range_value_t<R>> &&
             std::constructible_from<std::ranges::range_value_t<R>,
                                     std::ranges::range_reference_t<R>>
auto reduce_balanced(R&& range,
                     Op op,
                     std::ranges::range_value_t<R> zero = identity_element<Op>{}()) {
    return stlab::reduce_balanced(std::ranges::begin(range), std::ranges::end(range), std::move(op),
                                  std::move(zero));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
