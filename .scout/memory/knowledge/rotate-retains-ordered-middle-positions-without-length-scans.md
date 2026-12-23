---
title: "Rotate retains ordered middle positions without length scans"
entity_type: decision
confidence: 0.99
created: 2026-12-23T17:16:20Z
last_accessed: 2026-12-23T17:16:20Z
last_reinforced: 2026-12-23T17:16:20Z
access_count: 1
sources:
  - "include/stlab/algorithm/rotate.hpp:27"
  - "include/stlab/algorithm/rotate.hpp:34"
  - "include/stlab/algorithm/reverse_until.hpp:36"
  - "tests/algorithm_families_test.cpp:491"
tags: ["algorithms", "rotation", "iterator-cost"]
tier: knowledge
---

# Rotate retains ordered middle positions without length scans

`stlab::rotate` returns the old and new middle positions in sequence order and must recover that ordering as part of rotation rather than separately traversing both halves to measure them. For common bidirectional iterators it retains the original reverse/reverse_until algorithm; forward iterators and distinct sentinels use a swap cycle that tracks whether the new middle passes the old one. An empty left half with a distinct unsized sentinel still needs a traversal to materialize the end iterator. A counted-forward-iterator regression guards against the extra length scan.
