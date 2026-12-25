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

// Selection operations intentionally pair same-typed operand states and interval bounds.
// NOLINTBEGIN(bugprone-easily-swappable-parameters)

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
/// Ordinary boundary ranges use an explicit selection_state, defaulting to unselected.
/// When start_selected() is provided, that observed state takes precedence.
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

/// Membership before the first boundary, or after a processed boundary.
/// Example: selected with no boundaries represents the universal selection.
enum class selection_state : bool {
    unselected, ///< The region is not selected.
    selected    ///< The region is selected.
};

/// Advanced output and operand/result states of a selection combination.
/// The states can initialize a subsequent combination of boundary-stream suffixes.
template <class O>
struct selection_combine_result {
    O out;                         ///< Advanced transition output.
    selection_state left_state;    ///< Final left membership.
    selection_state right_state;   ///< Final right membership.
    selection_state initial_state; ///< Initial result membership.
    selection_state final_state;   ///< Final result membership.
};

namespace selection_detail {

/// A forward range of integer offsets, with or without an associated initial state.
template <class R>
concept offset_boundaries =
    std::ranges::forward_range<R> && selection_index<std::ranges::range_value_t<R>>;

/// Converts Boolean membership to an explicit selection state.
constexpr auto state(bool selected) -> selection_state {
    return selected ? selection_state::selected : selection_state::unselected;
}

/// Observes a range's initial membership, or uses the state of a plain boundary range.
template <class R>
auto initial_state(R& range, selection_state fallback) -> selection_state {
    if constexpr (requires {
                      { range.start_selected() } -> std::convertible_to<bool>;
                  })
        return state(bool(range.start_selected()));
    else
        return fallback;
}

/// Visits merged transitions until visit returns false, updating both memberships.
///
/// Boundaries are strictly ordered by comp. Equivalent boundaries toggle together.
/// Takes O(B1+B2) comparisons/increments and visits, with constant auxiliary space.
template <class I1, class S1, class I2, class S2, class C, class F>
auto sweep(I1& left,
           S1 left_last,
           I2& right,
           S2 right_last,
           bool& left_inside,
           bool& right_inside,
           C& comp,
           F& visit) -> bool {
    while (left != left_last || right != right_last) {
        if (right == right_last || (left != left_last && std::invoke(comp, *left, *right))) {
            left_inside = !left_inside;
            if (!std::invoke(visit, *left)) return false;
            ++left;
        } else if (left == left_last || std::invoke(comp, *right, *left)) {
            right_inside = !right_inside;
            if (!std::invoke(visit, *right)) return false;
            ++right;
        } else {
            left_inside = !left_inside;
            right_inside = !right_inside;
            if (!std::invoke(visit, *left)) return false;
            ++left;
            ++right;
        }
    }
    return true;
}

/// Tests all or any merged regions, including the initial and final regions.
/// Takes O(B1+B2) comparisons/increments and predicate calls, stopping on a decisive region.
template <class I1, class S1, class I2, class S2, class P, class C>
auto test(I1 left,
          S1 left_last,
          I2 right,
          S2 right_last,
          P& pred,
          C& comp,
          selection_state left_state,
          selection_state right_state,
          bool all) -> bool {
    bool a = left_state == selection_state::selected;
    bool b = right_state == selection_state::selected;
    if (bool(std::invoke(pred, a, b)) != all) return !all;
    auto visit = [&](auto&&) -> auto { return bool(std::invoke(pred, a, b)) == all; };
    return selection_detail::sweep(left, left_last, right, right_last, a, b, comp, visit) ? all :
                                                                                            !all;
}

} // namespace selection_detail

/// Appends transitions of pred(left_membership, right_membership) and returns their states.
///
/// Inputs are strictly ordered by comp; output does not overwrite unread input.
/// Ordering-equivalent boundaries toggle simultaneously, without requiring equality
/// or coordinate arithmetic. Preserves predicate operand order.
/// Takes O(B1+B2) comparisons, predicate calls, and increments, and constant auxiliary space.
/// Coordinate comparison/copy costs are additional. See the shared example.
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
auto selection_combine(I1 left,
                       S1 left_last,
                       I2 right,
                       S2 right_last,
                       O output,
                       selection_state left_state,
                       selection_state right_state,
                       P pred,
                       C comp) -> selection_combine_result<O> {
    bool left_inside = left_state == selection_state::selected;
    bool right_inside = right_state == selection_state::selected;
    const bool initial = std::invoke(pred, left_inside, right_inside);
    bool previous = initial;
    auto visit = [&](auto&& boundary) -> auto {
        const bool current = std::invoke(pred, left_inside, right_inside);
        if (previous != current) {
            *output = std::forward<decltype(boundary)>(boundary);
            ++output;
        }
        previous = current;
        return true;
    };
    selection_detail::sweep(left, left_last, right, right_last, left_inside, right_inside, comp,
                            visit);
    return {std::move(output), selection_detail::state(left_inside),
            selection_detail::state(right_inside), selection_detail::state(initial),
            selection_detail::state(previous)};
}

/// Combines boundary ranges; observes start_selected() when provided.
/// Otherwise the explicit states apply. Iterator combination's contract and example apply.
template <std::ranges::input_range R1,
          std::ranges::input_range R2,
          class O,
          class P,
          class C = std::less<>>
    requires std::indirectly_copyable<std::ranges::iterator_t<R1>, O> &&
             std::indirectly_copyable<std::ranges::iterator_t<R2>, O> &&
             std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<R1>,
                                    std::ranges::range_reference_t<R2>>
auto selection_combine(R1&& left,
                       R2&& right,
                       O output,
                       P pred,
                       C comp = {},
                       selection_state left_state = selection_state::unselected,
                       selection_state right_state = selection_state::unselected)
    -> selection_combine_result<O> {
    return stlab::selection_combine(
        std::ranges::begin(left), std::ranges::end(left), std::ranges::begin(right),
        std::ranges::end(right), std::move(output),
        selection_detail::initial_state(left, left_state),
        selection_detail::initial_state(right, right_state), std::move(pred), std::move(comp));
}

/// Appends union transitions; selection_combine's ordering, output, and cost contract applies.
/// Example: {1,3} union {2,4}, initially false, produces {1,4}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_union(I1 first1,
                     S1 last1,
                     I2 first2,
                     S2 last2,
                     O output,
                     C comp = {},
                     selection_state inside1 = selection_state::unselected,
                     selection_state inside2 = selection_state::unselected) -> O {
    return stlab::selection_combine(std::move(first1), last1, std::move(first2), last2,
                                    std::move(output), inside1, inside2, std::logical_or<>{},
                                    std::move(comp))
        .out;
}

/// Appends intersection transitions; selection_combine's ordering, output, and cost contract
/// applies. Example: {1,3} intersect {2,4}, initially false, produces {2,3}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_intersection(I1 first1,
                            S1 last1,
                            I2 first2,
                            S2 last2,
                            O output,
                            C comp = {},
                            selection_state inside1 = selection_state::unselected,
                            selection_state inside2 = selection_state::unselected) -> O {
    return stlab::selection_combine(std::move(first1), last1, std::move(first2), last2,
                                    std::move(output), inside1, inside2, std::logical_and<>{},
                                    std::move(comp))
        .out;
}

/// Appends left-minus-right transitions; selection_combine's ordering, output, and cost contract
/// applies. Example: {1,3} minus {2,4}, initially false, produces {1,2}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_difference(I1 first1,
                          S1 last1,
                          I2 first2,
                          S2 last2,
                          O output,
                          C comp = {},
                          selection_state inside1 = selection_state::unselected,
                          selection_state inside2 = selection_state::unselected) -> O {
    return stlab::selection_combine(
               std::move(first1), last1, std::move(first2), last2, std::move(output), inside1,
               inside2, [](bool a, bool b) -> auto { return a && !b; }, std::move(comp))
        .out;
}

/// Appends exclusive-or transitions; selection_combine's ordering, output, and cost contract
/// applies. Example: {1,3} xor {2,4}, initially false, produces {1,2,3,4}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class O,
          class C = std::less<>>
    requires std::indirectly_copyable<I1, O> && std::indirectly_copyable<I2, O> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_symmetric_difference(I1 first1,
                                    S1 last1,
                                    I2 first2,
                                    S2 last2,
                                    O output,
                                    C comp = {},
                                    selection_state inside1 = selection_state::unselected,
                                    selection_state inside2 = selection_state::unselected) -> O {
    return stlab::selection_combine(
               std::move(first1), last1, std::move(first2), last2, std::move(output), inside1,
               inside2, [](bool left, bool right) -> auto { return left != right; },
               std::move(comp))
        .out;
}

/// Returns whether pred is true in every joint constant-state region.
///
/// Includes the initial and final regions and stops at the first false result.
/// selection_combine's ordering and complexity contract applies, without output assignments.
/// Example: implication tests whether the left selection includes the right.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class P,
          class C = std::less<>>
    requires std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_all_of(I1 left,
                      S1 left_last,
                      I2 right,
                      S2 right_last,
                      P pred,
                      C comp = {},
                      selection_state left_state = selection_state::unselected,
                      selection_state right_state = selection_state::unselected) -> bool {
    return selection_detail::test(std::move(left), left_last, std::move(right), right_last, pred,
                                  comp, left_state, right_state, true);
}

/// Returns whether pred is true in any joint region, stopping at its first true result.
/// selection_all_of's ordering, regions, complexity, and example apply.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class P,
          class C = std::less<>>
    requires std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_any_of(I1 left,
                      S1 left_last,
                      I2 right,
                      S2 right_last,
                      P pred,
                      C comp = {},
                      selection_state left_state = selection_state::unselected,
                      selection_state right_state = selection_state::unselected) -> bool {
    return selection_detail::test(std::move(left), left_last, std::move(right), right_last, pred,
                                  comp, left_state, right_state, false);
}

/// Tests all joint regions of boundary ranges, observing their initial states when provided.
/// selection_all_of's iterator contract and example apply.
template <std::ranges::input_range R1, std::ranges::input_range R2, class P, class C = std::less<>>
    requires std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<R1>,
                                    std::ranges::range_reference_t<R2>>
auto selection_all_of(R1&& left,
                      R2&& right,
                      P pred,
                      C comp = {},
                      selection_state left_state = selection_state::unselected,
                      selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_all_of(std::ranges::begin(left), std::ranges::end(left),
                                   std::ranges::begin(right), std::ranges::end(right),
                                   std::move(pred), std::move(comp),
                                   selection_detail::initial_state(left, left_state),
                                   selection_detail::initial_state(right, right_state));
}

/// Tests any joint region of boundary ranges; the iterator contract and example apply.
template <std::ranges::input_range R1, std::ranges::input_range R2, class P, class C = std::less<>>
    requires std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<R1>,
                                    std::ranges::range_reference_t<R2>>
auto selection_any_of(R1&& left,
                      R2&& right,
                      P pred,
                      C comp = {},
                      selection_state left_state = selection_state::unselected,
                      selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_any_of(std::ranges::begin(left), std::ranges::end(left),
                                   std::ranges::begin(right), std::ranges::end(right),
                                   std::move(pred), std::move(comp),
                                   selection_detail::initial_state(left, left_state),
                                   selection_detail::initial_state(right, right_state));
}

/// Returns whether every right-selected region is left-selected.
/// selection_all_of's ordering and complexity apply. Example: {1,4} includes {2,3}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_includes(I1 left,
                        S1 left_last,
                        I2 right,
                        S2 right_last,
                        C comp = {},
                        selection_state left_state = selection_state::unselected,
                        selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_all_of(
        std::move(left), left_last, std::move(right), right_last,
        [](bool a, bool b) -> auto { return a || !b; }, std::move(comp), left_state, right_state);
}

/// Returns whether any region is selected by both operands.
/// selection_any_of's ordering and complexity apply. Example: {1,3} intersects {2,4}.
template <std::input_iterator I1,
          std::sentinel_for<I1> S1,
          std::input_iterator I2,
          std::sentinel_for<I2> S2,
          class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I1>, std::iter_reference_t<I2>>
auto selection_intersects(I1 left,
                          S1 left_last,
                          I2 right,
                          S2 right_last,
                          C comp = {},
                          selection_state left_state = selection_state::unselected,
                          selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_any_of(std::move(left), left_last, std::move(right), right_last,
                                   std::logical_and<>{}, std::move(comp), left_state, right_state);
}

/// Tests intersection of boundary ranges; the iterator contract and example apply.
template <std::ranges::input_range R1, std::ranges::input_range R2, class C = std::less<>>
    requires std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<R1>,
                                    std::ranges::range_reference_t<R2>>
auto selection_intersects(R1&& left,
                          R2&& right,
                          C comp = {},
                          selection_state left_state = selection_state::unselected,
                          selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_any_of(left, right, std::logical_and<>{}, std::move(comp), left_state,
                                   right_state);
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
    auto operator=(T&& value) const -> const append_iterator& {
        if constexpr (requires { _selection->push_back(std::forward<T>(value)); }) {
            _selection->push_back(std::forward<T>(value));
        } else {
            std::ranges::range_value_t<S> boundary(std::forward<T>(value));
            _selection->push_back(boundary);
        }
        return *this;
    }

    /// Returns an output position for the selection.
    auto operator*() const -> const append_iterator& { return *this; }
    /// Returns the output position unchanged.
    auto operator++() -> append_iterator& { return *this; }
    /// Returns the output position unchanged.
    auto operator++(int) -> append_iterator { return *this; }
};

/// Builds an independent left-type result of a Boolean operation in O(B1+B2) time/result storage.
/// Both ranges satisfy the shared ordering contract.
template <selection_result X, selection_range Y, class P, class C>
auto combine(X&& x, Y&& y, P pred, C comp) {
    std::remove_cvref_t<X> result(
        std::invoke(pred, bool(x.start_selected()), bool(y.start_selected())));
    stlab::selection_combine(
        std::ranges::begin(x), std::ranges::end(x), std::ranges::begin(y), std::ranges::end(y),
        append_iterator(result), selection_detail::state(bool(x.start_selected())),
        selection_detail::state(bool(y.start_selected())), std::move(pred), std::move(comp));
    return result;
}

/// Invokes proc(value, selected) in range order in O(N+B) time with constant auxiliary space.
/// Boundaries are strictly increasing offsets in [0,N], where N is the range length.
template <selection_detail::offset_boundaries S, std::ranges::input_range R, class P>
void visit(S&& selection,
           R&& range,
           P& proc,
           selection_state initial = selection_state::unselected) {
    auto boundary = std::ranges::begin(selection);
    const auto boundary_last = std::ranges::end(selection);
    bool inside = selection_detail::initial_state(selection, initial) == selection_state::selected;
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
auto partition(S boundaries,
               std::iter_difference_t<S> count,
               I first,
               I last,
               std::iter_difference_t<I> offset,
               bool inside,
               bool front_selected) -> I {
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

/// Returns an independent left-type result of a Boolean combination.
/// The shared ordering/example applies; O(B1+B2) operations and result storage.
template <selection_result X, selection_range Y, class P, class C = std::less<>>
    requires std::predicate<P&, bool, bool> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<X>,
                                    std::ranges::range_reference_t<Y>>
auto selection_combine(X&& x, Y&& y, P pred, C comp = {}) {
    return selection_detail::combine(x, y, std::move(pred), std::move(comp));
}

/// Returns an independent left-type union with the union's initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
    requires std::
        strict_weak_order<C&, std::ranges::range_reference_t<X>, std::ranges::range_reference_t<Y>>
    auto selection_union(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(x, y, std::logical_or<>{}, std::move(comp));
}

/// Returns an independent left-type intersection with the intersection's initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
    requires std::
        strict_weak_order<C&, std::ranges::range_reference_t<X>, std::ranges::range_reference_t<Y>>
    auto selection_intersection(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(x, y, std::logical_and<>{}, std::move(comp));
}

/// Returns an independent left-minus-right selection, initially left && !right.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
    requires std::
        strict_weak_order<C&, std::ranges::range_reference_t<X>, std::ranges::range_reference_t<Y>>
    auto selection_difference(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(
        x, y, [](bool left, bool right) -> auto { return left && !right; }, std::move(comp));
}

/// Returns an independent left-type exclusive-or with its exclusive-or initial state.
/// Shared ordering/example applies; O(B1+B2) time and result storage.
template <selection_result X, selection_range Y, class C = std::less<>>
    requires std::
        strict_weak_order<C&, std::ranges::range_reference_t<X>, std::ranges::range_reference_t<Y>>
    auto selection_symmetric_difference(X&& x, Y&& y, C comp = {}) {
    return selection_detail::combine(
        x, y, [](bool left, bool right) -> auto { return left != right; }, std::move(comp));
}

/// Returns whether x contains every selected interval of y, including initial/tail intervals.
/// Shared ordering/example applies; O(B1+B2) time and constant auxiliary space.
template <std::ranges::input_range X, std::ranges::input_range Y, class C = std::less<>>
    requires std::
        strict_weak_order<C&, std::ranges::range_reference_t<X>, std::ranges::range_reference_t<Y>>
    auto selection_includes(X&& x,
                            Y&& y,
                            C comp = {},
                            selection_state left_state = selection_state::unselected,
                            selection_state right_state = selection_state::unselected) -> bool {
    return stlab::selection_includes(std::ranges::begin(x), std::ranges::end(x),
                                     std::ranges::begin(y), std::ranges::end(y), std::move(comp),
                                     selection_detail::initial_state(x, left_state),
                                     selection_detail::initial_state(y, right_state));
}

/// Appends a union of boundary ranges; the iterator union contract and example apply.
template <std::ranges::input_range X, std::ranges::input_range Y, class O, class C = std::less<>>
    requires std::indirectly_copyable<std::ranges::iterator_t<X>, O> &&
             std::indirectly_copyable<std::ranges::iterator_t<Y>, O> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<X>,
                                    std::ranges::range_reference_t<Y>>
auto selection_union(X&& x,
                     Y&& y,
                     O output,
                     C comp = {},
                     selection_state left_state = selection_state::unselected,
                     selection_state right_state = selection_state::unselected) -> O {
    return stlab::selection_combine(x, y, std::move(output), std::logical_or<>{}, std::move(comp),
                                    left_state, right_state)
        .out;
}

/// Appends an intersection of boundary ranges; the iterator contract and example apply.
template <std::ranges::input_range X, std::ranges::input_range Y, class O, class C = std::less<>>
    requires std::indirectly_copyable<std::ranges::iterator_t<X>, O> &&
             std::indirectly_copyable<std::ranges::iterator_t<Y>, O> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<X>,
                                    std::ranges::range_reference_t<Y>>
auto selection_intersection(X&& x,
                            Y&& y,
                            O output,
                            C comp = {},
                            selection_state left_state = selection_state::unselected,
                            selection_state right_state = selection_state::unselected) -> O {
    return stlab::selection_combine(x, y, std::move(output), std::logical_and<>{}, std::move(comp),
                                    left_state, right_state)
        .out;
}

/// Appends a difference of boundary ranges; the iterator contract and example apply.
template <std::ranges::input_range X, std::ranges::input_range Y, class O, class C = std::less<>>
    requires std::indirectly_copyable<std::ranges::iterator_t<X>, O> &&
             std::indirectly_copyable<std::ranges::iterator_t<Y>, O> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<X>,
                                    std::ranges::range_reference_t<Y>>
auto selection_difference(X&& x,
                          Y&& y,
                          O output,
                          C comp = {},
                          selection_state left_state = selection_state::unselected,
                          selection_state right_state = selection_state::unselected) -> O {
    return stlab::selection_combine(
               x, y, std::move(output), [](bool a, bool b) -> auto { return a && !b; },
               std::move(comp), left_state, right_state)
        .out;
}

/// Appends an exclusive-or of boundary ranges; the iterator contract and example apply.
template <std::ranges::input_range X, std::ranges::input_range Y, class O, class C = std::less<>>
    requires std::indirectly_copyable<std::ranges::iterator_t<X>, O> &&
             std::indirectly_copyable<std::ranges::iterator_t<Y>, O> &&
             std::strict_weak_order<C&,
                                    std::ranges::range_reference_t<X>,
                                    std::ranges::range_reference_t<Y>>
auto selection_symmetric_difference(X&& x,
                                    Y&& y,
                                    O output,
                                    C comp = {},
                                    selection_state left_state = selection_state::unselected,
                                    selection_state right_state = selection_state::unselected)
    -> O {
    return stlab::selection_combine(x, y, std::move(output), std::not_equal_to<>{}, std::move(comp),
                                    left_state, right_state)
        .out;
}

/// Returns the number of selected elements; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N+B) time, or O(B) for a sized
/// input range, where N is the input length and B is the number of boundaries.
template <selection_detail::offset_boundaries S, std::ranges::input_range R>
auto selection_size(S&& selection, R&& range, selection_state initial = selection_state::unselected)
    -> std::ranges::range_difference_t<R> {
    std::ranges::range_difference_t<R> result = 0;
    if constexpr (std::ranges::sized_range<R>) {
        using difference_type = std::ranges::range_difference_t<R>;
        difference_type previous = 0;
        bool inside =
            selection_detail::initial_state(selection, initial) == selection_state::selected;
        for (auto&& boundary : selection) {
            auto position = static_cast<difference_type>(boundary);
            if (inside) result += position - previous;
            previous = position;
            inside = !inside;
        }
        if (inside) result += static_cast<difference_type>(std::ranges::size(range)) - previous;
    } else {
        auto count = [&](auto&&, bool inside) -> auto { result += inside; };
        selection_detail::visit(selection, range, count, initial);
    }
    return result;
}

namespace selection_detail {

/// Finds a lower/upper boundary and its index, observing the last skipped key.
///
/// Takes O(log(B+1)) comparisons and O(B) forward increments, or O(log(B+1))
/// increments for random-access iterators with a sized sentinel.
template <bool Upper, std::forward_iterator I, std::sentinel_for<I> S, class T, class C, class F>
auto bound(I first, S last, const T& point, C& comp, F skipped) {
    auto count = std::ranges::distance(first, last);
    std::iter_difference_t<I> index = 0;
    while (count != 0) {
        const auto half = count / 2;
        auto middle = std::ranges::next(first, half);
        const bool precedes = [&]() -> auto {
            if constexpr (Upper)
                return !std::invoke(comp, point, *middle);
            else
                return bool(std::invoke(comp, *middle, point));
        }();
        if (precedes) {
            std::invoke(skipped, *middle);
            first = ++middle;
            count -= half + 1;
            index += half + 1;
        } else {
            count = half;
        }
    }
    return std::pair(std::move(first), index);
}

} // namespace selection_detail

/// Borrows the first boundary not less than point, and returns its preceding boundary count.
///
/// Boundaries are strictly ordered by comp. Takes O(log(B+1)) comparisons and O(B)
/// forward increments, or O(log(B+1)) increments with sized random-access input.
/// Example: {1,3,4} at 3 returns the boundary 3 and count 1.
template <std::forward_iterator I, std::sentinel_for<I> S, class T, class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I>, const T&>
auto selection_lower_bound(I first, S last, const T& point, C comp = {}) {
    return selection_detail::bound<false>(std::move(first), last, point, comp,
                                          [](auto&&) -> auto {});
}

/// Borrows the first boundary greater than point and returns its preceding boundary count.
/// selection_lower_bound's ordering and complexity apply. Example: {1,3,4} at 3 yields 4,2.
template <std::forward_iterator I, std::sentinel_for<I> S, class T, class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I>, const T&>
auto selection_upper_bound(I first, S last, const T& point, C comp = {}) {
    return selection_detail::bound<true>(std::move(first), last, point, comp,
                                         [](auto&&) -> auto {});
}

/// Looks up a lower boundary in borrowed storage; the iterator contract and example apply.
template <std::ranges::forward_range R, class T, class C = std::less<>>
    requires std::ranges::borrowed_range<R> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&>
auto selection_lower_bound(R&& range, const T& point, C comp = {}) {
    return stlab::selection_lower_bound(std::ranges::begin(range), std::ranges::end(range), point,
                                        std::move(comp));
}

/// Looks up an upper boundary in borrowed storage; the iterator contract and example apply.
template <std::ranges::forward_range R, class T, class C = std::less<>>
    requires std::ranges::borrowed_range<R> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&>
auto selection_upper_bound(R&& range, const T& point, C comp = {}) {
    return stlab::selection_upper_bound(std::ranges::begin(range), std::ranges::end(range), point,
                                        std::move(comp));
}

/// Returns membership at point, with a boundary toggling at point itself.
///
/// selection_upper_bound's ordering and complexity apply; no coordinate arithmetic is needed.
/// Example: initially unselected {"ab","abc","ac"} contains "ab" and "ac", but not "abc".
template <std::forward_iterator I, std::sentinel_for<I> S, class T, class C = std::less<>>
    requires std::strict_weak_order<C&, std::iter_reference_t<I>, const T&>
auto selection_contains(I first,
                        S last,
                        const T& point,
                        C comp = {},
                        selection_state initial = selection_state::unselected) -> bool {
    auto result = stlab::selection_upper_bound(std::move(first), last, point, std::move(comp));
    return (initial == selection_state::selected) != (result.second % 2 != 0);
}

/// Tests membership in a boundary range, observing start_selected() when provided.
/// Otherwise initial applies. The iterator contract and string example apply.
template <std::ranges::forward_range R, class T, class C = std::less<>>
    requires std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&>
auto selection_contains(R&& range,
                        const T& point,
                        C comp = {},
                        selection_state initial = selection_state::unselected) -> bool {
    return stlab::selection_contains(std::ranges::begin(range), std::ranges::end(range), point,
                                     std::move(comp),
                                     selection_detail::initial_state(range, initial));
}

/// An owned, clipped constant-membership interval; state applies throughout [first,last).
/// Example: {"ab","abc","ac"} at "abc", clipped to ["aa","ad"), yields ["abc","ac").
template <class T>
struct selection_interval_result {
    T first;               ///< Inclusive endpoint.
    T last;                ///< Exclusive endpoint.
    selection_state state; ///< Membership throughout the interval.
};

/// Returns the constant-state interval containing point, clipped to [lower,upper).
///
/// point lies in [lower,upper) under comp. Boundaries are strictly ordered.
/// Copies endpoints; the result does not borrow boundary storage.
/// selection_upper_bound's complexity applies, with O(log(B+1)) coordinate copies.
/// Example: initially unselected {4.3,6.0,7.35} at 6.0 yields unselected [6.0,7.35).
template <std::forward_iterator I, std::sentinel_for<I> S, std::copyable T, class C = std::less<>>
    requires std::constructible_from<T, std::iter_reference_t<I>> &&
             std::strict_weak_order<C&, std::iter_reference_t<I>, const T&>
auto selection_find_interval(I first,
                             S last,
                             T lower,
                             T upper,
                             const T& point,
                             C comp = {},
                             selection_state initial = selection_state::unselected)
    -> selection_interval_result<T> {
    auto skipped = [&](auto&& key) -> auto {
        if (std::invoke(comp, lower, key)) lower = T(key);
    };
    auto [boundary, count] =
        selection_detail::bound<true>(std::move(first), last, point, comp, skipped);
    if (boundary != last && std::invoke(comp, *boundary, upper)) upper = T(*boundary);
    return {std::move(lower), std::move(upper),
            selection_detail::state((initial == selection_state::selected) != (count % 2 != 0))};
}

/// Finds an owned clipped interval in a boundary range; the iterator contract and example apply.
template <std::ranges::forward_range R, std::copyable T, class C = std::less<>>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&>
auto selection_find_interval(R&& range,
                             T lower,
                             T upper,
                             const T& point,
                             C comp = {},
                             selection_state initial = selection_state::unselected)
    -> selection_interval_result<T> {
    return stlab::selection_find_interval(
        std::ranges::begin(range), std::ranges::end(range), std::move(lower), std::move(upper),
        point, std::move(comp), selection_detail::initial_state(range, initial));
}

/// Applies proc to each nonempty selected interval clipped to [lower,upper), returning proc.
///
/// Boundaries are strictly ordered by comp, and upper does not precede lower.
/// Endpoints passed to proc are borrowed for that call only. Takes O(B) comparisons,
/// increments, and coordinate copies and O(K) calls for K emitted intervals.
/// Example: {"ab","abc","ac"} clipped to ["aa","ad") visits ["ab","abc"), ["ac","ad").
template <std::input_iterator I,
          std::sentinel_for<I> S,
          std::copyable T,
          class P,
          class C = std::less<>>
    requires std::constructible_from<T, std::iter_reference_t<I>> &&
             std::strict_weak_order<C&, std::iter_reference_t<I>, const T&> &&
             std::invocable<P&, const T&, const T&>
auto selection_for_each_interval(I first,
                                 S last,
                                 T lower,
                                 const T& upper,
                                 P proc,
                                 C comp = {},
                                 selection_state initial = selection_state::unselected) -> P {
    if (!std::invoke(comp, lower, upper)) return proc;
    bool inside = initial == selection_state::selected;
    for (; first != last && !std::invoke(comp, lower, *first); ++first)
        inside = !inside;
    for (; first != last && std::invoke(comp, *first, upper); ++first) {
        T next(*first);
        if (inside) std::invoke(proc, std::as_const(lower), std::as_const(next));
        lower = std::move(next);
        inside = !inside;
    }
    if (inside) std::invoke(proc, std::as_const(lower), upper);
    return proc;
}

/// Visits clipped selected intervals in a boundary range; the iterator contract and example apply.
template <std::ranges::input_range R, std::copyable T, class P, class C = std::less<>>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&> &&
             std::invocable<P&, const T&, const T&>
auto selection_for_each_interval(R&& range,
                                 T lower,
                                 const T& upper,
                                 P proc,
                                 C comp = {},
                                 selection_state initial = selection_state::unselected) -> P {
    return stlab::selection_for_each_interval(
        std::ranges::begin(range), std::ranges::end(range), std::move(lower), upper,
        std::move(proc), std::move(comp), selection_detail::initial_state(range, initial));
}

/// Sums last-first for selected intervals clipped to [lower,upper).
///
/// selection_for_each_interval's ordering and complexity apply, plus O(K) subtractions/additions.
/// With descending ordering the measure has the orientation of upper-lower.
/// Example: {1,3,4} clipped to [2,6) has measure 3.
template <std::input_iterator I, std::sentinel_for<I> S, std::copyable T, class C = std::less<>>
    requires std::constructible_from<T, std::iter_reference_t<I>> &&
             std::strict_weak_order<C&, std::iter_reference_t<I>, const T&> &&
             requires(const T& a, const T& b, decltype(b - a)& sum) { sum += b - a; }
auto selection_measure(I first,
                       S last,
                       T lower,
                       const T& upper,
                       C comp = {},
                       selection_state initial = selection_state::unselected)
    -> decltype(upper - lower) {
    decltype(upper - lower) result{};
    auto add = [&](const T& a, const T& b) -> auto { result += b - a; };
    stlab::selection_for_each_interval(std::move(first), last, std::move(lower), upper, add,
                                       std::move(comp), initial);
    return result;
}

/// Measures a clipped boundary range; the iterator measure contract and example apply.
template <std::ranges::input_range R, std::copyable T, class C = std::less<>>
    requires std::constructible_from<T, std::ranges::range_reference_t<R>> &&
             std::strict_weak_order<C&, std::ranges::range_reference_t<R>, const T&> &&
             requires(const T& a, const T& b, decltype(b - a)& sum) { sum += b - a; }
auto selection_measure(R&& range,
                       T lower,
                       const T& upper,
                       C comp = {},
                       selection_state initial = selection_state::unselected)
    -> decltype(upper - lower) {
    return stlab::selection_measure(std::ranges::begin(range), std::ranges::end(range),
                                    std::move(lower), upper, std::move(comp),
                                    selection_detail::initial_state(range, initial));
}

/// Copies selected elements in range order and returns advanced output; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]; output does not overwrite unread input.
/// Takes O(N+B) time and O(K) assignments for K selected elements.
template <selection_detail::offset_boundaries S, std::ranges::input_range R, class O>
    requires std::indirectly_copyable<std::ranges::iterator_t<R>, O>
auto selection_copy(S&& selection,
                    R&& range,
                    O output,
                    selection_state initial = selection_state::unselected) -> O {
    auto copy = [&](auto&& value, bool inside) -> auto {
        if (inside) *output++ = std::forward<decltype(value)>(value);
    };
    selection_detail::visit(selection, range, copy, initial);
    return output;
}

/// Copies unselected/selected subsequences to separate outputs and returns both advanced outputs.
///
/// Boundaries are strictly increasing offsets in [0,N]; output ranges do not overlap
/// each other or unread input. Takes O(N+B) time and N assignments. See the shared example.
template <selection_detail::offset_boundaries S, std::ranges::input_range R, class O1, class O2>
    requires std::indirectly_copyable<std::ranges::iterator_t<R>, O1> &&
             std::indirectly_copyable<std::ranges::iterator_t<R>, O2>
auto selection_partition_copy(S&& selection,
                              R&& range,
                              O1 false_output,
                              O2 true_output,
                              selection_state initial = selection_state::unselected)
    -> std::pair<O1, O2> {
    auto copy = [&](auto&& value, bool inside) -> auto {
        if (inside)
            *true_output++ = std::forward<decltype(value)>(value);
        else
            *false_output++ = std::forward<decltype(value)>(value);
    };
    selection_detail::visit(selection, range, copy, initial);
    return {std::move(false_output), std::move(true_output)};
}

/// Applies proc to selected elements in order and returns its resulting state.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N+B) time plus K calls
/// for K selected elements, without copying proc during traversal. See the shared example.
template <selection_detail::offset_boundaries S, std::ranges::input_range R, class P>
    requires std::invocable<P&, std::ranges::range_reference_t<R>>
auto selection_for_each(S&& selection,
                        R&& range,
                        P proc,
                        selection_state initial = selection_state::unselected) -> P {
    auto apply = [&](auto&& value, bool inside) -> auto {
        if (inside) std::invoke(proc, std::forward<decltype(value)>(value));
    };
    selection_detail::visit(selection, range, apply, initial);
    return proc;
}

/// Stable-partitions [range_first,range_last) unselected-first and returns the split.
///
/// Boundaries are strictly increasing offsets relative to first and lie in this subrange.
/// prior_boundary_count's parity is the selected state before its first boundary.
/// Takes O(N log(B+2)+B log(B+2)) forward increments, O(N log(B+2)) moves,
/// O(log(B+2)) stack space, and no dynamic storage. See the shared example.
template <std::forward_iterator S, std::sentinel_for<S> Sentinel, std::forward_iterator I>
    requires selection_index<std::iter_value_t<S>> && std::permutable<I>
auto selection_stable_partition(S selection_first,
                                Sentinel selection_last,
                                I first,
                                I range_first,
                                I range_last,
                                std::size_t prior_boundary_count = 0) -> I {
    return selection_detail::partition(
        selection_first, std::ranges::distance(selection_first, selection_last), range_first,
        range_last, std::distance(first, range_first), prior_boundary_count % 2 != 0, false);
}

/// Stable-partitions unselected-first and returns the split; see the shared example.
/// Boundaries are strictly increasing offsets in [0,N]. Takes O(N log(B+2)) moves,
/// O((N+B) log(B+2)) increments and O(log(B+2)) stack space, with no dynamic storage.
template <selection_detail::offset_boundaries S, std::ranges::forward_range R>
    requires std::permutable<std::ranges::iterator_t<R>> && std::ranges::borrowed_range<R>
auto selection_stable_partition(S&& selection,
                                R&& range,
                                selection_state initial = selection_state::unselected)
    -> std::ranges::iterator_t<R> {
    auto first = std::ranges::begin(range);
    auto last = std::ranges::next(first, std::ranges::end(range));
    return selection_detail::partition(
        std::ranges::begin(selection), std::ranges::distance(selection), first, last,
        std::ranges::range_difference_t<R>{0},
        selection_detail::initial_state(selection, initial) == selection_state::selected, false);
}

/// Moves selected elements into one stable interval adjoining the original pivot.
///
/// Unselected elements originally before/after pivot remain before/after that interval.
/// Returns its [first,last) iterators. Boundaries are strictly increasing offsets in
/// [0,N], and pivot is in [0,N]. Observes start_selected() when provided;
/// otherwise initial applies. Takes O(N log(B+2)) moves,
/// O((N+B) log(B+2)) increments and O(log(B+2)) stack space without dynamic storage.
/// See the shared example.
template <selection_detail::offset_boundaries S, std::ranges::forward_range R>
    requires std::permutable<std::ranges::iterator_t<R>> && std::ranges::borrowed_range<R>
auto selection_gather(S&& selection,
                      R&& range,
                      std::size_t pivot,
                      selection_state initial = selection_state::unselected)
    -> std::pair<std::ranges::iterator_t<R>, std::ranges::iterator_t<R>> {
    auto [split, count] = stlab::selection_lower_bound(selection, pivot);
    auto first = std::ranges::begin(range);
    auto middle = std::ranges::next(first, static_cast<std::ranges::range_difference_t<R>>(pivot));
    auto last = std::ranges::next(middle, std::ranges::end(range));
    const bool inside =
        selection_detail::initial_state(selection, initial) == selection_state::selected;
    auto left = selection_detail::partition(std::ranges::begin(selection), count, first, middle,
                                            std::ranges::range_difference_t<R>{0}, inside, false);
    auto right = selection_detail::partition(
        split, std::ranges::distance(split, std::ranges::end(selection)), middle, last,
        static_cast<std::ranges::range_difference_t<R>>(pivot), inside != (count % 2 != 0), true);
    return {left, right};
}

/// Appends initially-unselected boundaries coalescing sorted distinct discrete values.
///
/// next(value) strictly succeeds value under comp and does not pass a following input value.
/// Output does not overwrite unread input. Uses ordering equivalence, not equality.
/// Takes O(N) comparisons, successor calls, increments, and coordinate copies.
/// Example: values {"ab","abc"} with successors "abc","ac" produce {"ab","ac"}.
template <std::input_iterator I, std::sentinel_for<I> S, class O, class Next, class C = std::less<>>
    requires std::movable<std::iter_value_t<I>> &&
             std::constructible_from<std::iter_value_t<I>, std::iter_reference_t<I>> &&
             std::indirectly_copyable<I, O> && std::indirectly_writable<O, std::iter_value_t<I>> &&
             std::regular_invocable<Next&, const std::iter_value_t<I>&> &&
             std::convertible_to<std::invoke_result_t<Next&, const std::iter_value_t<I>&>,
                                 std::iter_value_t<I>> &&
             std::strict_weak_order<C&, const std::iter_value_t<I>&, std::iter_reference_t<I>>
auto selection_from_values(I first, S last, O output, Next next, C comp = {}) -> O {
    while (first != last) {
        using value_type = std::iter_value_t<I>;
        value_type value(*first);
        value_type end = std::invoke(next, std::as_const(value));
        *output = std::move(value);
        ++output;
        ++first;
        while (first != last && !std::invoke(comp, end, *first) &&
               !std::invoke(comp, *first, end)) {
            value = value_type(*first);
            end = std::invoke(next, std::as_const(value));
            ++first;
        }
        *output = std::move(end);
        ++output;
    }
    return output;
}

/// Coalesces values from a range; the iterator construction contract and example apply.
template <std::ranges::input_range R, class O, class Next, class C = std::less<>>
    requires requires(R& range, O output, Next next, C comp) {
        stlab::selection_from_values(std::ranges::begin(range), std::ranges::end(range),
                                     std::move(output), std::move(next), std::move(comp));
    }
auto selection_from_values(R&& range, O output, Next next, C comp = {}) -> O {
    return stlab::selection_from_values(std::ranges::begin(range), std::ranges::end(range),
                                        std::move(output), std::move(next), std::move(comp));
}

/// Appends boundaries for sorted distinct nonnegative integer indices.
///
/// Each successor is representable; output does not overwrite unread input.
/// Takes O(N) operations. Example: {1,2,4} produces {1,3,4,5}, initially unselected.
template <std::input_iterator I, std::sentinel_for<I> S, class O>
    requires selection_index<std::iter_value_t<I>> && std::indirectly_copyable<I, O> &&
             std::indirectly_writable<O, std::iter_value_t<I>>
auto selection_from_indices(I first, S last, O output) -> O {
    return stlab::selection_from_values(
        std::move(first), last, std::move(output),
        [](std::iter_value_t<I> value) -> std::iter_value_t<I> { return ++value; });
}

/// Constructs integer boundaries using successor +1; selection_from_indices's contract applies.
template <std::input_iterator I, std::sentinel_for<I> S, class O>
    requires selection_index<std::iter_value_t<I>> && std::indirectly_copyable<I, O> &&
             std::indirectly_writable<O, std::iter_value_t<I>>
auto selection_from_values(I first, S last, O output) -> O {
    return stlab::selection_from_indices(std::move(first), last, std::move(output));
}

/// Appends boundaries for an index range; the iterator contract and example apply.
template <std::ranges::input_range R, class O>
    requires selection_index<std::ranges::range_value_t<R>> &&
             std::indirectly_copyable<std::ranges::iterator_t<R>, O> &&
             std::indirectly_writable<O, std::ranges::range_value_t<R>>
auto selection_from_indices(R&& range, O output) -> O {
    return stlab::selection_from_indices(std::ranges::begin(range), std::ranges::end(range),
                                         std::move(output));
}

/// Constructs integer boundaries from a range; selection_from_indices's contract applies.
template <std::ranges::input_range R, class O>
    requires selection_index<std::ranges::range_value_t<R>> &&
             std::indirectly_copyable<std::ranges::iterator_t<R>, O> &&
             std::indirectly_writable<O, std::ranges::range_value_t<R>>
auto selection_from_values(R&& range, O output) -> O {
    return stlab::selection_from_indices(range, std::move(output));
}

/// Returns an independent, initially-unselected selection for an index set.
/// selection_from_indices's preconditions/example apply; O(N) time and result storage.
template <class Selection, std::ranges::input_range R>
    requires selection_result<Selection> && selection_index<std::ranges::range_value_t<R>>
auto selection_from_indices(R&& indices) -> Selection {
    Selection result(false);
    stlab::selection_from_indices(std::ranges::begin(indices), std::ranges::end(indices),
                                  selection_detail::append_iterator(result));
    return result;
}

/// Appends selected indices in [0,max_index) and returns advanced output.
/// Boundaries are strictly increasing nonnegative offsets; output does not overwrite them.
/// Takes O(B+K) time for B visited boundaries and K emitted indices, using constant
/// auxiliary space. Example: {1,3}, initially false, max_index=4 yields {1,2}.
template <std::input_iterator I, std::sentinel_for<I> S, selection_index N, class O>
    requires selection_index<std::iter_value_t<I>> && std::weakly_incrementable<O> &&
             std::indirectly_writable<O, N>
auto selection_to_indices(I boundary,
                          S last,
                          N max_index,
                          O output,
                          selection_state initial = selection_state::unselected) -> O {
    bool inside = initial == selection_state::selected;
    N index = 0;
    while (boundary != last) {
        const auto next_boundary = *boundary;
        if (!std::cmp_less(next_boundary, max_index)) break;
        const auto stop = static_cast<N>(next_boundary);
        if (inside)
            for (; index < stop; ++index) {
                *output = index;
                ++output;
            }
        else
            index = stop;
        inside = !inside;
        ++boundary;
    }
    if (inside)
        for (; index < max_index; ++index) {
            *output = index;
            ++output;
        }
    return output;
}

/// Appends indices from a boundary range, observing start_selected() when provided.
/// Otherwise initial applies. The iterator enumeration contract and example apply.
template <std::ranges::input_range R, selection_index N, class O>
    requires selection_index<std::ranges::range_value_t<R>> && std::weakly_incrementable<O> &&
             std::indirectly_writable<O, N>
auto selection_to_indices(R&& range,
                          N max_index,
                          O output,
                          selection_state initial = selection_state::unselected) -> O {
    return stlab::selection_to_indices(std::ranges::begin(range), std::ranges::end(range),
                                       max_index, std::move(output),
                                       selection_detail::initial_state(range, initial));
}

/** @} */

// NOLINTEND(bugprone-easily-swappable-parameters)

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

#endif
