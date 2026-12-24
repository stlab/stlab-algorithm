---
title: "Documentation Entry Points"
entity_type: concept
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "README.md:17-21"
  - "README.md:59-66"
  - "README.md:82-87"
  - "CMakeLists.txt:47-54"
  - "docs/getting-started.md:1-7"
  - "docs/getting-started.md:72-80"
tags: ["documentation", "getting-started", "doxygen", "tutorial", "migration"]
tier: knowledge
source: inferred
---

# Documentation Entry Points

Documentation is split into getting-started setup, domain tutorials, and a migration guide. CMake feeds specific Markdown and docs/reference.dox files into Doxygen, while README.md is the capability and command summary. For API changes, update the owning tutorial or reference page and run the docs preset with Doxygen available; generated build/docs/html is an output, not a source of truth. Source: README.md:17-21, 59-66, 82-87; CMakeLists.txt:47-54; docs/getting-started.md:1-7, 72-80.
Aliases / also known as: documentation entry points, getting started, range algorithms, reduction, selections, tuples, migration guide, Doxygen reference
