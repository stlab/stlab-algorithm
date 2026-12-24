# STLab Algorithm

[![CI](https://github.com/stlab/stlab-algorithm/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/stlab/stlab-algorithm/actions/workflows/ci.yml)
[![Documentation](https://img.shields.io/badge/docs-reference-blue)](https://stlab.github.io/stlab-algorithm/)

STLab Algorithm provides C++20 generic algorithms that complement the standard
library. Use it for stable reference selection, balanced reduction, boundary
selections, tuple operations, and intrusive node algorithms. It is header-only
and depends only on the C++ standard library.

Use C++20 standard algorithms, including `std::ranges`, when they provide the
operation you need. This library doesn't duplicate them or provide deprecated
STLab or Adobe Source Libraries (ASL) interfaces.

## Use the library

Include [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) in your CMake
project, then fetch version 4.0.0 and link `stlab::algorithm`:

```cmake
CPMAddPackage("gh:stlab/stlab-algorithm@4.0.0")
target_link_libraries(YOUR_TARGET PRIVATE stlab::algorithm)
```

Replace `YOUR_TARGET` with your executable or library target. Version 4.0.0
is the first standalone release, using STLab 3.0.1 as its version baseline.
The major increment reflects the C++20 requirement and canonical APIs; this
package is not a drop-in replacement for the complete STLab library. See the
[migration guide](docs/migration.md) when moving existing callers.

To develop against a local checkout instead, use:

```cmake
add_subdirectory("${STLAB_ALGORITHM_SOURCE_DIR}" stlab-algorithm-build)
target_link_libraries(YOUR_TARGET PRIVATE stlab::algorithm)
```

Set `STLAB_ALGORITHM_SOURCE_DIR` to the checkout's absolute path. CMake
generates the version configuration header and propagates the C++20 requirement.

Include individual headers for the operations you use:

```cpp
#include <stlab/algorithm/binary_search.hpp>
#include <stlab/algorithm/reduce.hpp>
#include <stlab/algorithm/sort.hpp>
#include <functional>
#include <vector>

int main() {
    std::vector values{3, 1, 2, 1};
    stlab::sort_unique(values); // {1, 2, 3}
    auto found = stlab::binary_find(values, 2);
    auto sum = stlab::reduce_balanced(values, std::plus<int>{}); // 6
    return found == values.begin() + 1 && sum == 6 ? 0 : 1;
}
```

## Choose an algorithm

The following families preserve semantics not supplied by a direct C++20
standard algorithm:

| Task | Headers under `stlab/algorithm/` |
| --- | --- |
| Select stable references, including the last equivalent maximum | `select.hpp`, `minmax.hpp`, `median.hpp`, `clamp.hpp` |
| Reduce in left-to-right, binary-counter grouping | `reduce.hpp`, `identity_element.hpp` |
| Combine boundary selections or partition selected elements | `selection_algorithms.hpp` |
| Gather elements or obtain both rotation boundaries | `gather.hpp`, `rotate.hpp` |
| Find equivalence matches, runs, or strictly ordered prefixes | `binary_search.hpp`, `find.hpp`, `sorted.hpp` |
| Copy bounded sequences or sentinel-terminated values; filter optional results | `copy.hpp`, `filter.hpp` |
| Process positions, generated values, adjacent differences, or partial reversals | `for_each_position.hpp`, `iota.hpp`, `numeric.hpp`, `reverse_until.hpp` |
| Apply tuple operations or container conveniences | `tuple.hpp`, `append.hpp`, `erase.hpp`, `sort.hpp` |
| Reverse intrusive node links without moving values | `node_reverse.hpp` |

For node iterators, include `<stlab/iterator/node_concepts.hpp>` and specialize
the hook from `<stlab/iterator/set_next.hpp>`. Node ownership and forest
containers remain outside this library.

See [Get started with STLab Algorithm](docs/getting-started.md) for a complete
CMake example and tutorials, or the [migration guide](docs/migration.md) for
old API replacements.

## Build and verify

Use a C++20 compiler, CMake 3.24 or later, and Ninja. Run these commands from
the checkout; on Windows, use a Visual Studio developer terminal:

```text
cmake --preset=test
cmake --build --preset=test
ctest --preset=test --no-tests=error
```

Confirm that all tests and the node tutorial example pass. These commands use
the build tree and don't install the library.

To generate the API reference and tutorials, put Doxygen on `PATH` and run:

```text
cmake --preset=docs
cmake --build --preset=docs
```

Open `docs\index.html` in the checkout to read the generated documentation.
