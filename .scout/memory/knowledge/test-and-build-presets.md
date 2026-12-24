---
title: "Test and Build Presets"
entity_type: procedure
confidence: 0.70
created: 2026-12-23T16:53:36Z
last_accessed: 2026-12-23T16:53:36Z
last_reinforced: 2026-12-23T16:53:36Z
access_count: 1
sources:
  - "README.md:68-87"
  - "CMakePresets.json:3-98"
  - ".github/workflows/ci.yml:1-3"
  - ".github/workflows/ci.yml:38-73"
  - ".github/workflows/ci.yml:89-96"
tags: ["cmake", "preset", "ctest", "ninja", "clang-tidy", "docs", "ci"]
tier: knowledge
source: inferred
---

# Test and Build Presets

Use CMake presets rather than ad hoc build flags for repository verification. The test preset configures a Debug Ninja build in build/test with testing enabled and exports compile commands; build with cmake --build --preset=test and run ctest --preset=test --no-tests=error. clang-tidy and docs use their named presets. CI repeats test builds across GCC/Clang and Windows/macOS, plus Linux clang-tidy, and builds docs only for releases. Do not edit CMakePresets.json or .github/workflows/ci.yml as generated/template-managed files without the cpp-library initialization workflow. Source: README.md:68-87; CMakePresets.json:3-98; .github/workflows/ci.yml:1-3, 38-73, 89-96.
Aliases / also known as: CMake build workflow, test preset, clang-tidy preset, docs preset, ctest preset, Ninja build, repository verification commands
