# Search and rearrange ranges

This tutorial shows C++ developers how to sort and search a sequence, gather
matching elements, and select a stable reference. It assumes you have completed
[Get started with STLab Algorithm](getting-started.md).

Replace `main.cpp` with this program:

```cpp
#include <stlab/algorithm/binary_search.hpp>
#include <stlab/algorithm/gather.hpp>
#include <stlab/algorithm/minmax.hpp>
#include <stlab/algorithm/sort.hpp>

#include <iostream>
#include <vector>

int main() {
    std::vector values{3, 1, 2, 1};
    stlab::sort_unique(values);
    auto found = stlab::binary_find(values, 2);
    if (found == values.end()) return 1;
    std::cout << "Found: " << *found << '\n';

    std::vector numbers{0, 1, 2, 3, 4, 5};
    auto [first, last] = stlab::gather(
        numbers, numbers.begin() + 3, [](int x) { return x % 2 == 0; });
    std::cout << "Gathered:";
    for (auto i = first; i != last; ++i) std::cout << ' ' << *i;
    std::cout << '\n';

    int a = 7, b = 7;
    std::cout << "Max chooses second: "
              << (&stlab::max(a, b) == &b) << '\n';
}
```

Rebuild and run the test as in [Get started with STLab Algorithm](getting-started.md).
Confirm that the output includes:

```text
Found: 2
Gathered: 0 2 4
Max chooses second: 1
```

`sort_unique` sorts the container and erases duplicates. `binary_find` requires
an already sorted range and returns the first comparator-equivalent element,
or the end iterator. Its iterator borrows the input; don't use it after an
operation invalidates the iterator or destroys the range.

`gather` stably moves matching elements together around the supplied pivot and
returns the boundaries of that group. The pivot must belong to the range or be
its end. `stlab::max` returns a reference to one of its lvalue arguments; for
equivalent arguments it selects the second. Keep the arguments alive while you
use that reference.

For more operations, see @ref stlab_sorting_algorithms "Sorting and searching",
@ref stlab_nonmutating_algorithms "Non-mutating algorithms", and
@ref stlab_mutating_algorithms "Mutating algorithms". These include stable
minimum and median selection, strict-order checks, bounded and sentinel copies,
filtering, rotation, container append and erase, generated values, and
position traversal.
