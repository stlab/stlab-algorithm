---
title: "Release-tag documentation deployment policy"
entity_type: pattern
confidence: 1.00
created: 2026-12-26T00:55:56Z
last_accessed: 2026-12-26T00:55:56Z
last_reinforced: 2026-12-26T00:55:56Z
access_count: 1
sources:
  - ".github/workflows/ci.yml:13-14"
  - ".github/workflows/ci.yml:75-84"
tags: ["release", "documentation", "github-pages", "deployment-policy"]
tier: knowledge
---

# Release-tag documentation deployment policy

Documentation deployment is intentionally triggered only by release publication, not by pushes or pull requests (.github/workflows/ci.yml:13-14,75-84). The docs job uses the github-pages environment, so that environment's deployment policy must allow version tags as well as the main branch. The verified policies are main (branch) and v* (tag).

A main-only branch policy does not permit release tags: GitHub rejects the docs job before any runner steps, leaving no job logs. The exact rejection appears in the check-run annotations. Inspect the environment's deployment-branch-policies API when a release docs job fails with empty steps; changing the workflow trigger is not the remedy.
