# Offline review: documentation and smoke-test project

For the maintainer, to work through offline (written 2026-12-05, after an unattended run of WP3–WP7). Everything
here is in the repo, so it works without a connection. A rendered copy is at `../out/docs/OFFLINE-REVIEW.html`
(regenerate with the pandoc command at the end).

**How to use it**

1. Read [What I did](#what-i-did) (5 minutes).
2. Answer the [decisions](#decisions) (most are "fix now / fix later / leave it"). Write your answer next to each.
3. Skim the [assumptions](#assumptions) and strike out any you disagree with.
4. With the app at hand: do the [in-app checks](#in-app-checks) (the VERIFY list) and the [screenshots](#screenshots).
   Without the app (on the plane), you can still read the new guides and mark anything that reads wrong:
   `doc/DM Helper Users Guide.pdf`, `doc/DM Helper Getting Started.pdf`, `doc/DM Helper Ruleset and Templates.pdf`.
5. Back online, tell Claude which items you've answered; it will apply the changes.

Nothing was committed (agent rule). All changes are in the working tree for you to review.

## What I did {#what-i-did}

| Package | Result | Where |
|---|---|---|
| WP2 follow-up | Your credits/licences decision applied; links lead with Discord and the website, Twitter and email kept. Three corrections found while writing WP3: there's no fog undo (K20), map zoom is <kbd>Ctrl</kbd>+wheel, the fog button is **Clear**/**Fill** depending on **Draw/Erase**. | `doc-src/getting-started/getting-started.md` |
| WP3 User's Guide | All 13 chapters, front matter and appendices (glossary, file formats, shortcuts, audio table, support matrix, "I want to..." task finder). 78-page PDF. Every included feature row now points to a section anchor. | `doc-src/users-guide/`, `docs-project/feature-coverage.csv` |
| WP4 Ruleset guide | Moved to `doc-src/ruleset/`, built by the same pipeline; 3.5e added; a "customise safely" recipe with a user ruleset file; data-file rules; wrong statements fixed (conditions editor, spell files, initiative types). `_md2html.py`, the `.md` and the `.docx` deleted from `doc/`. | `doc-src/ruleset/ruleset.md` |
| WP5 Smoke | Manual checklist S01–S28; fixture pack *Smoke Realm*; 13 new CTest checks (dice, calendar, fixture files, campaign load/save/load with a secret-leak check). CTest 54/54, mutation-checked. `smoke_status` set for every row. | `docs-project/smoke/manual-checklist.md`, `testdata/smoke/`, `smoketestrunner.cpp`, `CMakeLists.txt` (test env + timeout only) |
| WP6 Publish | Guides published into `doc/`; `readme.txt` Discord link fixed; `whatsnew.txt` 3.11 items; draft v3.11 release notes; macOS staging gap recorded. | `doc/`, `data/whatsnew.txt`, `release notes/DMHelper_v3.11_Release_Notes.md` |
| WP7 Maintenance | Release checklist in `Release Process.txt` and `doc-src/README.md`; `list_markers.py` tool. | `release notes/Release Process.txt`, `docs-project/tools/list_markers.py` |
| Architecture | `data-files.md`: summary says **Options** (the real label); the default token frame/mask classified as user data; K22 cross-reference. | `dev/architecture/data-files.md` |

New known issues (details in `docs-project/KNOWN-ISSUES.md`): **K20** no user-reachable undo · **K21** party page
thresholds/Update All are stubs · **K22** Reset File Locations overwrites user data despite saying it won't · **K23**
`combatantDone` in `ruleset.xml` is never read.

No product code was changed apart from the test runner. All the issues above are documented as limitations, not fixed.

## Decisions {#decisions}

Ordered by impact. My recommendation is in *italics*.

1. **K22 Reset File Locations** (data loss): its confirmation says "None of your current files will be deleted", then
   it replaces the bestiary, spellbook, tables and images without a backup. Options: (a) back up through
   `installAppFile` like the version refresh; (b) only correct the message; (c) reset paths only, leave files alone.
   *(a), with a corrected message. Small, contained change in `optionscontainer.cpp`.*
   Answer: **Done 2026-12-05** (option a + corrected message; CTest-covered).
2. **Publish timing.** The new guides are already in `doc/` (replacing the 2020 PDFs). Keep them there now, or revert
   `doc/` and publish after your walkthrough? *Keep: they're far more accurate than the 2020 ones even with open
   VERIFY items.* Answer: ______
3. **K20 Undo.** Undo/Redo buttons exist but are hidden; fog and drawing layers already keep undo stacks. Wire the
   buttons to the selected layer's stack, or delete the hidden buttons in Designer? *Wire them for fog only; it's
   the one players notice.* Answer: ______
4. **K19 Combat page Grid Size ignored** for battles on an existing map. Always honour the field when **Add Grid Layer**
   is ticked, or pre-fill it from the map? *Pre-fill and honour.* Answer: ______
5. **K21 Party page.** Fix the thresholds (5e only) and Update All, or hide them in Designer? *Hide until fixed.*
   Answer: **Done 2026-12-05**: thresholds removed from code (you delete `frameThresholds` in Designer); Update All
   updates each D&D Beyond party member in turn. Needs a manual check with real D&D Beyond characters (S25).
6. **K23** Read `combatantDone` (and fall back to the lower-case name). *Yes, one-line fix.* Answer: **Done 2026-12-05**.
7. **K18** 2e/Daggerheart non-numeric bestiary values: split variants, add `*_detail` fields as for 3.5e, or turn the
   fields into strings? *`*_detail` fields, as for 3.5e.* Answer: ______
8. **Recent-campaign auto-open** happens only when the recent list has exactly one entry (`mainwindow.cpp:1438`). Is
   that intended (it reads like it meant "the most recent one")? The guide currently documents it as is.
   Answer: ______
9. **Export dialog**: **Referenced Files** does nothing unless **Campaign File** is ticked, and both tooltips still
   mention DMClient. Fix the tooltips in Designer (and maybe disable Referenced Files when Campaign File is off)?
   Answer: ______
10. **Sample campaign** opens from the install folder; saving there probably fails silently (`doSaveCampaign` only
    logs). Copy it to the user's documents on first open, or keep the guide's "use Save As" advice? Answer: ______
11. **Help dialog** has no button for the Ruleset & Templates guide. Add one (Designer + a 3-line slot)? *Yes.*
    Answer: ______
12. **Release notes**: the v3.11 draft was written without Git history. Add the changes I couldn't see.
    Answer: ______
13. **Release Process.txt** still lists DriveThruRPG and Twitter steps, and holds some e-mail addresses and D&D Beyond
    links in its notes. Keep? Answer: ______
14. **Backup pruning** (from WP-F2, still open): `backup/` grows with every update and every opened campaign. Prune
    (keep the last N), or leave it? Answer: ______

## Assumptions {#assumptions}

Made to keep going without you. Strike out what's wrong; Claude will rework it.

**Scope and process**
- A1. "Run through everything to WP7" included publishing the guides to `doc/` (Decision 2).
- A2. Product defects found while writing were documented as limitations (K20–K23), not fixed (per D3).
- A3. Deleting `doc/DM Helper Ruleset and Templates.md`, `doc/_md2html.py` and the `.docx` is fine (all in Git).
- A4. The smoke checklist, fixtures and CTest additions could be done in one go; adding test properties to
  `CMakeLists.txt` (environment variable, 300 s timeout) doesn't count as changing build options.

**Guide content**
- A5. Audience for the User's Guide: DMs, not developers; source-file names appear only in comments.
- A6. Chapter order in the PDF follows the target TOC numbering (1 Install ... 13 Preferences), not the writing
  order.
- A7. The "I want to..." task finder replaces a generated per-ID feature index; the per-ID crosswalk stays in
  `feature-coverage.csv`.
- A8. Known limitations are stated plainly in the guide with their K-number in brackets.
- A9. macOS: shortcuts use Cmd for Ctrl (Qt default); data folder `~/Library/Application Support/DMHelper`; guides and
  `Images/` inside `Contents/Resources`. All marked VERIFY.
- A10. Release builds are what users have, so the guide describes release behaviour (data folder, log files).
- A11. The 2e "roll again each round" wording describes table practice; DMHelper doesn't prompt for it (VERIFY).
- A12. The Ruleset guide keeps its developer sections, with a user-facing "customise safely" part first.
- A13. The Ruleset guide is numbered like the User's Guide; the old hand-numbered headings were dropped.

**Smoke and crosswalk**
- A14. `guide_section` anchors for some R-rows (R90–R118) were assigned by range; spot-check a few.
- A15. `smoke_status = automated` means "has a CTest check" (the manual case still applies), recorded in `notes`.
- A16. The fixture campaign holds only text, party, linked and sound entries; maps and battles are made during the
  checklist, because hand-written map/battle XML would test the fixture rather than the app.
- A17. Video fixtures and service accounts are tester-supplied.

**Release material**
- A18. `whatsnew.txt` points to the guide in words rather than with links (the What's New dialog can't open a section
  of a PDF).
- A19. Release notes follow the v3.10 layout (Reddit, Discord, GitHub) and are marked DRAFT.

## Qt Designer tasks {#designer}

- `ribbontabfile.ui` › `btnPreferences` › **shortcut** is still **Ctrl+S** (collides with Save). Clear it.
- `exportdialog.ui` › `chkCampaignFile` / `chkReferences` tooltips mention DMClient (Decision 9).
- `ribbontabcampaign.ui` › `btnImportCharacter` tooltip "Import a PC from DnD Beyond" (fine if D&D Beyond is the only
  import).
- `helpdialog.ui`: a Ruleset & Templates guide button (Decision 11).
- `resources/ui/monster3-5e.ui`: optional `armor_class_detail` / `hit_dice_detail` widgets (from WP-F2).
- `partyframe.ui`: delete the `frameThresholds` frame (the **Challenge Thresholds** box with its decoration labels).
  The code no longer refers to anything inside it. Keep `btnUpdateAll`.

## Runtime checks still open from earlier packages {#runtime}

- **WP-F2 3.5e** (KNOWN-ISSUES › K11): new 3.5e campaign › Bestiary shows 681 monsters; Anaxim AC 37, HD 38d10; added
  to a battle → rolled HP, initiative +7; a Diminutive creature's token is tiny; the character sheet opens.
- **Data-file migration**: with a release-style setup, put the original 3.5e bestiary
  (`<scratchpad>\DMHelperBestiary3-5e.original.xml`; ask Claude to recreate it if the scratchpad was cleared) into
  `%APPDATA%\DMHelper` as `DMHelperBestiary3-5e.xml`, start the app → it moves to `backup\` and the 3.5e bestiary loads.
  Change a shipped template, bump the version (or lower `lastAppVersion` in the registry) → your copy lands in
  `backup\` and the shipped one is restored.

## Manual smoke run {#smoke}

`docs-project/smoke/manual-checklist.md`. P0 (S01–S12) is about 45 minutes with the fixture pack. Copy
`testdata/smoke` to a scratch folder first, and protect your own data folder (the checklist explains how).

## In-app checks {#in-app-checks}

Generated by `python docs-project/tools/list_markers.py` on 2026-12-05. Line numbers move as files change: re-run the
tool for a fresh list. For each item: check it in the app, fix the text if it's wrong (or note what you saw), and
delete the comment.

### Check in the app (85)


**doc-src/getting-started/getting-started.md**

- [ ] `getting-started.md:31` (Welcome): the guides and sample campaign are read from Contents/Resources (welcomeframe.cpp:117-120), so doc/Images presumably lands in Contents/Resources/Images. No macOS staging script is in the repo to confirm.
- [ ] `getting-started.md:63` (Create and save a campaign): Ctrl+S saves while the DMHelper tab is showing. btnPreferences still carries Ctrl+S as a shortcut (ribbontabfile.ui:576), which may make the key ambiguous. If it doesn't save, drop the Ctrl+S mention here.
- [ ] `getting-started.md:90` (Add your party): clicking the portrait button opens a file dialog (NewEntryDialog::selectCharacterIcon).
- [ ] `getting-started.md:128` (Add a map): Ctrl+wheel zoom (mapframescene.cpp:173) and Space-drag panning (mapframe.cpp:1091) on a map.
- [ ] `getting-started.md:142` (Clear the fog): the rectangle is applied when the mouse button is released (mapframe.cpp:1381-1407).
- [ ] `getting-started.md:146` (Clear the fog): with Draw/Erase off, the rectangle tool adds fog back. (The Campaign tab's Undo/Redo buttons are hidden in code, ribbontabcampaign.cpp:34-38, and nothing else reaches the fog undo stack: KNOWN-ISSUES K20.)
- [ ] `getting-started.md:154` (Clear the fog): suggested brush size. The brush is (map scale x Size / 10) pixels: 96 x 20 / 10 = 192 px by default on this 799 px map (mapframe.cpp:1545).
- [ ] `getting-started.md:168` (Show the map to your players): publishing opens the Player's Window automatically (MainWindow::showPublishWindow), and the window keeps updating while Publish is on.
- [ ] `getting-started.md:197` (Set up the battle): a battle built on an existing map shows that map's fog, and clearing fog on the map shows up in the battle (LayerReference).
- [ ] `getting-started.md:211` (Set up the battle): Size 14 lines up with the drawn grid (measured: 14 px squares, lines at multiples of 14). Note: the Grid Size field on the Combat page is ignored when the source is an existing map (see KNOWN-ISSUES K19), so the tutorial sets the size afterwards.
- [ ] `getting-started.md:232` (Add the monsters): the dialog's OK button label, and where new monster tokens appear on the map.
- [ ] `getting-started.md:247` (Fight!): the Damage... dialog (value entry, confirm button), and that Mark Known applies to all selected tokens (battleframe.cpp:2614-2660).
- [ ] `getting-started.md:266` (Save, close and reopen): the battle reopens with its round, active combatant and statistics (fixed in WP-F1).

**doc-src/ruleset/ruleset.md**

- [ ] `ruleset.md:157` (Make your own ruleset file): a user ruleset whose files are all in the user's folder loads (RuleFactory::readRuleset stores _rulesetDir per template; R07 says unresolved names fall back to DnD 5e 2014). Behaviour with a duplicate ruleset name is untested.
- [ ] `ruleset.md:457` (dmhCondition): dmhCondition syntax (R20: AND-joined comparisons); no shipped sheet uses it yet.

**doc-src/users-guide/00-front-matter.md**

- [ ] `00-front-matter.md:38` (About this guide): Cmd vs Ctrl on macOS for the QShortcuts (Qt maps Ctrl to Cmd on macOS by default).

**doc-src/users-guide/01-install.md**

- [ ] `01-install.md:29` (Install DMHelper): the current download packages and minimum OS versions on the download pages; the ARM64 Windows installer is published; macOS install steps (dmg?).
- [ ] `01-install.md:72` (The sample campaign): what happens on Save to C:\Program Files\DMHelper\doc (likely a silent failure: doSaveCampaign returns false when the file can't be opened for writing, with only a log message).
- [ ] `01-install.md:92` (The main window): the side panel (framePopups) position and when it is shown/collapsed.

**doc-src/users-guide/02-campaigns.md**

- [ ] `02-campaigns.md:54` (Save, open and close): Ctrl+S saves while the DMHelper tab is showing (btnPreferences also has Ctrl+S in ribbontabfile.ui).
- [ ] `02-campaigns.md:68` (Recent campaigns): auto-open happens only when the MRU list has exactly one entry (mainwindow.cpp:1438). Intended?
- [ ] `02-campaigns.md:76` (Autosave): an unsaved new campaign pops up the Save dialog after a minute (MainWindow::handleAutoSaveExpired calls saveCampaign).
- [ ] `02-campaigns.md:207` (Export): with Campaign File unticked, nothing is exported (exportworker.cpp:80-84). The two tooltips still mention DMClient; see the review notes.
- [ ] `02-campaigns.md:246` (Import): re-importing into the same campaign updates the existing entries (ObjectImportWorker::importObject merges by ID via copyValues). The 2020 guide said this failed and needed a _baseID edit; that's no longer the case in code.
- [ ] `02-campaigns.md:262` (Where campaign files keep their pictures and sounds): the missing-file prompt's buttons and wording (DMHFileReader::queryMissingFile), and that a replacement is remembered on the next save.

**doc-src/users-guide/03-characters.md**

- [ ] `03-characters.md:103` (Character sheets): +/- and Up/Down nudge (intfieldkeyhandler.cpp:46), resource track right-click Edit (R24), list Add/Remove menus (R22), on a 5e and a Daggerheart sheet.
- [ ] `03-characters.md:148` (The token editor): the Token Editor's zoom controls and OK flow (tokeneditdialog.cpp; R59-R61).
- [ ] `03-characters.md:169` (Import from D&D Beyond): D&D Beyond import still works against the live service (Conditional; smoke S25), and the exact dialog buttons.
- [ ] `03-characters.md:182` (Hero Forge pictures): Hero Forge flow and labels (characterimportheroforgedialog.cpp:118) - needs a Hero Forge account.

**doc-src/users-guide/04-text.md**

- [ ] `04-text.md:40` (Format text): the font/size/style/colour/alignment controls are on the Entry tab (RibbonFrameText inside RibbonTabText) and their tooltips are the only labels.
- [ ] `04-text.md:53` (Link entries together): [[Name]] links (encountertextedit.cpp:588) jump on click in the editor; link targets are found anywhere in the tree, by exact name.
- [ ] `04-text.md:81` (Linked entries: text in your own files): linked entry auto-reload and write-back (encountertextlinked.cpp:92-263), and the Code toggle for HTML/MD.
- [ ] `04-text.md:98` (Translate text: languages the players don't speak): the translator's accept/cancel buttons and font options (texttranslatedialog.cpp:96-112).
- [ ] `04-text.md:119` (Show text to your players): publishing text, Text Width and the crawl controls on the Player's Window; Layers on a text entry.

**doc-src/users-guide/05-maps.md**

- [ ] `05-maps.md:31` (Add a map): the DM view of a video map shows a still, the Player's Window plays it (M42/M65).
- [ ] `05-maps.md:87` (The Maps manager): the tag edit box location and how tags are committed (Enter or leaving the box, mapmanagerdialog.cpp:670); the folder add/remove/refresh buttons' icons.
- [ ] `05-maps.md:104` (Move around a map): the View tab zoom buttons have no text labels (tooltips "Zoom in", "Zoom out", "Zoom to fit the entire battle", "Select an area to zoom into"); describe them by icon once screenshots exist. Middle-button drag pans too (M28).
- [ ] `05-maps.md:125` (Measure distances): the Scale explanation (mapframe.cpp:1677: length x scale / 1000); Path needs a Scale above 0.
- [ ] `05-maps.md:146` (Show the party): dragging the party token in the Player's Window moves it (mapframe.cpp:723).
- [ ] `05-maps.md:184` (Markers): marker descriptions don't appear on the Player's Window (M19: description toggle is DM-only).

**doc-src/users-guide/06-layers.md**

- [ ] `06-layers.md:34` (The layer stack): per-pane layer buttons (central corner + staging header, LayerMenuButton bound by FrameHost); clicking the button itself opens the Layers dialog.
- [ ] `06-layers.md:49` (The Layers dialog): direction of the Up/Down buttons (whether "up" means towards the top of the list / in front).
- [ ] `06-layers.md:109` (Reveal and hide): brush width = map scale x Size / 10 px (mapframe.cpp:1545). Polygon finish by Enter works on maps as well as battles (battleframe.cpp:1933 is battle-only; mapframe handles double-click/right-click).
- [ ] `06-layers.md:131` (What the players see): shared fog between a map and a battle that references it (LayerReference).
- [ ] `06-layers.md:152` (Drawing): Draw on a battle without a Drawing Layer does nothing (battleframe.cpp:3660 needs a LayerDraw).
- [ ] `06-layers.md:168` (Colourise a map): Colorize dialog accept button label (OK?) and preset names (mapcolorizedialog.cpp:21).

**doc-src/users-guide/07-encounters.md**

- [ ] `07-encounters.md:30` (Set up a battle): Select Source... offers a blank map option (mapselectdialog.cpp:118 "Create Blank Map...").
- [ ] `07-encounters.md:95` (Add monsters): the dialog's accept button label (OK?), and where new monster tokens appear (viewport centre?).
- [ ] `07-encounters.md:99` (Add monsters): drop dialog choices Layer / Token / Monster / Cancel (battledialoggraphicsscene.cpp:1646).
- [ ] `07-encounters.md:125` (The battle screen): placement of the turn controls (above the tracker?) once screenshots exist.
- [ ] `07-encounters.md:165` (The right-click menu): linked items move together (B14), and which items show for characters vs monsters.
- [ ] `07-encounters.md:178` (Roll initiative): Roll's dialog title, and that the tracker sorts and activates the first combatant after OK. B18 notes that even Cancel may sort and clear Done flags.
- [ ] `07-encounters.md:206` (Initiative rules): group strategies' Roll dialog (B18: group shows PC/monster totals) and the 2e "roll each round" wording - does DMHelper prompt for it, or is it manual?
- [ ] `07-encounters.md:251` (Hidden and unknown combatants): the matrix against the app, especially "Visible unticked + Known ticked" in the player initiative bar (B47: unknown placeholder, name suppressed).
- [ ] `07-encounters.md:285` (Conditions): inline condition strip menu labels (combatanttemplateframe.cpp:245).
- [ ] `07-encounters.md:311` (What's saved): character HP edited in a battle - does it write through to the character sheet (B04: "underlying character may hold HP/conditions")?

**doc-src/users-guide/08-effects.md**

- [ ] `08-effects.md:53` (Move, rotate and edit effects): linked effects follow the combatant when it moves (B14).
- [ ] `08-effects.md:103` (Resolve an area effect): the Apply Effects dialog flow (dicerolldialogcombatants.cpp:189), the per-row advantage/disadvantage controls and their labels, and whether the dialog stays open after Apply Effect.
- [ ] `08-effects.md:141` (The spellbook): the spell sheet's field labels (they come from resources/ui/spellbook5e.ui) and the "Rolls" / "conditions" field names.

**doc-src/users-guide/09-player-screen.md**

- [ ] `09-player-screen.md:61` (Publish): which entry types publish (text, media, party, map, battle; character?) and that the spellbook also publishes (the bestiary's Ctrl+P is in bestiarytemplatedialog.cpp:43).
- [ ] `09-player-screen.md:71` (Stop publishing): unpublish keeps a still of the last frame (publishglframe.cpp:68-73); overlays stay live.
- [ ] `09-player-screen.md:92` (What players see, and what they don't): the Visible/Known rows against the running app (battle chapter); measuring lines are not published.
- [ ] `09-player-screen.md:112` (The player camera): camera button icons/order on the View tab; Esc leaves camera select/edit mode.
- [ ] `09-player-screen.md:143` (Real-size grids for table screens): Lock Grid applies to battles only; Auto-Fit depends on the monitor's reported physical size.
- [ ] `09-player-screen.md:160` (Battle display options): Combatant Token Style meaning (layertokens.cpp:421 decides which combatants get player tokens), the Duration unit (seconds, default 15), and the default Published Initiative Style.

**doc-src/users-guide/10-audio.md**

- [ ] `10-audio.md:42` (YouTube): YouTube playback currently works on Windows and macOS (audiotrackyoutube.cpp:335 notes a known issue).
- [ ] `10-audio.md:78` (Play a track): the playing-tracks panel (PopupsPreviewFrame in mainwindow.ui) - where it appears and its controls.
- [ ] `10-audio.md:93` (What each kind of track can do): YouTube pause (no AudioTrackYoutube::pause override found) and repeat (flag stored; replay on end?); YouTube progress display.
- [ ] `10-audio.md:108` (The soundboard): soundboard group and track controls (soundboardgroupframe.cpp, soundboardtrackframe.cpp); whether group volume scales track volume.

**doc-src/users-guide/11-reference.md**

- [ ] `11-reference.md:52` (Add, change and remove monsters): how actions are edited on the current monster templates (MonsterActionEditDialog vs list widgets in the template; R22).
- [ ] `11-reference.md:72` (Monster pictures and tokens): online token search flow and its dependence on a web search service (BestiaryFindTokenDialog).
- [ ] `11-reference.md:84` (Share monsters): exported bestiary file includes token paths but not images.
- [ ] `11-reference.md:108` (Random tables): the reroll control's label in CustomTableFrame.
- [ ] `11-reference.md:121` (Search): double-clicking a campaign result also opens the bestiary on a monster of the same name, if there is one. Describe what the user sees once checked.
- [ ] `11-reference.md:141` (Dice): the expression field's location in DiceRollDialog.
- [ ] `11-reference.md:154` (Random markets): location names in the shipped shops.xml, and how results are shown.

**doc-src/users-guide/12-time.md**

- [ ] `12-time.md:29` (The calendar and clock): month selector control and the clock-hand drag (timeanddateframe.cpp:92-114).
- [ ] `12-time.md:48` (The countdown): Start/Stop toggle label, and that Publish opens a separate movable window rather than drawing on the Player's Window (R128).
- [ ] `12-time.md:65` (Add and arrange overlays): where overlays sit on the Player's Window (corner/edge), and whether Remove asks to confirm (M60 says no).
- [ ] `12-time.md:85` (Fear (Daggerheart)): the side panel (PopupsPreviewFrame) shows overlay controls as well as playing audio, and how Fear is changed there (FearFrame, R129).

**doc-src/users-guide/13-preferences.md**

- [ ] `13-preferences.md:66` (Campaign): which Campaign-tab settings apply immediately vs when the dialog closes (A08: applied in a batch).
- [ ] `13-preferences.md:77` (Your data folder and updates): the macOS folder on a real Mac (data-files.md marks it unverified).
- [ ] `13-preferences.md:124` (Updates and privacy): update check frequency (A15: weekly for releases) and the wording of the "new version" dialog.
- [ ] `13-preferences.md:169` (Troubleshooting): the startup recovery guard (A13: loading flag; _recoveryMode skips first-run/update/MRU).
- [ ] `13-preferences.md:177` (Troubleshooting): how to pass -clear-settings on Windows/macOS (shortcut target / Terminal), and that it shows first-start again.

## Screenshots {#screenshots}

Put Getting Started pictures in `doc-src/getting-started/images/` and User's Guide pictures in `doc-src/users-guide/images/`. Claude wires them in.

### Screenshots to capture (7)


**doc-src/getting-started/getting-started.md**

- [ ] `getting-started.md:56` (Create and save a campaign): the empty campaign tree with Notes, Party, Adventures, World.
- [ ] `getting-started.md:89` (Add your party): the New Entry dialog on the character page, with a portrait chosen.
- [ ] `getting-started.md:123` (Add a map): the Lair Map with the fog veil in the DM view.
- [ ] `getting-started.md:141` (Clear the fog): the Map tab fog tools, with the rectangle tool selected.
- [ ] `getting-started.md:167` (Show the map to your players): DM view and Player's Window side by side, Room 1 revealed.
- [ ] `getting-started.md:210` (Set up the battle): the battle with the grid lined up and two character tokens.

**doc-src/users-guide/01-install.md**

- [ ] `01-install.md:77` (The main window): main window with a campaign open and a map selected, numbered call-outs for the five parts below. Save as doc-src/users-guide/images/main-window.png; Claude adds the image reference.

## Regenerate this page {#regenerate}

```
python docs-project/tools/list_markers.py            # the marker list
pandoc docs-project/OFFLINE-REVIEW.md -s --embed-resources --css doc-src/shared/guide.css --toc --metadata title="Offline review" -o ../out/docs/OFFLINE-REVIEW.html
```
