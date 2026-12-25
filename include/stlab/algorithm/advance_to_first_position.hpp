/*
    Copyright 2026 Sean Parent
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_ADVANCE_TO_FIRST_POSITION_HPP
#define STLAB_ALGORITHM_ADVANCE_TO_FIRST_POSITION_HPP

/*! @file advance_to_first_position.hpp
 *  @brief Advance an iterator to the first of several positions.
 */

#include <concepts>
#include <iterator>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_nonmutating_algorithms
 *  @{
 */

/// Returns the first reachable position among `position` and `positions` starting from `i`.
///
/// All iterators belong to the same sequence, and at least one position is reachable from `i`.
/// The returned iterator borrows that sequence. For k positions and d increments, uses
/// O(k(d+1)) comparisons and O(k) iterator storage.
/// Example: `i = advance_to_first_position(i, boundary, end)`.
template <std::forward_iterator I, std::same_as<I>... Positions>
constexpr auto advance_to_first_position(I i, I position, Positions... positions) -> I {
    while (i != position && ((i != positions) && ...))
        ++i;
    return i;
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
