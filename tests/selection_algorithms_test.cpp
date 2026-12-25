#include <doctest/doctest.h>

#include <initializer_list>
#include <stlab/algorithm/selection_algorithms.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <forward_list>
#include <functional>
#include <iterator>
#include <limits>
#include <numeric>
#include <ranges>
#include <span>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

template <class State>
concept explicit_selection_state = requires(int* p, State state) {
    stlab::selection_combine(p, p, p, p, p, state, state, std::logical_or<>{}, std::less<>{});
};

static_assert(explicit_selection_state<stlab::selection_state>);
static_assert(!explicit_selection_state<bool>);
static_assert(!explicit_selection_state<int>);

template <class T>
concept measurable_selection = requires(std::vector<T>& boundaries, T endpoint) {
    stlab::selection_measure(boundaries, endpoint, endpoint);
};

template <class R>
concept borrowed_selection_lookup = requires(R&& range) {
    stlab::selection_lower_bound(std::forward<R>(range), 1);
    stlab::selection_upper_bound(std::forward<R>(range), 1);
};

static_assert(measurable_selection<double>);
static_assert(!measurable_selection<std::string>);
static_assert(borrowed_selection_lookup<std::vector<int>&>);
static_assert(!borrowed_selection_lookup<std::vector<int>>);

TEST_CASE("offset algorithms accept plain boundary ranges and explicit enum states") {
    std::array boundaries{1, 3, 4};
    std::array original{0, 1, 2, 3, 4};
    std::vector<int> output;
    stlab::selection_copy(boundaries, original, std::back_inserter(output));
    CHECK(output == std::vector<int>{1, 2, 4});
    CHECK(stlab::selection_size(boundaries, original) == 3);
    output.clear();
    stlab::selection_copy(boundaries, original, std::back_inserter(output),
                          stlab::selection_state::selected);
    CHECK(output == std::vector<int>{0, 3});
    CHECK(stlab::selection_size(boundaries, original, stlab::selection_state::selected) == 2);
    int total = 0;
    stlab::selection_for_each(boundaries, original, [&](int value) -> void { total += value; });
    CHECK(total == 7);
    std::array<int, 5> no{};
    std::array<int, 5> yes{};
    auto split = stlab::selection_partition_copy(boundaries, original, no.begin(), yes.begin());
    CHECK(split.first == no.begin() + 2);
    CHECK(split.second == yes.begin() + 3);
    CHECK(std::vector<int>(no.begin(), split.first) == std::vector<int>{0, 3});
    CHECK(std::vector<int>(yes.begin(), split.second) == std::vector<int>{1, 2, 4});
    auto values = original;
    auto partition = stlab::selection_stable_partition(boundaries, values);
    CHECK(values == std::array{0, 3, 1, 2, 4});
    CHECK(partition == values.begin() + 2);
    values = original;
    auto gathered =
        stlab::selection_gather(boundaries, values, 2, stlab::selection_state::selected);
    CHECK(values == std::array{1, 0, 3, 2, 4});
    CHECK(gathered == std::pair(values.begin() + 1, values.begin() + 3));
}

TEST_CASE("selection construction coalesces string values with a custom successor") {
    std::vector<std::string> values{"ab", "abc", "ad"};
    std::vector<std::string> boundaries;
    int calls = 0;
    auto next = [&](const std::string& value) -> std::string {
        ++calls;
        if (value == "ab") return {"abc"};
        if (value == "abc") return {"ac"};
        return {"ae"};
    };
    auto output = stlab::selection_from_values(values, std::back_inserter(boundaries), next);
    CHECK(boundaries == std::vector<std::string>{"ab", "ac", "ad", "ae"});
    CHECK(calls == 3);
    *output = "af";
    CHECK(boundaries.back() == "af");
    boundaries.clear();
    values.clear();
    stlab::selection_from_values(values.begin(), values.end(), std::back_inserter(boundaries),
                                 next);
    CHECK(boundaries.empty());
    CHECK(calls == 3);
}

TEST_CASE("selection construction supports move-only coordinates") {
    struct coordinate {
        int value;
        explicit coordinate(int x) : value(x) {}
        coordinate(coordinate&&) = default;
        auto operator=(coordinate&&) -> coordinate& = default;
    };
    std::array values{coordinate{1}, coordinate{2}, coordinate{4}};
    std::vector<coordinate> boundaries;
    stlab::selection_from_values(
        std::make_move_iterator(values.begin()), std::make_move_iterator(values.end()),
        std::back_inserter(boundaries),
        [](const coordinate& x) -> coordinate { return coordinate{x.value + 1}; },
        [](const coordinate& a, const coordinate& b) -> bool { return a.value < b.value; });
    REQUIRE(boundaries.size() == 4);
    CHECK(boundaries[0].value == 1);
    CHECK(boundaries[1].value == 3);
    CHECK(boundaries[2].value == 4);
    CHECK(boundaries[3].value == 5);
}

TEST_CASE("selection construction supports single-pass values and ordering equivalence") {
    struct key {
        int value;
    };
    std::array values{key{1}, key{2}, key{4}};
    std::vector<key> boundaries;
    stlab::selection_from_values(
        values.begin(), values.end(), std::back_inserter(boundaries),
        [](const key& value) -> key { return key{value.value + 1}; },
        [](const key& a, const key& b) -> bool { return a.value < b.value; });
    REQUIRE(boundaries.size() == 4);
    CHECK(boundaries[0].value == 1);
    CHECK(boundaries[1].value == 3);
    CHECK(boundaries[2].value == 4);
    CHECK(boundaries[3].value == 5);
    std::istringstream input{"a b"};
    auto strings = std::ranges::istream_view<std::string>(input);
    std::vector<std::string> result;
    stlab::selection_from_values(strings, std::back_inserter(result),
                                 [](const std::string& x) -> std::string { return x + "x"; });
    CHECK(result == std::vector<std::string>{"a", "ax", "b", "bx"});
    std::array floating{4.25, 4.5, 7.25};
    std::vector<double> output;
    stlab::selection_from_values(floating, std::back_inserter(output),
                                 [](double x) -> double { return x + 0.25; });
    CHECK(output == std::vector<double>{4.25, 4.75, 7.25, 7.5});
}

TEST_CASE("string selection queries use ordering without coordinate arithmetic") {
    const std::vector<std::string> boundaries{"ab", "abc", "ac"};
    CHECK(stlab::selection_contains(boundaries, std::string("ab")));
    CHECK_FALSE(stlab::selection_contains(boundaries, std::string("abc")));
    CHECK(stlab::selection_contains(boundaries, std::string("ac")));
    CHECK(stlab::selection_lower_bound(boundaries, std::string("abc")) ==
          std::pair(boundaries.begin() + 1, std::ptrdiff_t{1}));
    CHECK(stlab::selection_upper_bound(boundaries, std::string("abc")) ==
          std::pair(boundaries.begin() + 2, std::ptrdiff_t{2}));
    auto interval = stlab::selection_find_interval(boundaries, std::string("aa"), std::string("ad"),
                                                   std::string("abc"));
    CHECK(interval.first == "abc");
    CHECK(interval.last == "ac");
    CHECK(interval.state == stlab::selection_state::unselected);
    auto clipped = stlab::selection_find_interval(boundaries, std::string("aba"),
                                                  std::string("abb"), std::string("aba"));
    CHECK(clipped.first == "aba");
    CHECK(clipped.last == "abb");
    CHECK(clipped.state == stlab::selection_state::selected);
    std::vector<std::pair<std::string, std::string>> intervals;
    stlab::selection_for_each_interval(
        boundaries, std::string("aa"), std::string("ad"),
        [&](const auto& a, const auto& b) -> auto { intervals.emplace_back(a, b); });
    CHECK(intervals ==
          std::vector<std::pair<std::string, std::string>>{{"ab", "abc"}, {"ac", "ad"}});
}

TEST_CASE("floating selection intervals preserve exact boundary membership") {
    const std::array boundaries{4.3, 6.0, 7.35};
    CHECK(stlab::selection_contains(boundaries, 4.3));
    CHECK_FALSE(stlab::selection_contains(boundaries, 6.0));
    CHECK(stlab::selection_contains(boundaries, 7.35));
    auto interval = stlab::selection_find_interval(boundaries, 0.0, 10.0, 6.0);
    CHECK(interval.first == 6.0);
    CHECK(interval.last == 7.35);
    CHECK(interval.state == stlab::selection_state::unselected);
    CHECK(stlab::selection_measure(boundaries, 5.0, 8.0) == doctest::Approx(1.65));
    CHECK(stlab::selection_measure(boundaries, 5.0, 8.0, std::less<>{},
                                   stlab::selection_state::selected) == doctest::Approx(1.35));
    std::forward_list<double> forward{4.3, 6.0, 7.35};
    auto [upper, count] = stlab::selection_upper_bound(forward, 6.0);
    CHECK(*upper == 7.35);
    CHECK(count == 2);
}

TEST_CASE("clipped interval traversal handles initial and final regions and callback state") {
    struct collector {
        std::vector<std::pair<int, int>> intervals;
        void operator()(int a, int b) { intervals.emplace_back(a, b); }
    };
    std::array boundaries{1, 3, 4};
    auto result = stlab::selection_for_each_interval(boundaries, 2, 6, collector{});
    CHECK(result.intervals == std::vector<std::pair<int, int>>{{2, 3}, {4, 6}});
    CHECK(stlab::selection_measure(boundaries, 2, 6) == 3);
    auto inverted = stlab::selection_for_each_interval(boundaries, 2, 6, collector{}, std::less<>{},
                                                       stlab::selection_state::selected);
    CHECK(inverted.intervals == std::vector<std::pair<int, int>>{{3, 4}});
    CHECK(stlab::selection_for_each_interval(boundaries, 3, 3, collector{}).intervals.empty());
    std::array<int, 0> empty{};
    CHECK(stlab::selection_for_each_interval(empty, 2, 6, collector{}).intervals.empty());
    CHECK(stlab::selection_for_each_interval(empty, 2, 6, collector{}, std::less<>{},
                                             stlab::selection_state::selected)
              .intervals == std::vector<std::pair<int, int>>{{2, 6}});
    auto universal = stlab::selection_find_interval(empty, 2, 6, 3, std::less<>{},
                                                    stlab::selection_state::selected);
    CHECK(universal.first == 2);
    CHECK(universal.last == 6);
    CHECK(universal.state == stlab::selection_state::selected);
    std::array descending{4, 3, 1};
    auto reversed =
        stlab::selection_for_each_interval(descending, 6, 0, collector{}, std::greater<>{});
    CHECK(reversed.intervals == std::vector<std::pair<int, int>>{{4, 3}, {1, 0}});
}

TEST_CASE("interval queries do not require coordinate equality") {
    struct key {
        int value;
    };
    std::array boundaries{key{1}, key{3}};
    auto less = [](const key& a, const key& b) -> bool { return a.value < b.value; };
    CHECK(stlab::selection_contains(boundaries, key{1}, less));
    auto interval = stlab::selection_find_interval(boundaries, key{0}, key{4}, key{1}, less);
    CHECK(interval.first.value == 1);
    CHECK(interval.last.value == 3);
    CHECK(interval.state == stlab::selection_state::selected);
    int calls = 0;
    stlab::selection_for_each_interval(
        boundaries, key{0}, key{4},
        [&](const key& a, const key& b) -> void {
            ++calls;
            CHECK(a.value == 1);
            CHECK(b.value == 3);
        },
        less);
    CHECK(calls == 1);
}

TEST_CASE("selection combine states resume streams with a move-only output") {
    struct output_iterator {
        using difference_type [[maybe_unused]] = std::ptrdiff_t;
        int* current;
        explicit output_iterator(int* p) : current(p) {}
        output_iterator(output_iterator&&) = default;
        auto operator=(output_iterator&&) -> output_iterator& = default;
        auto operator*() const -> int& { return *current; }
        auto operator++() -> output_iterator& {
            ++current;
            return *this;
        }
        void operator++(int) { ++current; }
    };
    std::array a{1, 3};
    std::array b{2, 4};
    std::array<int, 4> output{};
    using state = stlab::selection_state;
    auto first = stlab::selection_combine(a.begin(), a.begin() + 1, b.begin(), b.begin(),
                                          output_iterator(output.data()), state::unselected,
                                          state::unselected, std::logical_or<>{}, std::less<>{});
    CHECK(first.out.current == output.data() + 1);
    auto second = stlab::selection_combine(a.begin() + 1, a.end(), b.begin(), b.end(),
                                           std::move(first.out), first.left_state,
                                           first.right_state, std::logical_or<>{}, std::less<>{});
    CHECK(second.out.current == output.data() + 2);
    CHECK(std::vector<int>(output.data(), second.out.current) == std::vector<int>{1, 4});
    CHECK(second.initial_state == first.final_state);
    CHECK(second.final_state == state::unselected);
}

TEST_CASE("selection combine reports transitions and states for every Boolean function") {
    using state = stlab::selection_state;
    for (unsigned left_mask = 0; left_mask != 8; ++left_mask)
        for (unsigned right_mask = 0; right_mask != 8; ++right_mask)
            for (bool left_initial : {false, true})
                for (bool right_initial : {false, true})
                    for (unsigned table = 0; table != 16; ++table) {
                        std::vector<int> left;
                        std::vector<int> right;
                        for (int p = 0; p != 3; ++p) {
                            if ((left_mask >> p) & 1u) left.push_back(p);
                            if ((right_mask >> p) & 1u) right.push_back(p);
                        }
                        auto op = [table](bool a, bool b) -> bool {
                            return ((table >> (2 * unsigned(a) + unsigned(b))) & 1u) != 0;
                        };
                        bool a = left_initial;
                        bool b = right_initial;
                        const bool initial = op(a, b);
                        bool previous = initial;
                        bool all = initial;
                        bool any = initial;
                        bool intersects = a && b;
                        std::vector<int> expected;
                        for (int p = 0; p != 3; ++p) {
                            a = a != bool((left_mask >> p) & 1u);
                            b = b != bool((right_mask >> p) & 1u);
                            const bool current = op(a, b);
                            if (current != previous) expected.push_back(p);
                            previous = current;
                            all = all && current;
                            any = any || current;
                            intersects = intersects || (a && b);
                        }
                        const auto sa = left_initial ? state::selected : state::unselected;
                        const auto sb = right_initial ? state::selected : state::unselected;
                        std::vector<int> output;
                        auto result = stlab::selection_combine(
                            left.begin(), left.end(), right.begin(), right.end(),
                            std::back_inserter(output), sa, sb, op, std::less<>{});
                        CHECK(output == expected);
                        CHECK((result.left_state == state::selected) == a);
                        CHECK((result.right_state == state::selected) == b);
                        CHECK((result.initial_state == state::selected) == initial);
                        CHECK((result.final_state == state::selected) == previous);
                        CHECK(stlab::selection_all_of(left, right, op, std::less<>{}, sa, sb) ==
                              all);
                        CHECK(stlab::selection_any_of(left, right, op, std::less<>{}, sa, sb) ==
                              any);
                        CHECK(stlab::selection_intersects(left, right, std::less<>{}, sa, sb) ==
                              intersects);
                    }
}

TEST_CASE("ordered selection operations accept floating and string coordinates") {
    // The helper compares a binary operation with its expected boundary stream.
    // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
    auto check = []<class T>(std::vector<T> left, std::vector<T> right,
                             std::vector<T> expected) -> auto {
        std::vector<T> output;
        auto combined =
            stlab::selection_combine(left, right, std::back_inserter(output), std::logical_or<>{});
        CHECK(output == expected);
        CHECK(combined.initial_state == stlab::selection_state::unselected);
        CHECK(combined.final_state == stlab::selection_state::selected);
        CHECK(stlab::selection_intersects(left, right));
        CHECK_FALSE(stlab::selection_all_of(left, right, std::equal_to<>{}));
        CHECK(stlab::selection_any_of(left, right, std::logical_and<>{}));
        output.clear();
        stlab::selection_union(left, right, std::back_inserter(output));
        CHECK(output == expected);
        output.clear();
        stlab::selection_intersection(left, right, std::back_inserter(output));
        CHECK(output == right);
        output.clear();
        stlab::selection_difference(left, right, std::back_inserter(output));
        CHECK(output == std::vector<T>{left[0], right[0], right[1], left[1], left[2], right[2]});
        output.clear();
        stlab::selection_symmetric_difference(left, right, std::back_inserter(output));
        CHECK(output == std::vector<T>{left[0], right[0], right[1], left[1], left[2], right[2]});
        CHECK(stlab::selection_includes(left, right));
        CHECK_FALSE(stlab::selection_includes(right, left));
        output.clear();
        stlab::selection_union(left, right, std::back_inserter(output), std::less<>{},
                               stlab::selection_state::selected);
        CHECK(output == std::vector<T>{left[0], right[0], right[1], left[1], left[2], right[2]});
    };
    check(std::vector{4.3, 6.0, 7.35}, std::vector{4.5, 5.5, 8.0}, std::vector{4.3, 6.0, 7.35});
    check(std::vector<std::string>{"ab", "abc", "ac"}, std::vector<std::string>{"aba", "abb", "ad"},
          std::vector<std::string>{"ab", "abc", "ac"});
}

TEST_CASE("Boolean tests short circuit without consuming unnecessary boundaries") {
    std::istringstream a{"ab abc ac"};
    std::istringstream b{"aba abb ad"};
    auto left = std::ranges::istream_view<std::string>(a);
    auto right = std::ranges::istream_view<std::string>(b);
    int calls = 0;
    CHECK_FALSE(stlab::selection_all_of(left, right, [&](bool, bool) -> bool {
        ++calls;
        return false;
    }));
    CHECK(calls == 1);
    CHECK(*left.begin() == "abc");
    calls = 0;
    std::array<int, 0> empty{};
    CHECK(stlab::selection_any_of(empty, empty, [&](bool, bool) -> bool {
        ++calls;
        return true;
    }));
    CHECK(calls == 1);
}

TEST_CASE("selection combine consumes single pass string boundaries before advancing") {
    std::istringstream a{"ab abc ac"};
    std::istringstream b{"aba abb ad"};
    auto left = std::ranges::istream_view<std::string>(a);
    auto right = std::ranges::istream_view<std::string>(b);
    std::vector<std::string> output;
    auto result =
        stlab::selection_combine(left, right, std::back_inserter(output), std::logical_or<>{});
    CHECK(output == std::vector<std::string>{"ab", "abc", "ac"});
    CHECK(result.left_state == stlab::selection_state::selected);
    CHECK(result.right_state == stlab::selection_state::selected);
}

namespace selection_test {

/// A selection borrowing its boundary storage, initially unselected.
struct borrowed_selection : std::span<const std::size_t> {
    using std::span<const std::size_t>::span;
    /// Returns the state preceding every boundary.
    [[nodiscard]] auto start_selected() const -> bool { return false; }
};

} // namespace selection_test

template <>
inline constexpr bool std::ranges::enable_borrowed_range<selection_test::borrowed_selection> = true;

namespace {

/// A test selection whose offsets toggle its initial state.
template <class Storage = std::vector<std::size_t>>
struct selection {
    using value_type = std::size_t;
    Storage boundaries;
    bool initial{};

    /// Creates an empty boundary stream with the supplied initial state.
    explicit selection(bool state = false) : initial(state) {}
    /// Copies the supplied boundaries in O(B) time.
    selection(std::initializer_list<std::size_t> values, bool state = false) :
        boundaries(values), initial(state) {}
    /// Borrows the first mutable boundary.
    auto begin() { return boundaries.begin(); }
    /// Borrows the mutable end sentinel.
    auto end() { return boundaries.end(); }
    /// Borrows the first immutable boundary.
    [[nodiscard]] auto begin() const { return boundaries.begin(); }
    /// Borrows the immutable end sentinel.
    [[nodiscard]] auto end() const { return boundaries.end(); }
    /// Returns the state preceding every boundary.
    [[nodiscard]] auto start_selected() const -> bool { return initial; }
    /// Appends a boundary in amortized constant time for vector storage.
    void push_back(std::size_t value) { boundaries.push_back(value); }
};

static_assert(stlab::selection_range<selection<>>);
static_assert(!stlab::selection_range<std::vector<std::size_t>>);
static_assert(stlab::offset_selection<selection<>>);
static_assert(!stlab::offset_selection<std::vector<std::size_t>>);
static_assert(stlab::offset_selection<selection<std::vector<signed char>>>);
static_assert(stlab::offset_selection<selection<std::vector<unsigned char>>>);
static_assert(!stlab::offset_selection<selection<std::vector<bool>>>);
static_assert(!stlab::offset_selection<selection<std::vector<char>>>);
static_assert(!stlab::offset_selection<selection<std::vector<wchar_t>>>);
static_assert(!stlab::offset_selection<selection<std::vector<char8_t>>>);
static_assert(!stlab::offset_selection<selection<std::vector<char16_t>>>);
static_assert(!stlab::offset_selection<selection<std::vector<char32_t>>>);
static_assert(stlab::selection_result<selection<>>);
static_assert(!stlab::selection_result<selection_test::borrowed_selection>);

template <class T>
concept index_set_conversion_callable = requires(T* first, std::vector<int>& output) {
    stlab::selection_from_indices(first, first, std::back_inserter(output));
};

template <class T>
concept index_set_range_conversion_callable =
    requires(std::vector<T>& indices) { stlab::selection_from_indices<selection<>>(indices); };

template <class T>
concept selection_to_index_set_callable =
    requires(selection<>& s, T limit, std::vector<int>& output) {
        stlab::selection_to_indices(s, limit, std::back_inserter(output));
    };

template <class T>
concept stable_partition_callable = requires(T* boundaries, int* values) {
    stlab::selection_stable_partition(boundaries, boundaries, values, values, values);
};

static_assert(index_set_conversion_callable<int>);
static_assert(!index_set_conversion_callable<bool>);
static_assert(!index_set_conversion_callable<char>);
static_assert(index_set_range_conversion_callable<int>);
static_assert(!index_set_range_conversion_callable<bool>);
static_assert(!index_set_range_conversion_callable<char>);
static_assert(selection_to_index_set_callable<int>);
static_assert(!selection_to_index_set_callable<bool>);
static_assert(!selection_to_index_set_callable<char>);
static_assert(stable_partition_callable<int>);
static_assert(!stable_partition_callable<bool>);
static_assert(!stable_partition_callable<char>);

/// Whether boundary lookup can safely accept the supplied selection category.
template <class S>
concept boundary_lookup_callable =
    requires(S&& s) { stlab::selection_lower_bound(std::forward<S>(s), std::size_t{}); };

static_assert(boundary_lookup_callable<selection<>&>);
static_assert(boundary_lookup_callable<const selection<>&>);
static_assert(boundary_lookup_callable<selection_test::borrowed_selection>);
static_assert(boundary_lookup_callable<const selection_test::borrowed_selection>);
static_assert(!boundary_lookup_callable<selection<>>);
static_assert(!boundary_lookup_callable<const selection<>>);

/// An owning selection without const iteration or a value_type member.
struct mutable_selection {
    std::vector<std::size_t> boundaries;
    bool initial;
    /// Creates an empty boundary stream with the supplied initial state.
    explicit mutable_selection(bool state) : initial(state) {}
    /// Borrows the first boundary.
    auto begin() { return boundaries.begin(); }
    /// Borrows the end sentinel.
    auto end() { return boundaries.end(); }
    /// Returns the state preceding every boundary.
    auto start_selected() -> bool { return initial; }
    /// Appends a boundary in amortized constant time.
    void push_back(std::size_t& value) { boundaries.push_back(value); }
};

static_assert(stlab::selection_result<mutable_selection>);

struct index_proxy {
    const int* value;
    operator int() const { return *value; }
};

struct index_proxy_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    const int* value;
    auto operator*() const -> index_proxy { return {value}; }
    auto operator++() -> index_proxy_iterator& {
        ++value;
        return *this;
    }
    void operator++(int) { ++*this; }
    friend auto operator==(index_proxy_iterator left, index_proxy_iterator right) -> bool {
        return left.value == right.value;
    }
    friend auto operator!=(index_proxy_iterator left, index_proxy_iterator right) -> bool {
        return !(left == right);
    }
};

static_assert(std::input_iterator<index_proxy_iterator>);

namespace legacy_selection {

/// A selection whose namespace also declares a legacy selection operation.
struct container : selection<> {
    using selection<>::selection;
};

/// A retired legacy overload that must not intercept stlab's internal calls.
template <class I1, class I2, class O, class P, class C>
auto selection_operation(I1, I1, I2, I2, O, bool, bool, P, C) -> O = delete;

} // namespace legacy_selection

/// Returns the mathematical state at an offset by counting preceding toggles.
template <class S>
auto selected(const S& s, std::size_t offset) -> bool {
    auto count =
        std::ranges::count_if(s, [=](auto boundary) -> auto { return boundary <= offset; });
    return s.initial != (count % 2 != 0);
}

/// Makes one subset of the boundary positions [0, count).
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
auto make_selection(unsigned mask, unsigned count, bool initial) -> selection<> {
    selection<> result(initial);
    for (unsigned i = 0; i != count; ++i)
        if ((mask & (1u << i)) != 0) result.push_back(i);
    return result;
}

/// Counts all forward traversal performed through a borrowed iterator.
struct counted_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::forward_iterator_tag;
    int* current{};
    std::size_t* increments{};

    /// Borrows the current value.
    auto operator*() const -> int& { return *current; }
    /// Advances and records one forward increment.
    auto operator++() -> counted_iterator& {
        ++current;
        ++*increments;
        return *this;
    }
    /// Advances and returns the old position.
    auto operator++(int) -> counted_iterator {
        auto old = *this;
        ++*this;
        return old;
    }
    /// Returns whether both positions refer to the same element.
    friend auto operator==(counted_iterator a, counted_iterator b) -> bool {
        return a.current == b.current;
    }
};

struct counted_selection {
    counted_iterator first;
    counted_iterator last;
    bool initial{};

    [[nodiscard]] auto begin() const -> counted_iterator { return first; }
    [[nodiscard]] auto end() const -> counted_iterator { return last; }
    [[nodiscard]] auto start_selected() const -> bool { return initial; }
};

/// Counts all boundary access, traversal, comparison, and selection-state queries.
struct counted_boundary_selection {
    /// A borrowed forward boundary iterator charging each operation to its selection.
    struct iterator {
        using value_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;
        const std::size_t* current{};
        std::size_t* work{};

        /// Borrows the current boundary and records one read.
        auto operator*() const -> const std::size_t& {
            ++*work;
            return *current;
        }
        /// Advances and records one increment.
        auto operator++() -> iterator& {
            ++*work;
            ++current;
            return *this;
        }
        /// Advances and returns the previous position.
        auto operator++(int) -> iterator {
            auto old = *this;
            ++*this;
            return old;
        }
        /// Compares positions and records one comparison.
        friend auto operator==(iterator x, iterator y) -> bool {
            if (x.work) ++*x.work;
            return x.current == y.current;
        }
    };

    std::array<std::size_t, 4> boundaries{128, 130, 512, 514};
    std::size_t* work;

    /// Borrows the first boundary and records one range query.
    [[nodiscard]] auto begin() const -> iterator {
        ++*work;
        return {.current = boundaries.data(), .work = work};
    }
    /// Borrows the end position and records one range query.
    [[nodiscard]] auto end() const -> iterator {
        ++*work;
        return {.current = boundaries.data() + boundaries.size(), .work = work};
    }
    /// Returns the initial state and records one state query.
    [[nodiscard]] auto start_selected() const -> bool {
        ++*work;
        return false;
    }
};

/// Accumulates values in invocation order without sharing state with copies.
struct accumulator {
    std::vector<int> values;
    /// Records a value in amortized constant time.
    void operator()(int value) { values.push_back(value); }
};

/// Accumulates prvalue range elements without accepting lvalue references.
struct prvalue_accumulator {
    int total{};
    /// Adds the supplied temporary value.
    void operator()(int&& value) { total += value; }
};

/// Orders boundaries in descending order; construction requires explicit state.
struct descending {
    int* calls;
    /// Borrows the comparison counter.
    explicit descending(int& count) : calls(&count) {}
    /// Orders values descending and records one comparison.
    auto operator()(int a, int b) -> bool {
        ++*calls;
        return a > b;
    }
};

} // namespace

TEST_CASE("selection_contains counts boundary parity without a second scan") {
    std::array<int, 128> boundaries;
    std::iota(boundaries.begin(), boundaries.end(), 0);
    std::size_t increments = 0;
    counted_selection s{
        .first = {.current = boundaries.data(), .increments = &increments},
        .last = {.current = boundaries.data() + boundaries.size(), .increments = &increments}};
    int comparisons = 0;
    CHECK_FALSE(stlab::selection_contains(s, 128, [&](int left, int right) -> bool {
        ++comparisons;
        return left < right;
    }));
    CHECK(increments <= 2 * boundaries.size());
    CHECK(comparisons <= 8);
}

TEST_CASE("selection_size uses boundaries without traversing sized input") {
    std::array<int, 128> values{};
    std::size_t increments = 0;
    using range_type = std::ranges::subrange<counted_iterator, counted_iterator,
                                             std::ranges::subrange_kind::sized>;
    auto range = range_type(
        counted_iterator{.current = values.data(), .increments = &increments},
        counted_iterator{.current = values.data() + values.size(), .increments = &increments},
        values.size());
    selection<> s{1, 3, 4};
    CHECK(stlab::selection_size(s, range) == 126);
    CHECK(increments == 0);
}

TEST_CASE("selection counts and states agree for all small boundary streams") {
    constexpr int n = 5;
    std::array<int, n> sized{};
    std::forward_list<int> unsized(n);
    for (unsigned mask = 0; mask != (1u << (n + 1)); ++mask)
        for (bool initial : {false, true}) {
            auto s = make_selection(mask, n + 1, initial);
            int expected = 0;
            for (int i = 0; i != n; ++i) {
                const bool state = selected(s, static_cast<std::size_t>(i));
                expected += state;
                CHECK(stlab::selection_contains(s, static_cast<std::size_t>(i)) == state);
            }
            CHECK(stlab::selection_size(s, sized) == expected);
            CHECK(stlab::selection_size(s, unsized) == expected);
        }
}

TEST_CASE("selection_contains respects descending boundary order") {
    std::array boundaries{8, 5, 2};
    std::size_t increments = 0;
    counted_selection s{.first = {.current = boundaries.data(), .increments = &increments},
                        .last = {.current = boundaries.data() + 3, .increments = &increments}};
    CHECK_FALSE(stlab::selection_contains(s, 9, std::greater<>{}));
    CHECK(stlab::selection_contains(s, 8, std::greater<>{}));
    CHECK_FALSE(stlab::selection_contains(s, 5, std::greater<>{}));
    CHECK(stlab::selection_contains(s, 1, std::greater<>{}));
}

TEST_CASE("selection Boolean operations follow truth tables for all small streams") {
    for (unsigned a = 0; a != 16; ++a)
        for (unsigned b = 0; b != 16; ++b)
            for (bool initial_a : {false, true})
                for (bool initial_b : {false, true}) {
                    auto x = make_selection(a, 4, initial_a);
                    auto y = make_selection(b, 4, initial_b);
                    auto u = stlab::selection_union(x, y);
                    auto i = stlab::selection_intersection(x, y);
                    auto d = stlab::selection_difference(x, y);
                    auto s = stlab::selection_symmetric_difference(x, y);
                    CHECK(u.initial == (initial_a || initial_b));
                    CHECK(i.initial == (initial_a && initial_b));
                    CHECK(d.initial == (initial_a && !initial_b));
                    CHECK(s.initial == (initial_a != initial_b));
                    bool includes = !initial_b || initial_a;
                    for (std::size_t p = 0; p != 6; ++p) {
                        const bool left = selected(x, p);
                        const bool right = selected(y, p);
                        CHECK(selected(u, p) == (left || right));
                        CHECK(selected(i, p) == (left && right));
                        CHECK(selected(d, p) == (left && !right));
                        CHECK(selected(s, p) == (left != right));
                        includes = includes && (!right || left);
                    }
                    CHECK(stlab::selection_includes(x, y) == includes);
                    CHECK(std::ranges::adjacent_find(u) == u.end());
                    CHECK(std::ranges::adjacent_find(i) == i.end());
                    CHECK(std::ranges::adjacent_find(d) == d.end());
                    CHECK(std::ranges::adjacent_find(s) == s.end());
                }
}

TEST_CASE("noncommutative operations keep operand roles after either stream ends") {
    std::array<int, 0> empty{};
    std::array right{2, 4};
    std::array<int, 4> result{};
    auto difference = [](bool a, bool b) -> bool { return a && !b; };
    using state = stlab::selection_state;
    auto out = stlab::selection_combine(empty.begin(), empty.end(), right.begin(), right.end(),
                                        result.begin(), state::selected, state::unselected,
                                        difference, std::less<>{})
                   .out;
    CHECK(out == result.begin() + 2);
    CHECK(result[0] == 2);
    CHECK(result[1] == 4);
    std::array left{1};
    out = stlab::selection_combine(left.begin(), left.end(), right.begin(), right.end(),
                                   result.begin(), state::unselected, state::unselected, difference,
                                   std::less<>{})
              .out;
    CHECK(out == result.begin() + 3);
    CHECK(std::vector<int>(result.begin(), out) == std::vector<int>{1, 2, 4});
    out = stlab::selection_combine(right.begin(), right.end(), empty.begin(), empty.end(),
                                   result.begin(), state::unselected, state::selected, difference,
                                   std::less<>{})
              .out;
    CHECK(out == result.begin());
    out = stlab::selection_combine(right.begin(), right.end(), empty.begin(), empty.end(),
                                   result.begin(), state::unselected, state::unselected, difference,
                                   std::less<>{})
              .out;
    CHECK(out == result.begin() + 2);
    CHECK(std::vector<int>(result.begin(), out) == std::vector<int>{2, 4});
}

TEST_CASE("iterator Boolean wrappers return their advanced transition outputs") {
    std::array a{1, 3};
    std::array b{2, 4};
    std::array<int, 4> output{};
    auto end =
        stlab::selection_intersection(a.begin(), a.end(), b.begin(), b.end(), output.begin());
    CHECK(std::vector<int>(output.begin(), end) == std::vector<int>{2, 3});
    end = stlab::selection_difference(a.begin(), a.end(), b.begin(), b.end(), output.begin());
    CHECK(std::vector<int>(output.begin(), end) == std::vector<int>{1, 2});
    end = stlab::selection_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(),
                                                output.begin());
    CHECK(std::vector<int>(output.begin(), end) == std::vector<int>{1, 2, 3, 4});
}

TEST_CASE("iterator Boolean wrappers accept move-only input iterators") {
    auto check = [](auto operation, std::vector<int> expected) -> auto {
        std::istringstream left_input{"1 3"};
        std::istringstream right_input{"2 4"};
        auto left = std::ranges::istream_view<int>(left_input);
        auto right = std::ranges::istream_view<int>(right_input);
        std::vector<int> result;
        operation(left.begin(), left.end(), right.begin(), right.end(), std::back_inserter(result));
        CHECK(result == expected);
    };
    check([](auto a, auto ae, auto b, auto be,
             auto out) -> auto { stlab::selection_union(std::move(a), ae, std::move(b), be, out); },
          {1, 4});
    check(
        [](auto a, auto ae, auto b, auto be, auto out) -> auto {
            stlab::selection_intersection(std::move(a), ae, std::move(b), be, out);
        },
        {2, 3});
    check(
        [](auto a, auto ae, auto b, auto be, auto out) -> auto {
            stlab::selection_difference(std::move(a), ae, std::move(b), be, out);
        },
        {1, 2});
    check(
        [](auto a, auto ae, auto b, auto be, auto out) -> auto {
            stlab::selection_symmetric_difference(std::move(a), ae, std::move(b), be, out);
        },
        {1, 2, 3, 4});
}

TEST_CASE("selection Boolean operations do not dispatch through associated legacy namespaces") {
    legacy_selection::container left({1, 3});
    legacy_selection::container right({2, 4});
    auto result = stlab::selection_union(left, right);
    CHECK(result.boundaries == std::vector<std::size_t>{1, 4});
    auto combined = stlab::selection_combine(left, right, std::logical_or<>{});
    CHECK(combined.boundaries == result.boundaries);
    CHECK(combined.start_selected() == result.start_selected());
    CHECK_FALSE(result.initial);
}

TEST_CASE("selection operations support distinct mutable range types and custom ordering") {
    selection<> left({1, 3});
    selection<std::forward_list<std::size_t>> right({2, 4});
    auto result = stlab::selection_union(left, right);
    CHECK(result.boundaries == std::vector<std::size_t>{1, 4});
    CHECK_FALSE(stlab::selection_includes(left, right));
    auto [boundary, count] = stlab::selection_lower_bound(right, 3u);
    CHECK(*boundary == 4);
    CHECK(count == 1);
    mutable_selection mutable_only(true);
    mutable_only.boundaries = {2, 4};
    auto mutable_result = stlab::selection_difference(mutable_only, right);
    CHECK(mutable_result.initial);
    CHECK(mutable_result.boundaries == std::vector<std::size_t>{2, 4});
    const selection<> const_right{{1, 3}};
    auto const_result = stlab::selection_difference(mutable_only, const_right);
    CHECK(const_result.initial);
    CHECK(const_result.boundaries == std::vector<std::size_t>{1, 4});
    std::array<std::size_t, 3> indices{1, 2, 4};
    auto from_indices = stlab::selection_from_indices<mutable_selection>(indices);
    CHECK_FALSE(from_indices.initial);
    CHECK(from_indices.boundaries == std::vector<std::size_t>{1, 3, 4, 5});
    std::array data{0, 1, 2, 3, 4};
    CHECK(stlab::selection_size(mutable_only, data) == 3);
    stlab::selection_for_each(mutable_only, data, [](int& value) -> void { value += 10; });
    CHECK(data == std::array{10, 11, 2, 3, 14});
    std::array a{5, 1};
    std::array b{4, 2};
    std::array<int, 4> output{};
    int comparisons = 0;
    auto end = stlab::selection_union(a.begin(), a.end(), b.begin(), b.end(), output.begin(),
                                      descending(comparisons));
    CHECK(end == output.begin() + 2);
    CHECK(output[0] == 5);
    CHECK(output[1] == 1);
    CHECK(comparisons > 0);
}

TEST_CASE("equivalent boundaries use the comparator rather than equality") {
    /// An offset deliberately without equality operators.
    struct boundary {
        int value;
    };
    std::array a{boundary{1}, boundary{3}};
    std::array b{boundary{1}, boundary{4}};
    std::vector<boundary> output;
    auto less = [](const boundary& x, const boundary& y) -> bool { return x.value < y.value; };
    stlab::selection_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(output),
                           less);
    REQUIRE(output.size() == 2);
    CHECK(output[0].value == 1);
    CHECK(output[1].value == 4);
    CHECK(stlab::selection_includes(b.begin(), b.end(), a.begin(), a.end(), less));
}

TEST_CASE("selected traversal preserves functor state and advances raw pointer outputs") {
    selection<> s({1, 3, 4, 6});
    std::forward_list<int> values{0, 1, 2, 3, 4, 5, 6};
    std::array<int, 7> yes{};
    std::array<int, 7> no{};
    auto copied = stlab::selection_copy(s, values, yes.data());
    CHECK(copied == yes.data() + 4);
    CHECK(std::vector<int>(yes.data(), copied) == std::vector<int>{1, 2, 4, 5});
    auto [false_end, true_end] = stlab::selection_partition_copy(s, values, no.data(), yes.data());
    CHECK(false_end == no.data() + 3);
    CHECK(true_end == yes.data() + 4);
    CHECK(std::vector<int>(no.data(), false_end) == std::vector<int>{0, 3, 6});
    CHECK(std::vector<int>(yes.data(), true_end) == std::vector<int>{1, 2, 4, 5});
    auto proc = stlab::selection_for_each(s, values, accumulator{});
    CHECK(proc.values == std::vector<int>{1, 2, 4, 5});
    CHECK(stlab::selection_size(s, values) == 4);
    CHECK_FALSE(stlab::selection_contains(s, 0u));
    CHECK(stlab::selection_contains(s, 1u));
    CHECK_FALSE(stlab::selection_contains(s, 3u));
    CHECK(stlab::selection_lower_bound(s, 3u).second == 1);
    CHECK(*stlab::selection_lower_bound(s, 3u).first == 3);
}

TEST_CASE("empty and universal selections work on empty and nonempty ranges") {
    std::array<int, 0> empty{};
    std::array values{1, 2, 3};
    selection<> none;
    selection<> all(true);
    CHECK(stlab::selection_size(none, values) == 0);
    CHECK(stlab::selection_size(all, values) == 3);
    CHECK(stlab::selection_size(all, empty) == 0);
    CHECK(stlab::selection_for_each(all, empty, accumulator{}).values.empty());
    CHECK(stlab::selection_contains(all, 100u));
    CHECK(stlab::selection_lower_bound(all, 0u).first == all.end());
    std::array<int, 3> output{};
    CHECK(stlab::selection_copy(none, values, output.data()) == output.data());
    CHECK(stlab::selection_copy(all, empty, output.data()) == output.data());
    CHECK(stlab::selection_partition_copy(all, empty, output.data(), output.data()).first ==
          output.data());
}

TEST_CASE("selected traversal preserves the reference category of prvalue ranges") {
    selection<> s({1, 4});
    auto values = std::views::iota(0, 5);
    auto result = stlab::selection_for_each(s, values, prvalue_accumulator{});
    CHECK(result.total == 6);
    std::array<int, 5> output{};
    auto end = stlab::selection_copy(s, values, output.data());
    CHECK(std::vector<int>(output.data(), end) == std::vector<int>{1, 2, 3});
}

TEST_CASE("offset traversals scan forward ranges linearly") {
    constexpr std::size_t n = 128;
    std::array<int, n> values{};
    std::array<int, n> output{};
    selection<> s;
    for (std::size_t p = 0; p <= n; ++p)
        s.push_back(p);
    std::size_t increments = 0;
    auto range = std::ranges::subrange(
        counted_iterator{.current = values.data(), .increments = &increments},
        counted_iterator{.current = values.data() + n, .increments = &increments});
    stlab::selection_copy(s, range, output.data());
    CHECK(increments <= 2 * n);
    increments = 0;
    CHECK(stlab::selection_size(s, range) == n / 2);
    CHECK(increments <= 2 * n);
    increments = 0;
    stlab::selection_for_each(s, range, accumulator{});
    CHECK(increments <= 2 * n);
    increments = 0;
    stlab::selection_partition_copy(s, range, output.data(), output.data() + n / 2);
    CHECK(increments <= 2 * n);
}

TEST_CASE("stable partitions preserve both subsequences at every pivot") {
    constexpr std::size_t n = 5;
    for (unsigned mask = 0; mask != (1u << (n + 1)); ++mask)
        for (bool initial : {false, true}) {
            auto s = make_selection(mask, n + 1, initial);
            std::vector<int> expected;
            std::size_t unselected_count = 0;
            for (int i = 0; std::cmp_not_equal(i, n); ++i)
                if (!selected(s, i)) {
                    expected.push_back(i);
                    ++unselected_count;
                }
            for (int i = 0; std::cmp_not_equal(i, n); ++i)
                if (selected(s, i)) expected.push_back(i);
            std::forward_list<int> values{0, 1, 2, 3, 4};
            auto middle = stlab::selection_stable_partition(s, values);
            CHECK(std::vector<int>(values.begin(), values.end()) == expected);
            CHECK(std::distance(values.begin(), middle) == unselected_count);
            for (std::size_t pivot = 0; pivot <= n; ++pivot) {
                expected.clear();
                for (std::size_t i = 0; i != pivot; ++i)
                    if (!selected(s, i)) expected.push_back(static_cast<int>(i));
                const auto first_selected = expected.size();
                for (std::size_t i = 0; i != n; ++i)
                    if (selected(s, i)) expected.push_back(static_cast<int>(i));
                const auto last_selected = expected.size();
                for (std::size_t i = pivot; i != n; ++i)
                    if (!selected(s, i)) expected.push_back(static_cast<int>(i));
                values = {0, 1, 2, 3, 4};
                auto [first, last] = stlab::selection_gather(s, values, pivot);
                CHECK(std::vector<int>(values.begin(), values.end()) == expected);
                CHECK(std::distance(values.begin(), first) == first_selected);
                CHECK(std::distance(values.begin(), last) == last_selected);
            }
        }
}

TEST_CASE("stable partition handles empty ranges and iterator overload state") {
    selection<> s({0}, true);
    std::array<int, 0> empty{};
    CHECK(stlab::selection_stable_partition(s, empty) == empty.end());
    CHECK(stlab::selection_gather(s, empty, 0) == std::pair(empty.begin(), empty.end()));
    std::array values{0, 1, 2, 3};
    std::array boundaries{1, 3};
    auto middle = stlab::selection_stable_partition(
        boundaries.begin(), boundaries.end(), values.begin(), values.begin(), values.end(), 1);
    CHECK(values == std::array{1, 2, 0, 3});
    CHECK(middle == values.begin() + 2);
}

TEST_CASE("stable partition does not restart forward scans at the original range beginning") {
    constexpr std::size_t n = 512;
    std::array<int, n> values{};
    std::iota(values.begin(), values.end(), 0);
    selection<> s;
    for (std::size_t p = 0; p <= n; ++p)
        s.push_back(p);
    std::size_t increments = 0;
    auto range = std::ranges::subrange(
        counted_iterator{.current = values.data(), .increments = &increments},
        counted_iterator{.current = values.data() + n, .increments = &increments});
    auto middle = stlab::selection_stable_partition(s, range);
    CHECK(middle.current == values.data() + n / 2);
    CHECK(increments <= 12 * n * 11);
    for (std::size_t p = 0; p != n / 2; ++p) {
        CHECK(values[p] == 2 * p + 1);
        CHECK(values[p + n / 2] == 2 * p);
    }
}

TEST_CASE("index conversions coalesce consecutive positions and honor initial state") {
    std::array indices{0u, 1u, 4u, 6u, 7u};
    std::vector<unsigned> boundaries;
    auto out = stlab::selection_from_indices(indices.begin(), indices.end(),
                                             std::back_inserter(boundaries));
    *out = 10;
    CHECK(boundaries == std::vector<unsigned>{0, 2, 4, 5, 6, 8, 10});
    auto s = stlab::selection_from_indices<selection<>>(indices);
    CHECK(s.boundaries == std::vector<std::size_t>{0, 2, 4, 5, 6, 8});
    std::array<unsigned, 8> result{};
    auto end = stlab::selection_to_indices(s, 8u, result.data());
    CHECK(std::vector<unsigned>(result.data(), end) == std::vector<unsigned>{0, 1, 4, 6, 7});
    selection<> all(true);
    end = stlab::selection_to_indices(all, 3u, result.data());
    CHECK(std::vector<unsigned>(result.data(), end) == std::vector<unsigned>{0, 1, 2});
}

TEST_CASE("index conversion accepts move-only input iterators") {
    std::istringstream input{"1 2 4"};
    auto indices = std::ranges::istream_view<int>(input);
    std::vector<int> boundaries;
    stlab::selection_from_indices(indices.begin(), indices.end(), std::back_inserter(boundaries));
    CHECK(boundaries == std::vector<int>{1, 3, 4, 5});
}

TEST_CASE("index conversion accepts proxy references") {
    const std::array indices{1, 2, 4};
    std::vector<int> boundaries;
    stlab::selection_from_indices(index_proxy_iterator{indices.data()},
                                  index_proxy_iterator{indices.data() + 3},
                                  std::back_inserter(boundaries));
    CHECK(boundaries == std::vector<int>{1, 3, 4, 5});
}

TEST_CASE("sparse index conversion visits boundaries rather than unselected indices") {
    std::size_t work = 0;
    counted_boundary_selection selected{.boundaries = {128, 130, 512, 514}, .work = &work};
    std::vector<std::size_t> output;
    stlab::selection_to_indices(selected, std::size_t{2048}, std::back_inserter(output));
    CHECK(output == std::vector<std::size_t>{128, 129, 512, 513});
    const auto total_work = work + output.size();
    const auto bound = 8 * (selected.boundaries.size() + output.size() + 1);
    CAPTURE(total_work);
    CAPTURE(bound);
    CHECK(total_work <= bound);

    auto convert = [](auto&& s, auto limit) -> auto {
        std::vector<std::size_t> indices;
        stlab::selection_to_indices(s, limit, std::back_inserter(indices));
        return indices;
    };
    CHECK(convert(selection<>({2}), 5u) == std::vector<std::size_t>{2, 3, 4});
    CHECK(convert(selection<>({3, 5}, true), 3u) == std::vector<std::size_t>{0, 1, 2});
    CHECK(convert(selection<>({5}, true), 3u) == std::vector<std::size_t>{0, 1, 2});
    CHECK(convert(selection<>({5}), 3u).empty());
    CHECK(convert(selection<>(true), 3u) == std::vector<std::size_t>{0, 1, 2});
    CHECK(convert(selection<>({0}, true), 0u).empty());
    CHECK(convert(selection<>(false), 255u).empty());
    constexpr auto limit = std::numeric_limits<unsigned char>::max();
    const selection<> near_limit({std::size_t{limit} - 2, limit, std::size_t{limit} + 1});
    CHECK(convert(near_limit, limit) ==
          std::vector<std::size_t>{std::size_t{limit} - 2, std::size_t{limit} - 1});
}

TEST_CASE("boundary lookup accepts borrowed temporaries without restricting partition inputs") {
    std::array<std::size_t, 2> boundaries{1, 3};
    auto [found, count] =
        stlab::selection_lower_bound(selection_test::borrowed_selection(boundaries), 2u);
    CHECK(*found == 3);
    CHECK(count == 1);
    const selection<> owned({1, 3});
    CHECK(*stlab::selection_lower_bound(owned, 2u).first == 3);
    std::array values{0, 1, 2, 3};
    auto [first, last] = stlab::selection_gather(selection<>({1, 3}), values, 2);
    CHECK(std::vector<int>(first, last) == std::vector<int>{1, 2});
}
