/*
    Copyright 2013 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#ifndef STLAB_ALGORITHM_IDENTITY_ELEMENT_HPP
#define STLAB_ALGORITHM_IDENTITY_ELEMENT_HPP

/*! @file identity_element.hpp
 *  @brief Identity elements for binary operations.
 */

#include <functional>
#include <stlab/algorithm/config.hpp>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/** @addtogroup stlab_function_objects
 *  @{
 */

/// A specialization point providing an operation's two-sided identity.
///
/// Specializations expose `result_type` and a nullary call returning that type.
/// Example: `identity_element<std::plus<int>>{}()` is zero.
template <class Op>
struct identity_element;

/// Supplies zero as the identity of typed addition.
///
/// T(0) is a two-sided additive identity. Example: `identity_element<std::plus<int>>{}()`.
template <class T>
    requires requires { T(0); }
struct identity_element<std::plus<T>> {
    /// The additive identity's value type.
    using result_type = T;
    /// Returns the additive identity. Example: `identity_element<std::plus<int>>{}()` is 0.
    constexpr auto operator()() const -> T { return T(0); }
};

/// Supplies one as the identity of typed multiplication.
///
/// T(1) is a two-sided multiplicative identity.
/// Example: `identity_element<std::multiplies<int>>{}()`.
template <class T>
    requires requires { T(1); }
struct identity_element<std::multiplies<T>> {
    /// The multiplicative identity's value type.
    using result_type = T;
    /// Returns the multiplicative identity. Example: `identity_element<std::multiplies<int>>{}()`
    /// is 1.
    constexpr auto operator()() const -> T { return T(1); }
};

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab
#endif
