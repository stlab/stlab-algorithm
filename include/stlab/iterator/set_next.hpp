/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
/**************************************************************************************************/

#ifndef STLAB_ITERATOR_SET_NEXT_HPP
#define STLAB_ITERATOR_SET_NEXT_HPP

/*! @file set_next.hpp
 *  @brief Intrusive forward/bidirectional iterator helpers (`set_next`, splice, skip).
 */

#include <iterator>

#include <stlab/algorithm/config.hpp>

/**************************************************************************************************/

/// Intrusive node iterator concepts and algorithms.
namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()
/// Intrusive node operations requiring valid nodes and links.
/// @ingroup stlab_iterator
namespace unsafe {

/** @defgroup stlab_iterator_set_next Link operations
 *  @ingroup stlab_iterator
 *  @brief Intrusive forward/bidirectional iterator helpers (`set_next`, splice, skip).
 *
 *  For forward node iterators `a`, `b`, `c`, and an end position `end`:
 *  @code
 *  stlab::unsafe::set_next(a, end);
 *  stlab::unsafe::set_next(b, c);
 *  stlab::unsafe::set_next(c, end);
 *  stlab::unsafe::splice_node_range(a, b, c); // a -> b -> c -> end
 *  stlab::unsafe::skip_next_node(a);         // a -> c -> end
 *  @endcode
 *  The iterators retain their node identities; only links change.
 *  Complexity counts iterator operations and link updates; their own costs are additional.
 *  @{
 */

/**************************************************************************************************/

/// Customization hook for replacing a node's successor without changing node values.
///
/// Specializations are default-constructible and callable with two `const I&` arguments.
/// Calling the hook with `x` and `y` makes the successor of `x` equal to `y`, preserving
/// iterator positions and all other successor links. For bidirectional iterators, it also
/// makes the predecessor of `y` equal to `x`.
/// Specializations document their construction and call costs.
///
/// @pre `x` denotes a writable node and `y` is a node or end position supported by the hook.
///
/// @see stlab_iterator_set_next for link-operation examples.
template <typename I>
struct set_next_fn;

/**************************************************************************************************/

/// Sets the successor of the node at `x` to `y` using `set_next_fn<I>`.
///
/// @pre `x` and `y` satisfy the specialization's node and end-position requirements.
///
/// Iterator positions and node values are unchanged. Costs follow the customization hook,
/// including its construction.
/// @see stlab_iterator_set_next for an example.
template <typename I>
    requires requires(const I& x, const I& y) { set_next_fn<I>()(x, y); }
inline void set_next(const I& x, const I& y) {
    set_next_fn<I>()(x, y);
}

/**************************************************************************************************/

/// Links `location` to `first` and `last` to the former successor of `location`.
///
/// @pre `I` models `forward_node_iterator`. The nonempty chain from `first` through `last`
/// excludes `location` and its successor. All link updates satisfy the customization hook.
///
/// Does not unlink the chain from a source sequence or change node values.
/// Performs one iterator increment and two link updates, storing one successor iterator.
/// @see stlab_iterator_set_next for an example.
template <typename I>
inline void splice_node_range(I location, I first, I last) {
    I successor(std::next(location));
    set_next(location, first);
    set_next(last, successor);
}

/// Skips the node after `location` by linking `location` to the node after next.
///
/// @pre `I` models `forward_node_iterator`. The successor of `location` is a distinct node
/// with a valid successor position, and the link update satisfies the customization hook.
///
/// Does not destroy the skipped node or change node values.
/// Performs two iterator increments and one link update.
/// @see stlab_iterator_set_next for an example.
template <typename I>
inline void skip_next_node(I location) {
    set_next(location, std::next(std::next(location)));
}

/// Bypasses the node at `location` in a bidirectional chain without destroying it.
///
/// @pre `I` models `forward_node_iterator` and `std::bidirectional_iterator`.
/// `location` has a predecessor node and a valid successor position, both distinct from it.
/// The link customization updates reciprocal predecessor links and accepts these positions.
///
/// Node values are unchanged. Performs one iterator decrement, one increment, and one
/// link update. For a chain `a <-> b <-> c`, `skip_node(b)` leaves `a <-> c`.
template <typename I>
inline void skip_node(I location) {
    set_next(std::prev(location), std::next(location));
}

/**************************************************************************************************/

/** @} */

} // namespace unsafe
STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

/**************************************************************************************************/

#endif // STLAB_ITERATOR_SET_NEXT_HPP

/**************************************************************************************************/
