---
title: "Node Link Recipe"
entity_type: procedure
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "include/stlab/iterator/set_next.hpp:50-73"
  - "tests/node_algorithms_test.cpp:41-51"
  - "include/stlab/iterator/node_concepts.hpp:25-34"
tags: ["node-link", "set-next-fn", "customization", "intrusive-iterator", "test-recipe"]
tier: knowledge
source: inferred
---

# Node Link Recipe

To support a node type, specialize stlab::unsafe::set_next_fn<I> with a default-constructible callable accepting two const I& values and update the successor so it equals y; for bidirectional iterators also update y's predecessor to x. Node iterator tests should verify static concept membership and behavior for splice, skip, reverse, empty, and invalid categories. Preserve node values and iterator positions; do not make set_next generic for ordinary pointers or nodes that cannot support end positions. Source: include/stlab/iterator/set_next.hpp:50-73; tests/node_algorithms_test.cpp:41-51, static assertions at the start; include/stlab/iterator/node_concepts.hpp:25-34.
Aliases / also known as: node link customization recipe, set_next_fn specialization, intrusive iterator setup, node hook, set_next implementation, node iterator specialization
