/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/

#ifndef STLAB_ALGORITHM_REVERSE_UNTIL_HPP
#define STLAB_ALGORITHM_REVERSE_UNTIL_HPP

/*! @file reverse_until.hpp
 *  @brief Reverse opposite elements until a bound reaches a middle position.
 */

#include <stlab/algorithm/config.hpp>

#include <iterator>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Exchanges opposite elements of `[first, last)` until either bound reaches `middle`.
///
/// Returns the remaining, un-reversed half-open range.
/// - Precondition: `middle` is in `[first, last]`.
/// - Complexity: At most half the range length in swaps; constant auxiliary space.
/// @code
/// int a[]{0, 1, 2, 3, 4};
/// auto remaining = stlab::reverse_until(a, a + 1, a + 5);
/// // a is {4, 1, 2, 3, 0}; remaining is {a + 1, a + 4}.
/// @endcode
template <std::bidirectional_iterator I>
    requires std::permutable<I>
constexpr auto reverse_until(I first, I middle, I last) -> std::pair<I, I> {
    while (first != middle && middle != last) {
        --last;
        std::ranges::iter_swap(first, last);
        ++first;
    }
    return {first, last};
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

#endif
