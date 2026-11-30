# DMHelper user documentation assessment

> **WP0.1 update (Claude, 2026-11-30):** I extracted the full text of all three PDFs with `pypdf` in a scratch
> virtualenv. The Copilot "partial TOC" limitation below is closed. See
> [§ Full-text review of existing PDFs](#full-text-review-of-existing-pdfs-wp01) at the end of this file.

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
| [DM Helper Getting Started.pdf](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Getting%20Started.pdf) | 16 pages in the PDF viewer. Cover calls it “A Dungeon Masters Helping Hand,” credits the DMHelper Team, and dates it July 28, 2020. File last modified 2026-05-29 (filesystem timestamp; not proof of a content revision). | Contents page visibly lists “First Steps”: Empty Campaign; Creating the First Content; Summary; and an Epilogue containing Download, Contact, Support Us, Thanks, and Legal References. No claim is made about other unseen detail. |
| [DM Helper Users Guide.pdf](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Users%20Guide.pdf) | 67 pages in the PDF viewer. Cover says v2.0 and credits the DMHelper Team; no cover date was visible. File last modified 2026-05-29 (filesystem timestamp only). | The visible contents-page portion lists: Introduction to DMHelper; Menu Ribbon; Campaign Tree; DM View; Combat View; Player Window; Party View; The Bestiary; Keyboard Shortcuts; Combat Scene; Spell Effects; The Player's Window; Party View; Characters & Character Sheets; and D&D Beyond Import. The contents page is cut off in the available visual inspection; remaining chapter titles are unknown here. |
| [DM Helper Ruleset and Templates.md](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Ruleset%20and%20Templates.md) | 10 numbered chapters, two appendices; file last modified 2026-08-22. | Ruleset/template overview and concepts; architecture and class responsibilities; loading behavior; campaign ruleset changes; creating/modifying rulesets; XML/UI resource references; `.ui` property reference; files not to hand-edit; glossary. Includes code/class/path-level detail and is mainly for campaign authors/developers rather than a general task-based user manual. |
| [DM Helper Ruleset and Templates.html](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Ruleset%20and%20Templates.html) | HTML counterpart last modified 2026-08-22. | Mirrors the Markdown guide's ruleset/template subject. |
| [DM Helper Ruleset and Templates.pdf](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Ruleset%20and%20Templates.pdf) | 18 pages in the PDF viewer; file last modified 2026-05-29. Visible title and contents correspond to the 10-chapter Markdown ruleset guide. | Same technical ruleset/template coverage. The PDF's filesystem timestamp predates the current Markdown/HTML files; equivalence of their contents was not verified. |
| [DM Helper Ruleset and Templates.docx](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/DM%20Helper%20Ruleset%20and%20Templates.docx) | Present; last modified 2026-05-29. No DOCX reader/extractor was available. | Contents not inspected; do not assume it matches the other formats. |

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
| [../release notes/DMHelper_v3.9_Release_Notes.md](../../../../Documents/GitHub/DMHelper/DMHelper/src/release%20notes/DMHelper_v3.9_Release_Notes.md) | v3.9.0 tag and compare link in file; modified 2026-06-22. | Release-oriented coverage: large DM-view/Fog-of-War performance improvement; polygon FoW; animated effects; multiple PC tokens; initiative monster grouping and combatant status; camera rectangle; token health bars; custom initiative events; customizable conditions, spellbooks, health/initiative rules; field formatting/computed fields; bulk operations; Linux and Intel/Apple Silicon macOS support; and fixes for HP limits, looping video/audio, text entry, FoW cursor, and grid sizing. |
| [../release notes/DMHelper_v3.10_Release_Notes.md](../../../../Documents/GitHub/DMHelper/DMHelper/src/release%20notes/DMHelper_v3.10_Release_Notes.md) | v3.10.0 tag and v3.9.0...v3.10.0 compare link; modified 2026-08-27. | Release-oriented coverage: video playback/performance and macOS reliability, direct Apple Silicon support, movement categories for multiple movement modes, combatant grouping and drag/drop, contextual Edit Conditions with multi-selection, health-bar display/rotation, initiative health updates, event behavior, and default Lair Actions. |
| [../data/whatsnew.txt](../../../../Documents/GitHub/DMHelper/DMHelper/src/data/whatsnew.txt) | HTML title says “Version 3.10 and 3.11”; 3.11 items are explicitly marked. Modified 2026-10-02. | In-app update summary: v3.10 playback/platform/movement/grouping/conditions/health bar/event changes plus v3.11 combatant resizing and a grid-lock crash fix; also reminds users of the Player Window `F` fullscreen shortcut. |
| [../data/firststart.txt](../../../../Documents/GitHub/DMHelper/DMHelper/src/data/firststart.txt) | No version/date in content; file last modified 2026-05-29. | Onboarding prompt: create a campaign and add PCs/map/combat; community links; bestiary; fullscreen shortcut; Getting Started link; privacy/update choices. |
| [../release_notes.txt](../../../../Documents/GitHub/DMHelper/DMHelper/src/release_notes.txt) | Legacy plain-text notes include v3.3, v3.0, and v1.1.0 headings/content; file last modified 2026-05-29. | Historical development/release notes and TODO material, not a current release-note series. Avoid using this file as the maintained current feature list without confirming its intended status. |

### Delivery and in-app wiring

- [helpdialog.cpp](../../../../Documents/GitHub/DMHelper/DMHelper/src/helpdialog.cpp) wires the Help dialog's Getting Started and User's Guide buttons to open signals; [helpdialog.ui](../../../../Documents/GitHub/DMHelper/DMHelper/src/helpdialog.ui) labels the two PDF actions. `mainwindow.cpp` connects the signals.
- [welcomeframe.cpp](../../../../Documents/GitHub/DMHelper/DMHelper/src/welcomeframe.cpp) opens the two PDFs by filename. It checks for file existence and reports a visible error if missing. Windows and other non-macOS builds resolve PDFs from `<applicationDir>/doc/`; macOS resolves from the app bundle's `Resources/`.
- Build staging scripts copy `src/doc/*` into the Windows build output's `doc` directory; the deployment script also copies `src/doc/*` into the installer package's `data/doc`. This is evidence for those Windows paths, not proof of every platform's packaging behavior.
- [resources.qrc](../../../../Documents/GitHub/DMHelper/DMHelper/src/resources.qrc) embeds `data/whatsnew.txt` and `data/firststart.txt`. [whatsnewdialog.cpp](../../../../Documents/GitHub/DMHelper/DMHelper/src/whatsnewdialog.cpp) reads the HTML from Qt resources (or an explicitly supplied file). [mainwindow.cpp](../../../../Documents/GitHub/DMHelper/DMHelper/src/mainwindow.cpp) displays first-start content on initial setup and What's New when the application version changes; the welcome screen also opens What's New.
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
2. Render HTML using the existing [\_md2html.py](../../../../Documents/GitHub/DMHelper/DMHelper/src/doc/_md2html.py) path as a starting point. Confirm its output styles, links, image paths, generated table of contents, and asset copying are adequate before adopting it; current script is a basic Markdown-to-HTML converter, not a complete documentation pipeline.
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

---

## Full-text review of existing PDFs (WP0.1)

Source: full text plus PDF metadata/outline, extracted 2026-11-30. Verdicts are relative to the 3.11.1 feature
inventory. **Keep** = still accurate in substance. **Rewrite** = feature exists but the UI or behaviour changed.
**Drop** = obsolete. **Move** = belongs in another guide.

### Provenance findings

| PDF | Producer | Created | Editable source in repo? |
|---|---|---|---|
| Getting Started (16 pp) | MiKTeX pdfTeX + hyperref (LaTeX, D&D-style template) | 2020-07-28 | **No.** No `.tex/.cls/.sty` anywhere in the repo. The style can't be regenerated. |
| Users Guide v2.0 (67 pp) | MiKTeX pdfTeX + hyperref | 2020-08-03 | **No.** Same as above. |
| Ruleset and Templates (18 pp) | Microsoft Word 2019 | 2026-05-01 | Yes: `DM Helper Ruleset and Templates.md`. The PDF has the same 10 chapters and covers Daggerheart, 2024, resource layouts and `dmhCondition`. It is about 70 words behind the MD (4,610 vs 4,679), so **regenerate it; it doesn't need rewriting**. It has no PDF bookmarks. |

Consequences for **D1**:
- The two user guides must be rebuilt from new Markdown in any case.
- Matching the old LaTeX look would mean adopting a LaTeX toolchain, which isn't installed.
- The Ruleset PDF came from Word, so there is currently no reproducible PDF path for any guide.

### Getting Started (2020): reuse the storyline, rewrite every step

The tutorial builds the **"DMHelper Realm"** campaign, which matches the shipped sample `doc/DMHelper Realm.xml`
and `doc/Images/*` (Lair of the Necromancer map, donated character art). Steps in order:

1. New campaign "DMHelper Realm" from the "DM Helper" menu tab.
2. New PCs John, Viol, Tick and Grog under Party, and set portraits.
3. Text entries "Lair of the Necromancer" > "Encounters", "Maps".
4. New Map "Lair Map" from LairoftheNecromancer.jpg. Clear fog with the FoW Area tool or square brush; zoom.
5. Text entries "Room 1" and "Room 19" with read-aloud descriptions.
6. New Combat "Room 19 Battle". Add the map via Combat tab "New Map". Fit the grid with Grid Size / H-Shift / V-Shift.
7. PCs are auto-added. Enter initiative and press Sort. Add Monster: 2 Giant Rats, plus 4 with **Known** unchecked.
8. Drag tokens (movement range shown). **Publish** opens the player window. **Next (Ctrl+N)**.
9. Cone effect from the background right-click menu. Left-drag moves it, right-drag rotates it, and hit targets are highlighted.
10. Summary, then the epilogue: download portals, contact, Patreon, credits, OGL 1.0a.

| Part | Verdict | Notes |
|---|---|---|
| Storyline + sample assets | **Keep** | A strong, familiar narrative, and the assets already ship. The new tutorial can be the same story. Check that `DMHelper Realm.xml` still opens and matches. The smoke fixture stays separate and synthetic. |
| Steps 1–9 | **Rewrite** | Ribbon names, map/grid setup (now layers), the combat ribbon, the add-monster flow and effects UI have all changed. Verify every label in WP0.4. |
| Omitted from 2020 and needed now | **Add** | Ruleset choice at campaign creation; fog/privacy check in the player window; camera rectangle; health-bar mode; Save/reopen; fullscreen `F`. |
| Epilogue links | **User to verify** | itch.io, DriveThruRPG, Patreon, Discord invite, Twitter handle, info@ email. |
| Credits + OGL 1.0a | **User decision** | Keep the art credits for reused assets. Legal text needs a project decision: the OGL wording, whether the SRD 5.1 CC-BY-4.0 notice applies, and coverage of the 2024 and Daggerheart rulesets. |

### Users Guide v2.0 (2020): full outline with verdicts

| Part (PDF page) | Content summary | Verdict |
|---|---|---|
| 1 Introduction (p3–7): ribbon, campaign tree, DM view, combat view, player window, party view, bestiary | One-page concept overviews in a humorous tone | **Rewrite** as a short orientation (Ch1). The concepts are still valid. |
| 1 Keyboard shortcuts (p7) | Ctrl+M Bestiary, O Open, S Save, D Dice, E DM Screen, R Quick Ref, T Tables, K Calendar, P Publish, W Preview, N Next, Q Quit; Esc resets cursor mode | **Verify each in WP0.4.** Inventory confirms Ctrl+O/S, Alt+Left/Right, Esc, Ctrl+B/I/U, Ctrl+Alt+N and `F`. Feeds the appendix. |
| 2 Ribbon: "DM Helper" tab + Options (p9–10) | File-style tab; Options with General / File Locations; font, initiative icons, countdown, pointer image, update and usage-data consent | **Rewrite.** The tab is now **File**. Preferences grew a lot (A06–A10: campaign scope, data locations, token defaults, health bars). |
| 2 Campaign tab (p11) | Add Text/Party/PC-NPC/Map/Combat/Scroll Text; Remove; Export/Import (excluding PCs); Import PC (D&D Beyond) | **Rewrite** (C01–C08, C14). Scroll Text is now part of text entries (C13). The Export dialog has asset options (C06). |
| 2 Tools tab (p12) | Bestiary ± import/export, DM Screen, Tables, Quick Ref, Soundboard ("WIP"), Roll Dice, Show Text, Translate, Market, Calendar, Timer | **Rewrite** (R families, C17, C12). The soundboard is now full-featured. Check whether Show Text and Timer survive in WP0.4 (likely countdown/overlays now). |
| 2 Map tab (p13–15) | Zoom In/Out/One/Full/Select; FoW toggle, Draw/Erase, Smooth, round/square brush, size, FoW Area, Fill/Clear; camera Couple/Zoom Full/Select/Edit; Ruler + Height; Grid toggle/Scale/H-/V-Shift; Pointer (Space) | **Rewrite** (M family). The concepts carry over, but layers, polygon fog, fog undo, grid calibration, the camera rectangle and movement categories are new. The zoom and camera descriptions are a good base. |
| 2 Combat tab (p16–17) | New Map + Refresh; Add PC/NPC/Mob/Object; Radius/Cube/Cone/Line effects; Show Living/Dead/Effects, Movement; Lair Actions at 20; Next, Sort, Statistics | **Rewrite** (B family). Now there are groups, events, conditions, health bars, duplicate/paste, animated effects and size changes (3.11). **Statistics: see K1/K4.** |
| 2 Text / Animation tabs (p17–18) | Font, size, colour, B/I, alignment; animation background, speed (px/s), text width, rewind | **Rewrite** (C09–C13). Linked Markdown files and translation are new. |
| 2 Player Window & Publish (p18–19) | Player window toggle, rotate L/R, FoW colour/orientation indicator, Publish, Publish Visible, Publish Zoom, Preview | **Rewrite** (M player family, A09). Verify that Publish Visible/Zoom and Preview still exist. |
| 3 Flexible campaign tree (p21) | Nest anything under anything | **Keep** the concept (C02) and add reorder, icons, drag-drop and navigation history. |
| 4 DM View: maps, text entries, scrolling text (p23–24) | Grey FoW for DM vs black for players; auto-hyperlinks to entry names; scrolling text with image/video background | **Keep/Rewrite.** Auto-linking must be verified (C11). |
| 5 Combat view: initiative list, scene, spell effects (p26–29) | Party auto-added; sort and drag reorder; Activate; damage attributed to the active combatant; **Known vs Visible** semantics; lair popup; double-click opens details; grid size drives token/effect scale; objects; effect edit (inactive/invisible); **save roller** (8 numbered controls) | **Rewrite.** Known/Visible is still core (B, smoke S04), and the save roller description is reusable if the dialog is unchanged. Damage attribution and statistics fall under K1/K4. |
| 6 Player window (p31–32) | Initiative bar (active + next two, countdown); publishable object types; display setups (2nd monitor, TV, table TV, streaming, OBS); `F` fullscreen | **Keep the setups list** (still true and useful). Rewrite the rest. |
| 7 Party, PCs and NPCs (p34–36) | Active vs inactive members (auto-add to combat); companions as inactive NPCs; PC vs NPC by party membership; 5e paper-style sheet; copy from bestiary; **D&D Beyond import + Sync** | **Rewrite.** Sheets are now ruleset-template driven (R family). D&D Beyond is Conditional; verify it still works before documenting it (S25). Hero Forge is new. |
| 8 Bestiary (p38–39) | Drop-down/arrows, image + Reload/Clear, publish, New (copy from), Delete, size/AC/speed/HP/CR relevance, action editor (dice + bonus) | **Rewrite** (R bestiary family). The token editor (crop/mask/frame) and template-driven monsters are new. |
| 9 Import/Export XML items (p41–42) | Export an item with its children; import under the selected node; **same-campaign import fails (edit `_baseID`)**; monster export picker with overwrite Yes/No to All | **Rewrite** (C06–C07, R). Re-verify the same-campaign/`_baseID` limitation in code before repeating it. See K8. |
| 10 XML files (p44–62): basics, calendar, equipment, quickref, shops, tables (weights, subtables), bestiary schema | Hand-editing reference with examples | **Move** to the Ruleset & Templates / data-files guide. Calendar, shops and tables examples are **likely still valid**; check them against the current `.xsd`. The quickref and equipment parts are mostly valid. The **bestiary schema section is obsolete** (now bestiary v2.4, template-driven). |
| 11 Epilogue (p64–67): thanks, partners, legal | Contacts, socials, OGL | As for Getting Started: **user to verify** links and decide on the legal text. |

### Takeaways for WP2/WP3
- Most of the v2.0 *concepts* survive. Almost every *procedure* and label must be re-derived from the current `.ui` files (WP0.4).
- Reusable prose: the display-setup list, Known/Visible semantics, camera concept, campaign-tree nesting,
  tables/shops/calendar XML examples, and the save-roller walkthrough (if the dialog is unchanged).
- None of the 2020 screenshots can be reused. The text extraction showed about 3–15 images per page, and all will be retaken.
- Tone: the 2020 guides are jokey. Decide on a voice for the new guides (suggest friendly but plain, with the jokes trimmed).
