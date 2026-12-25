---
title: "Public-header lint and template-instantiation coverage"
entity_type: pattern
confidence: 1.00
created: 2026-12-25T07:55:28Z
last_accessed: 2026-12-25T07:55:28Z
last_reinforced: 2026-12-25T07:55:28Z
access_count: 1
sources:
  - ".clang-tidy:1-17"
  - "CMakeLists.txt:25-56"
tags: ["clang-tidy", "public-headers", "testing"]
tier: knowledge
---

# Public-header lint and template-instantiation coverage

Keep clang-tidy's HeaderFilterRegex matching include/stlab headers so diagnostics from public template definitions instantiated in tests and examples are not suppressed as non-user code. Retain registered standalone-header checks and doctest execution as complementary validation: header self-sufficiency does not prove instantiated generic behavior. Sources: .clang-tidy:1-17 configures checks and the public-header filter; CMakeLists.txt:25-56 registers public headers, all five doctest test sources, and the node example.
