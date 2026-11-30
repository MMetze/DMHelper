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


---

# DMHelper user documentation assessment

**Scope:** Read-only assessment of shipped documentation and in-app help wiring in `DMHelper/src`. No repository or Git changes were made.  
**Assessment date:** 2026-10-11.  
**Path convention:** The clickable links below are relative to this report. The inline paths in the inventory and plan are source-relative paths, as if starting in `DMHelper/src/doc`.

## Executive summary

The source tree contains two legacy PDF user guides, a more recent but developer-oriented Ruleset & Template System guide in Markdown/HTML/PDF/DOCX forms, release notes for v3.9 and v3.10, and in-app first-start/what's-new HTML fragments. The PDFs are delivered alongside the application and the two user PDFs are opened from both the welcome screen and Help dialog. What's New and first-start content are separate HTML resources embedded through `resources.qrc`.

The most direct evidence of user-guide age is the Getting Started cover date (July 28, 2020); the User's Guide cover says v2.0, without a visible date in the inspected cover. The ruleset Markdown and HTML were last modified 2026-08-22 and contain current system/implementation detail, but their audience and subject are narrower than a full user guide. The in-app What's New fragment, modified 2026-10-02, combines v3.10 and v3.11 highlights.

**PDF extraction limitation:** no PDF text/page extraction package or command-line PDF utility was available. I did not install anything or infer unseen PDF content. Page totals were read from the existing PDF viewer; the Getting Started contents and the visible portion of the User's Guide contents were visually inspected. Thus, the User's Guide chapter list below is explicitly partial; a complete heading/page inventory requires running an extractor in an environment where one already exists.

## Documentation inventory and evidence

### PDFs and ruleset/template guide

| Artifact (path relative to `src/doc`) | Evidence observed | Topics evidenced |
|---|---|---|
| [DM Helper Getting Started.pdf](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Getting Started.pdf>) | 16 pages in the PDF viewer. Cover calls it “A Dungeon Masters Helping Hand,” credits the DMHelper Team, and dates it July 28, 2020. File last modified 2026-05-29 (filesystem timestamp; not proof of a content revision). | Contents page visibly lists “First Steps”: Empty Campaign; Creating the First Content; Summary; and an Epilogue containing Download, Contact, Support Us, Thanks, and Legal References. No claim is made about other unseen detail. |
| [DM Helper Users Guide.pdf](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Users Guide.pdf>) | 67 pages in the PDF viewer. Cover says v2.0 and credits the DMHelper Team; no cover date was visible. File last modified 2026-05-29 (filesystem timestamp only). | The visible contents-page portion lists: Introduction to DMHelper; Menu Ribbon; Campaign Tree; DM View; Combat View; Player Window; Party View; The Bestiary; Keyboard Shortcuts; Combat Scene; Spell Effects; The Player's Window; Party View; Characters & Character Sheets; and D&D Beyond Import. The contents page is cut off in the available visual inspection; remaining chapter titles are unknown here. |
| [DM Helper Ruleset and Templates.md](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Ruleset and Templates.md>) | 10 numbered chapters, two appendices; file last modified 2026-08-22. | Ruleset/template overview and concepts; architecture and class responsibilities; loading behavior; campaign ruleset changes; creating/modifying rulesets; XML/UI resource references; `.ui` property reference; files not to hand-edit; glossary. Includes code/class/path-level detail and is mainly for campaign authors/developers rather than a general task-based user manual. |
| [DM Helper Ruleset and Templates.html](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Ruleset and Templates.html>) | HTML counterpart last modified 2026-08-22. | Mirrors the Markdown guide's ruleset/template subject. |
| [DM Helper Ruleset and Templates.pdf](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Ruleset and Templates.pdf>) | 18 pages in the PDF viewer; file last modified 2026-05-29. Visible title and contents correspond to the 10-chapter Markdown ruleset guide. | Same technical ruleset/template coverage. The PDF's filesystem timestamp predates the current Markdown/HTML files; equivalence of their contents was not verified. |
| [DM Helper Ruleset and Templates.docx](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/DM Helper Ruleset and Templates.docx>) | Present; last modified 2026-05-29. No DOCX reader/extractor was available. | Contents not inspected; do not assume it matches the other formats. |

The Markdown guide's observed top-level outline is:

1. Overview
2. Core Concepts
3. Architecture: Classes and Responsibilities
4. How a Ruleset is Loaded
5. Modifying the Campaign Ruleset
6. Creating a New Ruleset
7. Modifying an Existing Ruleset
8. Reference: Resource XML Files
9. Reference: Resource UI Files
10. Property Reference for `.ui` Files

The Markdown also ends with appendices on files not to hand-edit and a quick glossary. The source includes five image files in `doc/Images/`; their use within the PDFs was not audited.

### Release and in-app material

| Artifact (path relative to `src/doc`) | Version/date evidence | Topic and role |
|---|---|---|
| [../release notes/DMHelper_v3.9_Release_Notes.md](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/release notes/DMHelper_v3.9_Release_Notes.md>) | v3.9.0 tag and compare link in file; modified 2026-06-22. | Release-oriented coverage: large DM-view/Fog-of-War performance improvement; polygon FoW; animated effects; multiple PC tokens; initiative monster grouping and combatant status; camera rectangle; token health bars; custom initiative events; customizable conditions, spellbooks, health/initiative rules; field formatting/computed fields; bulk operations; Linux and Intel/Apple Silicon macOS support; and fixes for HP limits, looping video/audio, text entry, FoW cursor, and grid sizing. |
| [../release notes/DMHelper_v3.10_Release_Notes.md](<C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/release notes/DMHelper_v3.10_Release_Notes.md>) | v3.10.0 tag and v3.9.0...v3.10.0 compare link; modified 2026-08-27. | Release-oriented coverage: video playback/performance and macOS reliability, direct Apple Silicon support, movement categories for multiple movement modes, combatant grouping and drag/drop, contextual Edit Conditions with multi-selection, health-bar display/rotation, initiative health updates, event behavior, and default Lair Actions. |
| [../data/whatsnew.txt](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/data/whatsnew.txt) | HTML title says “Version 3.10 and 3.11”; 3.11 items are explicitly marked. Modified 2026-10-02. | In-app update summary: v3.10 playback/platform/movement/grouping/conditions/health bar/event changes plus v3.11 combatant resizing and a grid-lock crash fix; also reminds users of the Player Window `F` fullscreen shortcut. |
| [../data/firststart.txt](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/data/firststart.txt) | No version/date in content; file last modified 2026-05-29. | Onboarding prompt: create a campaign and add PCs/map/combat; community links; bestiary; fullscreen shortcut; Getting Started link; privacy/update choices. |
| [../release_notes.txt](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/release_notes.txt) | Legacy plain-text notes include v3.3, v3.0, and v1.1.0 headings/content; file last modified 2026-05-29. | Historical development/release notes and TODO material, not a current release-note series. Avoid using this file as the maintained current feature list without confirming its intended status. |

### Delivery and in-app wiring

- [helpdialog.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/helpdialog.cpp) wires the Help dialog's Getting Started and User's Guide buttons to open signals; [helpdialog.ui](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/helpdialog.ui) labels the two PDF actions. `mainwindow.cpp` connects the signals.
- [welcomeframe.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/welcomeframe.cpp) opens the two PDFs by filename. It checks for file existence and reports a visible error if missing. Windows and other non-macOS builds resolve PDFs from `<applicationDir>/doc/`; macOS resolves from the app bundle's `Resources/`.
- Build staging scripts copy `src/doc/*` into the Windows build output's `doc` directory; the deployment script also copies `src/doc/*` into the installer package's `data/doc`. This is evidence for those Windows paths, not proof of every platform's packaging behavior.
- [resources.qrc](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/resources.qrc) embeds `data/whatsnew.txt` and `data/firststart.txt`. [whatsnewdialog.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/whatsnewdialog.cpp) reads the HTML from Qt resources (or an explicitly supplied file). [mainwindow.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/mainwindow.cpp) displays first-start content on initial setup and What's New when the application version changes; the welcome screen also opens What's New.
- The in-app Help dialog does **not** currently expose the ruleset/template guide or release-note files in the inspected UI. The PDFs are filesystem documents, not Qt resources; their installed paths and filenames are part of the current link contract.

## Release deltas versus user documentation

This is a cross-reference of the release-note claims against the documentation artifacts actually inspected. It is not a determination that a topic is absent from the full PDFs: the PDF text was not extractable here, and only part of the User's Guide contents page was readable.

| Release | Feature/topic groups highlighted in notes | Evidence in currently inspected user-facing material |
|---|---|---|
| v3.9 | Map/FoW performance, polygon fog, animated effects, multi-token PCs, initiative groups/status, camera rectangle, token HP bars, custom initiative events, configurable conditions/spellbooks/health/initiative, formatted/computed sheet fields, bulk effect/combatant operations, Linux/macOS support, and fixes. | The in-app 3.10/3.11 What's New does not list v3.9-specific features. The ruleset Markdown explicitly covers the ruleset, conditions, template fields, formatting, and compute expressions, but does not constitute evidence about operational UI steps for release features. Whether the PDFs cover any of these v3.9 topics remains unverified. |
| v3.10 | Video/macOS/Apple Silicon, movement categories, grouping and drag/drop, right-click condition editing, health-bar modes/rotation, initiative health refresh, event and Lair Action behavior. | The combined What's New fragment summarizes most listed areas, though not as step-by-step instructions; it mentions playback, Apple Silicon, movement, groups, condition editing, health bars, damage/healing, events and Lair Actions. It is a changelog-style in-app summary, not evidence of full user procedures. |
| v3.11 | Combatant size changes and grid-lock combat crash fix. | Explicitly identified in the combined What's New fragment. No detailed usage instructions were inspected. |

**Coverage conclusion:** the current material has a recognizable onboarding guide, a substantial but old general guide, a detailed technical customization guide, and release/update announcements. The available evidence supports prioritizing an up-to-date task-based user manual and a validated link between release changes and actionable instructions. It does **not** support claiming that any release-note feature is absent from the entire Getting Started or User's Guide PDF.

## Proposed enhanced user documentation

### Proposed contents

Use a task-first structure, with an initial quick-start path and reference material separated from procedures:

1. **Start here**
   - What DMHelper does; DM view versus Player Window; supported platforms and version.
   - Install/launch, first-run choices, sample campaign, and where files are stored.
2. **First session in 15 minutes**
   - Create/open a campaign; choose a ruleset.
   - Add one PC, monster, map, and combat; start/stop the Player Window.
   - Save, reopen, and recover a campaign.
3. **Campaigns and content**
   - Campaign tree, parties, PCs/NPCs, bestiary, imports, encounters, backups.
   - Practical examples of making/editing/removing content; explain destructive actions and save state.
4. **Maps and the DM view**
   - Add/reorder/configure layers; image, video/audio, text, grid and scale.
   - Fog of War: reveal/hide, polygon workflows, performance tips.
   - Effects, camera rectangle, token placement, visibility/known state, and sizing.
5. **Running combat**
   - Build/start/end a combat; initiative, groups, turns, rounds, custom events.
   - HP/damage/healing, conditions, movement modes, token bars and visibility.
   - Multi-selection/context menus and common mid-combat tasks.
6. **Player Window**
   - Display selection, publish/visibility behavior, fullscreen (`F`), resolution and troubleshooting.
7. **Characters and rulesets**
   - Edit sheets and resources; spellbooks and conditions.
   - Safe campaign-level customization, formatting/computed fields, and a clear boundary between user configuration and developer-authored templates.
8. **Preferences, portability and troubleshooting**
   - Data locations, backups, logs, update/privacy options, media/platform limitations, common errors and recovery.
9. **Quick reference**
   - Current keyboard shortcuts, tooltips/icons, glossary, supported systems, release/version compatibility.
10. **Authoring and developer appendices**
    - Link to the specialized Ruleset & Template System guide; XML/UI reference and Qt Designer workflows.
    - Keep this optional track distinct from end-user procedures.

Add a compact index/task finder (for example “show a map”, “hide an enemy”, “change HP”, “go fullscreen”) and cross-link related procedures rather than duplicating long explanations.

### Source of truth and render/package workflow

Recommended source of truth: maintain one user-guide source in Markdown under `src/doc` (for example `DMHelper User Guide.md`), with screenshots in a purpose-specific `src/doc/Images/UserGuide/` folder. Keep code examples and release/version notes as clearly marked references, not as duplicate copies of prose. The existing `DM Helper Ruleset and Templates.md` remains authoritative for its technical topic; do not silently replace it with user-facing instructions.

Suggested deterministic workflow:

1. Edit canonical Markdown and source screenshots only.
2. Render HTML using the existing [\_md2html.py](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/doc/_md2html.py) path as a starting point. Confirm its output styles, links, image paths, generated table of contents, and asset copying are adequate before adopting it; current script is a basic Markdown-to-HTML converter, not a complete documentation pipeline.
3. Produce a tagged/reviewed PDF from the same canonical source through one documented, pinned renderer; retain only deliberate distributable outputs. Avoid treating Markdown, HTML, DOCX and PDF as four independent editable authorities.
4. In review, verify rendered navigation, external/local links, tables/code blocks, page breaks, image resolution, accessibility basics, and version/date metadata. Regenerate outputs only from the documented command and fail review if outputs are stale.
5. Update release notes with user-guide section links for material workflow changes, and update the relevant task and What's New entry together. Make the docs version/last-reviewed app version visible so old screenshots and instructions can be triaged.

### Phases, priorities and acceptance criteria

**P0 — Establish inventory and baseline (small, first).**
- Obtain a complete PDF text/heading/page inventory using an existing PDF reader/extractor (without requiring a user to rely on the current partial visual inspection).
- Record document owner, version/date, audience, editable source and render provenance for each maintained artifact.
- **Accept when:** every in-scope guide has a verified table of contents/page count and a recorded source-of-truth decision; PDF version metadata is cross-checked against its cover and current Markdown.

**P1 — Refresh quick start and core play loop (highest user value).**
- Rewrite/replace obsolete onboarding with the first-session path, campaign creation, basic PC/monster/map/combat setup, save/reopen, and Player Window/fullscreen.
- Use current UI captures, tested sample data, and task-level expected results.
- **Accept when:** a new tester can complete a fresh campaign-to-visible-player-screen path on supported Windows and macOS packaging without undocumented assumptions; each instruction matches the current UI; first-start and Help links reach the intended version.

**P2 — Cover common table workflows and recent releases.**
- Add map/layer/FoW, combat/initiative, conditions, movement, grouping, token/HP display, event, and media procedures corresponding to supported workflows and relevant v3.9-v3.11 changes.
- Link features from release notes/What's New to the task instructions; distinguish platform-specific behavior and known limitations.
- **Accept when:** every release-note feature selected for user action has either a tested procedure or an explicit “announcement only / no procedure needed” decision; sampled procedures are verified against the current app and screenshots.

**P3 — Publish reference, maintainability and accessibility improvements.**
- Separate advanced customization/developer material from everyday tasks; add glossary, index, troubleshooting and compatibility notes.
- Adopt one canonical editable source and reproducible HTML/PDF generation with stale-output checks.
- **Accept when:** the renderer can reproduce committed outputs from a clean supported environment; links and images validate; readers can navigate by headings/TOC; document owner and update trigger are defined.

### In-app and packaging requirements

- Choose explicitly whether the user guide opens as an installed PDF (lowest change to existing contract) or local HTML. For PDF, preserve the existing filenames or update all call sites, and keep packaging at Windows `<app>/doc/` and macOS bundle `Resources/` locations in sync.
- If adding a new in-app entry point for the Ruleset guide, release notes, or HTML help, add it through Qt Designer rather than hand-editing `.ui`; register static content in the appropriate resource/package lists and implement explicit missing-file/load error reporting.
- Validate the actual Windows installer payload and macOS app bundle, not just source-tree presence; open every Help/welcome entry point from an installed build. Check spaces/unicode in file paths, offline operation, and that linked images/assets resolve from installed locations.
- Keep What's New concise and versioned; link to full instructions instead of embedding a second manual. Ensure first-start text and recurring What's New content do not become competing documentation sources.

### Screenshot, sample and fixture requirements

- Capture screenshots from the current supported app version at readable native scale; crop to the relevant UI and use stable, non-personal sample campaigns.
- Maintain a small, redistributable documentation fixture set: sample campaign, PC, monster, map/layers, initiative/combat with conditions and multiple movement speeds, and media/effect examples where licensing permits. Use the existing sample campaign only after checking it still opens and illustrates documented workflows.
- Store fixtures and screenshots with source/license/version notes; avoid embedding private campaign data or copyrighted third-party rulebook text/art. Prefer original illustrative assets or project-owned content.
- For each screenshot-led procedure, record app version/platform and expected UI state; refresh captures when controls, defaults, or dialog structure change. Add a review checklist for broken links, outdated labels, image legibility, and fixture compatibility.

## Method and limitations

- Inspected the named `src/doc`, `release notes`, and `data` artifacts; source references in `helpdialog.cpp`, `helpdialog.ui`, `welcomeframe.cpp`, `whatsnewdialog.cpp`, `mainwindow.cpp`, `resources.qrc`, and Windows staging/deployment scripts.
- Python probes found none of `pypdf`, `PyPDF2`, `fitz`, `pdfminer`, `pdfplumber`, or `docx`; `pdftotext`, `pdfinfo`, `mutool`, `gswin64c`, `qpdf`, and ImageMagick were also unavailable. No dependency was installed.
- PDF viewer page totals observed: Getting Started 16, User's Guide 67, Ruleset and Templates 18. These are viewer-observed totals, not extracted PDF metadata.
- Full User's Guide heading inventory and full PDF text search are unavailable in this assessment. The evidence above deliberately distinguishes observed contents from unknown content and makes no absence claims based on that gap.
- Filesystem modification timestamps are recorded as inventory clues only; they are not authenticated publication dates or proof of content changes.
