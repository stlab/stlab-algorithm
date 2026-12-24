---
title: "binary_find retains count across standard-library implementations"
entity_type: decision
confidence: 0.99
created: 2026-12-23T20:29:10Z
last_accessed: 2026-12-23T20:29:10Z
last_reinforced: 2026-12-23T20:29:10Z
access_count: 1
sources:
  - "include/stlab/algorithm/binary_search.hpp:44"
  - "tests/algorithm_families_test.cpp:342"
tags: ["binary-find", "iterator-cost", "libstdc++", "regression"]
tier: knowledge
---

# binary_find retains count across standard-library implementations

For distinct unsized sentinels, binary_find materializes the end and count in one traversal. Pass that count through std::counted_iterator and std::default_sentinel to lower_bound: libstdc++ may remeasure iterator bounds when given a sized subrange, adding a full traversal. The counted-forward-iterator regression bounds total increments and caught 383 rather than at most 256 increments for 128 elements on Ubuntu GCC and Clang.
