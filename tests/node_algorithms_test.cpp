#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <stlab/algorithm/reverse.hpp>

#include <cstddef>
#include <iterator>

namespace {

struct node {
    int value;
    node* next;
};

struct node_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using reference = int&;
    using pointer = int*;
    using iterator_category = std::forward_iterator_tag;

    node* current{};

    auto operator*() const -> reference { return current->value; }
    auto operator++() -> node_iterator& {
        current = current->next;
        return *this;
    }
    auto operator++(int) -> node_iterator {
        auto result = *this;
        ++*this;
        return result;
    }
    friend auto operator==(node_iterator, node_iterator) -> bool = default;
};

} // namespace

namespace stlab {
STLAB_NODE_ALGORITHMS_VERSION_NAMESPACE_BEGIN()
namespace unsafe {

template <>
struct set_next_fn<node_iterator> {
    void operator()(node_iterator x, node_iterator y) const { x.current->next = y.current; }
};

} // namespace unsafe
STLAB_NODE_ALGORITHMS_VERSION_NAMESPACE_END()
} // namespace stlab

TEST_CASE("reverse_nodes reverses links without changing values") {
    node end{0, nullptr};
    node c{3, &end};
    node b{2, &c};
    node a{1, &b};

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
    node end{0, nullptr};
    node a{1, &end};

    CHECK(stlab::unsafe::reverse_nodes(node_iterator{&end}, node_iterator{&end}).current == &end);
    CHECK(stlab::unsafe::reverse_nodes(node_iterator{&a}, node_iterator{&end}).current == &a);
    CHECK(a.next == &end);
}
