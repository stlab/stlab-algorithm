#include <doctest/doctest.h>

#include <stlab/algorithm/numeric.hpp>
#include <stlab/algorithm/reverse_until.hpp>
#include <stlab/algorithm/tuple.hpp>

#include <array>
#include <chrono>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

TEST_CASE("reverse_until returns the remaining middle range") {
    std::array values{0, 1, 2, 3, 4};
    auto remaining = stlab::reverse_until(values.begin(), values.begin() + 1, values.end());
    CHECK(values == std::array{4, 1, 2, 3, 0});
    CHECK(remaining.first == values.begin() + 1);
    CHECK(remaining.second == values.begin() + 4);
    CHECK(stlab::reverse_until(values.begin(), values.begin(), values.end()) ==
          std::pair{values.begin(), values.end()});
    CHECK(stlab::reverse_until(values.end(), values.end(), values.end()) ==
          std::pair{values.end(), values.end()});
}

TEST_CASE("tuple search short circuits and returns size when absent") {
    const std::tuple values{1, 2.0, 3L};
    int calls = 0;
    CHECK(stlab::tuple_find_if(values, [&](auto value) -> auto {
              ++calls;
              return value == 2;
          }) == 1);
    CHECK(calls == 2);
    CHECK(stlab::tuple_find_if(values, [](auto) -> auto { return false; }) == 3);
    CHECK(stlab::tuple_find_if(std::tuple<>{}, [](auto) -> auto { return true; }) == 0);
}

TEST_CASE("tuple traversal preserves order and mutable elements") {
    std::tuple values{1, 2L};
    int sequence = 0;
    stlab::tuple_for_each(values, [&](auto& value) -> auto {
        sequence = sequence * 10 + static_cast<int>(value);
        ++value;
    });
    CHECK(sequence == 12);
    CHECK(values == std::tuple{2, 3L});
    stlab::tuple_for_each(std::tuple<>{}, [](auto&) -> auto { FAIL("empty tuple visited"); });
}

TEST_CASE("runtime tuple access and invocation handle missing indices") {
    std::tuple values{1, 2L};
    CHECK(stlab::tuple_get(values, 1, [](auto x) -> auto { return int(x * 2); }, -1) == 4);
    CHECK(stlab::tuple_get(values, 2, [](auto x) -> auto { return int(x); }, -1) == -1);
    CHECK(stlab::tuple_get(std::tuple<>{}, 0, [](auto) -> auto { return 7; }, -1) == -1);
    int calls = 0;
    stlab::tuple_invoke(values, 0, [&](auto& x) -> auto {
        ++x;
        ++calls;
    });
    stlab::tuple_invoke(values, 10, [&](auto&) -> auto { ++calls; });
    CHECK(calls == 1);
    CHECK(std::get<0>(values) == 2);
}

TEST_CASE("indexed application forwards references and move-only values") {
    std::tuple values{3, 4};
    int& selected =
        stlab::apply_indexed<std::index_sequence<1>>([](int& x) -> int& { return x; }, values);
    selected = 9;
    CHECK(std::get<1>(values) == 9);
    auto owned = stlab::apply_indexed<std::index_sequence<0>>(
        [](std::unique_ptr<int> x) -> std::unique_ptr<int> { return x; },
        std::tuple{std::make_unique<int>(7)});
    CHECK(*owned == 7);
    CHECK(stlab::apply_indexed<std::index_sequence<>>([]() -> int { return 42; }, values) == 42);
    static_assert(std::is_same_v<stlab::tuple_cat_t<std::tuple<int>, std::tuple<long>>,
                                 std::tuple<int, long>>);
    static_assert(
        std::is_same_v<stlab::voidless_tuple<void, int, void, long>, std::tuple<int, long>>);
}

TEST_CASE("maximum adjacent difference preserves signed gaps and first ties") {
    std::array values{10, 5, 1, -3};
    CHECK(stlab::max_adjacent_difference(values.begin(), values.end()) == values.begin() + 1);
    CHECK(stlab::max_adjacent_difference(values.begin(), values.begin()) == values.begin());
    CHECK(stlab::max_adjacent_difference(values.begin(), values.begin() + 1) == values.begin());
    using namespace std::chrono;
    std::array times{steady_clock::time_point{seconds{0}}, steady_clock::time_point{seconds{1}},
                     steady_clock::time_point{seconds{5}}};
    CHECK(stlab::max_adjacent_difference(times) == times.begin() + 1);
}
