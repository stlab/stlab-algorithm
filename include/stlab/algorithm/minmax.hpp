/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_MINMAX_HPP
#define STLAB_ALGORITHM_MINMAX_HPP

/*! @file minmax.hpp
 *  @brief Select stable minimum and maximum references.
 */

#include <concepts>
#include <functional>
#include <stlab/algorithm/config.hpp>
#include <stlab/algorithm/select.hpp>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_sorting_algorithms
 *  @{
 */

/// Borrows the smaller lvalue, choosing the first equivalent argument.
///
/// Comp is a strict weak ordering. Example: `min(a, b) = 0` changes the selected argument.
template <class T, class C = std::less<>>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto(min)(T& a, T& b, C comp = {}) -> T& {
    return stlab::select_0_2(a, b, std::move(comp));
}

/// Borrows the larger lvalue, choosing the second equivalent argument.
///
/// Comp is a strict weak ordering. Example: equivalent a and b give `&max(a,b) == &b`.
template <class T, class C = std::less<>>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto(max)(T& a, T& b, C comp = {}) -> T& {
    return stlab::select_1_2(a, b, std::move(comp));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
