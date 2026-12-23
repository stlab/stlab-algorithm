---
title: "Tuple Utilities Preserve Reference Categories"
entity_type: concept
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "include/stlab/algorithm/tuple.hpp:19-66"
  - "include/stlab/algorithm/tuple.hpp:79-151"
tags: ["tuple", "apply-indexed", "tuple-find", "tuple-get", "tuple-cat", "voidless-tuple"]
tier: knowledge
source: inferred
---

# Tuple Utilities Preserve Reference Categories

The tuple utilities are compile-time traversal helpers that preserve selected tuple element references and value categories through tuple_apply_indexed and std::forward forwarding. Runtime-indexed helpers tuple_get and tuple_invoke recurse over std::index_sequence-like tuple indices and provide a fallback or no-op when absent. tuple_cat_t and voidless_tuple are type-level composition operations. Changes to these helpers must retain constexpr behavior where documented, preserve callbacks and fallback types, and avoid runtime indexing assumptions. Source: include/stlab/algorithm/tuple.hpp:19-66, 79-151.
Aliases / also known as: stlab::tuple utilities, tuple utilities, apply_indexed, tuple_find_if, tuple_for_each, tuple_get, tuple_invoke, tuple_cat_t, voidless_tuple, tuple traversal
