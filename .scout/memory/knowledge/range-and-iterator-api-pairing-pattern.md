---
title: "Range and Iterator API Pairing Pattern"
entity_type: pattern
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "include/stlab/algorithm/find.hpp:24-75"
  - "include/stlab/algorithm/reduce.hpp:61-69"
  - "include/stlab/algorithm/reduce.hpp:114-126"
  - "include/stlab/algorithm/reduce.hpp:166-176"
tags: ["range-api", "iterator", "sentinel", "borrowed-range", "overload-pattern"]
tier: knowledge
source: inferred
---

# Range and Iterator API Pairing Pattern

Public algorithms are commonly exposed in both an iterator/sentinel overload and a ranges or borrowed-range overload. The range overload validates a range concept, forwards std::ranges::begin/end, moves predicates or operations when forwarding, and does not return an owning borrow. Preserve this pattern for new range APIs and test both overloads; range overloads should use the iterator overload's contract rather than duplicate semantics. Source: include/stlab/algorithm/find.hpp:24-75; include/stlab/algorithm/reduce.hpp:61-69, 114-126, 166-176.
Aliases / also known as: iterator range overload pattern, range overload, sentinel overload, ranges API pattern, borrowed_range, iterator-sentinel pair
