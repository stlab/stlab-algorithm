/*
    Copyright 2013 Adobe
    Copyright 2026 Sean Parent
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/

#ifndef STLAB_ALGORITHM_SELECTION_ALGORITHMS_HPP
#define STLAB_ALGORITHM_SELECTION_ALGORITHMS_HPP

/*! @file selection_algorithms.hpp
 *  @brief Combine and apply boundary selections.
 */

#include <stlab/algorithm/config.hpp>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_selection_algorithms
 *  @{
 */

/// A forward boundary range with an explicitly observable initial state.
///
/// Boundary selections toggle state at each boundary, including the boundary itself.
///
/// Boundaries are strictly increasing under the supplied strict weak ordering.
/// Unless specified otherwise, operations use O(1) auxiliary storage and linear
/// time in the number of input boundaries. Initial state describes the interval
/// preceding every boundary, even when the first boundary is zero.
///
/// Shared example: boundaries {1, 3, 4}, initially false, select offsets 1, 2,
/// and all offsets >= 4. In a five-element range {a,b,c,d,e}, copying yields
/// {b,c,e}, partitioning yields {a,d,b,c,e}, and partitioning about offset 2
/// yields {a,b,c,e,d}.
template <class S>
concept selection_range = std::ranges::forward_range<S> && requires(S& s) {
    { s.start_selected() } -> std::convertible_to<bool>;
};

/// A standard signed or unsigned integer type, such as `int` or `std::size_t`.
template <class T>
concept selection_index =
    std::same_as<std::remove_cv_t<T>, signed char> ||
    std::same_as<std::remove_cv_t<T>, unsigned char> || std::same_as<std::remove_cv_t<T>, short> ||
    std::same_as<std::remove_cv_t<T>, unsigned short> || std::same_as<std::remove_cv_t<T>, int> ||
    std::same_as<std::remove_cv_t<T>, unsigned int> || std::same_as<std::remove_cv_t<T>, long> ||
    std::same_as<std::remove_cv_t<T>, unsigned long> ||
    std::same_as<std::remove_cv_t<T>, long long> ||
    std::same_as<std::remove_cv_t<T>, unsigned long long>;

/// A selection whose boundaries are selection indices into another range.
template <class S>
concept offset_selection = selection_range<S> && selection_index<std::ranges::range_value_t<S>>;

/// An owning selection constructible with an initial state and appendable boundaries.
template <class S>
concept selection_result =
    selection_range<S> && std::constructible_from<std::remove_cvref_t<S>, bool> &&
    requires(std::remove_cvref_t<S>& s, std::ranges::range_reference_t<S> boundary) {
        s.push_back(boundary);
    };

/// Appends transitions of pred(this_inside, other_inside) while the first state toggles.
///
/// The boundaries are strictly ordered and output does not overwrite unread input.
/// Takes O(B) predicate calls and increments for B boundaries. See the shared example.
template <std::input_iterator I, std::sentinel_for<I> S, class O, class P>
    requires std::indirectly_copyable<I, O> && std::predicate<P&, bool, bool>
O selection_operation_remainder(
    I first, S last, O output, bool this_inside, bool other_inside, P pred) {
    bool previous = std::invoke(pred, this_inside, other_inside);
    for (; first != last; ++first) {
        this_inside = !this_inside;
        const bool current = std::invoke(pred, this_inside, other_inside);
        if (previous != current) *output++ = *first;
        previous = current;
    }
    return output;
}

/// Appends the transitions of pred(left_state, right_state) and returns advanced output.
///
/// Inputs are strictly ordered by comp; output does not overwrite unread input.
/// Equivalent boundaries toggle simultaneously. pred's operand order and its local
/// state are preserved throughout. Takes O(B1+B2) calls/increments. See the shared example.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class P,
          class C>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
O selection_operation(I1 left,
                      S1 left_last,
                      I2 right,
                      S2 right_last,
                      O output,
                      bool left_inside,
                      bool right_inside,
                      P pred,
                      C comp) {
    bool previous = std::invoke(pred, left_inside, right_inside);
    while (left != left_last || right != right_last) {
        if (right == right_last || (left != left_last && std::invoke(comp, *left, *right))) {
            left_inside = !left_inside;
            const bool current = std::invoke(pred, left_inside, right_inside);
            if (previous != current) *output++ = *left;
            previous = current;
            ++left;
        } else if (left == left_last || std::invoke(comp, *right, *left)) {
            right_inside = !right_inside;
            const bool current = std::invoke(pred, left_inside, right_inside);
            if (previous != current) *output++ = *right;
            previous = current;
            ++right;
        } else {
            left_inside = !left_inside;
            right_inside = !right_inside;
            const bool current = std::invoke(pred, left_inside, right_inside);
            if (previous != current) *output++ = *left;
            previous = current;
            ++left;
            ++right;
        }
    }
    return output;
}

/// Appends union transitions; selection_operation's ordering, output, and cost contract applies.
/// Example: {1,3} union {2,4}, initially false, produces {1,4}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
O selection_union(I1 first1,
                  S1 last1,
                  I2 first2,
                  S2 last2,
                  O output,
                  C comp = {},
                  bool inside1 = false,
                  bool inside2 = false) {
    return stlab::selection_operation(std::move(first1), last1, std::move(first2), last2,
                                      std::move(output), inside1, inside2, std::logical_or<>{},
                                      std::move(comp));
}

/// Appends intersection transitions; selection_operation's ordering, output, and cost contract
/// applies. Example: {1,3} intersect {2,4}, initially false, produces {2,3}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
O selection_intersection(I1 first1,
                         S1 last1,
                         I2 first2,
                         S2 last2,
                         O output,
                         C comp = {},
                         bool inside1 = false,
                         bool inside2 = false) {
    return stlab::selection_operation(std::move(first1), last1, std::move(first2), last2,
                                      std::move(output), inside1, inside2, std::logical_and<>{},
                                      std::move(comp));
}

/// Appends left-minus-right transitions; selection_operation's ordering, output, and cost contract
/// applies. Example: {1,3} minus {2,4}, initially false, produces {1,2}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
O selection_difference(I1 first1,
                       S1 last1,
                       I2 first2,
                       S2 last2,
                       O output,
                       C comp = {},
                       bool inside1 = false,
                       bool inside2 = false) {
    return stlab::selection_intersection(std::move(first1), last1, std::move(first2), last2,
                                         std::move(output), std::move(comp), inside1, !inside2);
}

/// Appends exclusive-or transitions; selection_operation's ordering, output, and cost contract
/// applies. Example: {1,3} xor {2,4}, initially false, produces {1,2,3,4}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
O selection_symmetric_difference(I1 first1,
                                 S1 last1,
                                 I2 first2,
                                 S2 last2,
                                 O output,
                                 C comp = {},
                                 bool inside1 = false,
                                 bool inside2 = false) {
    return stlab::selection_operation(
        std::move(first1), last1, std::move(first2), last2, std::move(output), inside1, inside2,
        [](bool left, bool right) { return left != right; }, std::move(comp));
}

/// Returns whether every right-selected interval is left-selected, including initial/tail
/// intervals.
///
/// Inputs are strictly ordered by comp. Takes O(B1+B2) comparisons/increments,
/// without allocation. Example: initially false, {1,4} includes {2,3}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
bool selection_includes(I1 left,
                        S1 left_last,
                        I2 right,
                        S2 right_last,
                        C comp = {},
                        bool left_inside = false,
                        bool right_inside = false) {
    while (true) {
        if (right_inside && !left_inside) return false;
        if (left == left_last && right == right_last) return true;
        if (right == right_last || (left != left_last && std::invoke(comp, *left, *right))) {
            left_inside = !left_inside;
            ++left;
        } else if (left == left_last || std::invoke(comp, *right, *left)) {
            right_inside = !right_inside;
            ++right;
        } else {
            left_inside = !left_inside;
            right_inside = !right_inside;
            ++left;
            ++right;
        }
    }
}

/// Selection algorithm implementation.
namespace selection_detail {

/// An output iterator that appends values to a selection.
template <class S>
class append_iterator {
    S* _selection;

public:
    using difference_type = std::ptrdiff_t;

    /// Borrows the selection to receive appended values.
    explicit append_iterator(S& selection) : _selection(&selection) {}

    /// Appends a value to the selection.
    template <class T>
        requires(requires(S& s, T&& value) { s.push_back(std::forward<T>(value)); } ||
                 (std::constructible_from<std::ranges::range_value_t<S>, T &&> &&
                  requires(S& s, std::ranges::range_value_t<S>& value) { s.push_back(value); }))
    const append_iterator& operator=(T&& value) const {
        if constexpr (requires { _selection->push_back(std::forward<T>(value)); }) {
            _selection->push_back(std::forward<T>(value));
        } else {
            std::ranges::range_value_t<S> boundary(std::forward<T>(value));
            _selection->push_back(boundary);
        }
        return *this;
    }

    /// Returns an output position for the selection.
    const append_iterator& operator*() const { return *this; }
    /// Returns the output position unchanged.
    append_iterator& operator++() { return *this; }
    /// Returns the output position unchanged.
    append_iterator operator++(int) { return *this; }
};

/// Builds an independent left-type result of a Boolean operation in O(B1+B2) time/result storage.
/// Both ranges satisfy the shared ordering contract.
template <selection_result X, selection_range Y, class P, class C>
auto combine(X&& x, Y&& y, P pred, C comp) {
    std::remove_cvref_t<X> result(
        std::invoke(pred, bool(x.start_selected()), bool(y.start_selected())));
    stlab::selection_operation(std::ranges::begin(x), std::ranges::end(x), std::ranges::begin(y),
                               std::ranges::end(y), append_iterator(result), x.start_selected(),
                               y.start_selected(), std::move(pred), std::move(comp));
    return result;
}

/// Invokes proc(value, selected) in range order in O(N+B) time with constant auxiliary space.
/// Boundaries are strictly increasing offsets in [0,N], where N is the range length.
template <offset_selection S, std::ranges::input_range R, class P>
void visit(S&& selection, R&& range, P& proc) {
    auto boundary = std::ranges::begin(selection);
    const auto boundary_last = std::ranges::end(selection);
    bool inside = selection.start_selected();
    std::ranges::range_difference_t<R> index = 0;
    for (auto&& value : range) {
        if (boundary != boundary_last && std::cmp_equal(*boundary, index)) {
            inside = !inside;
            ++boundary;
        }
        std::invoke(proc, std::forward<decltype(value)>(value), inside);
        ++index;
    }
}

/// Stable-partitions a subrange with its first state and preferred front state.
///
/// The count boundaries are sorted offsets in [offset, offset+distance(first,last)].
/// Takes O(N log(B+2)+B log(B+2)) forward increments, O(N log(B+2)) moves,
/// and O(log(B+2)) stack space for N elements and B boundaries; allocates no storage.
template <std::forward_iterator S, std::forward_iterator I>
    requires selection_index<std::iter_value_t<S>> && std::permutable<I>
I partition(S boundaries,
            std::iter_difference_t<S> count,
            I first,
            I last,
            std::iter_difference_t<I> offset,
            bool inside,
            bool front_selected) {
    if (count == 0) return inside == front_selected ? last : first;
    const auto half = count / 2;
    const auto middle_boundary = std::next(boundaries, half);
    const auto middle_offset = static_cast<std::iter_difference_t<I>>(*middle_boundary);
    const auto middle = std::next(first, middle_offset - offset);
    const auto left = selection_detail::partition(boundaries, half, first, middle, offset, inside,
                                                  front_selected);
    const auto right =
        selection_detail::partition(std::next(middle_boundary), count - half - 1, middle, last,
                                    middle_offset, inside != ((half + 1) % 2 != 0), front_selected);
    return std::ranges::rotate(left, middle, right).begin();
}

} // namespace selection_detail

/// Returns an independent left-type union with the union's initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
auto selection_union(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(x, y, std::logical_or<>{}, std::move(comp));
}

/// Returns an independent left-type intersection with the intersection's initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
auto selection_intersection(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(x, y, std::logical_and<>{}, std::move(comp));
}

/// Returns an independent left-minus-right selection, initially left && !right.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
auto selection_difference(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(
        x, y, [](bool left, bool right) { return left && !right; }, std::move(comp));
}

/// Returns an independent left-type exclusive-or with its exclusive-or initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
auto selection_symmetric_difference(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(
        x, y, [](bool left, bool right) { return left != right; }, std::move(comp));
}

/// Returns whether x contains every selected interval of y, including initial/tail intervals.
/// Shared ordering/example applies; O(B1+B2) time and constant auxiliary space.
template <selection_range X, selection_range Y, class C = std::less<>>
bool selection_includes(X&& x, Y&& y, C comp = {}) {
    return stlab::selection_includes(std::ranges::begin(x), std::ranges::end(x),
                                     std::ranges::begin(y), std::ranges::end(y), std::move(comp),
                                     x.start_selected(), y.start_selected());
}

/// Returns the number of selected elements; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N+B) time, or O(B) for a sized
/// input range, where N is the input length and B is the number of boundaries.
template <offset_selection S, std::ranges::input_range R>
auto selection_size(S&& selection, R&& range) -> std::ranges::range_difference_t<R> {
    std::ranges::range_difference_t<R> result = 0;
    if constexpr (std::ranges::sized_range<R>) {
        using difference_type = std::ranges::range_difference_t<R>;
        difference_type previous = 0;
        bool inside = selection.start_selected();
        for (auto&& boundary : selection) {
            auto position = static_cast<difference_type>(boundary);
            if (inside) result += position - previous;
            previous = position;
            inside = !inside;
        }
        if (inside) result += static_cast<difference_type>(std::ranges::size(range)) - previous;
    } else {
        auto count = [&](auto&&, bool inside) { result += inside; };
        selection_detail::visit(selection, range, count);
    }
    return result;
}

/// Returns the selected state at index, with a boundary toggling at index itself.
/// Shared ordering/example applies; O(B) increments, O(log(B+1)) comparisons for sized ranges.
template <selection_range S, class Index, class C = std::less<>>
    requires std::strict_weak_order<C&, Index, std::ranges::range_reference_t<S>>
bool is_selected(S&& selection, const Index& index, C comp = {}) {
    auto first = std::ranges::begin(selection);
    auto count = std::ranges::distance(selection);
    bool inside = selection.start_selected();
    while (count != 0) {
        auto half = count / 2;
        auto middle = std::ranges::next(first, half);
        if (!std::invoke(comp, index, *middle)) {
            first = ++middle;
            count -= half + 1;
            if ((half + 1) % 2 != 0) inside = !inside;
        } else {
            count = half;
        }
    }
    return inside;
}

/// Copies selected elements in range order and returns advanced output; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]; output does not overwrite unread input.
/// Takes O(N+B) time and O(K) assignments for K selected elements.
template <offset_selection S, std::ranges::input_range R, class O>
    requires std::indirectly_copyable<std::ranges::iterator_t<R>, O>
O selection_copy(S&& selection, R&& range, O output) {
    auto copy = [&](auto&& value, bool inside) {
        if (inside) *output++ = std::forward<decltype(value)>(value);
    };
    selection_detail::visit(selection, range, copy);
    return output;
}

/// Copies unselected/selected subsequences to separate outputs and returns both advanced outputs.
///
/// Boundaries are strictly increasing offsets in [0,N]; output ranges do not overlap
/// each other or unread input. Takes O(N+B) time and N assignments. See the shared example.
template <offset_selection S, std::ranges::input_range R, class O1, class O2>
    requires std::indirectly_copyable<std::ranges::iterator_t<R>, O1> &&
             std::indirectly_copyable<std::ranges::iterator_t<R>, O2>
std::pair<O1, O2> selection_partition_copy(S&& selection,
                                           R&& range,
                                           O1 false_output,
                                           O2 true_output) {
    auto copy = [&](auto&& value, bool inside) {
        if (inside)
            *true_output++ = std::forward<decltype(value)>(value);
        else
            *false_output++ = std::forward<decltype(value)>(value);
    };
    selection_detail::visit(selection, range, copy);
    return {std::move(false_output), std::move(true_output)};
}

/// Applies proc to selected elements in order and returns its resulting state.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N+B) time plus K calls
/// for K selected elements, without copying proc during traversal. See the shared example.
template <offset_selection S, std::ranges::input_range R, class P>
    requires std::invocable<P&, std::ranges::range_reference_t<R>>
P selection_foreach(S&& selection, R&& range, P proc) {
    auto apply = [&](auto&& value, bool inside) {
        if (inside) std::invoke(proc, std::forward<decltype(value)>(value));
    };
    selection_detail::visit(selection, range, apply);
    return proc;
}

/// Returns the first boundary not less than position and the number preceding it.
/// The returned iterator borrows the selection's boundary storage.
/// Shared ordering/example applies; O(B) time, or O(log(B+1)) comparisons/increments
/// for sized random-access ranges.
template <selection_range S, class Position, class C = std::less<>>
    requires std::ranges::borrowed_range<S> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<S>, Position>
auto selection_find_boundary(S&& selection, const Position& position, C comp = {}) {
    auto first = std::ranges::begin(selection);
    if constexpr (std::ranges::random_access_range<S> && std::ranges::sized_range<S>) {
        auto bound = std::ranges::lower_bound(selection, position, std::move(comp));
        return std::pair(bound, bound - first);
    } else {
        std::ranges::range_difference_t<S> count = 0;
        const auto last = std::ranges::end(selection);
        for (; first != last && std::invoke(comp, *first, position); ++first)
            ++count;
        return std::pair(first, count);
    }
}

/// Stable-partitions [range_first,range_last) unselected-first and returns the split.
///
/// Boundaries are strictly increasing offsets relative to first and lie in this subrange.
/// prior_boundary_count's parity is the selected state before its first boundary.
/// Takes O(N log(B+2)+B log(B+2)) forward increments, O(N log(B+2)) moves,
/// O(log(B+2)) stack space, and no dynamic storage. See the shared example.
template <std::forward_iterator S, std::sentinel_for<S> Sentinel, std::forward_iterator I>
    requires selection_index<std::iter_value_t<S>> && std::permutable<I>
I selection_stable_partition(S selection_first,
                             Sentinel selection_last,
                             I first,
                             I range_first,
                             I range_last,
                             std::size_t prior_boundary_count = 0) {
    return selection_detail::partition(
        selection_first, std::ranges::distance(selection_first, selection_last), range_first,
        range_last, std::distance(first, range_first), prior_boundary_count % 2 != 0, false);
}

/// Stable-partitions unselected-first and returns the split; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N log(B+2)) moves,
/// O((N+B) log(B+2)) increments and O(log(B+2)) stack space, with no dynamic storage.
template <offset_selection S, std::ranges::forward_range R>
    requires std::permutable<std::ranges::iterator_t<R>> && std::ranges::borrowed_range<R>
auto selection_stable_partition(S&& selection, R&& range) -> std::ranges::iterator_t<R> {
    auto first = std::ranges::begin(range);
    auto last = std::ranges::next(first, std::ranges::end(range));
    return selection_detail::partition(
        std::ranges::begin(selection), std::ranges::distance(selection), first, last,
        std::ranges::range_difference_t<R>{0}, bool(selection.start_selected()), false);
}

/// Moves selected elements into one stable interval adjoining the original pivot.
///
/// Unselected elements originally before/after pivot remain before/after that interval.
/// Returns its [first,last) iterators. Boundaries are strictly increasing offsets in
/// [0,N], and pivot is in [0,N]. prior_boundary_count supplies additional toggles before
/// the selection's initial state (normally zero). Takes O(N log(B+2)) moves,
/// O((N+B) log(B+2)) increments and O(log(B+2)) stack space without dynamic storage.
/// See the shared example.
template <offset_selection S, std::ranges::forward_range R>
    requires std::permutable<std::ranges::iterator_t<R>> && std::ranges::borrowed_range<R>
auto selection_stable_partition_about(S&& selection,
                                      R&& range,
                                      std::size_t pivot,
                                      std::size_t prior_boundary_count = 0)
    -> std::pair<std::ranges::iterator_t<R>, std::ranges::iterator_t<R>> {
    auto [split, count] = stlab::selection_find_boundary(selection, pivot);
    auto first = std::ranges::begin(range);
    auto middle = std::ranges::next(first, static_cast<std::ranges::range_difference_t<R>>(pivot));
    auto last = std::ranges::next(middle, std::ranges::end(range));
    const bool inside = bool(selection.start_selected()) != (prior_boundary_count % 2 != 0);
    auto left = selection_detail::partition(std::ranges::begin(selection), count, first, middle,
                                            std::ranges::range_difference_t<R>{0}, inside, false);
    auto right = selection_detail::partition(
        split, std::ranges::distance(split, std::ranges::end(selection)), middle, last,
        static_cast<std::ranges::range_difference_t<R>>(pivot), inside != (count % 2 != 0), true);
    return {left, right};
}

/// Returns the end of the consecutive run starting at n and the first missing value.
/// Input is strictly increasing and incrementing its values does not overflow.
/// Takes O(K) increments for a K-element run. Example: {1,2,4}, n=1 yields {at 4,3}.
template <std::input_iterator I, std::sentinel_for<I> S, selection_index N>
    requires selection_index<std::iter_value_t<I>> &&
             std::equality_comparable_with<std::iter_value_t<I>, N>
std::pair<I, N> find_sequence_end(I first, S last, N n) {
    for (; first != last && *first == n; ++first)
        ++n;
    return {std::move(first), n};
}

/// Appends initially-unselected boundaries for sorted distinct nonnegative indices.
/// Each index's successor is representable; output does not overwrite unread input.
/// Takes O(N) time and returns advanced output. Example: {1,2,4} produces {1,3,4,5}.
template <std::input_iterator I, std::sentinel_for<I> S, class O>
    requires selection_index<std::iter_value_t<I>> && std::indirectly_copyable<I, O>
O index_set_to_selection(I first, S last, O output) {
    while (first != last) {
        std::iter_value_t<I> n(*first);
        *output++ = n;
        ++first;
        auto run = stlab::find_sequence_end(std::move(first), last, ++n);
        first = std::move(run.first);
        *output++ = run.second;
    }
    return output;
}

/// Returns an independent, initially-unselected selection for an index set.
/// index_set_to_selection's preconditions/example apply; O(N) time and result storage.
template <class Selection, std::ranges::input_range R>
    requires selection_result<Selection> && selection_index<std::ranges::range_value_t<R>>
Selection index_set_to_selection(R&& indices) {
    Selection result(false);
    stlab::index_set_to_selection(std::ranges::begin(indices), std::ranges::end(indices),
                                  selection_detail::append_iterator(result));
    return result;
}

/// Appends selected indices in [0,max_index) and returns advanced output.
/// Boundaries are strictly increasing nonnegative offsets; output does not overwrite them.
/// Takes O(B+K) time for B visited boundaries and K emitted indices, using constant
/// auxiliary space. Example: {1,3}, initially false, max_index=4 yields {1,2}.
template <offset_selection S, selection_index N, class O>
    requires std::weakly_incrementable<O> && std::indirectly_writable<O, N>
O selection_to_index_set(S&& selection, N max_index, O output) {
    auto boundary = std::ranges::begin(selection);
    const auto last = std::ranges::end(selection);
    bool inside = selection.start_selected();
    N index = 0;
    while (boundary != last) {
        const auto next_boundary = *boundary;
        if (!std::cmp_less(next_boundary, max_index)) break;
        const auto stop = static_cast<N>(next_boundary);
        if (inside)
            for (; index < stop; ++index)
                *output++ = index;
        else
            index = stop;
        inside = !inside;
        ++boundary;
    }
    if (inside)
        for (; index < max_index; ++index)
            *output++ = index;
    return output;
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

#endif
