# STLab Algorithm

STLab Algorithm is a header-only C++20 library of generic algorithms that
complement the standard library. Prefer standard algorithms when they provide
the required semantics. The `stlab::algorithm` CMake target propagates C++20
and the generated version configuration header.

## Build, test, and lint

Use CMake 3.24 or later, Ninja, and a C++20 compiler. Run from the repository
root; on Windows, use a Visual Studio developer terminal.

```text
cmake --preset=test
cmake --build --preset=test
ctest --preset=test --no-tests=error -E "install|package"
```

To build and run one CTest executable:

```text
cmake --build --preset=test --target algorithm_families_test
ctest --preset=test --no-tests=error -R "^algorithm_families_test$"
```

`CMakeLists.txt` lists the test targets. To run static analysis and its tests:

```text
cmake --preset=clang-tidy
cmake --build --preset=clang-tidy
ctest --preset=clang-tidy --no-tests=error -E "install|package"
```

For the API reference and tutorials, put Doxygen on `PATH` and run:

```text
cmake --preset=docs
cmake --build --preset=docs
```

Use the repository's `.clang-format` on C++ sources. Its C++20 setting is
necessary to preserve `<=>`; see stlab/cpp-library#88. Do not format
`include/stlab/algorithm/config.hpp.in` with clang-format: it changes CMake
substitution tokens.

## Architecture and conventions

- Public algorithm and iterator headers are registered in `cpp_library_setup`
  in `CMakeLists.txt`, along with tests, examples, and Doxygen inputs. Register
  additions there. CMake generates `stlab/algorithm/config.hpp` in the build
  tree from `config.hpp.in`; public headers use its version-namespace macros.
- Many algorithms provide iterator/sentinel and range overloads. Keep their
  contracts aligned and preserve borrowing and iterator-lifetime constraints.
  Public API comments describe preconditions, reference ownership, complexity,
  and examples; Doxygen groups and navigation are configured in
  `docs/reference.dox` and `docs/DoxygenLayout.xml`.
- `for_each_position` passes a mutable iterator lvalue to support output
  iterators; callbacks must not change the iterator or invalidate unvisited
  positions.
- Boundary selections store strictly increasing transition points and an
  initial selected state. Every boundary toggles the state, including at the
  boundary. Offset algorithms require standard signed or unsigned integer
  indices and bounds within the input; preserve both the initial and final
  states when changing selection operations.
- Balanced reduction uses binary-counter slots to group operands while
  preserving input order; an occupied slot contains earlier operands than its
  carry. Node algorithms instead mutate intrusive links through
  `stlab::unsafe::set_next_fn<I>`; bidirectional customizations also update
  the successor's predecessor. Node ownership remains with the caller.
- Tests use doctest. Test sources are registered in `CMakeLists.txt`;
  `SHARED_TEST_MAIN ON` supplies their shared main and doctest implementation.
  Do not define `DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN` in ordinary test sources.
  The test build also checks that registered public headers compile alone.
