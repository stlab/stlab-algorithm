#include <doctest/doctest.h>
#include <stlab/algorithm/config.hpp>
#include <stlab/iterator/node_concepts.hpp>
#include <stlab/iterator/set_next.hpp>

#include <stlab/algorithm/node_reverse.hpp>

#include <cstddef>
#include <iterator>
#include <ranges>

namespace {

struct node {
    int value;
    node* next;
};

template <typename Category>
struct basic_node_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using reference = int&;
    using pointer = int*;
    using iterator_category = Category;

    node* current{};

    auto operator*() const -> reference { return current->value; }
    auto operator++() -> basic_node_iterator& {
        current = current->next;
        return *this;
    }
    auto operator++(int) -> basic_node_iterator {
        auto result = *this;
        ++*this;
        return result;
    }
    friend auto operator==(basic_node_iterator, basic_node_iterator) -> bool = default;
};

using node_iterator = basic_node_iterator<std::forward_iterator_tag>;
using input_node_iterator = basic_node_iterator<std::input_iterator_tag>;

struct bidirectional_node {
    int value;
    bidirectional_node* next;
    bidirectional_node* prev;
};

struct bidirectional_node_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::bidirectional_iterator_tag;

    bidirectional_node* current{};

    auto operator*() const -> int& { return current->value; }
    auto operator++() -> bidirectional_node_iterator& {
        current = current->next;
        return *this;
    }
    auto operator++(int) -> bidirectional_node_iterator {
        auto result = *this;
        ++*this;
        return result;
    }
    auto operator--() -> bidirectional_node_iterator& {
        current = current->prev;
        return *this;
    }
    auto operator--(int) -> bidirectional_node_iterator {
        auto result = *this;
        --*this;
        return result;
    }
    friend auto operator==(bidirectional_node_iterator, bidirectional_node_iterator)
        -> bool = default;
};

} // namespace

namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()
namespace unsafe {

template <typename Category>
struct set_next_fn<basic_node_iterator<Category>> {
    void operator()(basic_node_iterator<Category> x, basic_node_iterator<Category> y) const {
        x.current->next = y.current;
    }
};

template <>
struct set_next_fn<bidirectional_node_iterator> {
    void operator()(bidirectional_node_iterator x, bidirectional_node_iterator y) const {
        x.current->next = y.current;
        y.current->prev = x.current;
    }
};

} // namespace unsafe
STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

static_assert(stlab::forward_node_iterator<node_iterator>);
static_assert(stlab::forward_node_iterator<bidirectional_node_iterator>);
static_assert(std::bidirectional_iterator<bidirectional_node_iterator>);
static_assert(!stlab::forward_node_iterator<input_node_iterator>);
static_assert(!stlab::forward_node_iterator<int>);
static_assert(!stlab::forward_node_iterator<int*>);
static_assert(!stlab::forward_node_iterator<std::istream_iterator<int>>);

TEST_CASE("set_next changes the successor without changing node values") {
    node end{.value = 0, .next = nullptr};
    node b{.value = 2, .next = &end};
    node a{.value = 1, .next = &end};

    stlab::unsafe::set_next(node_iterator{&a}, node_iterator{&b});
    CHECK(a.next == &b);
    CHECK(b.next == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);

    stlab::unsafe::set_next_fn<node_iterator>{}(node_iterator{&a}, node_iterator{&end});
    CHECK(a.next == &end);
    CHECK(b.next == &end);
}

TEST_CASE("splice_node_range inserts a whole chain before the old successor") {
    node end{.value = 0, .next = nullptr};
    node d{.value = 4, .next = &end};
    node c{.value = 3, .next = &end};
    node b{.value = 2, .next = &c};
    node a{.value = 1, .next = &d};

    stlab::unsafe::splice_node_range(node_iterator{&a}, node_iterator{&b}, node_iterator{&c});
    CHECK(a.next == &b);
    CHECK(b.next == &c);
    CHECK(c.next == &d);
    CHECK(d.next == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(c.value == 3);
    CHECK(d.value == 4);
}

TEST_CASE("splice_node_range inserts a singleton chain before the end") {
    node end{.value = 0, .next = nullptr};
    node b{.value = 2, .next = &end};
    node a{.value = 1, .next = &end};

    stlab::unsafe::splice_node_range(node_iterator{&a}, node_iterator{&b}, node_iterator{&b});
    CHECK(a.next == &b);
    CHECK(b.next == &end);
}

TEST_CASE("skip_next_node bypasses an interior or final node") {
    node end{.value = 0, .next = nullptr};
    node c{.value = 3, .next = &end};
    node b{.value = 2, .next = &c};
    node a{.value = 1, .next = &b};

    SUBCASE("interior") {
        stlab::unsafe::skip_next_node(node_iterator{&a});
        CHECK(a.next == &c);
        CHECK(c.next == &end);
    }
    SUBCASE("final") {
        stlab::unsafe::skip_next_node(node_iterator{&b});
        CHECK(a.next == &b);
        CHECK(b.next == &end);
    }
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(c.value == 3);
}

TEST_CASE("skip_node preserves reciprocal links at each list position") {
    bidirectional_node before{.value = 0, .next = nullptr, .prev = nullptr};
    bidirectional_node end{.value = 0, .next = nullptr, .prev = nullptr};
    bidirectional_node c{.value = 3, .next = &end, .prev = nullptr};
    bidirectional_node b{.value = 2, .next = &c, .prev = nullptr};
    bidirectional_node a{.value = 1, .next = &b, .prev = &before};
    before.next = &a;
    b.prev = &a;
    c.prev = &b;
    end.prev = &c;

    SUBCASE("first") {
        stlab::unsafe::skip_node(bidirectional_node_iterator{&a});
        CHECK(std::next(bidirectional_node_iterator{&before}) == bidirectional_node_iterator{&b});
        CHECK(b.prev == &before);
        CHECK(b.next == &c);
        CHECK(c.prev == &b);
    }
    SUBCASE("interior") {
        stlab::unsafe::skip_node(bidirectional_node_iterator{&b});
        CHECK(before.next == &a);
        CHECK(a.next == &c);
        CHECK(c.prev == &a);
        CHECK(c.next == &end);
    }
    SUBCASE("final") {
        stlab::unsafe::skip_node(bidirectional_node_iterator{&c});
        CHECK(a.next == &b);
        CHECK(b.next == &end);
        CHECK(end.prev == &b);
    }
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(c.value == 3);
}

TEST_CASE("reverse_append reverses a prefix onto a nonempty tail") {
    node end{.value = 0, .next = nullptr};
    node tail{.value = 3, .next = &end};
    node stop{.value = 4, .next = &end};
    node b{.value = 2, .next = &stop};
    node a{.value = 1, .next = &b};

    auto first = stlab::unsafe::reverse_append(node_iterator{&a}, node_iterator{&stop},
                                               node_iterator{&tail});
    CHECK(first.current == &b);
    CHECK(b.next == &a);
    CHECK(a.next == &tail);
    CHECK(tail.next == &end);
    CHECK(stop.next == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(tail.value == 3);
    CHECK(stop.value == 4);
}

TEST_CASE("reverse_append handles empty and singleton ranges with a distinct tail") {
    node end{.value = 0, .next = nullptr};
    node tail{.value = 2, .next = &end};
    node stop{.value = 0, .next = &end};
    node a{.value = 1, .next = &stop};

    CHECK(stlab::unsafe::reverse_append(node_iterator{&stop}, node_iterator{&stop},
                                        node_iterator{&tail})
              .current == &tail);
    CHECK(
        stlab::unsafe::reverse_append(node_iterator{&a}, node_iterator{&stop}, node_iterator{&tail})
            .current == &a);
    CHECK(a.next == &tail);
    CHECK(tail.next == &end);
    CHECK(stop.next == &end);
}

TEST_CASE("reverse_append accepts a range and preserves its stored bounds") {
    node end{.value = 0, .next = nullptr};
    node tail{.value = 3, .next = &end};
    node b{.value = 2, .next = &end};
    node a{.value = 1, .next = &b};
    const auto range = std::ranges::subrange(node_iterator{&a}, node_iterator{&end});

    auto first = stlab::unsafe::reverse_append(range, node_iterator{&tail});
    CHECK(first.current == &b);
    CHECK(b.next == &a);
    CHECK(a.next == &tail);
    CHECK(tail.next == &end);
    CHECK(range.begin().current == &a);
    CHECK(range.end().current == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(tail.value == 3);
}

TEST_CASE("reverse_nodes reverses links without changing values") {
    node end{.value = 0, .next = nullptr};
    node c{.value = 3, .next = &end};
    node b{.value = 2, .next = &c};
    node a{.value = 1, .next = &b};

    auto first = stlab::unsafe::reverse_nodes(node_iterator{&a}, node_iterator{&end});
    CHECK(first.current == &c);
    CHECK(c.next == &b);
    CHECK(b.next == &a);
    CHECK(a.next == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);
    CHECK(c.value == 3);
}

TEST_CASE("reverse_nodes handles empty and singleton ranges") {
    node end{.value = 0, .next = nullptr};
    node a{.value = 1, .next = &end};

    CHECK(stlab::unsafe::reverse_nodes(node_iterator{&end}, node_iterator{&end}).current == &end);
    CHECK(stlab::unsafe::reverse_nodes(node_iterator{&a}, node_iterator{&end}).current == &a);
    CHECK(a.next == &end);
}

TEST_CASE("reverse_nodes accepts a standard iterator subrange") {
    node end{.value = 0, .next = nullptr};
    node b{.value = 2, .next = &end};
    node a{.value = 1, .next = &b};
    auto range = std::ranges::subrange(node_iterator{&a}, node_iterator{&end});

    auto first = stlab::unsafe::reverse_nodes(range);
    CHECK(first.current == &b);
    CHECK(b.next == &a);
    CHECK(a.next == &end);
    CHECK(range.begin().current == &a);
    CHECK(range.end().current == &end);
    CHECK(a.value == 1);
    CHECK(b.value == 2);
}

TEST_CASE("reverse_nodes accepts empty and singleton const range views") {
    node end{.value = 0, .next = nullptr};
    node a{.value = 1, .next = &end};
    const auto empty = std::ranges::subrange(node_iterator{&end}, node_iterator{&end});
    const auto singleton = std::ranges::subrange(node_iterator{&a}, node_iterator{&end});

    CHECK(stlab::unsafe::reverse_nodes(empty).current == &end);
    CHECK(stlab::unsafe::reverse_nodes(singleton).current == &a);
    CHECK(a.next == &end);
}
