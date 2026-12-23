#ifndef STLAB_ITERATOR_NODE_CONCEPTS_HPP
#define STLAB_ITERATOR_NODE_CONCEPTS_HPP

/*! @file node_concepts.hpp
 *  @brief C++20 iterator concepts.
 */

#include <iterator>

#include <stlab/algorithm/config.hpp>
#include <stlab/iterator/set_next.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @defgroup stlab_iterator Node iterators
 *  @brief Concepts and link operations for intrusive node iterators.
 */

/** @defgroup stlab_iterator_concepts Concepts
 *  @ingroup stlab_iterator
 *  @brief C++20 iterator concepts.
 *  @{
 */

/// A forward iterator with customizable successor links and stable node identity.
///
/// Changing a successor preserves iterator positions and node values. For bidirectional
/// iterators, the link customization also updates the successor's predecessor.
/// A customized intrusive-list iterator models this concept; an ordinary `int*` does not.
/// @see unsafe::set_next_fn for the customization contract.
template <class I>
concept forward_node_iterator = std::forward_iterator<I> && requires(I i) {
    { stlab::unsafe::set_next(i, i) };
};

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

#endif
