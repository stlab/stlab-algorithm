/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_OTHER_OF_HPP
#define STLAB_ALGORITHM_OTHER_OF_HPP

/*! @file other_of.hpp
 *  @brief Select the other of two elements.
 */

#include <array>
#include <concepts>
#include <functional>
#include <stlab/algorithm/config.hpp>
#include <tuple>
#include <type_traits>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_nonmutating_algorithms
 *  @{
 */

/// Borrows the other of the first two elements accessible with `std::get`.
///
/// Pred is an equivalence relation and x matches at least one element. If both
/// match, returns the second. Example: `other_of(pair, pair.first)` returns pair.second.
template <class P, class T, class C = std::equal_to<>>
    requires requires(P& pair, const T& x, C& pred) {
        requires std::same_as<decltype(std::get<0>(pair)), decltype(std::get<1>(pair))>;
        requires std::is_lvalue_reference_v<decltype(std::get<0>(pair))>;
        { std::invoke(pred, std::get<0>(pair), x) } -> std::convertible_to<bool>;
    }
constexpr auto other_of(P& pair, const T& x, C pred = {}) -> decltype(auto) {
    return (std::invoke(pred, std::get<0>(pair), x) ? std::get<1>(pair) : std::get<0>(pair));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
