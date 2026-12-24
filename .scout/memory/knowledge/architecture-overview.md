---
title: "Architecture Overview"
entity_type: concept
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "README.md:3-10"
  - "README.md:45-66"
  - "CMakeLists.txt:22-68"
tags: ["architecture", "header-only", "c++20", "public-api", "stlab-algorithm"]
tier: knowledge
source: inferred
---

# Architecture Overview

Purpose: a header-only C++20 generic-algorithm library that complements std::ranges and std::algorithms rather than duplicating them. Boundaries: public headers live under include/stlab/algorithm and include/stlab/iterator; CMake registers them and tests/docs through cpp_library_setup. Some range algorithms provide both iterator and range overloads; check the relevant header rather than assuming both exist. Public contracts preserve preconditions and complexity, and deprecated ASL/STLab interfaces are excluded. First-to-read paths are README.md for capabilities and build commands, CMakeLists.txt for the public surface, and the relevant include/stlab header before tests. Source: README.md:3-10, README.md:45-66; CMakeLists.txt:22-68.
Aliases / also known as: Architecture Overview, architecture, library boundaries, public API, header-only library, stlab-algorithm, STLab Algorithm
