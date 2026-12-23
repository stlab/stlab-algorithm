/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_APPEND_HPP
#define STLAB_ALGORITHM_APPEND_HPP

/*! @file append.hpp
 *  @brief Append ranges to containers.
 */

#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Appends copies of `source` and returns the first inserted position, or `end` if empty.
///
/// Invalidation and allocation follow `container.insert`.
/// - Precondition: The source does not overlap storage invalidated by insertion.
/// - Complexity: The container's range-insertion cost for the source length.
/// @code
/// std::vector<int> a{1}, b{2, 3};
/// auto inserted = stlab::append(a, b); // a is {1, 2, 3}; *inserted is 2.
/// @endcode
template <class C, std::ranges::common_range R>
    requires requires(C& c, const R& r) {
        c.insert(c.end(), std::ranges::begin(r), std::ranges::end(r));
    }
auto append(C& container, const R& source) {
    return container.insert(container.end(), std::ranges::begin(source), std::ranges::end(source));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
