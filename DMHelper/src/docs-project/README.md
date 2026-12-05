# DMHelper user-documentation and smoke-test project

Working folder for rebuilding the DMHelper user documentation and smoke-test suite.
**Not shipped:** build staging copies `src/doc/*` into packages, so working material stays
here. Only finished guides go into `src/doc/`.

- **Origin:** a static source audit by a GitHub Copilot session, 2026-10-11, on branch `v3.12` @ `398d167`.
  The app version was 3.11.1 pre-release.
- **Ingested into Claude:** 2026-11-29. Spot-checked anchors (`mainwindow.cpp:1403/3052`,
  `battleframe.cpp:4363/5514`, `battledialogmodel.cpp:950`) still match the current tree, and
  `dmversion.h` is still 3.11.1.
- **Nothing in the audit was runtime-tested.** Every claim is source inspection only.

## Start-of-session protocol (Claude)

1. Read this file and [PLAN.md](PLAN.md). Find the next unchecked work package.
2. Load **only** the inventory file for that package's subsystem (the files are 15–95 KB each).
3. Check [KNOWN-ISSUES.md](KNOWN-ISSUES.md) before documenting any combat, export or spell workflow.
4. Verify against current code and `.ui` labels before writing. Inventory line anchors can drift.
5. Update `doc_status` / `smoke_status` in [feature-coverage.csv](feature-coverage.csv) for every ID touched.
6. Tick the work package in PLAN.md and add a one-line entry to its log.

## Files

| File | Role | Canonical? |
|---|---|---|
| [PLAN.md](PLAN.md) | Ordered work packages, open decisions, status log | **Yes, the driver** |
| [KNOWN-ISSUES.md](KNOWN-ISSUES.md) | Source-found defects/limits that constrain what docs may promise | Yes |
| [OFFLINE-REVIEW.md](OFFLINE-REVIEW.md) | The maintainer's review list after the unattended WP3–WP7 run: decisions, assumptions, in-app checks, screenshots | Yes, until worked through |
| [smoke/manual-checklist.md](smoke/manual-checklist.md) | Fill-in manual smoke checklist S01–S28 (fixtures in `../testdata/smoke/`) | Yes |
| [../dev/architecture/](../dev/architecture/README.md) | Architecture decisions shared by code and docs. Guide text about this behaviour takes its wording from each file's "User-facing summary" | No (lives in `dev/`) |
| [feature-coverage.csv](feature-coverage.csv) | One row per feature ID (294), with doc/smoke tracking columns | Yes, the tracker |
| [smoke-spec.md](smoke-spec.md) | S01–S28 scenarios, fixture pack, tiers, existing automation contract | Yes |
| [existing-docs-assessment.md](existing-docs-assessment.md) | State of current PDFs/MD/in-app help + proposed guide TOC; **full-text review of the 2020 PDFs with reuse verdicts** (end of file) | Reference |
| [ui-labels.md](ui-labels.md) | Real ribbon tab names, verified shortcut table, Designer defects, then the raw label harvest of all 106 `.ui` files | **Yes, for labels** |
| [original-copilot-plan.md](original-copilot-plan.md) | Copilot's D0–D6 plan (superseded by PLAN.md, kept for its acceptance criteria) | Reference |
| `inventory/` | Feature inventory split by subsystem (see below) | Reference |
| `raw/` | Unmodified Copilot output, incl. 6,482-row function index and source-file index | Archive only |

### Inventory split (by feature-ID prefix)

| File | IDs | Contents |
|---|---|---|
| [00-overview.md](inventory/00-overview.md) | — | Scope, status vocabulary, top-level findings |
| [A-application.md](inventory/A-application.md) | A01–A23 | Startup, welcome, preferences, autosave/backups, help, logs, CLI, disabled network |
| [C-campaign.md](inventory/C-campaign.md) | C01–C19 | Campaign tree, save/export/import, text entries, parties, audio/soundboard, calendar |
| [B-combat.md](inventory/B-combat.md) | B01–B52 | Encounters, initiative, health/conditions/resources, effects, combat publishing. **Holds the high-risk findings** |
| [M-maps-player.md](inventory/M-maps-player.md) | M01–M68 | Maps, travel, grid/camera, layers, fog, player window, overlays |
| [R-rules-tools.md](inventory/R-rules-tools.md) | R01–R132 | Rulesets/templates, characters, bestiary, spells, references, dice, tables, search, time |

### Availability vocabulary (`availability` column)

Active 140 · Conditional 88 · Contextual 41 · Uncertain 11 · Legacy 8 · Disabled 2 · Internal 2 · Limited 2.
Only **Active / Contextual / Conditional** rows get user-guide procedures. Conditional rows also need a
prerequisites note. Uncertain rows must be triaged (WP0.3) first. Legacy, Disabled and Internal rows are
excluded or appear only as compatibility notes.

### Tracker status values

- `doc_status`: `todo` → `drafted` → `needs-app-verify` (has `<!-- VERIFY: -->` markers the user must
  check in the running app) → `verified`; or `excluded` (reason in `notes`); or `blocked` (waiting on a decision, named in `notes`).
- `smoke_status`: `not-run` / `automated` / `manual-script` / `pass` / `fail` / `blocked` / `regression-only` / `excluded`.
- `guide_section`: where the feature is documented, as `guide#anchor` (e.g. `users-guide#ch-maps`). Guides are
  `users-guide`, `getting-started` and `ruleset` (until WP4 builds it, the checker treats it as pending). Every row that
  isn't excluded must have one. WP1 set each row to its chapter; WP3 narrows rows to section anchors as chapters are
  written. `tools/check_docs.py` checks that every target exists.

## Guide sources and tools

- Sources, build script and writing conventions: [../doc-src/README.md](../doc-src/README.md).
- [tools/check_docs.py](tools/check_docs.py): after a build, checks links, anchors, embedded images, PDF bookmarks and
  the `guide_section` crosswalk. Run it at the end of every docs session.

## Hard rules (from CLAUDE.md, restated for this project)

- No Git actions of any kind. All changes stay uncommitted for the user.
- Never hand-edit `.ui` or restructure `.qrc`. If the docs need a UI change (e.g. a Help-dialog link to the
  Ruleset guide), describe it for the user to do in Qt Designer.
- New `.cpp`/`.h` files (e.g. smoke-test code) must be announced first and added to `CMakeLists.txt` in the same change.
- Don't document Disabled features (`INCLUDE_NETWORK_SUPPORT`, `LAYERVIDEO_USE_OPENGL`) as supported.
- Documentation work doesn't fix product code. Defects in KNOWN-ISSUES get fixed as separate, user-approved tasks.
- No copyrighted rulebook text in guides or fixtures. Use synthetic sentinel data.
