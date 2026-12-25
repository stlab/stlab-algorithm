//! [node]
#include <stlab/algorithm/config.hpp>
#include <stlab/algorithm/node_reverse.hpp>
#include <stlab/iterator/node_concepts.hpp>
#include <stlab/iterator/set_next.hpp>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <exception>
#include <iostream>
#include <iterator>

/// A caller-owned value and its non-owning successor link.
struct node {
    int value;
    node* next;
};
//! [node]

//! [iterator]
/// A forward iterator that follows node links; a null position denotes the end.
struct node_iterator {
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::forward_iterator_tag;

    node* current{};

    auto operator*() const -> int& { return current->value; }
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
//! [iterator]

//! [customization]
namespace stlab {
STLAB_ALGORITHM_VERSION_NAMESPACE_BEGIN()
namespace unsafe {

/// Changes a node's successor without moving or changing its stored value.
template <>
struct set_next_fn<node_iterator> {
    void operator()(node_iterator x, node_iterator y) const {
        // The successor may be the null end position, so only dereference x.
        x.current->next = y.current;
    }
};

} // namespace unsafe
STLAB_ALGORITHM_VERSION_NAMESPACE_END()
} // namespace stlab

static_assert(stlab::forward_node_iterator<node_iterator>);
//! [customization]

//! [reversal]
/// Writes each value in a node range with a leading space, then a newline.
/// Performs one traversal and writes each value once.
void print_values(node_iterator first, node_iterator last) {
    std::for_each(first, last, [](int value) -> void { std::cout << ' ' << value; });
    std::cout << '\n';
}

auto main() -> int try {
    try {
        node third{.value = 3, .next = nullptr};
        node second{.value = 2, .next = &third};
        node first{.value = 1, .next = &second};
        auto begin = node_iterator{&first};
        const auto end = node_iterator{};

        std::cout << "Before:";
        print_values(begin, end);

        begin = stlab::unsafe::reverse_nodes(begin, end);

        assert(begin.current == &third);
        assert(third.next == &second && second.next == &first);
        assert(first.next == nullptr);
        assert(first.value == 1 && second.value == 2 && third.value == 3);

        std::cout << "After:";
        print_values(begin, end);
    } catch (const std::exception& error) {
        std::cerr << "Node reversal example failed: " << error.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Node reversal example failed with an unknown exception\n";
        return 1;
    }
} catch (...) {
    // Reporting a failure can itself throw.
    return 1;
}
//! [reversal]
