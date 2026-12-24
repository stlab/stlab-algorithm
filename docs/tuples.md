# Work with tuples

This tutorial shows C++ developers how to visit a heterogeneous tuple and use
a runtime index to select an element. It assumes you have completed
[Get started with STLab Algorithm](getting-started.md).

Replace `main.cpp` with this program:

```cpp
#include <stlab/algorithm/tuple.hpp>

#include <iostream>
#include <tuple>

int main() {
    std::tuple values{1, 2L, 3.0};
    stlab::tuple_for_each(values, [](auto& value) { ++value; });
    auto index = stlab::tuple_find_if(values, [](auto value) {
        return value == 3;
    });
    auto selected = stlab::tuple_get(
        values, index, [](auto value) { return static_cast<int>(value); }, -1);
    auto missing = stlab::tuple_get(
        values, 10, [](auto value) { return static_cast<int>(value); }, -1);
    std::cout << "Index: " << index << "; value: " << selected << '\n';
    std::cout << "Missing: " << missing << '\n';
}
```

Rebuild and run the test as in [Get started with STLab Algorithm](getting-started.md).
Confirm that the output includes:

```text
Index: 1; value: 3
Missing: -1
```

`tuple_for_each` visits elements in index order and passes references through to
the callback. `tuple_find_if` returns the first matching index, or the tuple size
if nothing matches. The predicate must accept every element type.
`tuple_get` invokes its function on the indexed element and converts the result
to the fallback's type. For an out-of-range index, it returns the fallback.
The function must be valid for every element type.

See @ref stlab_tuple_utilities "Tuple utilities" for indexed invocation,
compile-time indexed application, and tuple type utilities.
