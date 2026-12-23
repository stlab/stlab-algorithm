/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_SORT_HPP
#define STLAB_ALGORITHM_SORT_HPP

/*! @file sort.hpp
 *  @brief Sort containers and remove equivalent elements.
 */

#include <algorithm>
#include <functional>
#include <ranges>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_sorting_algorithms
 *  @{
 */

/// Sorts a sequence container and erases adjacent equal values.
///
/// Invalidation follows the container's range erasure.
/// - Precondition: Equality agrees with ordering equivalence.
/// - Complexity: O(N log N) comparisons and moves, plus container range erasure,
///   for N elements; auxiliary storage follows `std::ranges::sort`.
/// @code
/// std::vector<int> a{3, 1, 3};
/// stlab::sort_unique(a); // a is {1, 3}.
/// @endcode
template <std::ranges::random_access_range C>
    requires std::sortable<std::ranges::iterator_t<C>, std::less<>>
void sort_unique(C& container) {
    std::ranges::sort(container, std::less<>{});
    auto removed = std::ranges::unique(container);
    container.erase(removed.begin(), removed.end());
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
