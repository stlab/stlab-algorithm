---
title: "shared-doctest-main-registration"
entity_type: pattern
confidence: 0.99
created: 2026-12-24T21:21:50Z
last_accessed: 2026-12-24T21:21:50Z
last_reinforced: 2026-12-24T21:21:50Z
access_count: 1
sources:
  - "CMakeLists.txt:54-55"
  - "CMakeLists.txt:70"
  - ".github/copilot-instructions.md:70-73"
tags: ["testing", "cmake", "doctest"]
tier: knowledge
---

# shared-doctest-main-registration

Ordinary test executables registered in cpp_library_setup share a single generated main and doctest implementation through SHARED_TEST_MAIN ON. Keep DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN out of ordinary test sources and do not add a per-target main compile definition; otherwise the shared runtime can conflict with a second implementation. Preserve the opt-in when registering new tests. CMakeLists.txt:54-55 registers all five doctest sources; CMakeLists.txt:70 enables the shared runtime; .github/copilot-instructions.md:70-73 states the contributor invariant. Validation linked all five executables to stlab-algorithm_doctest_main.lib and both ordinary and strict clang-tidy non-install CTest suites passed 7/7.
