---
title: "Selection queries preserve boundary traversal information"
entity_type: decision
confidence: 0.99
created: 2026-12-23T17:57:22Z
last_accessed: 2026-12-23T17:57:22Z
last_reinforced: 2026-12-23T17:57:22Z
access_count: 1
sources:
  - "include/stlab/algorithm/selection_algorithms.hpp:405"
  - "include/stlab/algorithm/selection_algorithms.hpp:434"
  - "tests/selection_algorithms_test.cpp:319"
  - "tests/selection_algorithms_test.cpp:334"
tags: ["selection", "algorithm-complexity"]
tier: knowledge
---

# Selection queries preserve boundary traversal information

For sized input ranges, selection_size computes selected length from the boundary offsets and input size without visiting input elements; unsized input ranges retain a single-pass fallback. is_selected accumulates parity while binary-searching the boundaries, retaining logarithmic comparison complexity without a separate traversal from the beginning to the bound. Counted iterator tests guard these properties.
