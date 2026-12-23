/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_OTHER_OF_HPP
#define STLAB_ALGORITHM_OTHER_OF_HPP

#include <concepts>
#include <functional>
#include <stlab/algorithm/config.hpp>
#include <type_traits>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_nonmutating_algorithms
 *  @{
 */

/// Returns the other member of a pair, borrowing that member from pair.
///
/// Pred is an equivalence relation and x matches at least one member. If both
/// match, returns the second. Example: `other_of(pair, pair.first)` returns pair.second.
template <class P, class T, class C = std::equal_to<>>
    requires requires(P& pair, const T& x, C& pred) {
        requires std::same_as<decltype((pair.first)), decltype((pair.second))>;
        requires std::is_lvalue_reference_v<decltype((pair.first))>;
        { std::invoke(pred, pair.first, x) } -> std::convertible_to<bool>;
    }
constexpr decltype(auto) other_of(P& pair, const T& x, C pred = {}) {
    return (std::invoke(pred, pair.first, x) ? pair.second : pair.first);
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
