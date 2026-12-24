# Work with boundary selections

This tutorial shows C++ developers how to represent selected intervals, combine
them, and copy selected values. It assumes you have completed
[Get started with STLab Algorithm](getting-started.md).

A *boundary selection* toggles between selected and unselected at each boundary.
Its `start_selected()` state applies before the first boundary. In this example,
the boundaries are offsets into a separate sequence.

Replace `main.cpp` with this program:

```cpp
#include <stlab/algorithm/selection_algorithms.hpp>

#include <cstddef>
#include <iostream>
#include <iterator>
#include <vector>

struct selection {
    using value_type = std::size_t;
    std::vector<std::size_t> boundaries;
    bool initial;

    explicit selection(bool state) : initial(state) {}
    auto begin() { return boundaries.begin(); }
    auto end() { return boundaries.end(); }
    auto begin() const { return boundaries.begin(); }
    auto end() const { return boundaries.end(); }
    bool start_selected() const { return initial; }
    void push_back(std::size_t boundary) { boundaries.push_back(boundary); }
};

int main() {
    selection left{false};
    left.boundaries = {1, 3};
    selection right{false};
    right.boundaries = {2, 4};

    auto combined = stlab::selection_union(left, right);
    std::vector values{'a', 'b', 'c', 'd', 'e'};
    std::vector<char> result;
    stlab::selection_copy(combined, values, std::back_inserter(result));

    std::cout << "Selected:";
    for (char value : result) std::cout << ' ' << value;
    std::cout << '\n';
}
```

Rebuild and run the test as in [Get started with STLab Algorithm](getting-started.md).
Confirm that the output includes:

```text
Selected: b c d
```

The left selection covers offsets `[1, 3)` and the right covers `[2, 4)`.
Their union has boundaries `{1, 4}`, so it selects offsets one through three.
The union is an independent result with the left selection's type. The result
type must support construction from an initial state and `push_back`.

For offset-based operations, boundaries must be strictly increasing and lie in
`[0, N]`, where `N` is the input length. Offset and index types must be standard
signed or unsigned integer types, such as `int` or `std::size_t`. A boundary
toggles the state at that offset, and the final state continues to the end of the
input. Copy output must not overwrite unread input.

See @ref stlab_selection_algorithms "Selections" for intersection, difference,
exclusive-or, partitioning, size, and boundary lookup operations.
