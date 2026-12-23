# Migrate STLab and ASL algorithms

If you use STLab or Adobe Source Libraries (ASL) algorithms, this guide maps
those interfaces to C++20 standard algorithms and STLab Algorithm. The original
libraries retain deprecated adapters, so you can migrate callers incrementally.
STLab Algorithm itself contains no deprecated APIs.

## Before you begin

Use C++20 and add the `stlab::algorithm` CMake dependency to targets that call
the extracted algorithms directly. Keep the original library dependency for
forest containers, ASL types, and concurrency facilities.

The deprecated adapters preserve Boost iterator-pair ranges. For direct C++20
calls, turn a pair into `std::ranges::subrange(pair.first, pair.second)`, or pass
its two iterators.

## 1. Replace standard-equivalent calls

Use the corresponding `std::ranges` operation for ordinary sorting, searching,
copying, heap operations, set operations, partitioning, and transformations.
Use `<numeric>` algorithms for numeric wrappers such as `accumulate`; C++20
doesn't provide range overloads for these numeric algorithms.

Adapt the result when your caller uses the old return value:

| Old result | Direct C++20 result |
| --- | --- |
| Advanced output iterator from copy, transform, merge, or set operations | `.out` |
| New logical end from remove or unique | `.begin()` of the returned subrange |
| Iterator pair from mismatch | `{result.in1, result.in2}` |
| Boolean from next or previous permutation | `.found` |
| Partition point from stable partition | `.begin()` of the returned subrange |

For example, preserve a caller's output position with `.out`:

```cpp
auto end = std::ranges::copy(input, output).out;
```

Legacy equality and mismatch overloads with only a second starting iterator
assume a sufficiently long second sequence. Prefer bounded C++20 calls with both
complete ranges. `std::ranges::equal` compares lengths as well as values; an
unreachable second sentinel doesn't emulate prefix equality.

Default ranges ordering requires a totally ordered value type. If your type
only defines `<`, pass `std::less<>{}` explicitly. For a heterogeneous bound
search whose comparator only accepts one argument direction, use a projection
or a unary predicate with `std::ranges::partition_point`.

## 2. Replace distinctive algorithms

Use these names in the `stlab` namespace and include their individual headers:

| Legacy API | Replacement |
| --- | --- |
| ASL `binary_search`, which returns an iterator | `binary_find` in `binary_search.hpp` |
| ASL `copy_sentinal` | `copy_sentinel` in `copy.hpp` |
| ASL `sorted` | `strictly_sorted_until` in `sorted.hpp` |
| Strict ASL `is_sorted` overloads | `is_strictly_sorted` in `sorted.hpp` |
| ASL `size(selection, range)` | `selection_size` in `selection_algorithms.hpp` |
| ASL `selection_operation` | `selection_combine(...).out` |
| ASL `is_selected` | `selection_contains` |
| ASL `selection_find_boundary` | `selection_lower_bound` |
| ASL `selection_foreach` | `selection_for_each` |
| ASL `selection_stable_partition_about` | `selection_gather` |
| ASL `index_set_to_selection` | `selection_from_indices` |
| ASL `selection_to_index_set` | `selection_to_indices` |
| ASL `rotate`, with two boundary results | `rotate` in `rotate.hpp` |
| ASL `max_adjacent_difference` | The same name in `numeric.hpp` |
| STLab node reversal | The same names in `node_reverse.hpp` |
| STLab `reverse_until` | The same name in `reverse_until.hpp` |
| Generic STLab tuple operations | The names described in the next section, in `tuple.hpp` |

Other distinctive algorithms, including stable `min`, `max`, `median`, `gather`,
balanced reduction, and the four named selection Boolean combinations, retain
their names.

For selection algorithms, replace explicit Boolean initial-state flags with
`selection_state::unselected` or `selection_state::selected`. The state applies
before the first boundary. Existing range types with Boolean `start_selected()`
members remain supported. ASL adapters retain their legacy Boolean signatures.

For a four-argument `selection_stable_partition_about` call, combine the original
initial state with the parity of `prior_count`. Pass plain boundary storage so
the range's `start_selected()` member does not override the combined state:

```cpp
const bool inside = selection.start_selected() != (prior_count % 2 != 0);
const auto state = inside ? stlab::selection_state::selected
                          : stlab::selection_state::unselected;
auto boundaries = std::ranges::subrange(selection);
auto result = stlab::selection_gather(boundaries, range, pivot, state);
```

To replace `selection_operation_remainder`, combine the remaining first stream
with an empty second stream and keep its fixed second state. Extract `.out`
if the caller only needs the advanced output. The legacy consecutive-index
helper `find_sequence_end` remains in ASL; use `selection_from_indices` for
boundary construction rather than calling that helper directly.

Preserve the following semantic distinctions:

- Stable `stlab::max` returns the second equivalent argument; `std::max` returns
  the first. Reference selection results alias the caller's arguments.
- Balanced reduction preserves operand order and binary-counter grouping.
  `std::reduce` permits regrouping and reordering.
- ASL's no-argument range `is_sorted(range)` accepts equivalent neighbors.
  Its iterator, comparator, and projection overloads require strict ordering.
  Choose `std::ranges::is_sorted` or `stlab::is_strictly_sorted` accordingly.
- Existing `adobe::identity_element` specializations still govern the deprecated
  Adobe reductions. Specialize `stlab::identity_element` or pass an identity
  explicitly when calling the extracted reductions.

## 3. Update tuple and node customization calls

Replace `tuple_find`, `get_i`, and `void_i` with `tuple_find_if`, `tuple_get`,
and `tuple_invoke`. The extracted empty-tuple search returns zero, the tuple
size; the old `tuple_find` adapter preserves its historical result of one.
Future-specific tuple transformations remain in STLab.

Include `<stlab/iterator/node_concepts.hpp>` instead of
`<stlab/iterator/concepts.hpp>`. Use the `stlab::forward_node_iterator` concept
directly instead of `STLAB_CONCEPT(forward_node_iterator)`.

For node customization, specialize `stlab::unsafe::set_next_fn`. Existing Adobe
customizations remain supported through the ASL bridge. Do not define both an
Adobe and a STLab customization for the same iterator; migrate the hook and its
callers together. See the [node reversal tutorial](tutorial.md) for the hook's
contract and version-namespace placement.

## 4. Verify the migration

Build your callers with deprecation warnings enabled and run their existing
tests. Check tied values, strict versus non-strict ordering, empty inputs, output
positions, and any code that stores a returned reference or iterator. Remove the
old algorithm includes after their last caller migrates; keep original-library
includes still needed for other facilities.
