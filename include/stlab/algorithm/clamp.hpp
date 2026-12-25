/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_CLAMP_HPP
#define STLAB_ALGORITHM_CLAMP_HPP

/*! @file clamp.hpp
 *  @brief Select references within ordered or unordered bounds.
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

/// Borrows value within ordered bounds, otherwise the exceeded bound.
///
/// Comp is a strict weak ordering and high is not less than low. Equivalent value
/// wins ties with either bound.
/// Example: `clamp(value, low, high) = 0` changes the selected argument.
template <class T, class C = std::less<>>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto clamp(T& value, T& low, T& high, C comp = {}) -> T& {
    return stlab::select_1_3_ac(low, value, high, std::move(comp));
}

/// Borrows the stable median of low, value, high without requiring ordered bounds.
///
/// Comp is a strict weak ordering; uses at most three comparisons.
/// Example: `clamp_unordered(value, high, low)` also accepts reversed bounds.
template <class T, class C = std::less<>>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto clamp_unordered(T& value, T& low, T& high, C comp = {}) -> T& {
    return stlab::select_1_3(low, value, high, std::move(comp));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
