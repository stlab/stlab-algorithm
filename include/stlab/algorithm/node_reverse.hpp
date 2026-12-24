/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
/**************************************************************************************************/

#ifndef STLAB_ALGORITHM_NODE_REVERSE_HPP
#define STLAB_ALGORITHM_NODE_REVERSE_HPP

/*! @file node_reverse.hpp
 *  @brief Reverse algorithms for intrusive node sequences.
 */

#include <iterator>

#include <stlab/algorithm/config.hpp>
#include <stlab/iterator/node_concepts.hpp>
#include <stlab/iterator/set_next.hpp>

/**************************************************************************************************/

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @defgroup stlab_algorithm_node_reverse Node reversal
 *  @ingroup stlab_mutating_algorithms
 *  @brief Reverse algorithms for intrusive forward sequences.
 *
 *  For node iterators with links `a -> b -> c -> end`:
 *  @code
 *  auto first = stlab::unsafe::reverse_nodes(a, end); // c -> b -> a -> end
 *  @endcode
 *  To reverse `a -> b -> stop` onto a separate tail starting at `tail`:
 *  @code
 *  auto first = stlab::unsafe::reverse_append(a, stop, tail); // b -> a -> tail
 *  @endcode
 *  Range overloads accept objects with `std::begin` and `std::end` returning the same
 *  node iterator type, including `std::ranges::subrange`. They change links, not the
 *  range object's stored bounds; use the returned iterator as the new beginning.
 */

/**************************************************************************************************/

namespace unsafe {

/** @addtogroup stlab_algorithm_node_reverse
 *  @{
 */

/**************************************************************************************************/

/// Reverses the range `[first, last)` and appends `end`. Returns the beginning of the
/// reversed range such that `[result, end)` is a valid range.
///
/// @pre `[first, last)` is a finite valid range and `end` is outside it.
/// All link updates satisfy the `set_next_fn<I>` node and end-position requirements.
///
/// Node values and successor links outside `[first, last)` are unchanged.
/// An empty range returns `end`.
/// For N nodes, performs O(N) iterator operations and N link updates, storing O(1)
/// iterator values. Iterator and customization costs are additional.
/// @see stlab_algorithm_node_reverse for examples.
template <forward_node_iterator I>
auto reverse_append(I first, I last, I end) -> I {
    while (first != last) {
        I prior(first);
        ++first;
        stlab::unsafe::set_next(prior, end);
        end = prior;
    }
    return end;
}

/// Reverses `range` and appends `end`.  Returns the beginning of the reversed range such that
/// `[result, end)` is a valid range.
///
/// @pre `std::begin(range)` and `std::end(range)` have type `I` and satisfy the
/// iterator overload's requirements with `end`. `I` models `forward_node_iterator`.
///
/// Node values and the range object's stored bounds are unchanged.
/// Complexity is that of obtaining the bounds and the iterator overload.
/// @see stlab_algorithm_node_reverse for examples.
template <typename R, typename I>
inline auto reverse_append(R& range, I end) -> I {
    return stlab::unsafe::reverse_append(std::begin(range), std::end(range), end);
}

/// Reverses the range `[first, last)` and returns the beginning of the reversed range such that
/// `[result, last)` is a valid range.
///
/// @pre `I` models `forward_node_iterator`. `[first, last)` is a finite valid range
/// whose link updates to nodes and `last` satisfy the customization hook.
///
/// Node values and successor links outside the range are unchanged.
/// An empty range returns `last`.
/// For N nodes, performs O(N) iterator operations and N link updates, storing O(1)
/// iterator values. Iterator and customization costs are additional.
/// @see stlab_algorithm_node_reverse for examples.
template <typename I>
inline auto reverse_nodes(I first, I last) -> I {
    return stlab::unsafe::reverse_append(first, last, last);
}

/// Reverses `range` and returns its new beginning, ending at the original end position.
///
/// @pre `std::begin(range)` and `std::end(range)` have the same type and satisfy the
/// iterator overload's requirements.
///
/// Node values and the range object's stored bounds are unchanged.
/// Complexity is that of obtaining the bounds and the iterator overload.
/// @see stlab_algorithm_node_reverse for examples.
template <typename R>
inline auto reverse_nodes(R& range) -> decltype(std::begin(range)) {
    return stlab::unsafe::reverse_nodes(std::begin(range), std::end(range));
}

/**************************************************************************************************/

/** @} */

} // namespace unsafe

/**************************************************************************************************/

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

/**************************************************************************************************/

#endif // STLAB_ALGORITHM_NODE_REVERSE_HPP

/**************************************************************************************************/
