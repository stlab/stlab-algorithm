#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <stlab/algorithm/append.hpp>
#include <stlab/algorithm/erase.hpp>
#include <stlab/algorithm/sort.hpp>

#include <list>
#include <vector>

TEST_CASE("append returns the first inserted position") {
    std::vector<int> values{1};
    const std::vector<int> tail{2, 3};
    auto first = stlab::append(values, tail);
    CHECK(values == std::vector{1, 2, 3});
    CHECK(first == values.begin() + 1);
    CHECK(stlab::append(values, std::vector<int>{}) == values.end());
}

TEST_CASE("partial erase preserves elements outside its range") {
    std::vector<int> values{2, 1, 2, 3, 2};
    stlab::erase_if(values, values.begin() + 1, values.end() - 1, [](int x) { return x % 2 == 0; });
    CHECK(values == std::vector{2, 1, 3, 2});
    std::list<int> nodes{1, 2, 3, 4};
    int* retained = &*std::next(nodes.begin(), 2);
    stlab::erase_if(nodes, nodes.begin(), nodes.end(), [](int x) { return x % 2 == 0; });
    CHECK(nodes == std::list{1, 3});
    CHECK(&nodes.back() == retained);
    stlab::erase_if(nodes, nodes.end(), nodes.end(), [](int) { return true; });
    CHECK(nodes.size() == 2);
}

TEST_CASE("sort_unique removes duplicate values after sorting") {
    std::vector<int> values{3, 1, 3, 2, 1};
    stlab::sort_unique(values);
    CHECK(values == std::vector{1, 2, 3});
    values.clear();
    stlab::sort_unique(values);
    CHECK(values.empty());
}
