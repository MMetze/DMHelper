# DMHelper feature and function inventory

**Audit date:** 2026-10-11. **Source baseline:** `398d167f9f0d3c6aee720c3047160b445100715e` on `v3.12`.
**Declared application version:** 3.11.1 pre-release (not inferred from branch name).

## Risk summary

**High documentation/reliability risk:** source-discovered battle-ribbon lifecycle and combat-statistics persistence problems can invalidate user recipes, while availability and tested support must be distinguished across the full feature set. This is a documentation/functional audit, not a full correctness or security review.

## Scope and reading guide

- Active product boundary: `DMHelper/src`. Archived backend/client/shared/test trees are not reviewed as supported products and were not modified. The current CMake file still references 14 archived shared `.cpp` files; that fact is recorded, not treated as a supported network feature.
- All **338 top-level local `.cpp` files** are indexed; **336** appear in the explicit application source list. Two additional files are unregistered. Every source-index row is discovery/accounting, not proof of a line-by-line behavioral audit.
- "Features and functions" means user-facing capabilities and operations, backed by implementation/UI evidence. This file documents those operations; the CSV companion indexes **6482 discovered qualified implementation definitions plus main**, including internal functions and legacy/unregistered files marked accordingly.
- The function index is a source-text discovery index, **not a C++ AST/reflection export**. It excludes inline header bodies, macro-generated methods, lambdas, and free functions other than `main`; it does not determine compiled branch reachability or public/private API semantics. Do not claim it is every C++ function in the repository.
- `Active` = reached from normal product wiring; `Conditional` = data/platform/service dependent; `Disabled` = excluded feature flag; `Legacy` = compatibility implementation; `Uncertain` = not enough reachability evidence; `Internal` = infrastructure. Source inspection does not establish runtime correctness.
- Stable IDs use A (application), C (campaign/content/audio), B (battle), M (maps/player), R (rules/libraries/tools). Feature families overlap where workflows cross subsystems; row counts are not independent button counts.
- This deliverable intentionally summarizes owned/reference content; it does not reproduce copyrighted rulebooks, guides, credentials or external-service payloads.
- Audit artifacts are stored outside the worktree. No application code, UI XML, feature flag, archived source, branch or commit was changed.

## Deliverables

- [Documentation enhancement plan](documentation-enhancement-plan.md)
- [Prioritized smoke-test plan](smoke-test-plan.md)
- [Implementation function index](implementation-function-index.csv)
- [Source-file accounting index](source-file-index.csv)
- [Per-feature documentation/smoke crosswalk](feature-documentation-smoke-crosswalk.csv) (proposed family-level routing; D0 must validate exact assertions)

## Inventory sections and ID counts

| Section | Referenced feature IDs |
|---|---:|
| Application | 23 |
| Campaign | 19 |
| Combat | 52 |
| Maps | 68 |
| Rules | 132 |


## Review findings

1. **High - combat workflow blockers:** the combat section reports battle-ribbon disconnection on model switches and live statistics not using the serialized model logger. It also records medium ordering/accounting/resource/event-restore risks with source locations, impact and minimal suggested fixes. These were not runtime-reproduced; validate before promising corresponding workflows. No fixes were made.
2. **Medium - documentation coverage:** use the evidence-based documentation assessment in the companion plan to reconcile release-note deltas with manuals. Source presence alone must not become a user promise.
3. **Medium - availability ambiguity:** network sessions, dormant legacy classes/publishers and the disabled OpenGL layer-video path need explicit exclusion/compatibility labels, rather than main-guide tutorials.
4. **Medium - smoke coverage:** existing automation covers startup dependencies and focused health/resource behavior, not the full interactive feature set, two-window privacy, portability, or online integrations.
5. **Info - source boundary:** the source list contains archived shared references and omits two on-disk local implementations. The index records these without repairing unrelated build/source organization.

## What looks correct

The architecture exposes clear feature families, a separate player presentation path, explicit source registration, configurable rules/templates, and an existing JSON-reporting smoke runner/CTest health-resource test that can be extended instead of replaced.

---

