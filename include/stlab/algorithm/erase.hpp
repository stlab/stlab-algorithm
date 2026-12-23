/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_ERASE_HPP
#define STLAB_ALGORITHM_ERASE_HPP

/*! @file erase.hpp
 *  @brief Erase matching elements from a container range.
 */

#include <algorithm>
#include <functional>
#include <iterator>
#include <ranges>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_mutating_algorithms
 *  @{
 */

/// Erases matching elements in `[first, last)`, preserving the other elements' order.
///
/// Random-access containers compact values; other containers erase individual nodes,
/// preserving references to retained elements.
/// - Precondition: The iterator range belongs to `container`; node erasure invalidates only
///   the erased position.
/// - Complexity: One predicate invocation per input element. Random-access containers perform
///   linear element moves and one range erasure; other containers perform one single-position
///   erasure per match. Erasure costs follow the container; auxiliary space is constant.
/// @code
/// std::vector<int> a{1, 2, 3, 4};
/// stlab::erase_if(a, a.begin() + 1, a.end(), [](int x) { return x % 2 == 0; });
/// // a is {1, 3}.
/// @endcode
template <std::ranges::forward_range C, class P>
    requires std::indirect_unary_predicate<P, std::ranges::iterator_t<C>> &&
             ((std::ranges::random_access_range<C> && std::permutable<std::ranges::iterator_t<C>> &&
               requires(C& c, std::ranges::iterator_t<C> i) { c.erase(i, i); }) ||
              (!(std::ranges::random_access_range<C> &&
                 std::permutable<std::ranges::iterator_t<C>>) &&
               requires(C& c, std::ranges::iterator_t<C> i) { c.erase(i); }))
void erase_if(C& container,
              std::ranges::iterator_t<C> first,
              std::ranges::iterator_t<C> last,
              P predicate) {
    if constexpr (std::ranges::random_access_range<C> &&
                  std::permutable<std::ranges::iterator_t<C>>) {
        auto removed = std::ranges::remove_if(first, last, std::ref(predicate));
        container.erase(removed.begin(), last);
    } else {
        while (first != last) {
            auto current = first++;
            if (std::invoke(predicate, *current)) container.erase(current);
        }
    }
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
