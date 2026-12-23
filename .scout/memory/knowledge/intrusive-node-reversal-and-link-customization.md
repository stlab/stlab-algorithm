---
title: "Intrusive Node Reversal and Link Customization"
entity_type: concept
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "include/stlab/iterator/set_next.hpp:59-111"
  - "include/stlab/iterator/node_concepts.hpp:25-34"
  - "include/stlab/algorithm/node_reverse.hpp:55-115"
tags: ["intrusive-node", "set-next", "reverse-nodes", "reverse-append", "forward-node-iterator", "unsafe"]
tier: knowledge
source: inferred
---

# Intrusive Node Reversal and Link Customization

The node utilities are an unsafe customization boundary: stlab::unsafe::set_next_fn<I> is the specialization point that rewrites successor and, for bidirectional nodes, predecessor links. forward_node_iterator requires forward_iterator plus set_next support, while reverse_append/reverse_nodes change links in place and return the new beginning without moving node values or changing nodes outside the range. Changes to node algorithms must preserve finite-range preconditions, end positions, O(N) behavior, and reciprocal bidirectional links. Source: include/stlab/iterator/set_next.hpp:59-73, 80-111; include/stlab/iterator/node_concepts.hpp:25-34; include/stlab/algorithm/node_reverse.hpp:55-115.
Aliases / also known as: stlab::unsafe::set_next_fn, set_next_fn, set_next, forward_node_iterator, stlab::unsafe::reverse_append, reverse_append, stlab::unsafe::reverse_nodes, reverse_nodes, intrusive node reversal, node links
