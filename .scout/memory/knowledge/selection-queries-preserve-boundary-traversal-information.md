---
title: "Selection queries preserve boundary traversal information"
entity_type: decision
confidence: 0.99
created: 2026-12-23T17:57:22Z
last_accessed: 2026-12-23T17:57:22Z
last_reinforced: 2026-12-23T17:57:22Z
access_count: 1
sources:
  - "include/stlab/algorithm/selection_algorithms.hpp:719"
  - "include/stlab/algorithm/selection_algorithms.hpp:825"
tags: ["selection", "algorithm-complexity"]
tier: knowledge
---

# Selection queries preserve boundary traversal information

For sized input ranges, selection_size computes selected length from the boundary offsets and input size without visiting input elements; unsized input ranges retain a single-pass fallback. selection_lower_bound and selection_upper_bound retain the preceding boundary count while binary-searching. selection_contains uses that count's parity without a second scan. Counted iterator tests guard these properties. Generic boundary queries accept ordered keys such as strings and floating-point values; only offset-based sequence operations require integer coordinates.
