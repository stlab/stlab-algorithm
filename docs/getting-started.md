# Get started with STLab Algorithm

If you're a C++ developer, this guide shows you how to add STLab Algorithm to a
CMake project and use it to sort, search, and reduce a sequence. The library is
header-only, uses C++20, and complements rather than replaces standard
algorithms. For legacy API replacements, see the [migration guide](migration.md).

## Before you begin

You need a checkout of this repository, a C++20 compiler, CMake 3.24 or later,
and Ninja. CMake also needs access to the build dependencies through a
configured CPM cache or an internet connection. On Windows, use a Visual Studio
developer terminal.

## Create a project

1. Create a directory for the example and add a `CMakeLists.txt` file:

   ```cmake
   cmake_minimum_required(VERSION 3.24)
   project(algorithm_example LANGUAGES CXX)

   set(BUILD_TESTING OFF CACHE BOOL "")
   set(STLAB_ALGORITHM_INSTALL OFF CACHE BOOL "")
   add_subdirectory("${STLAB_ALGORITHM_SOURCE_DIR}" stlab-algorithm-build)

   add_executable(getting_started main.cpp)
   target_link_libraries(getting_started PRIVATE stlab::algorithm)
   enable_testing()
   add_test(NAME getting_started COMMAND getting_started)
   ```

   `stlab::algorithm` supplies the include paths and C++20 requirement. CMake
   generates the library's configuration header in its build tree.

2. Add `main.cpp` in the same directory:

   ```cpp
   #include <stlab/algorithm/binary_search.hpp>
   #include <stlab/algorithm/reduce.hpp>
   #include <stlab/algorithm/sort.hpp>

   #include <functional>
   #include <iostream>
   #include <vector>

   int main() {
       std::vector values{3, 1, 2, 1};
       stlab::sort_unique(values);
       auto found = stlab::binary_find(values, 2);
       auto sum = stlab::reduce_balanced(values, std::plus<int>{});

       if (found == values.end() || *found != 2 || sum != 6) return 1;
       std::cout << "Found " << *found << "; sum = " << sum << '\n';
   }
   ```

   `sort_unique` modifies the vector. `binary_find` returns an iterator into
   that vector, or its end iterator if there is no equivalent value.

## Build and verify

1. From the example directory, configure the project:

   ```text
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSTLAB_ALGORITHM_SOURCE_DIR=PATH_TO_STLAB_ALGORITHM
   ```

   Replace `PATH_TO_STLAB_ALGORITHM` with the absolute path to the checkout.
   Quote the argument if the path contains spaces.

2. Build the example:

   ```text
   cmake --build build
   ```

3. Run the example through CTest:

   ```text
   ctest --test-dir build -R "^getting_started$" --verbose
   ```

   Confirm that the test passes and its output includes:

   ```text
   Found 2; sum = 6
   ```

## Explore the library

The following tutorials use the same project setup. Replace `main.cpp` with a
tutorial's complete program, rebuild, and rerun the `getting_started` test:

- [Search and rearrange ranges](range-algorithms.md)
- [Reduce values](reduction.md)
- [Work with boundary selections](selections.md)
- [Work with tuples](tuples.md)
- [Reverse an intrusive node sequence](tutorial.md), which has its own example
  target and build instructions

For complete signatures and preconditions, browse the Reference topics and the
Index. Prefer a standard algorithm when it supplies the operation you need.
