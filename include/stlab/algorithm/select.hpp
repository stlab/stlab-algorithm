/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_SELECT_HPP
#define STLAB_ALGORITHM_SELECT_HPP

/*! @file select.hpp
 *  @brief Select stable references from two or three values.
 */

#include <concepts>
#include <functional>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

// T& deduces only from lvalues, including const lvalues; results borrow those arguments.
// NOLINTBEGIN(bugprone-return-const-ref-from-parameter)

/** @addtogroup stlab_sorting_algorithms
 *  @{
 */

/// Borrows the smaller argument, choosing a on equivalence under strict weak ordering comp.
///
/// Example: `&select_0_2(a, b, comp) == &a` when a and b are equivalent.
template <class T, class C>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto select_0_2(T& a, T& b, C comp) -> T& {
    return std::invoke(comp, b, a) ? b : a;
}

/// Borrows the larger argument, choosing b on equivalence under strict weak ordering comp.
///
/// Example: `&select_1_2(a, b, comp) == &b` when a and b are equivalent.
template <class T, class C>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto select_1_2(T& a, T& b, C comp) -> T& {
    return std::invoke(comp, b, a) ? a : b;
}

/// Borrows the stable median in argument order a, b, c, with a not greater than c.
///
/// Comp is a strict weak ordering. Example: three equivalent arguments select b.
template <class T, class C>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto select_1_3_ac(T& a, T& b, T& c, C comp) -> T& {
    return std::invoke(comp, b, a) ? a : stlab::select_0_2(b, c, std::ref(comp));
}

/// Borrows the stable median in argument order a, b, c, with a not greater than b.
///
/// Comp is a strict weak ordering. Example: three equivalent arguments select b.
template <class T, class C>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto select_1_3_ab(T& a, T& b, T& c, C comp) -> T& {
    return std::invoke(comp, c, b) ? stlab::select_1_2(a, c, std::ref(comp)) : b;
}

/// Borrows the median, preserving argument order among equivalents under strict weak ordering comp.
///
/// Uses at most three comparisons. Example: three equivalent arguments select b.
template <class T, class C>
    requires std::strict_weak_order<C&, T&, T&>
constexpr auto select_1_3(T& a, T& b, T& c, C comp) -> T& {
    return std::invoke(comp, b, a) ? stlab::select_1_3_ab(b, a, c, std::ref(comp)) :
                                     stlab::select_1_3_ab(a, b, c, std::ref(comp));
}

/** @} */

// NOLINTEND(bugprone-return-const-ref-from-parameter)

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
