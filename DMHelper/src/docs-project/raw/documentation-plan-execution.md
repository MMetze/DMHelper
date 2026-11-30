# DMHelper user-documentation enhancement plan

**Baseline:** source-declared 3.11.1 pre-release, branch `v3.12`, commit `398d167f9f0d3c6aee720c3047160b445100715e`. Audit date 2026-10-11.

This plan updates user documentation, not the application. Existing-guide assessment and release-note evidence follow the execution plan. Companion deliverables: [feature/function inventory](feature-function-inventory.md), [smoke-test plan](smoke-test-plan.md).

## Outcomes

1. A beginner can install, create/save a campaign, add a party/map, start a battle and safely publish to players without guessing where controls live.
2. An experienced DM can find every supported operation and understand persistence, player visibility, ruleset dependencies, external-service requirements and limitations.
3. A custom-rules author can configure data/templates without confusing compatibility-only classes with supported editing workflows.
4. A maintainer can trace every active feature ID to a guide section and a smoke/regression decision.

## Documentation architecture

Keep the existing three-guide product shape:

- **Getting Started:** task-driven 20-30 minute synthetic campaign tutorial, not a reference dump.
- **User Guide:** searchable complete task/reference guide, organized by workflow and linked to quick-start recipes.
- **Ruleset and Templates:** advanced data/schema/template guide using existing Markdown source, updated for resources and current rule strategies.

Proposed sources under the existing `doc/` directory: `getting-started.md`, `users-guide.md` (or a linked chapter directory if size requires it), updated `DM Helper Ruleset and Templates.md`, and `feature-coverage.csv`. These are proposals, not files already implemented by this audit.

Use Markdown as editable source and HTML/PDF as generated delivery formats. Preserve current bundled guide filenames and paths so existing Welcome/File/Help links keep working. Choose one reproducible renderer after checking existing release tooling; do not invent a new build dependency during this audit. Generate searchable PDFs with bookmarks, correct heading hierarchy, accessible image descriptions and clickable links.

The online edition may supplement but must not replace offline help. Do not advertise experimental Linux, remote-player sessions, or disabled GPU layer-video behavior as established support.

## Target user-guide table of contents

| Chapter | Must document | Inventory family / smoke |
|---|---|---|
| 1. Installation, first launch and orientation | Actual released platform packages, consent/update behavior, DM/player windows, contextual ribbon, Help/About, sample campaign and reset cautions | A01-A05, A15-A20 / S01, S27-S28 |
| 2. Campaign lifecycle and organization | New/open/save/save as/close, dirty prompts, nesting/reordering/icons, navigation history, notes, autosave vs backups, import/export and asset portability | A03-A04, A11-A14, C / S02, S12-S13 |
| 3. Parties and characters | Ruleset selection, template-driven sheets, party membership, portraits/tokens, supported character imports and Hero Forge prerequisites; source vs encounter overrides | C, R / S03, S19, S25 |
| 4. Text, notes, handouts and linked content | Rich formatting, links, linked Markdown refresh, translations/script fonts, text publishing/scroll/animation options, private notes and audio popups | C / S10, S24 |
| 5. Maps and world travel | Import/blank/media maps, manager and directories, scale/grids/calibration, markers/links, party travel/movement/time, camera/pan/zoom/rotation | M / S06, S14 |
| 6. Layers, drawing and fog | Layer order/reference/visibility, image/blank/grid/token/video/draw/effect/particle variants, fog tool modes, reveal/cover/fill/undo, image colorize and effects | M / S07-S08, S15-S16 |
| 7. Building and running encounters | Add PCs/monsters, battle maps/token layers, initiative strategies/groups/reminder events, rounds, attack/roll/damage/heal/conditions/health/resources, difficulty/XP where exposed; current combat-log persistence risks; no dedicated death-save or automatic recharge tutorial without implementation | B / S04-S05, S08, S18 |
| 8. Effects, spells and presentation | Shape/object/animated effects, attachment and layer positioning, spell defaults/casting/resources, exact supported animation controls and limitations | B, M, R / S09, S16, S20 |
| 9. Player screen and privacy | Publish/unpublish/freeze, camera crop, fullscreen via F/Escape and OS monitor placement/grid locks, initiative/token/name categories, health-bar modes, overlays; OS screenshots rather than an unverified in-app save command; DM-only vs player-visible content | A08-A09, M, B / S06-S09, S17, S23, S27 |
| 10. Audio and soundboard | Local/URL tracks, volume/loop/seek limitations by adapter, soundboard groups, Syrinscape desktop/online and YouTube prerequisites, network failure behavior | C / S11, S24, S26 |
| 11. Reference and preparation tools | Bestiary/action/token editing, spellbook/import/export, quick reference, DM screen, global search, dice/selected rolls, tables, shops/random markets | A18, R / S19-S22 |
| 12. Time, counters and overlays | Calendar/date/time advance, travel integration, countdown/start/pause/reset, fear/counter/timer overlays and persisted vs live state | R, M / S14, S23 |
| 13. Preferences and troubleshooting | Global vs campaign scope, data file reset/browse, template dependencies, missing media repair, backups/logs, update/privacy settings, packaged guide/media issues, recovery limits | A06-A17, A20-A21 / S13, S28 |
| Appendices | Terminology, file formats/version compatibility, verified shortcuts, per-adapter limitations, supported/conditional/disabled matrix, feature-to-chapter index | All / coverage contract |

Do not turn every source enum or legacy implementation into a documented feature. Exact labels/shortcuts must be verified in the running build and existing `.ui` files, not invented from method names.

## Standard feature-page recipe

Every feature entry should contain:

1. User goal and exact current UI path, with prerequisites and supported platform/ruleset.
2. A short sequence using the synthetic shared example, including a safe cancel/reset path.
3. Expected visible result in the DM view and player view separately.
4. What is saved in campaign/library/preferences, what is transient, and whether a source template/library is modified.
5. Constraints, conditional integrations, failure handling and links to related operations.
6. One representative screenshot or annotated diagram when UI is non-obvious; redact keys, personal paths, hidden campaign text and private logs.
7. Feature ID(s), guide version, source evidence and smoke/regression mapping in maintainers' metadata.

## Phased work packages

| Phase / priority | Work and owner | Dependencies | Acceptance / exit |
|---|---|---|---|
| D0 - P0, baseline reconciliation | Documentation owner + feature owners validate inventory rows marked uncertain/conditional, walk all ribbons/dialogs, compare actual guides with release-note changes | This audit | Every active row has verified UI entry/availability/persistence; unsupported items excluded; per-ID crosswalk created |
| D1 - P0, quick start and safety | Writer creates synthetic campaign tutorial; QA supplies screenshots. Cover save/close/export, fog and private publishing, health-bar defaults, first-launch paths | D0, owned fixture pack | New user independently completes tutorial in <=30 minutes; saved campaign reopens; no DM-secret leak; S01-S12 pass using tutorial fixture |
| D2 - P0, core full-guide chapters | Feature owners/writer complete campaign, maps/layers/fog, combat, player screen and local media chapters | D0-D1 | All core active feature IDs have usable steps and persistence/privacy notes; no dead screenshot/UI path; S02-S18 selected cases pass |
| D3 - P1, reference and customization | Library/rules owner updates character/monster/spell/template/resource/initiative/conditions coverage; writer covers tools/audio/calendar and advanced operations | D0, current data/schema verification; D2 useful but not a hard blocker | Every active R/C tool family documented; scalar vs resource health and global vs campaign scope are explicit; synthetic examples load; S19-S24 pass |
| D4 - P1, integration/platform constraints | Authorized testers validate import/audio/update workflows and packaging/display differences; writer records conditional requirements/error paths | D0 and test accounts/actual released packages | Conditional operations have prerequisites and last-verified context; unavailable services recorded, not guessed; S25-S28 results/waivers |
| D5 - P0 before release, publish and package | Release engineer establishes Markdown -> HTML/PDF process, retains names, updates packaging/help delivery as needed; QA checks installed packages | D1-D4 content ready, renderer decision | All in-app guide links open installed correct-version files offline; PDF text searchable/bookmarks/links work; no stale packaged copy |
| D6 - ongoing | Maintainers add documentation/test crosswalk review to feature-change checklist and release process | D5 | No active feature ID without guide/test disposition; changed UI/assets/flags update docs in same logical change |

Suggested staffing: one writer/editor, one rotating feature owner per chapter, one QA tester and one release owner. Estimate after a pilot of D1/D2; do not promise a schedule from source-file count alone.

## Coverage contract

Proposed `feature-coverage.csv` columns:

`feature_id, feature_name, availability, ui_entry, source_file_line, guide_section, quickstart_step, smoke_id, regression_disposition, platform_ruleset_prerequisites, owner, last_verified_version, status`

- Every inventory ID needs a row. Active IDs require a guide section and smoke or explicit regression-only rationale.
- Conditional IDs need supported adapter/platform/account prerequisites and a blocked-test policy.
- Disabled/internal/legacy-only IDs require exclusion or compatibility-note disposition; they do not inflate supported-feature coverage.
- A smoke scenario can cover several IDs, but the per-ID mapping must name the exact operation checked, not just a broad chapter.
- Source file/line anchors can drift; use feature IDs as stable cross-document identifiers and refresh source links when code moves.

## Required evidence and assets

- Synthetic reusable campaign + two maps + two-window screenshots across image, battle, fog, groups, health-bars, effects and text.
- Before/after screenshots for grid sizing, layer order, fog undo, token editing and player privacy.
- Template/resource field diagrams and global/campaign settings scope table.
- Audio adapter capability matrix based on implementation and live authorized checks.
- Calendar/travel example with deterministic scale/time values.
- Installed help/open-guide evidence on released Windows/macOS architectures; capture package versions.
- Sanitized failure screenshots for missing asset, invalid data and unavailable integration.

## Documentation validation and definition of done

1. Run local link/anchor and crosswalk checks; zero missing source or documentation targets.
2. Render source and inspect HTML/PDF headings, bookmarks, search, links, image captions and offline readability.
3. Walk each changed recipe against the release candidate with fixture pack; record case status and source version.
4. Run existing health-resource CTest through CMake Tools plus selected proposed smoke cases. A documentation change that only alters prose does not justify rebuilding all application code.
5. Open guides from Welcome, File and Help on installed packages; preserve exact existing filenames/locations or wire intentional changes in a separately reviewed implementation.
6. Have a non-author novice complete quick start and experienced DM locate advanced operations using index/search.
7. No invented feature promises, no real secrets/player data in examples and no reproductions of copyrighted rules/manual text.
8. Release owner signs off exceptions, unresolved conditional availability and test coverage. Maintain a version/date header in every generated guide.

## Scope not implemented by this audit

The guides have not been rewritten, screenshots/fixtures have not been generated, packaging has not been changed, new test code has not been implemented, and smoke cases have not been run. This document is a prioritized plan and acceptance contract; the companion inventory is source inspection, not runtime certification.

## Source-discovered blockers to verify before publication

The combat audit reports high-risk battle-ribbon lifecycle disconnection and loss of live statistics on encounter switches, plus medium ordering/accounting/resource-default/event-restore risks. These findings are source-backed, not reproduced runtime failures. D0 must reproduce or dismiss them using focused cases; any fixes are separate implementation tasks. Until resolved, the guide must not promise durable combat statistics or uniformly correct alternate initiative behavior. Complete export/import portability also needs explicit limitations for linked files and map layers. Do not silently convert these limitations into smoke-test passes or rewrite product code in a documentation change.
