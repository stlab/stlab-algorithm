# Work with boundary selections

This tutorial shows C++ developers how to represent selected intervals, combine
them, and copy selected values. It assumes you have completed
[Get started with STLab Algorithm](getting-started.md).

A *boundary selection* toggles between selected and unselected at each boundary.
An explicit `selection_state` applies before the first boundary. Ordinary
boundary ranges default to `selection_state::unselected`; state-bearing ranges
can instead expose `start_selected()`, as the example below does.

Boundaries need only a strict weak ordering for Boolean operations, membership,
boundary lookup, and interval traversal. Both `{4.3, 6.0, 7.35}` and
`{"ab", "abc", "ac"}` are valid boundary sequences. Integer offsets are required
only when selecting positions in a separate sequence.

## Copy selected sequence elements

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

## Use ordered coordinates without a container

Pass ordinary ranges and an output iterator to combine selections. This example
uses string coordinates and visits the selected intervals within finite limits:

```cpp
#include <stlab/algorithm/selection_algorithms.hpp>

#include <functional>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> left{"ab", "abc", "ac"};
    std::vector<std::string> right{"aba", "abb", "ad"};
    std::vector<std::string> result;

    auto combined = stlab::selection_combine(
        left, right, std::back_inserter(result), std::logical_or<>{});
    stlab::selection_for_each_interval(
        result, std::string("aa"), std::string("ae"),
        [](const auto& first, const auto& last) {
            std::cout << '[' << first << ", " << last << ")\n";
        },
        std::less<>{}, combined.initial_state);
}
```

The output is:

```text
[ab, abc)
[ac, ae)
```

`selection_combine` returns `.out`, both final operand states, and the initial
and final result states. Use the operand states when processing subsequent
suffixes split at a common coordinate. Pass `selection_state::selected` for
an initially selected plain boundary range; do not insert an artificial first
boundary to represent inversion. The named union, intersection, difference,
and symmetric-difference algorithms return only their advanced output.

`selection_contains` tests membership at a point. `selection_lower_bound` and
`selection_upper_bound` return a boundary iterator and its preceding boundary
count. Their iterators borrow the boundary range. `selection_find_interval`
returns owned, clipped endpoints and a `selection_state`; a point on a boundary
belongs to the interval beginning there.

`selection_all_of` and `selection_any_of` test a Boolean function of two
memberships over all joint regions, including the initial and final regions.
They short-circuit. `selection_includes` and `selection_intersects` provide
the corresponding named relations.

Use `selection_measure` when endpoint subtraction defines a length. It sums
selected lengths within explicit limits; strings have no such operation.
Use `selection_size` to count selected elements in a separate sequence.

## Construct boundaries from discrete values

`selection_from_indices` coalesces sorted distinct integer indices into
initially unselected boundaries. For example, `{1, 2, 4}` produces `{1, 3, 4, 5}`.
`selection_to_indices` enumerates selected indices below an explicit limit.

`selection_from_values` accepts a successor operation for other discrete
domains, including strings. The successor must strictly advance in the
coordinate ordering and must not pass the following input value. Adjacent
values coalesce by ordering equivalence, without requiring equality operators.
For example, values `"ab"` and `"abc"`, with respective successors `"abc"`
and `"ac"`, produce boundaries `{"ab", "ac"}`.

## Rearrange selected elements

`selection_stable_partition` places unselected elements before selected
elements. `selection_gather` gathers selected elements around a pivot offset.
Both preserve the order within each resulting subsequence and support forward
iterators. `selection_for_each` visits selected elements and returns the
callback's resulting state.

See @ref stlab_selection_algorithms "Selections" for intersection, difference,
exclusive-or, partitioning, size, and boundary lookup operations.
