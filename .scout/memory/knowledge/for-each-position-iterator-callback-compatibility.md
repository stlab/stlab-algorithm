---
title: "for_each_position iterator callback compatibility"
entity_type: decision
confidence: 0.95
created: 2026-12-23T16:56:03Z
last_accessed: 2026-12-23T16:56:03Z
last_reinforced: 2026-12-23T16:56:03Z
access_count: 1
sources:
  - "include/stlab/algorithm/for_each_position.hpp:23-32"
tags: ["for_each_position", "iterators", "compatibility"]
tier: knowledge
source: inferred
---

# for_each_position iterator callback compatibility

On branch stlab-forest, `for_each_position` deliberately invokes its callback with a mutable iterator lvalue while requiring the callback not to change the iterator or invalidate unvisited positions. Do not replace the callback argument with a const reference without checking output-iterator compatibility: an existing counted output-iterator use failed under that restriction, so the mutable-reference interface and documented precondition were retained.
