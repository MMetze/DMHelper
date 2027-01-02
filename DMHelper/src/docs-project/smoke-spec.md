# DMHelper smoke-test plan

Date: 2026-10-11. Baseline: source-declared **3.11.1 pre-release**, branch `v3.12`, commit `398d167f9f0d3c6aee720c3047160b445100715e`.

This is an executable-by-a-tester specification and automation roadmap, **not a claim that these tests have run**. No application, CTest, external account operation, or forced crash was executed for this documentation audit.

## Objectives and boundaries

- Quickly detect startup, data-loss, publishing/privacy, combat-state, and packaged-dependency regressions.
- Use a small mandatory release gate, a scheduled extended set, and conditional integration checks. Do not put every obscure setting in every release smoke run.
- Every active feature family must map to a case or explicitly to later regression coverage. Individual sliders, shader algorithms, every rule formula, codecs and arbitrary custom templates need deeper regression tests beyond smoke.
- User actions must be tested through the UI when UI wiring matters. Model roundtrip tests alone cannot certify player-window rendering, accessibility, or dialog reachability.
- Disabled network sessions and the disabled GPU layer-video path are exclusions, not skipped supported features.

## Safe fixture pack

Create a versioned, freely redistributable synthetic pack under a proposed `data/smoke/` directory in a later implementation change. Do not create/commit it as part of this audit.

| Fixture | Required contents and purpose |
|---|---|
| Campaign | `Smoke Realm` with a party, two PCs, two synthetic monsters, two battle maps, world map, rich-text entry, linked Markdown entry, local audio, nested entries, and an obvious `DM SECRET` string that must never be accidentally published |
| Images | Two small PNG maps with high-contrast numbered grid/corner landmarks; one square and one non-square; a transparent token; an object image; independently owned assets only |
| Video / audio | Locally generated 3-5 second looping MP4 with a moving landmark, silent/no-audio variant, short WAV tone, second distinguishable tone; record codecs and expected duration |
| Data | Small valid bestiary, spellbook, conditions, equipment, shop, random table, calendar, and ruleset/template files; distinct synthetic sentinel values, not copies of copyrighted rules text |
| Rules | One D&D-style scalar-health campaign, one Daggerheart-style resource-track campaign and one alternate initiative/group configuration; minimum template resources needed to exercise UI |
| Roundtrip | Read-only baseline campaign and a copied scratch output directory; all referenced assets use portable paths tested after moving exported data |
| Failures | Missing-media reference, malformed XML copy, unsupported-version copy, nonexistent path; no malicious payloads, massive files, or destructive filesystem locations |
| Profile | Dedicated OS account/VM or backed-up isolated settings/data scope. Debug `DEBUG` subgroup alone is not sufficient assurance that all filesystem data is isolated |

Record fixture hash/version, app version, OS/architecture, build type, selected CMake preset, Qt/VLC versions, GPU/driver, display count/DPI and settings profile for every run.

## Execution tiers

| Tier | Frequency | Cases | Target budget |
|---|---|---|---|
| P0 release gate | Every release candidate and relevant feature merge | S01-S12, S29, current automated health test | 30-45 minutes manually once fixtures exist; refine using measured pilot timings |
| P1 extended smoke | Weekly and before release; select impacted cases on PRs | S13-S24 | Additional 45-60 minutes |
| P2 connected/platform | Each release on supported package/architecture matrix; opt-in integrations when available | S25-S28 | 20-40 minutes, excluding service/account setup |

Durations are planning estimates, not measured performance thresholds. Case budgets are stop-and-investigate limits; they do not excuse incorrect output.

## Mandatory P0 cases

Every case starts from a fresh scratch copy unless it explicitly continues a previous case. Compare exact fixture values, not merely "no crash".

| ID / feature family | Setup and actions | Required observations / pass oracle |
|---|---|---|
| S01 Startup, help, packaging (A01-A03, A16-A19) | Start packaged app in isolated profile; dismiss consent with automatic checks disabled. Open bundled sample, About, Getting Started, User Guide and Help. Run existing full smoke mode against same package. | Main window usable; expected sample objects visible; About matches source/package version; guide targets open; infrastructure report has no failed checks. Missing dependency or guide is a failure, not a pass with a warning. |
| S02 Campaign lifecycle and tree | Create campaign; add nested text/map/party/battle objects; rename, reorder/reparent one object and change icon. Save As, close, reopen. Cancel one unsaved close, then discard a scratch edit. | Exact object names, types, parent relationships and counts survive reopen; cancel retains open dirty campaign; discard removes only unsaved change; original fixture unchanged. |
| S03 Character, party, templates | Create PC from selected ruleset, edit distinctive name, scalar and resource values; add/remove/re-add party member. Save/reopen. | Expected template fields render; exact scalar and resource current/max values persist; party contains intended PC UUID once; source library unaffected by encounter-only edits. |
| S04 Battle/initiative | Add two PCs and two monsters on tokens; roll/enter initiative, order, advance a turn and round, edit initiative and use chosen grouping mode. | Correct configured ordering, one active turn/expected group, round increment exactly once, tracker and highlighted token agree; encounter survives save/reopen. |
| S05 Damage/resources/conditions | Apply deterministic damage/heal under scalar-health rules; add/remove known condition; edit current/max resource; use the visible per-resource manual Reset control where the template exposes one. | Exact expected HP/current/max, health fraction and condition state; manual reset restores defined maximum; library source untouched. Automatic turn/round/rest recharge and dedicated death-save tracking have no current UI consumer established; exclude them from supported-feature assertions. |
| S06 Grid/camera/player window | Publish landmark map, set/calibrate square grid, zoom/pan/rotate, move camera; fullscreen/unfullscreen and hide/show player window. | DM camera matches player crop and landmarks; grid aligns with fixture; no DM-only controls/text leak; second-window controls remain responsive. Check actual player window, not just DM preview. |
| S07 Fog/privacy/undo | Cover map, reveal a rectangle/polygon/freehand region, undo/redo last operation, then switch map and return. Put hidden monster and secret marker outside revealed area. | Pixel/landmark visibility matches operations and undo/redo; intended fog survives switching/reopen; hidden/DM-only token/marker/notes remain absent on player display. |
| S08 Tokens/layers and map switching | Move, resize/rotate and hide/unhide a token; create second token layer, reorder/hide one layer; switch two maps repeatedly and return to encounter. | Correct map/layer token ownership and exact positions preserved; no duplicate/lost token; selected and active token UI remains usable; layer visibility respected on player screen. |
| S09 Effects | Add representative radius/cone/line/rectangle/object effects; change size/color/opacity; attach one where supported; publish then delete. | Expected shapes/dimensions and anchoring in both windows; deleting removes correct effect; no unintended source-spell edit; saved supported settings roundtrip. |
| S10 Text and publishing | Edit heading/list/link/font in rich entry; publish an entry containing only intended player content while keeping `DM SECRET` in campaign notes or an unpublished entry; open linked Markdown fixture and update source file using supported refresh workflow. | Formatting/link behavior agrees with implementation; player display excludes private notes/unpublished entry; linked content refreshes; saved rich content survives reopen. Publishing a whole text entry does not imply automatic redaction within its body. |
| S11 Local media | Publish short video map; exercise only transport controls actually exposed for that context, plus Audio/Looping toggles. Play/pause/stop local audio and change volume; switch from video to image and back. | Moving landmark advances on the player output and looping follows the configured setting; supported pause controls stop playback, if exposed. DM map video may intentionally show a still preview. No stale player frame on switch; correct tone audible/muted; UI remains responsive. Internal seek/restart APIs alone do not establish map-ribbon transport features. |
| S12 Save/export portability | Save composite scratch campaign; export object/subtree/campaign with assets using implemented options; move export folder and import/open it. Keep a manifest of dependencies actually copied. Repeat 3 activation/publish/close cycles. | Intended names/state and supported copied media reopen from moved folder; no dependency on old absolute scratch location for those copied assets; no unintended export outside explicit scope. Linked-text copying and map-layer transfer are unfinished in inspected workers: assert the documented limitation and explicit dependency manifest, not unsupported complete portability. Missing supported assets or lost saved state fail. |
| S29 Workspace modes (PREP/PLAY) | Open a scratch campaign; switch PREP/PLAY; collapse, overlay and pin both side panels; in PLAY open a text entry and a battle in staging, publish each from staging, resize/minimise/swap the staging side; open a monster in staging and publish it; use back/forward in both modes. | PREP can't publish (no corner Publish, Ctrl+P inert); the Map tab holds the mode's map controls and the toolbox the rest, swapping on a mode change; the Player's Window group is always in the toolbox; PLAY central pane always shows the published entry; staging publish swaps the panes without closing either editor; the Player's Window shows exactly the published entry or monster; staged-battle initiative state moves with the battle; history follows the mode's pane; panel layout survives restart; mode always starts in PREP. |

## P1 extended cases

| ID / feature family | Setup and actions | Required observations / pass oracle |
|---|---|---|
| S13 Autosave/backups/preferences (A06-A13) | Save scratch campaign, enable autosave, edit distinctive note, wait >=70 seconds without modal dialogs, reopen. Disable autosave and repeat. Restart after changing copied data path/font/MRU count. Inspect backup location. | First change saved; disabled-autosave change not silently saved; global settings persist; campaign ruleset preferences remain campaign-local. Validate documented backup policy, not "every save creates a new backup". |
| S14 World map/travel/markers | Calibrate map scale, create linked marker and party icon, configure travel mode, traverse known fixture distance/time; publish selected marker content. | Distance and time agree with calibrated scale and selected ruleset units; links navigate to intended entry; private marker absent from player view; saved state returns. |
| S15 Layer types/drawing | Add blank/image/reference/grid/fog/draw/token layers as exposed; reorder/reference source; draw and remove known objects with available undo; recolor image. | Rendering order and independent visibility match expected fixture; reference changes affect intended maps only; saved drawings/configuration persist; unsupported undo operations not promised. |
| S16 Animated effects | Add representative fire/smoke/sparks/light and particle/video-layer effects; adjust one meaningful parameter, pause/freeze, unpublish/republish and switch objects. | Animation changes expected region only; freeze behavior matches supported control; both windows remain responsive; reopen preserves serializable settings; no claim of precise frame timing without measurement. |
| S17 Health-bar privacy and alternate health | Test Off, DM-only, Both Views with healthy/damaged/dead PCs and monsters; repeat resource-track counting-up health with Daggerheart fixture. | Bars appear only in configured view, fraction/color follows health semantics, dead/unconscious tint recovers after healing; source PC/monster sheets unchanged by instance overrides. |
| S18 Initiative variants/events/groups | Exercise each shipped reachable initiative strategy with a minimal deterministic fixture; add fixed-initiative reminder event, edit groups and manually reset an exposed resource counter. | Mode-specific ordering/group semantics match selected rule; reminder dialog occurs at configured initiative, not an automated action/script; grouped token/map-switch cycle has no duplicate/lost combatant. Source audit identified ordering/event-restore risks; record failures, do not accept them as passing behavior. Split variations into regression tests if budget exceeded. |
| S19 Bestiary/token editor | Search/filter bestiary, duplicate/create/edit synthetic monster and action; crop/transparent/mask/frame token; export/import selected entry. | Distinct field/action/token values persist; original unchanged; import produces intended number of entries; local token preview matches applied mask/frame. |
| S20 Spellbook/casting/templates | Search/filter/create/edit synthetic spell, set supported effect metadata; use spell effect in encounter; manipulate slot/resource controls where ruleset exposes them; close/reopen library. | Correct spell selected and saved; effect shape/defaults use saved metadata; resource/slot state follows chosen template; source spell not silently changed by encounter edits. Dedicated spellbook import/export commands are TODO stubs, not supported smoke actions; any generic campaign spell-dependency exchange is tested separately in S12. |
| S21 Search/references/DM screen | Search sentinel across campaign and libraries; open result. Open quick reference, DM screen and equipment fixture. | Correct result type/count for fixture and correct target activation; displayed reference/equipment values match fixture, no empty success-shaped panels. |
| S22 Dice/tables/markets | Roll `2d6+3` and deterministic modifier-only case if accepted, selected-combatant roll; run seeded/fixed table and small synthetic market. | Dice total is in 5..15 and individual dice in 1..6; modifiers applied once; table result belongs to expected entries; market honors configured synthetic inventory/price constraints. Never use a distribution claim based on one roll. |
| S23 Calendar/countdown/fear/overlays | Change date across fixture month/year boundary, advance time; start/pause/reset countdown; add/edit/remove counter/timer/fear overlays. | Exact calendar rollover per fixture; timer decreases only while running and reset returns configured duration; overlays show correct value/order/visibility and no duplicate after reopening where persistence exists. |
| S24 Audio playlists/soundboard/popups | Create two local tracks and soundboard group; play each with volume/loop control and remove one. Configure a supported entry audio popup and activate. | Intended local tone plays, stop/loop and group membership behave correctly; removal affects only intended item; navigation doesn't leave unintended concurrent sound; persisted settings return. |

## P2 conditional cases

| ID | Setup and actions | Required observations / pass oracle |
|---|---|---|
| S25 Authorized imports | Use synthetic character import supported by configured ruleset; separately use tester-owned Hero Forge credentials/model if available. | Schema mapping produces expected synthetic fields; authorized token/model import reaches UI; network/auth failure reports an error without modifying existing PC. Mark unavailable account/service as Blocked, not Passed. |
| S26 Online audio | Tester-approved URL, YouTube and Syrinscape desktop/online configurations; no unsolicited requests or posts. Exercise reachable controls per adapter. | Correct destination/track/URI command and documented adapter limitations; unreachable service handled explicitly. This is separate from supported local audio certification. |
| S27 Display/platform matrix | Repeat S01, S06-S08, S11-S12 and S17 on Windows x64/ARM64 and macOS Intel/Apple Silicon packages actually released; test mixed DPI/second monitor and offline launch. | Native package dependencies/paths correct; no hidden content leakage, clipping or render break during display changes; no online dependency for local campaign play. Linux remains experimental unless explicitly promoted and packaged. |
| S28 Recovery/error/support | Disposable profile only: simulate startup-loading flag under a supported test harness; missing media replacement, invalid XML/version fixture, help/logs/backups; opt-in update-check failure/success. | Initialization guard avoids repeated failing auto-open path; dialogs/logs identify failure; no unrelated saved data overwritten; debug/release log behavior documented. Do not claim full crashed-session recovery or force crashes in normal smoke. |

## Existing automation: reuse before adding tooling

Evidence: [main.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/main.cpp:51), [smoketestrunner.cpp](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/smoketestrunner.cpp:77), [CTest registration](C:/Users/turne/Documents/GitHub/DMHelper/DMHelper/src/CMakeLists.txt:922).

- Existing flags: `--smoke-test`, `--health-resource-test`, `--skip-opengl`, `--test-report PATH`. There is no established arbitrary `--case`, fixture or filter flag; do not document proposed flags as existing.
- Existing CTest test: `health-resources`, conditional on `BUILD_TESTING`. Run via VS Code CMake Tools **Run Tests** (`RunCtest_CMakeTools`); use **Build** (`Build_CMakeTools`) if the selected preset lacks an existing build tree. Do not substitute terminal CMake/CTest commands.
- Focused checks cover resource/scalar semantics, Daggerheart migration/precedence, resource current/max, damage/death/healing floors, override/source isolation, XML roundtrip, PC tint/unconscious behavior, and preservation of D&D scalar-health behavior.
- Full runner additionally checks embedded assets, registered fonts, app-resource files/directories, VLC library/plugins/init and offscreen OpenGL context creation.
- OpenGL-context creation does **not** certify shaders, actual drawing, fullscreen/display switching or threaded video playback. Current resource checks do **not** certify packaged user guides or all template assets.
- JSON root: boolean `passed`, array `checks`, object `summary` with `total`, `passed`, `failed`, `skipped`; each ordinary check has `name`/`passed`, skipped checks have `name`/`skipped`, optional `detail`. Exit 0 means no failures; a skipped GL check can coexist with exit 0.
- Report write failure returns exit 1. Capture stdout and exit code as well as report existence so a stale JSON file cannot look like a new successful run.

## Automation implementation roadmap

1. **Fixture and result contract:** add owned fixtures, scratch isolation/cleanup and a run manifest. Agree deterministic expected values and feature IDs. No global settings clearing in unattended tests.
2. **Model tests:** expand existing CTest integration for campaign/export/import roundtrip, library CRUD, initiative/group/event rules, fog undo, template resources and calendar arithmetic. Add new sources to explicit CMake lists in the same change. Avoid large rewrites of the existing runner.
3. **Qt UI tests:** adopt existing Qt testing support if present or explicitly plan Qt Test dependency changes. Exercise dialog signals, tree manipulation, template controls and routed publishing with data-driven tests. No hand-edits to `.ui` files.
4. **GPU and package checks:** independent real-context/two-window render tests on GPU-capable hosts; compare landmark regions with tolerance, not whole-screen font-sensitive screenshots. Keep driver-specific failures visible.
5. **Integration checks:** optional credentials from approved secret storage; local stubs for error paths where practical; no real credentials or external campaigns in fixtures/logs. Do not enable disabled feature flags.
6. **Documentation tests:** validate feature-to-chapter-to-test IDs, local links/anchors and packaged help filenames. Add smoke assertions for all guide entry points.

## Results and release criteria

Per-case record: ID, feature IDs from the inventory, fixture version/hash, expected values, observed values, status **Pass / Fail / Blocked / Not Run**, platform, duration, log/report path, sanitized DM/player screenshots, defect reference and tester.

- All P0 cases must Pass on primary release packages; no Fail in publishing privacy, save/export/reopen or health semantics.
- Required P1 impacted cases must Pass; any omitted active family needs an explicit release-owner waiver and a regression follow-up.
- P2 unavailability is recorded as Blocked with service/account reason. A GL skip is not a rendering pass.
- Every released architecture must pass the reduced platform matrix; a debug build cannot stand in for an installed release package.
- Stop immediately on data loss/privacy leak or repeated crash. Preserve scratch evidence; never retry against original user campaigns.
- Pilot-run and refine the smoke set; move slow combinatorial variations into regression, but retain one representative of each active feature family.

## Crosswalk maintenance

The companion feature inventory includes finer-grained subsystem smoke candidates. Those are a regression backlog, not extra mandatory tests. Map every C/B/M/R/A feature ID to S01-S28 or explicitly to "disabled/internal", "conditional", or "regression-only". Broad family mapping above is a starting point; completing a per-ID machine-readable crosswalk is a documentation-plan acceptance criterion, not an already executed coverage guarantee.
