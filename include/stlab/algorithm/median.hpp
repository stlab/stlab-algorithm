/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_MEDIAN_HPP
#define STLAB_ALGORITHM_MEDIAN_HPP

/*! @file median.hpp
 *  @brief Select the median of three references.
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

/// Borrows the median lvalue, preserving argument order among equivalents.
///
/// Comp is a strict weak ordering; uses at most three comparisons.
/// Example: three equivalent arguments give `&median(a,b,c) == &b`.
template <class T, class C = std::less<>>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto median(T& a, T& b, T& c, C comp = {}) -> T& {
    return stlab::select_1_3(a, b, c, std::move(comp));
}

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
