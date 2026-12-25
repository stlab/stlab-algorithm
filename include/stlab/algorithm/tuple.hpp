/*
    Copyright 2015 Adobe
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or copy at http://www.boost.org/LICENSE_1_0.txt)
    Original tuple algorithms by Felix Petriconi.
*/

#ifndef STLAB_ALGORITHM_TUPLE_HPP
#define STLAB_ALGORITHM_TUPLE_HPP

/*! @file tuple.hpp
 *  @brief Apply functions to tuples and access elements by runtime index.
 */

#include <stlab/algorithm/config.hpp>

#include <cstddef>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()

/// Tuple traversal implementation.
namespace tuple_detail {

/// Invokes `function` with the selected tuple elements, preserving their value categories.
template <class F, class T, std::size_t... I>
constexpr auto tuple_apply_indexed(F&& function, T&& tuple, std::index_sequence<I...>)
    -> decltype(auto) {
    return std::invoke(std::forward<F>(function), std::get<I>(std::forward<T>(tuple))...);
}

/// Returns the first matching tuple index at or after `I`, or the tuple size.
///
/// - Complexity: At most the remaining element count in predicate invocations and stack space.
template <std::size_t I, class T, class P>
constexpr auto tuple_find_from(const T& tuple, P& predicate) -> std::size_t {
    if constexpr (I == std::tuple_size_v<T>) {
        return I;
    } else {
        if (std::invoke(predicate, std::get<I>(tuple))) return I;
        return tuple_find_from<I + 1>(tuple, predicate);
    }
}

/// Applies `function` to the indexed tuple element, or returns `fallback`.
///
/// - Complexity: At most the tuple size in comparisons and stack space.
template <std::size_t I, class T, class F, class D>
constexpr auto tuple_get_from(T&& tuple, std::size_t index, F& function, D&& fallback)
    -> std::decay_t<D> {
    if constexpr (I == std::tuple_size_v<std::remove_cvref_t<T>>) {
        return std::forward<D>(fallback);
    } else {
        if (index == I) return std::invoke(function, std::get<I>(std::forward<T>(tuple)));
        return tuple_get_from<I + 1>(std::forward<T>(tuple), index, function,
                                     std::forward<D>(fallback));
    }
}

/// Invokes `function` on the indexed tuple element, or does nothing if absent.
///
/// - Complexity: At most the tuple size in comparisons and stack space.
template <std::size_t I, class T, class F>
constexpr void tuple_invoke_from(T&& tuple, std::size_t index, F& function) {
    if constexpr (I != std::tuple_size_v<std::remove_cvref_t<T>>) {
        if (index == I)
            std::invoke(function, std::get<I>(std::forward<T>(tuple)));
        else
            tuple_invoke_from<I + 1>(std::forward<T>(tuple), index, function);
    }
}

} // namespace tuple_detail

/** @addtogroup stlab_tuple_utilities
 *  @{
 */

/// Invokes `function` with tuple elements selected by `Indices`, preserving references.
///
/// - Complexity: One invocation plus the cost of the selected element accesses.
/// @code
/// auto t = std::tuple{1, 2};
/// auto second = stlab::apply_indexed<std::index_sequence<1>>([](int x) { return x; }, t);
/// @endcode
template <class Indices, class F, class T>
constexpr auto apply_indexed(F&& function, T&& tuple) -> decltype(auto) {
    return tuple_detail::tuple_apply_indexed(std::forward<F>(function), std::forward<T>(tuple),
                                             Indices{});
}

/// Returns the first matching tuple index, or the tuple size if no element matches.
///
/// - Complexity: At most the tuple size in predicate invocations and stack space.
/// @code
/// auto i = stlab::tuple_find_if(std::tuple{1, 2.0}, [](auto x) { return x == 2; }); // 1
/// @endcode
template <class T, class P>
constexpr auto tuple_find_if(const T& tuple, P predicate) -> std::size_t {
    return tuple_detail::tuple_find_from<0>(tuple, predicate);
}

/// Invokes `function` on each tuple element in index order, preserving references.
///
/// - Complexity: One invocation per element; constant auxiliary space, excluding the callback.
/// @code
/// auto t = std::tuple{1, 2L};
/// stlab::tuple_for_each(t, [](auto& x) { ++x; });
/// @endcode
template <class T, class F>
constexpr void tuple_for_each(T&& tuple, F function) {
    std::apply(
        [&](auto&&... elements) -> auto {
            (static_cast<void>(std::invoke(function, std::forward<decltype(elements)>(elements))),
             ...);
        },
        std::forward<T>(tuple));
}

/// Returns `function(element)` converted to the fallback's value type, or `fallback` if absent.
///
/// - Complexity: At most the tuple size in comparisons and stack space, plus one invocation.
/// @code
/// auto x = stlab::tuple_get(std::tuple{1, 2L}, 1, [](auto v) { return int(v); }, -1); // 2
/// @endcode
template <class T, class F, class D>
constexpr auto tuple_get(T&& tuple, std::size_t index, F function, D&& fallback)
    -> std::decay_t<D> {
    return tuple_detail::tuple_get_from<0>(std::forward<T>(tuple), index, function,
                                           std::forward<D>(fallback));
}

/// Invokes `function` on the indexed element, or does nothing if the index is absent.
///
/// - Complexity: At most the tuple size in comparisons and stack space, plus one invocation.
/// @code
/// auto t = std::tuple{1, 2L};
/// stlab::tuple_invoke(t, 1, [](auto& x) { ++x; }); // t is {1, 3L}.
/// @endcode
template <class T, class F>
constexpr void tuple_invoke(T&& tuple, std::size_t index, F&& function) {
    tuple_detail::tuple_invoke_from<0>(std::forward<T>(tuple), index, function);
}

/// The tuple type formed by concatenating tuple types; for example, `tuple_cat_t<std::tuple<int>>`.
template <class... T>
using tuple_cat_t = decltype(std::tuple_cat(std::declval<T>()...));

/// A tuple omitting `void` types; for example, `voidless_tuple<void, int>` is `std::tuple<int>`.
template <class... T>
using voidless_tuple =
    tuple_cat_t<std::conditional_t<std::is_void_v<T>, std::tuple<>, std::tuple<T>>...>;

/** @} */

STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

#endif
