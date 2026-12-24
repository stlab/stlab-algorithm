---
title: "Selection value construction preserves move-only coordinates"
entity_type: pattern
confidence: 0.99
created: 2026-12-23T22:25:00Z
last_accessed: 2026-12-23T22:25:00Z
last_reinforced: 2026-12-23T22:25:00Z
access_count: 1
sources:
  - "include/stlab/algorithm/selection_algorithms.hpp:1110-1135"
  - "tests/selection_algorithms_test.cpp:101-119"
tags: ["selection", "generic-algorithms", "move-semantics", "regression"]
tier: knowledge
---

# Selection value construction preserves move-only coordinates

`selection_from_values` supports move-only coordinates when the input reference permits moving, for example through `std::move_iterator`. Its constraints require a movable coordinate constructible from the input reference and writable to the output, not unconditional coordinate copyability. The `std::indirectly_copyable<I, O>` requirement does not imply a copyable value type when the input reference is an rvalue.

Preserve the endpoint lifetime ordering: compute the successor before moving the run's first coordinate into output; finish adjacency comparisons before moving the run's final endpoint. Assigning either consumed local as an lvalue silently strengthens the implementation to require copying and breaks otherwise accepted inputs. Keep both endpoint writes as moves rather than adding a copyability constraint.

The move-only value-coordinate regression consumes values {1, 2, 4} through move iterators and requires coalesced boundaries {1, 3, 4, 5}. Restoring the old lvalue output assignments was verified to fail with a deleted-copy-constructor diagnostic; the moved-endpoint implementation passes.
