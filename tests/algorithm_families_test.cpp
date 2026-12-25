/*
    Copyright 2026 Sean Parent
    Distributed under the Boost Software License, Version 1.0.
    (See accompanying file LICENSE or https://www.boost.org/LICENSE_1_0.txt)
*/
#include <concepts>
#include <cstddef>
#include <doctest/doctest.h>

// Model STLab's unversioned implementation namespace to detect inline-namespace collisions.
namespace stlab::detail {
inline constexpr bool algorithm_family_namespace_probe = true;
}

#include <stlab/algorithm/advance_to_first_position.hpp>
#include <stlab/algorithm/binary_search.hpp>
#include <stlab/algorithm/clamp.hpp>
#include <stlab/algorithm/copy.hpp>
#include <stlab/algorithm/filter.hpp>
#include <stlab/algorithm/find.hpp>
#include <stlab/algorithm/for_each_position.hpp>
#include <stlab/algorithm/gather.hpp>
#include <stlab/algorithm/identity_element.hpp>
#include <stlab/algorithm/iota.hpp>
#include <stlab/algorithm/median.hpp>
#include <stlab/algorithm/minmax.hpp>
#include <stlab/algorithm/other_of.hpp>
#include <stlab/algorithm/reduce.hpp>
#include <stlab/algorithm/rotate.hpp>
#include <stlab/algorithm/select.hpp>
#include <stlab/algorithm/slide.hpp>
#include <stlab/algorithm/sorted.hpp>

static_assert(stlab::detail::algorithm_family_namespace_probe);

#include <algorithm>
#include <array>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {

struct keyed {
    int key;
    int identity;
};

struct key_less {
    auto operator()(const keyed& a, const keyed& b) const -> bool { return a.key < b.key; }
};

struct mutable_equal {
    int value;
    auto operator==(int other) -> bool { return value == other; }
};

struct mutable_left_plus {
    auto operator()(int& left, const int& right) const -> int { return left + right; }
};

struct mutable_left_or {
    auto operator()(bool& left, const bool& right) const -> bool { return left || right; }
};

struct slide_value {
    int value;
    int* moves;

    slide_value(int value, int& moves) : value(value), moves(&moves) {}
    slide_value(const slide_value&) = delete;
    auto operator=(const slide_value&) -> slide_value& = delete;
    slide_value(slide_value&& other) noexcept : value(other.value), moves(other.moves) { ++*moves; }
    auto operator=(slide_value&& other) noexcept -> slide_value& {
        value = other.value;
        moves = other.moves;
        ++*moves;
        return *this;
    }
};

struct counted_forward_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using iterator_concept = std::forward_iterator_tag;

    int* current{};
    std::size_t* increments{};

    auto operator*() const -> int& { return *current; }
    auto operator++() -> counted_forward_iterator& {
        ++current;
        ++*increments;
        return *this;
    }
    auto operator++(int) -> counted_forward_iterator {
        auto result = *this;
        ++*this;
        return result;
    }
    friend auto operator==(counted_forward_iterator a, counted_forward_iterator b) -> bool {
        return a.current == b.current;
    }
};

struct counted_forward_sentinel {
    int* end{};
    friend auto operator==(counted_forward_iterator i, counted_forward_sentinel s) -> bool {
        return i.current == s.end;
    }
};

struct pointer_sentinel {
    int* end{};
    friend auto operator==(int* i, pointer_sentinel s) -> bool { return i == s.end; }
};

struct bool_proxy {
    bool* value;
    operator bool() const { return *value; }
    auto operator=(bool other) -> bool_proxy& {
        *value = other;
        return *this;
    }
};

struct bool_proxy_iterator {
    using value_type = bool;
    using difference_type = std::ptrdiff_t;
    bool* value;
    auto operator*() const -> bool_proxy { return {value}; }
    auto operator++() -> bool_proxy_iterator& {
        ++value;
        return *this;
    }
    void operator++(int) { ++*this; }
    friend auto operator==(bool_proxy_iterator, bool_proxy_iterator) -> bool = default;
};

static_assert(std::input_iterator<bool_proxy_iterator>);
static_assert(!std::indirectly_writable<bool_proxy_iterator, bool>);

// Different difference types reproduce the old random-access copy_bounded failure.
template <class T>
struct short_difference_iterator {
    using value_type = T;
    using difference_type = short;
    using iterator_concept = std::random_access_iterator_tag;
    T* pointer{};
    auto operator*() const -> T& { return *pointer; }
    auto operator[](difference_type n) const -> T& { return pointer[n]; }
    auto operator++() -> short_difference_iterator& {
        ++pointer;
        return *this;
    }
    auto operator++(int) -> short_difference_iterator {
        auto old = *this;
        ++*this;
        return old;
    }
    auto operator--() -> short_difference_iterator& {
        --pointer;
        return *this;
    }
    auto operator--(int) -> short_difference_iterator {
        auto old = *this;
        --*this;
        return old;
    }
    auto operator+=(difference_type n) -> short_difference_iterator& {
        pointer += n;
        return *this;
    }
    auto operator-=(difference_type n) -> short_difference_iterator& {
        pointer -= n;
        return *this;
    }
    friend auto operator+(short_difference_iterator i, difference_type n)
        -> short_difference_iterator {
        return i += n;
    }
    friend auto operator+(difference_type n, short_difference_iterator i)
        -> short_difference_iterator {
        return i += n;
    }
    friend auto operator-(short_difference_iterator i, difference_type n)
        -> short_difference_iterator {
        return i -= n;
    }
    friend auto operator-(short_difference_iterator a, short_difference_iterator b)
        -> difference_type {
        return static_cast<difference_type>(a.pointer - b.pointer);
    }
    friend auto operator<=>(short_difference_iterator, short_difference_iterator) = default;
};

template <class R>
concept can_binary_find = requires(R&& r) { stlab::binary_find(std::forward<R>(r), 2); };

template <class R>
concept can_find_range = requires(R&& r) { stlab::find_range(std::forward<R>(r), 2); };

template <class R>
concept can_rotate = requires(R&& r) { stlab::rotate(std::forward<R>(r), std::ranges::begin(r)); };

template <class R>
concept can_slide = requires(R&& r) {
    stlab::slide(std::forward<R>(r),
                 std::ranges::subrange(std::ranges::begin(r), std::ranges::end(r)),
                 std::ranges::begin(r));
};

template <class R>
concept can_slide_subrange =
    requires(R&& r) { stlab::slide(std::forward<R>(r), std::ranges::begin(r)); };

static_assert(!can_binary_find<std::vector<int>>);
static_assert(can_binary_find<std::vector<int>&>);
static_assert(!can_slide<std::vector<int>>);
static_assert(can_slide<std::vector<int>&>);
static_assert(!can_slide_subrange<std::vector<int>>);
static_assert(can_slide_subrange<std::vector<int>&>);
static_assert(!can_slide_subrange<std::forward_list<int>&>);
static_assert(!can_find_range<std::vector<int>>);
static_assert(!can_rotate<std::vector<int>>);
static_assert(std::random_access_iterator<short_difference_iterator<int>>);
static_assert(stlab::reduction_operation<std::plus<int>, int>);
static_assert(stlab::reduction_operation<mutable_left_plus, int>);
static_assert(!stlab::reduction_operation<std::negate<int>, int>);
static_assert(stlab::nonzero_reducible<std::plus<int>, int*>);
static_assert(!stlab::nonzero_reducible<std::negate<int>, int*>);

} // namespace

TEST_CASE("binary_find uses ordering equivalence and first matching position") {
    std::array values{keyed{.key = 1, .identity = 0}, keyed{.key = 2, .identity = 1},
                      keyed{.key = 2, .identity = 2}, keyed{.key = 4, .identity = 3}};
    CHECK(stlab::binary_find(values, keyed{2, 9}, key_less{}) == values.begin() + 1);
    CHECK(stlab::binary_find(values, 4, std::less<>{}, &keyed::key) == values.begin() + 3);
    CHECK(stlab::binary_find(values, 3, std::less<>{}, &keyed::key) == values.end());
    std::forward_list<int> forward{1, 3, 5};
    CHECK(*stlab::binary_find(forward, 3) == 3);
    CHECK(stlab::binary_find(forward, 0) == forward.end());
    std::array<int, 0> empty{};
    CHECK(stlab::binary_find(empty, 1) == empty.end());
}

TEST_CASE("bounded and sentinel copies stop at the right boundary") {
    // Built-in arrays exercise pointer and array-range overloads.
    // NOLINTBEGIN(modernize-avoid-c-arrays)
    int source[]{1, 2, 3, 4};
    int destination[]{9, 9};
    auto result = stlab::copy_bounded(std::begin(source), std::end(source),
                                      short_difference_iterator<int>{destination},
                                      short_difference_iterator<int>{destination + 2});
    CHECK(result.first == source + 2);
    CHECK(result.second.pointer == destination + 2);
    CHECK(std::ranges::equal(destination, std::array{1, 2}));
    int larger[6]{};
    CHECK(stlab::copy_bounded(source, larger).second == larger + 4);
    CHECK(stlab::copy_bounded(source, source, larger, larger + 6).first == source);
    CHECK(stlab::copy_bounded(source, source + 4, larger, larger).first == source);
    std::istringstream input{"5 6 7"};
    auto input_result = stlab::copy_bounded(std::istream_iterator<int>{input},
                                            std::istream_iterator<int>{}, larger, larger + 2);
    CHECK(larger[0] == 5);
    CHECK(larger[1] == 6);
    CHECK(*input_result.first == 7);
    const char text[]{"abc"};
    std::string copied;
    auto sentinel_result = stlab::copy_sentinel(text, std::back_inserter(copied));
    CHECK(copied == "abc");
    CHECK(sentinel_result.first == text + 3);
    CHECK(stlab::copy_sentinel(source, larger, 3).first == source + 2);
    CHECK(stlab::copy_sentinel(source, larger, 1).first == source);
    // NOLINTEND(modernize-avoid-c-arrays)
}

TEST_CASE("filter permits zero or multiple outputs and position traversal exposes iterators") {
    std::istringstream input{"1 2 3"};
    std::vector<int> result;
    stlab::filter(std::ranges::istream_view<int>(input), std::back_inserter(result),
                  [](int value, auto output) -> auto {
                      if (value % 2) {
                          *output++ = value;
                          *output++ = -value;
                      }
                      return output;
                  });
    CHECK(result == std::vector<int>{1, -1, 3, -3});
    std::array<int, 0> empty{};
    int calls = 0;
    stlab::filter(empty, result.begin(), [&](int, auto output) -> auto {
        ++calls;
        return output;
    });
    CHECK(calls == 0);
    stlab::for_each_position(result, [](auto& position) -> auto { *position *= 2; });
    CHECK(result == std::vector<int>{2, -2, 6, -6});
    stlab::for_each_position(empty, [&](auto) -> auto { ++calls; });
    CHECK(calls == 0);
    std::istringstream positions{"2 3"};
    int total = 0;
    stlab::for_each_position(std::ranges::istream_view<int>(positions),
                             [&](auto& position) -> auto { total += *position; });
    CHECK(total == 5);
    std::vector<int> written;
    stlab::for_each_position(std::counted_iterator{std::back_inserter(written), 2},
                             std::default_sentinel, [](auto& position) -> auto { *position = 7; });
    CHECK(written == std::vector<int>{7, 7});
}

TEST_CASE("find helpers identify the first maximal matching run") {
    std::forward_list<int> values{1, 2, 2, 3, 2};
    CHECK(*stlab::find_not(values, 1) == 2);
    auto run = stlab::find_range(values, 2);
    CHECK(std::distance(run.first, run.second) == 2);
    CHECK(*run.second == 3);
    auto odds = stlab::find_range_if(values, [](int x) -> bool { return x % 2 != 0; });
    CHECK(odds.first == values.begin());
    CHECK(std::distance(odds.first, odds.second) == 1);
    CHECK(stlab::find_range(values, 7) == std::pair{values.end(), values.end()});
    std::array all{2, 2};
    CHECK(stlab::find_not(all, 2) == all.end());
    CHECK(stlab::find_range(all, 2) == std::pair{all.begin(), all.end()});
    std::array<int, 0> empty{};
    CHECK(stlab::find_range(empty, 1) == std::pair{empty.end(), empty.end()});
    std::istringstream input{"1 1 4"};
    auto view = std::ranges::istream_view<int>(input);
    CHECK(*stlab::find_not(view, 1) == 4);
}

TEST_CASE("find_range_if tests each element only once") {
    std::array values{1, 2, 2, 3};
    int calls = 0;
    auto result = stlab::find_range_if(values, [&](int value) -> bool {
        ++calls;
        return value == 2;
    });
    CHECK(result == std::pair{values.begin() + 1, values.begin() + 3});
    CHECK(calls == 4);
}

TEST_CASE("binary_find retains the end found while measuring an unsized range") {
    std::array<int, 128> values;
    std::iota(values.begin(), values.end(), 0);
    std::size_t increments = 0;
    counted_forward_iterator first{.current = values.data(), .increments = &increments};
    auto result =
        stlab::binary_find(first, counted_forward_sentinel{values.data() + values.size()}, -1);
    CHECK(result.current == values.data() + values.size());
    CHECK(increments <= 2 * values.size());
}

TEST_CASE("binary_find handles hits and misses with a distinct unsized sentinel") {
    std::array values{1, 2, 2, 4};
    std::size_t increments = 0;
    counted_forward_iterator first{.current = values.data(), .increments = &increments};
    counted_forward_sentinel last{values.data() + values.size()};
    CHECK(stlab::binary_find(first, last, 2).current == values.data() + 1);
    CHECK(stlab::binary_find(first, last, 3).current == values.data() + values.size());
    CHECK(stlab::binary_find(first, last, 5).current == values.data() + values.size());
    CHECK(stlab::binary_find(first, counted_forward_sentinel{values.data()}, 1).current ==
          values.data());
}

TEST_CASE("find helpers preserve mutable element references") {
    std::array values{mutable_equal{1}, mutable_equal{2}, mutable_equal{2}, mutable_equal{3}};
    CHECK(stlab::find_not(values, 1) == values.begin() + 1);
    CHECK(stlab::find_range(values, 2) == std::pair{values.begin() + 1, values.begin() + 3});
}

TEST_CASE("gather stably surrounds the pivot") {
    std::vector<int> values{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    auto even = [](int x) -> bool { return x % 2 == 0; };
    auto gathered = stlab::gather(values, values.begin() + 4, even);
    CHECK(values == std::vector<int>{1, 3, 0, 2, 4, 6, 8, 5, 7, 9});
    CHECK(gathered == std::pair{values.begin() + 2, values.begin() + 7});
    CHECK(stlab::gather(values, values.begin(), [](int) -> bool { return false; }) ==
          std::pair{values.begin(), values.begin()});
    CHECK(stlab::gather(values, values.end(), [](int) -> bool { return true; }) ==
          std::pair{values.begin(), values.end()});
    values.clear();
    CHECK(stlab::gather(values, values.begin(), even) == std::pair{values.end(), values.end()});
}

TEST_CASE("gather accepts a predicate on mutable element references") {
    std::vector<int> values{1, 2, 3, 4};
    auto is_even = [](int& value) -> bool { return value % 2 == 0; };
    auto gathered = stlab::gather(values, values.begin() + 2, is_even);
    CHECK(values == std::vector<int>{1, 2, 4, 3});
    CHECK(gathered == std::pair{values.begin() + 1, values.begin() + 3});
}

TEST_CASE("iota returns its next value and identities and other_of retain their semantics") {
    std::array<int, 3> values{};
    CHECK(stlab::iota(values, 4) == 7);
    CHECK(values == std::array{4, 5, 6});
    CHECK(stlab::iota(values.begin(), values.begin(), 8) == 8);
    std::vector<int> appended;
    CHECK(stlab::iota(std::counted_iterator{std::back_inserter(appended), 2}, std::default_sentinel,
                      9) == 11);
    CHECK(appended == std::vector<int>{9, 10});
    // Typed functors select the corresponding identity_element specializations.
    // NOLINTNEXTLINE(modernize-use-transparent-functors)
    CHECK(stlab::identity_element<std::plus<int>>{}() == 0);
    // NOLINTNEXTLINE(modernize-use-transparent-functors)
    CHECK(stlab::identity_element<std::multiplies<int>>{}() == 1);
    std::pair pair{2, 3};
    CHECK(&stlab::other_of(pair, 2) == &pair.second);
    CHECK(&stlab::other_of(pair, 3, std::equal_to<>{}) == &pair.first);
}

TEST_CASE("other_of borrows the opposite element of a tuple or array") {
    std::tuple values{2, 3};
    CHECK(&stlab::other_of(values, 2) == &std::get<1>(values));
    stlab::other_of(values, 3) = 4;
    CHECK(std::get<0>(values) == 4);

    const std::tuple equal_values{5, 5};
    CHECK(&stlab::other_of(equal_values, 5) == &std::get<1>(equal_values));

    std::array array{6, 7};
    CHECK(&stlab::other_of(array, 7) == &array[0]);
}

TEST_CASE("stable reference selection preserves identity across every key arrangement") {
    for (int a = 0; a != 3; ++a)
        for (int b = 0; b != 3; ++b)
            for (int c = 0; c != 3; ++c) {
                std::array values{keyed{.key = a, .identity = 0}, keyed{.key = b, .identity = 1},
                                  keyed{.key = c, .identity = 2}};
                std::array order{&values[0], &values[1], &values[2]};
                std::ranges::stable_sort(order,
                                         [](auto x, auto y) -> auto { return x->key < y->key; });
                auto& [x, y, z] = values;
                CHECK(&stlab::select_0_2(x, y, key_less{}) == (b < a ? &y : &x));
                CHECK(&stlab::select_1_2(x, y, key_less{}) == (b < a ? &x : &y));
                CHECK(&stlab::min(x, y, key_less{}) == (b < a ? &y : &x));
                CHECK(&stlab::max(x, y, key_less{}) == (b < a ? &x : &y));
                CHECK(&stlab::select_1_3(x, y, z, key_less{}) == order[1]);
                CHECK(&stlab::median(x, y, z, key_less{}) == order[1]);
                if (a <= b) CHECK(&stlab::select_1_3_ab(x, y, z, key_less{}) == order[1]);
                if (a <= c) CHECK(&stlab::select_1_3_ac(x, y, z, key_less{}) == order[1]);
                CHECK(&stlab::clamp_unordered(y, x, z, key_less{}) == order[1]);
            }
    int a = 1, b = 2, c = 3;
    stlab::min(a, b) = 0;
    stlab::max(a, b) = 4;
    stlab::median(a, b, c) = 5;
    CHECK(a == 0);
    CHECK(b == 4);
    CHECK(c == 5);
    const int low = 1, middle = 2, high = 3;
    CHECK(&stlab::median(low, middle, high) == &middle);
    CHECK(&stlab::min(low, middle) == &low);
    CHECK(&stlab::max(low, middle) == &middle);
    CHECK(&stlab::clamp_unordered(middle, high, low) == &middle);
}

TEST_CASE("mutable clamp borrows bounds only outside them and preserves equivalent input") {
    keyed low{.key = 1, .identity = 0}, value{.key = 1, .identity = 1},
        high{.key = 3, .identity = 2};
    CHECK(&stlab::clamp(value, low, high, key_less{}) == &value);
    value.key = 0;
    CHECK(&stlab::clamp(value, low, high, key_less{}) == &low);
    value.key = 4;
    CHECK(&stlab::clamp(value, low, high, key_less{}) == &high);
    int a = 0, b = 1, c = 2;
    stlab::clamp(a, b, c) = 9;
    CHECK(b == 9);
}

TEST_CASE("clamp borrows const arguments without requiring mutability") {
    const int low = 1, high = 3, below = 0, inside = 2, above = 4, equal = 1;
    static_assert(std::same_as<decltype(stlab::clamp(inside, low, high)), const int&>);
    CHECK(&stlab::clamp(below, low, high) == &low);
    CHECK(&stlab::clamp(inside, low, high) == &inside);
    CHECK(&stlab::clamp(above, low, high) == &high);
    CHECK(&stlab::clamp(equal, low, high) == &equal);
}

TEST_CASE("balanced reduction preserves operand order and binary-counter grouping") {
    std::vector<std::string> values{"a", "", "b", "c", "d", "e", "f", "g"};
    CHECK(stlab::reduce_nonzeros(values, std::plus<>{}, std::string{}) == "abcdefg");
    CHECK(stlab::reduce_balanced(values, std::plus<>{}, std::string{}) == "abcdefg");
    std::vector<std::pair<std::string, std::string>> combinations;
    auto concatenation = [&](const std::string& a, const std::string& b) -> std::string {
        combinations.emplace_back(a, b);
        return a + b;
    };
    CHECK(stlab::reduce_balanced(values, concatenation, std::string{}) == "abcdefg");
    CHECK(combinations ==
          std::vector<std::pair<std::string, std::string>>{
              {"a", "b"}, {"c", "d"}, {"ab", "cd"}, {"e", "f"}, {"ef", "g"}, {"abcd", "efg"}});
    combinations.clear();
    std::vector<std::string> slots{"a", "bc"};
    CHECK(stlab::add_to_counter(slots.begin(), slots.end(), concatenation, std::string{"d"},
                                std::string{}) == "bcad");
    CHECK(combinations ==
          std::vector<std::pair<std::string, std::string>>{{"a", "d"}, {"bc", "ad"}});
    CHECK(slots == std::vector<std::string>{"", ""});
    CHECK(stlab::add_to_counter(slots, concatenation, std::string{"x"}, std::string{}).empty());
    CHECK(slots[0] == "x");
    CHECK(stlab::add_to_counter(slots, concatenation, std::string{}, std::string{}).empty());
    CHECK(slots[0] == "x");
    std::array<int, 0> empty{};
    CHECK(stlab::reduce_balanced(empty, std::plus<int>{}) == 0);
    CHECK(stlab::reduce_nonzeros(empty, std::multiplies<int>{}) == 1);
    std::istringstream input{"0 1 2 3 4"};
    CHECK(stlab::reduce_balanced(std::ranges::istream_view<int>(input), std::plus<int>{}) == 10);
    std::istringstream sparse{"0 2 0 3"};
    CHECK(stlab::reduce_nonzeros(std::ranges::istream_view<int>(sparse), std::plus<int>{}) == 5);
    std::array zeros{0, 0};
    CHECK(stlab::reduce_nonzeros(zeros, std::plus<int>{}) == 0);
    std::vector<std::pair<int, int>> integer_combinations;
    std::array cancelling{1, -1, 0, 2};
    CHECK(stlab::reduce_nonzeros(
              cancelling,
              [&](int a, int b) -> int {
                  integer_combinations.emplace_back(a, b);
                  return a + b;
              },
              0) == 2);
    CHECK(integer_combinations == std::vector<std::pair<int, int>>{{1, -1}, {0, 2}});
}

TEST_CASE("balanced reduction accepts an operation requiring a mutable left operand") {
    std::array values{1, 2, 3, 4, 5, 6, 7};
    CHECK(stlab::reduce_balanced(values, mutable_left_plus{}, 0) == 28);
}

TEST_CASE("reductions accept mutable-left operations with proxy counter slots") {
    std::vector<bool> slots{true, true};
    CHECK(stlab::add_to_counter(slots, mutable_left_or{}, true, false));
    CHECK(slots == std::vector<bool>{false, false});
    std::array values{true, false, true};
    CHECK(stlab::reduce_balanced(values, mutable_left_or{}, false));
}

TEST_CASE("counter accepts a proxy writable without const assignment") {
    // The proxy iterator below borrows contiguous bool storage.
    // NOLINTNEXTLINE(modernize-avoid-c-arrays)
    bool slots[]{true, true};
    CHECK(stlab::add_to_counter(bool_proxy_iterator{slots}, bool_proxy_iterator{slots + 2},
                                mutable_left_or{}, true, false));
    CHECK_FALSE(slots[0]);
    CHECK_FALSE(slots[1]);
    slots[0] = slots[1] = true;
    auto range = std::ranges::subrange(bool_proxy_iterator{slots}, bool_proxy_iterator{slots + 2});
    CHECK(stlab::add_to_counter(range, mutable_left_or{}, true, false));
    CHECK_FALSE(slots[0]);
    CHECK_FALSE(slots[1]);
}

TEST_CASE("rotate returns old and new middle positions in sequence order for forward iterators") {
    for (int size = 0; size != 8; ++size)
        for (int split = 0; split <= size; ++split) {
            std::forward_list<int> values;
            for (int n = size; n != 0; --n)
                values.push_front(n - 1);
            auto middle = std::next(values.begin(), split);
            auto result = stlab::rotate(values, middle);
            CHECK(std::distance(values.begin(), result.first) == std::min(split, size - split));
            CHECK(std::distance(values.begin(), result.second) == std::max(split, size - split));
            std::vector<int> expected(static_cast<std::size_t>(size));
            stlab::iota(expected, 0);
            std::ranges::rotate(expected, expected.begin() + split);
            CHECK(std::ranges::equal(values, expected));
        }
}

TEST_CASE("advance_to_first_position stops at the earliest reachable position") {
    std::array values{0, 1, 2, 3, 4};
    std::size_t increments = 0;
    counted_forward_iterator current{.current = values.data() + 1, .increments = &increments};
    counted_forward_iterator earlier{.current = values.data(), .increments = &increments};
    counted_forward_iterator later{.current = values.data() + 4, .increments = &increments};
    counted_forward_iterator nearest{.current = values.data() + 3, .increments = &increments};
    auto result = stlab::advance_to_first_position(current, earlier, later, nearest);
    CHECK(current.current == values.data() + 1);
    CHECK(result == nearest);
    CHECK(increments == 2);

    current = result;
    current = stlab::advance_to_first_position(current, later, current, nearest);
    CHECK(current == nearest);
    CHECK(increments == 2);

    current = stlab::advance_to_first_position(current, later);
    CHECK(current == later);
    CHECK(increments == 3);

    counted_forward_iterator end{.current = values.data() + values.size(),
                                 .increments = &increments};
    current = stlab::advance_to_first_position(current, end);
    CHECK(current == end);
    CHECK(increments == 4);

    result = stlab::advance_to_first_position(
        counted_forward_iterator{.current = values.data() + 4, .increments = &increments}, end);
    CHECK(result == end);
    CHECK(increments == 5);
}

TEST_CASE("slide moves each subrange to every position and returns its new bounds") {
    constexpr int n = 6;
    for (int first = 0; first <= n; ++first)
        for (int last = first; last <= n; ++last)
            for (int position = 0; position <= n; ++position) {
                std::vector<int> expected(n);
                std::iota(expected.begin(), expected.end(), 0);
                auto result_first = first;
                if (position < first || position > last) {
                    std::vector<int> selected(expected.begin() + first, expected.begin() + last);
                    expected.erase(expected.begin() + first, expected.begin() + last);
                    result_first = position < first ? position : position - (last - first);
                    expected.insert(expected.begin() + result_first, selected.begin(),
                                    selected.end());
                }

                auto check = [&](auto& values) -> auto {
                    auto begin = values.begin();
                    auto result = stlab::slide(
                        values,
                        std::ranges::subrange(std::next(begin, first), std::next(begin, last)),
                        std::next(begin, position));
                    CHECK(std::ranges::equal(values, expected));
                    CHECK(std::distance(values.begin(), result.begin()) == result_first);
                    CHECK(std::distance(values.begin(), result.end()) ==
                          result_first + last - first);
                };
                std::vector<int> random_access(n);
                std::iota(random_access.begin(), random_access.end(), 0);
                std::forward_list<int> forward(random_access.begin(), random_access.end());
                std::list<int> bidirectional(random_access.begin(), random_access.end());
                check(random_access);
                check(forward);
                check(bidirectional);

                std::iota(random_access.begin(), random_access.end(), 0);
                auto result =
                    stlab::slide(random_access.begin() + first, random_access.begin() + last,
                                 random_access.begin() + position);
                CHECK(random_access == expected);
                CHECK(result.begin() == random_access.begin() + result_first);
                CHECK(result.end() == random_access.begin() + result_first + (last - first));

                std::iota(random_access.begin(), random_access.end(), 0);
                auto result_from_subrange =
                    stlab::slide(std::ranges::subrange(random_access.begin() + first,
                                                       random_access.begin() + last),
                                 random_access.begin() + position);
                CHECK(random_access == expected);
                CHECK(result_from_subrange.begin() == random_access.begin() + result_first);
                CHECK(result_from_subrange.end() ==
                      random_access.begin() + result_first + (last - first));
            }
}

TEST_CASE("slide accepts a random-access subrange with a distinct sentinel") {
    std::array values{0, 1, 2, 3, 4};
    auto selected = std::ranges::subrange(values.data() + 1, pointer_sentinel{values.data() + 3});
    auto result = stlab::slide(selected, values.data() + 5);
    CHECK(values == std::array{0, 3, 4, 1, 2});
    CHECK(result.begin() == values.data() + 3);
    CHECK(result.end() == values.data() + 5);
}

TEST_CASE("slide does not move elements when the position lies in the subrange") {
    int moves = 0;
    std::array values{slide_value{0, moves}, slide_value{1, moves}, slide_value{2, moves},
                      slide_value{3, moves}};
    for (int position = 1; position <= 3; ++position) {
        auto result =
            stlab::slide(values.begin() + 1, values.begin() + 3, values.begin() + position);
        CHECK(result.begin() == values.begin() + 1);
        CHECK(result.end() == values.begin() + 3);
        auto subrange = std::ranges::subrange(values.begin() + 1, values.begin() + 3);
        auto range_result = stlab::slide(subrange, values.begin() + position);
        CHECK(range_result.begin() == values.begin() + 1);
        CHECK(range_result.end() == values.begin() + 3);
    }
    CHECK(moves == 0);
    auto result = stlab::slide(values.begin() + 1, values.begin() + 3, values.begin());
    CHECK(result.begin() == values.begin());
    CHECK(result.end() == values.begin() + 2);
    CHECK(values[0].value == 1);
    CHECK(values[1].value == 2);
    CHECK(values[2].value == 0);
    CHECK(values[3].value == 3);
}

TEST_CASE("slide accepts a forward range with a distinct sentinel") {
    std::array values{0, 1, 2, 3, 4};
    std::size_t increments = 0;
    counted_forward_iterator first{.current = values.data(), .increments = &increments};
    auto range =
        std::ranges::subrange(first, counted_forward_sentinel{values.data() + values.size()});
    auto selected = std::ranges::subrange(
        counted_forward_iterator{.current = values.data() + 1, .increments = &increments},
        counted_forward_iterator{.current = values.data() + 3, .increments = &increments});
    auto result = stlab::slide(
        range, selected,
        counted_forward_iterator{.current = values.data() + 5, .increments = &increments});
    CHECK(values == std::array{0, 3, 4, 1, 2});
    CHECK(result.begin().current == values.data() + 3);
    CHECK(result.end().current == values.data() + 5);
}

TEST_CASE("rotate avoids a separate length scan for forward iterators") {
    std::array<int, 128> values;
    std::iota(values.begin(), values.end(), 0);
    std::size_t increments = 0;
    counted_forward_iterator first{.current = values.data(), .increments = &increments};
    counted_forward_iterator middle{.current = values.data() + 64, .increments = &increments};

    auto result = stlab::rotate(first, middle, counted_forward_sentinel{values.data() + 128});

    CHECK(result.first.current == values.data() + 64);
    CHECK(result.second.current == values.data() + 64);
    CHECK(increments <= 192);
    CHECK(values.front() == 64);
    CHECK(values.back() == 63);
}

TEST_CASE("rotate handles every small split with distinct sentinels and bidirectional iterators") {
    for (int size = 0; size != 16; ++size)
        for (int split = 0; split <= size; ++split) {
            std::vector<int> expected(static_cast<std::size_t>(size));
            std::iota(expected.begin(), expected.end(), 0);
            std::array<int, 16> values{};
            std::ranges::copy(expected, values.begin());
            std::list<int> bidirectional(expected.begin(), expected.end());
            std::ranges::rotate(expected, expected.begin() + split);

            std::size_t increments = 0;
            counted_forward_iterator first{.current = values.data(), .increments = &increments};
            auto result = stlab::rotate(first,
                                        counted_forward_iterator{.current = values.data() + split,
                                                                 .increments = &increments},
                                        counted_forward_sentinel{values.data() + size});
            CHECK(result.first.current == values.data() + std::min(split, size - split));
            CHECK(result.second.current == values.data() + std::max(split, size - split));
            CHECK(std::ranges::equal(std::ranges::subrange(values.begin(), values.begin() + size),
                                     expected));

            auto bidirectional_result =
                stlab::rotate(bidirectional, std::next(bidirectional.begin(), split));
            CHECK(std::distance(bidirectional.begin(), bidirectional_result.first) ==
                  std::min(split, size - split));
            CHECK(std::distance(bidirectional.begin(), bidirectional_result.second) ==
                  std::max(split, size - split));
            CHECK(std::ranges::equal(bidirectional, expected));
        }
}

TEST_CASE("strict sortedness rejects adjacent equivalence unlike standard sortedness") {
    std::array values{1, 2, 2, 3};
    CHECK(stlab::strictly_sorted_until(values) == values.begin() + 2);
    CHECK_FALSE(stlab::is_strictly_sorted(values));
    CHECK(std::ranges::is_sorted(values));
    std::forward_list<int> increasing{1, 2, 3};
    CHECK(stlab::is_strictly_sorted(increasing));
    std::array decreasing{3, 2, 1};
    CHECK(stlab::is_strictly_sorted(decreasing, std::greater<>{}));
    std::array projected{keyed{.key = 1, .identity = 0}, keyed{.key = 2, .identity = 1}};
    CHECK(stlab::is_strictly_sorted(projected, std::less<>{}, &keyed::key));
    std::array<int, 0> empty{};
    CHECK(stlab::strictly_sorted_until(empty) == empty.end());
    CHECK(stlab::is_strictly_sorted(empty));
    std::array singleton{1};
    CHECK(stlab::is_strictly_sorted(singleton));
}

TEST_CASE("strict sortedness accepts a projection on mutable element references") {
    std::array values{keyed{.key = 1, .identity = 0}, keyed{.key = 2, .identity = 1},
                      keyed{.key = 2, .identity = 2}};
    auto key = [](keyed& value) -> int { return value.key; };
    CHECK(stlab::strictly_sorted_until(values, std::less<>{}, key) == values.begin() + 2);
}
