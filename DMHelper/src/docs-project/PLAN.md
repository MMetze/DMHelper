# Execution plan: user documentation + smoke tests

Restructured from the Copilot D0–D6 plan ([original-copilot-plan.md](original-copilot-plan.md)) into
session-sized packages, one subsystem per session (CLAUDE.md rule). The acceptance criteria in the
original plan still apply.

## Who does what

| Claude can | Needs the user |
|---|---|
| Read code, `.ui` labels, data files, and the existing PDFs (page by page) | Run the app and confirm `<!-- VERIFY: -->` items |
| Draft Markdown guides, tester scripts, fixture data (XML, synthetic text) | Screenshots (two-window, player view) |
| Extend `SmokeTestRunner` / CTest with model-level checks; build and run CTest from the terminal (D5) | Runtime checks of fixes in the real app |
| Run `doc/_md2html.py` and link/crosswalk checks | Image/video/audio fixture assets, accounts for Hero Forge/Syrinscape/YouTube |
| Re-verify KNOWN-ISSUES statically | Qt Designer changes (e.g. new Help-dialog links), decisions below |

## Decisions (all resolved by the user, 2026-11-30)

| # | Decision | Consequence |
|---|---|---|
| D1 | **Markdown → HTML + PDF.** The PDF comes from one pinned, reproducible renderer. **Keep the existing PDF filenames** so no in-app link code changes. | WP1 picks and pins the renderer (candidates: Pandoc, or headless Chrome/Edge printing the HTML). Installing a tool is a user-approved step. |
| D2 | **Chapter files** merged at render time. | `doc-src/users-guide/NN-*.md` source → `DM Helper Users Guide.html/.pdf`. Getting Started is a single file. *(WP1 moved the sources from the planned `doc/userguide/` to `doc-src/`, so they aren't shipped.)* |
| D3 | **Fix the combat defects first**, as separate battle-subsystem tasks (WP-F1), before the combat chapter. | K1, K3, K4, K5, K6 and K17 are fixed in code, then the docs describe the corrected behaviour. |
| D4 | Fixtures go in a **new test directory: `DMHelper/src/testdata/smoke/`**. | Not shipped. Confirm staging scripts don't copy it. |
| D5 | **Terminal cmake allowed**: `cmake --build --preset windows-debug` and `ctest --preset …`. | CLAUDE.md build section updated to match. |
| D6 | WP0.3 triage **accepted**. | Excluded rows appear only as limitations or in the support-matrix appendix. |
| D7 | **Fix the 3.5e data files** (WP-F2). | R10/R32/R55 unblock once F2 is done. |
| D8 | **Update legal properly:** keep art credits for reused assets; add SRD 5.1 CC-BY-4.0 attribution and 2024/Daggerheart notices as applicable; link to licences rather than embedding the OGL text. **The user verifies the final wording and links.** | WP2 epilogue. |
| D9 | **Voice: friendly and plain.** Warm, direct, second person, an occasional light touch, no gags in procedures. | All guides. |
| D10 | **The user fixes the Designer defects** in Qt Designer before WP2 screenshots. | Checklist below. |

### D10 checklist for Qt Designer (user)
- [ ] `ribbontabfile.ui` › `btnPreferences` › **shortcut**: clear it (it is currently Ctrl+S and collides with Save).
- [ ] `ribbontabcampaign.ui` › `btnNewParty` › toolTip → "Add a party to the campaign".
- [ ] `ribbontabcampaign.ui` › `btnOverlays` › toolTip → "View and edit the campaign overlays".
- [ ] `ribbontabcampaign.ui` › `btnImportCharacter` › toolTip: match what the import dialog actually supports.
- [ ] `ribbontabmap.ui` › `btnColorize` › toolTip → e.g. "Colorize the map image".
- [ ] `ribbontabtools.ui` › `btnLockedRatio` / `btnLockedGrid` › toolTips: distinguish "Lock the grid aspect ratio" from "Lock the grid size in combat".
- [ ] `dicerolldialogcombatants.ui` › `btnApplyConditions` / `btnApplyEffect` / `btnApplyEffectandDelete` › distinct toolTips
  ("Apply conditions to failed targets" / "Apply damage to failed targets" / "Apply damage and delete the effect").

## Work packages

### WP0 Baseline: ✅ done 2026-11-30
- [x] **0.1 Read the existing PDFs completely** (Getting Started 16 pp, Users Guide 67 pp, Ruleset 18 pp). This closes
  the Copilot gap, where no extractor was available. Append to `existing-docs-assessment.md`: the full TOC and,
  per chapter, a reuse / rewrite / drop verdict. Note which screenshots are obsolete.
- [x] **0.2 Re-verify KNOWN-ISSUES K1–K16 statically** against current code. Set each status. Propose a
  reproduction step for the user on each High issue.
- [x] **0.3 Triage the 11 Uncertain, 8 Legacy and 2 Limited rows** in `feature-coverage.csv` to include or exclude, with reasons.
- [x] **0.4 UI label harvest.** Extract ribbon/dialog button texts, tooltips and shortcuts from the `.ui` files into
  `ui-labels.md`, so guides use real labels rather than names inferred from methods. Also record the verified
  keyboard shortcuts for the appendix.

### WP1 Toolchain and skeleton (needs D1, D2): ✅ done 2026-12-01
- [x] **Renderer:** pandoc 3.11 (already installed, version pinned in the build script) → self-contained HTML, then
  headless Chrome (131+) prints the same HTML to PDF. No new tool installs. One stylesheet covers screen and print.
  - Output: US Letter like the old PDFs; page numbers; a page per chapter; bookmarks; clickable contents; version
    from `dmversion.h` and the date in the title block.
  - `_md2html.py` (Python-Markdown) was rejected: it has no TOC page, numbering, PDF or image embedding, and needs a
    pip install. It stays only for the Ruleset guide until WP4.
  - Typst/LaTeX PDF engines were rejected: they need new installs and a second styling system.
  - Chrome can't be pinned. `build-info.json` records the browser version, and `check_docs.py` guards the one Chrome
    quirk found (font-dependent duplicated bookmark titles, avoided by using Trebuchet MS).
- [x] **Source location (D2 adjusted):** `doc-src/` instead of `doc/userguide/`, because `doc/` is copied whole into
  every install. Builds go to `../out/docs` and reach `doc/` only with `--publish` (WP6).
- [x] **Skeletons:** `doc-src/users-guide/00-front-matter.md`, `01`–`13` chapters, `90-appendices.md`, and
  `doc-src/getting-started/getting-started.md`. Each has a stable anchor and a writer brief in a comment (from the
  target TOC, this plan and KNOWN-ISSUES).
- [x] **Crosswalk:** `guide_section` filled for all 280 included rows (`users-guide#ch-…`, from the first
  `proposed_chapter`). Excluded rows are blank.
- [x] **Checker:** `docs-project/tools/check_docs.py` checks links, anchors, image embedding, PDF bookmarks and the
  crosswalk. Clean on the skeleton build; fault-injection tested.
- Follow-ups: WP4 moves the Ruleset guide into `doc-src/ruleset/` and retires `_md2html.py` and the `.docx`. WP6 checks
  how `doc/` gets into the macOS bundle (no CMake rule stages it today).

### WP-F Product fixes (from D3, D7): code tasks, one subsystem each, build-verified
- [x] **F1 Combat (battle subsystem).** ✅ 2026-11-30. Code done, built, and CTest 30/30. The user's runtime checks (KNOWN-ISSUES ›
  "WP-F1 fixes") all passed in the app on 2026-11-30. Done in this order:
  - K5: `getResourceCount` default matches the displayed max.
  - K17: track and disconnect the per-model filter connections in `battleModelChanged`.
  - K6: resolve `activeId` against the full combatant + event list.
  - K3: the model sort delegates unequal-initiative ordering to the ruleset comparator.
  - K4: one damage-logging producer and one signed convention, logging the applied delta after clamps; guard /0 rounds.
  - K1: the frame displays and writes the model-owned logger.
  Build after each change; add model-level CTest checks where feasible (feeds WP5c). The user runs the KNOWN-ISSUES
  repro steps afterwards.
- [x] **F2 3.5e ruleset data (rules subsystem).** ✅ 2026-11-30. Build clean, CTest 37/37 (mutation-checked). Details
  are in KNOWN-ISSUES › K11.
  - [x] Removed the stray lines from `resources/character3-5e.xml` (an unused scratch list of display names).
  - [x] Converted `bestiary/DMHelperBestiary3-5e.xml` to v2.3 after a field audit. All 681 monsters were verified
    field by field. AC/HD full text is kept in new `*_detail` template fields.
  - [x] Size mapping for Fine/Diminutive/Colossal+.
  - [x] `ruleset_data_*` CTest checks for every ruleset.
  - [ ] **User:** runtime check (K11 note); optionally add `armor_class_detail` / `hit_dice_detail` widgets in Designer.
  - [x] Existing installs: generalised into the data-file rules in `dev/architecture/data-files.md` (the user decided
    2026-12-01). App-owned files are refreshed on a new version with a backup; the user-data 3.5e bestiary is
    replaced only if unloadable. CTest `data_install_*` (41/41).
  - [x] 3.5e has no conditions or spellbook, like 2e (the user decided 2026-12-01). The docs must state it.
  - [ ] Add 3.5e to the Ruleset & Templates guide (moved to WP4).
- [x] **F3 (user) D10 Designer checklist** above. Done by the user (2026-12-01). The re-harvest confirmed every
  tooltip fix, but `btnPreferences` still has the Ctrl+S shortcut (`ribbontabfile.ui:576`). Ctrl+S Save is a VERIFY
  item in Getting Started.

### WP2 Getting Started rewrite (P0): drafted 2026-12-01, needs the user's walkthrough
- [x] Tutorial drafted in `doc-src/getting-started/getting-started.md`. It builds and checks clean (14 pp PDF).
  - Storyline: the 2020 "DMHelper Realm" / Lair of the Necromancer, using the art that ships in `doc/Images` (WP0.1
    verdict). "Smoke Realm" stays synthetic for the smoke tests (WP5b).
  - Steps: campaign (ruleset) and save; party with two portrait PCs; adventure text entry; map with fog; clear Room 1
    with the rectangle tool; publish privately and use fullscreen; battle on the existing map (shared fog, grid Size
    14); monsters, including unknown reinforcements; Roll / Next / Damage... / Mark Known; publish the battle; save,
    close and reopen; next steps and links; credits and licences.
  - Every label is from the re-harvested `ui-labels.md`. Behaviour was read from code. Unconfirmed points are
    `<!-- VERIFY: -->` comments (17), and picture spots are `<!-- SCREENSHOT: -->` comments (6).
- [ ] **User walkthrough:** follow the tutorial in the app, resolve every VERIFY comment (or report back), and capture
  the SCREENSHOTs (put them in `doc-src/getting-started/images/`).
- [x] **User decisions on credits and licences (D8):** 2026-12-05: credits and licences accepted as written; links
  lead with Discord and dm-helper.com, Twitter (@TheRealDMHelper) and info@dm-helper.com kept. Original questions:
  - Which donor made the Lair of the Necromancer map?
  - Are the SRD 5.1 / SRD 5.2 / OGL (3.5e) / DPCGL (Daggerheart) notices worded and attributed correctly, and does
    the 2024 data come from SRD 5.2?
  - **The 2e ruleset and bestiary:** no open licence for that content is visible in the source. Decide what notice (or
    what change) applies.
  - Are the links current? DriveThruRPG, the Twitter handle and info@ were dropped from the 2020 list.
- Found while writing: **K19** (Combat page Grid Size ignored for existing maps); the tutorial works around it.

### WP3 User Guide chapters: drafted 2026-12-05 (all 13 + front matter + appendices), needs the user's walkthrough
- [x] Every chapter written from code and the inventories, in one session (the user asked for an unattended run to
  WP7). The full guide builds to a 78-page PDF; `check_docs.py` is clean.
- [x] `feature-coverage.csv`: `guide_section` refined from chapter to section anchors for all 280 included rows;
  `doc_status` = `drafted`. Backup: `<scratchpad>\feature-coverage.before-wp3.csv`.
- [x] New issues found while writing: **K20** (no undo), **K21** (party page stubs), **K22** (Reset File Locations
  overwrites user data despite its message). Getting Started corrected (undo, Ctrl+wheel zoom, Clear/Fill label).
- [ ] **User:** walk through the `VERIFY` markers and capture the `SCREENSHOT`s (lists in `OFFLINE-REVIEW.md`).

Chapter numbers refer to the target TOC in `original-copilot-plan.md`.

| Order | Chapter | Inventory | Smoke | Blocked by |
|---|---|---|---|---|
| 1 | Ch2 Campaign lifecycle & organization | C, A03–A04, A11–A14 | S02, S12, S13 | K8 |
| 2 | Ch5 Maps & world travel | M | S06, S14 | |
| 3 | Ch6 Layers, drawing & fog | M | S07, S08, S15, S16 | |
| 4 | Ch9 Player screen & privacy | M, A08–A09, B | S06–S09, S17, S23 | K15, K16 |
| 5 | Ch7 Building & running encounters | B | S04, S05, S08, S18 | **WP-F1** (K7 is documented as a limitation) |
| 6 | Ch8 Effects, spells & presentation | B, M, R | S09, S16, S20 | K10 |
| 7 | Ch3 Parties & characters | C, R | S03, S19, S25 | K11 |
| 8 | Ch4 Text, notes, handouts | C | S10, S24 | |
| 9 | Ch10 Audio & soundboard | C | S11, S24, S26 | K9 |
| 10 | Ch11 Reference & prep tools | A18, R | S19–S22 | K12–K14 |
| 11 | Ch12 Time, counters & overlays | R, M | S14, S23 | |
| 12 | Ch13 Preferences & troubleshooting | A | S13, S28 | |
| 13 | Ch1 Install & orientation (written last, once everything else is known) | A01–A05, A15–A20 | S01, S27 | |
| 14 | Appendices: shortcuts, file formats, support matrix, feature index | all | — | WP0.4 |

Each chapter follows the "standard feature-page recipe" in `original-copilot-plan.md`: goal and UI path,
steps, DM vs player result, what persists, limits, related links.

**Architecture sources.** Where a chapter describes behaviour covered by a decision in `dev/architecture/`, it takes
its wording from that file's "User-facing summary" and links back to it in the source. Don't restate the rules
independently. Currently: Ch13 (Preferences & troubleshooting) has a "Your data folder and updates" section from
`data-files.md`, and Ch1 (Install) mentions where data lives.

### WP4 Ruleset & Templates guide refresh (P1): done 2026-12-05 (draft; user review pending)
- [x] Moved to `doc-src/ruleset/ruleset.md`, built by `build_docs.py` (key `ruleset`, numbered). `doc/` copies of the
  `.md`, `_md2html.py` and the `.docx` were deleted; the `.html`/`.pdf` in `doc/` are replaced by `--publish` (WP6).
- [x] Updated: 3.5e (no conditions/spellbook), the ruleset table, initiative types (`group-monsters`, `none`), health
  types, no in-app conditions editor (K14), `spell5e.xml` vs `spellbook.xml`, `perRoundResources` (K7), K18 advice,
  the data-file rules and a "customise safely" recipe with a user ruleset file, data/UI file reference tables with
  owners. Source-file links became plain names (the shipped guide can't reach the source tree).
- [x] Found **K23**: the registry reads `combatantdone`, so `combatantDone` in `ruleset.xml` is ignored.
- [x] `dmh_default_frame.png` / `dmh_default_mask.png` classified as user data in `dev/architecture/data-files.md`.
- [ ] **User:** review, especially the "Customise a ruleset safely" recipe (VERIFY: a user ruleset file loads).

### WP5 Smoke tests: done 2026-12-05 (automated part verified; manual run pending)
- [x] 5a `docs-project/smoke/manual-checklist.md`: S01–S28 as fill-in steps with exact expected values, adjusted to
  current behaviour (no undo, no travel time, K7/K12/K13/K15/K21/K22 noted).
- [x] 5b `testdata/smoke/`: *Smoke Realm* campaign, bestiary, table, linked Markdown, generated PNG maps/token and WAV
  tones (`tools/make_assets.py`, stdlib, deterministic), README manifest. Video and accounts are tester-supplied. No
  staging script copies `testdata/` (checked).
- [x] 5c `SmokeTestRunner`: `dice_*` (3), `calendar_*` (3), `smoke_fixture_*` (7, incl. a campaign load/save/load
  round trip that asserts the tree and that `DM SECRET` stays in its entry). CTest passes `DMH_SMOKE_DATA` and a
  300 s timeout (`CMakeLists.txt`). **54/54 pass**; mutation-checked (secret moved into Notes → both campaign checks
  fail). No new source files.
- [x] `smoke_status` set: 21 automated, 259 manual-script, 14 excluded (`notes` names the CTest checks).
- [ ] **User:** run the manual checklist (P0 at least) on a release build.

Original items:
- [x] **5a Manual tester script.** Turn S01–S28 into a fill-in checklist (`smoke/manual-checklist.md`):
  steps, expected values, Pass/Fail/Blocked columns. Most cases need the GUI and two windows, so they are manual.
- [ ] **5b Fixture pack (needs D4).** Synthetic campaign XML, bestiary/spellbook/tables/calendar/ruleset data
  with sentinel values, and a `DM SECRET` string. The user supplies or approves the image/video/audio assets.
- [ ] **5c Automated model-level checks (needs D5).** Extend `smoketestrunner.cpp` (existing
  `--smoke-test` / `--health-resource-test` / `--test-report` contract) with headless cases: campaign XML
  roundtrip, initiative ordering per strategy (reproduces K3), active-event restore (K6), resource
  default/decrement (K5), calendar arithmetic, dice bounds. Prefer adding to existing files. Any new `.cpp`
  is announced first and added to CMake. Register it with CTest beside `health-resources`.
- [ ] Set `smoke_status` for every row: automated / manual-script / regression-only / excluded.

### WP6 Publish and package: done 2026-12-05 except the user's installed-build checks
- [x] `build_docs.py --publish`: all three guides (HTML + PDF) are in `doc/` under the existing names. These are the
  WP2–WP4 drafts; revert `doc/` in Git if they should wait for the walkthrough.
- [x] `doc/readme.txt`: old Discord invite replaced. `data/whatsnew.txt`: 3.11 items, pointing to the guide for the
  data-file rules. `data/firststart.txt` links checked (current).
- [x] Draft `release notes/DMHelper_v3.11_Release_Notes.md` (Reddit / Discord / GitHub), data-file wording from
  `data-files.md`. Built without Git history, so other 3.11 changes may be missing.
- [x] macOS: the app reads the guides, the sample and its `Images/` from `Contents/Resources/` (flat). No CMake rule or
  script in the repo stages `doc/` there; recorded in `doc-src/README.md` (Release checklist).
- [ ] **User:** open the guides from Welcome, **DMHelper** tab and **Help** on an installed Windows build and on macOS;
  verify the macOS data folder path; decide on a Help-dialog button for the Ruleset guide (Qt Designer + a small slot).

Original items:
- [ ] Render final outputs into `src/doc/` under the existing filenames (or per D1).
- [ ] Have the user verify that the Welcome, File and Help links open the right files from an installed build on Windows and macOS.
- [ ] Release notes for this version: say that rulesets, templates, conditions and UI files are now refreshed on
  update (with backups), and that bestiaries, the spellbook, tables and images are never overwritten (wording from
  `dev/architecture/data-files.md`). Verify the macOS data folder path stated there.
- [ ] Update `data/whatsnew.txt` to link to guide sections, not duplicate them. Suggest a Help-dialog link to the
  Ruleset guide (Qt Designer change, by the user).

### WP7 Maintenance: done 2026-12-05
- [x] `release notes/Release Process.txt` step 2 expanded into a docs/coverage checklist; the same list is in
  `doc-src/README.md` (Release checklist), with the macOS staging note.
- [x] `docs-project/tools/list_markers.py` lists open VERIFY/SCREENSHOT markers (85 / 7 on 2026-12-05).
- [ ] **User:** confirm the checklist wording, and whether `Release Process.txt` should keep the old DriveThruRPG/
  Twitter steps.

## Log
- 2026-11-29: Ingested the Copilot audit. Split the inventory. Built the tracker CSV (294 rows) and KNOWN-ISSUES.
  Spot-checked anchors; they still match.
- 2026-11-30: **WP0 complete.**
  - 0.1: full text of all three PDFs extracted (pypdf in a scratch venv); per-part verdicts in `existing-docs-assessment.md`.
  - 0.2: K1, K3–K8 and K10–K14 confirmed. **K2 dismissed** (wrong `disconnect` overload read). New **K17**
    (filter connections leak across battles). K15 reframed.
  - 0.3: 14 rows excluded, 3 blocked (3.5e).
  - 0.4: `ui-labels.md` generated, with a curated shortcut table, tab names and Designer defects. Ctrl+N is "new entry",
    the first tab is "DMHelper" (not "File"), and there's a Ctrl+S collision on btnPreferences.
  - New decisions D7–D10.
- 2026-11-30: **All decisions D1–D10 resolved** (table above). Added WP-F (combat fixes F1, 3.5e data F2, Designer
  checklist F3). CLAUDE.md build section updated for terminal cmake (D5).
- 2026-11-30: **WP-F1 complete** (K5, K17, K6, K3, K4, K1).
  - 4 headless `combat_*` CTest checks added to `SmokeTestRunner` (seeds WP5c); mutation-checked.
  - Build quirk recorded in CLAUDE.md: windows-debug is ARM64 and needs an ARM64 VS dev shell.
  - Runtime checks K1, K3 (2e), K4 and K17 passed (user, in app).
- 2026-11-30: **WP-F2 complete** (K11).
  - 3.5e character template trimmed. 3.5e bestiary converted to v2.3 (681 monsters, verified). Size mapping extended.
  - `checkRulesetData` CTest checks added (37/37).
  - Found **K18**: 2e and Daggerheart have non-numeric values in integer/dice fields.
  - R10, R32 and R55 are unblocked.
- 2026-12-01: **Data-file update rules decided and implemented.**
  - App-owned files are refreshed on a version change with backups. Tables and images are now copy-if-missing.
  - Rules recorded centrally in the new `dev/architecture/` (linked from CLAUDE.md and the Copilot instructions).
  - CTest 41/41.
- 2026-12-01: **WP1 complete.**
  - Pipeline: pandoc 3.11 → HTML → headless Chrome → PDF. Sources are in `doc-src/`; builds go to `../out/docs`.
  - 15 User Guide files and 1 Getting Started file as skeletons. `guide_section` filled.
  - `check_docs.py` passes with 0 errors.
- 2026-12-05: **WP3–WP7 run unattended** at the user's request, with assumptions logged in `OFFLINE-REVIEW.md`.
  User Guide written (78 pp), Ruleset guide moved and updated, smoke checklist + fixture pack + 13 new CTest checks
  (54/54), guides published to `doc/`, release notes drafted, release checklist added. New issues K20–K23. WP2
  credits/links settled by the user (links: Discord and website first; Twitter and email kept).
- 2026-12-01: **F3 done** (user). **WP2 drafted**: Getting Started is written. It waits on the user's walkthrough
  (VERIFY/SCREENSHOT comments) and the D8 legal decisions. `ui-labels.md` was re-harvested after F3. New **K19**.
