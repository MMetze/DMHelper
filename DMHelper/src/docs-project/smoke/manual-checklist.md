# DMHelper manual smoke checklist

Fill-in version of the smoke spec (`docs-project/smoke-spec.md`), adjusted to what DMHelper 3.11.1 actually does
(see `KNOWN-ISSUES.md`: no undo K20, no travel time, no death saves K7, Next has no shortcut). Each case says what to
do and the exact result to expect. Record **Pass / Fail / Blocked / Not run**; Blocked needs a reason (missing
account, missing video fixture, single monitor).

Written 2026-12-05 (WP5a). Steps are from code and the User's Guide drafts, not yet from a run: if a step doesn't
match the app, the checklist (or the guide) is wrong. Note it and carry on.

## Before you start

| | |
|---|---|
| Build / package tested | |
| OS, architecture, monitors | |
| Tester, date | |
| Automated run | `ctest --test-dir ../out/build/windows-debug --output-on-failure` → all `health-resources` checks pass (54 on 2026-12-05). For a package: `DMHelper --smoke-test --test-report report.json`. |

1. **Protect your own data.** Use a separate Windows account, or copy `%APPDATA%\DMHelper` somewhere safe and restore
   it afterwards. Don't use your real campaigns.
2. Copy `testdata/smoke` to a scratch folder, for example `C:\SmokeRun`. All paths below are in that copy.
3. Supply `smoke-video.mp4` (and `smoke-video-silent.mp4`) yourself if you'll run S11/S16 (see `testdata/smoke/README.md`).
4. Sentinels: `SMOKE-NOTES-001`, `PLAYER-SAFE-TEXT-002`, `DM SECRET: the vault code is 7319` (must never reach the
   Player's Window), `SMOKE-LINKED-004`, monster *Smoke Sentinel* AC 17 / HP 22 / HD 4d8+4.

**Stop at once** on data loss, a secret on the Player's Window, or a repeated crash. Keep the scratch folder and logs.

**Publishing needs PLAY mode.** DMHelper starts in **PREP**, where the publish controls are hidden. For every step
that says **Publish**, switch to **PLAY** (bottom-right corner), select the entry (it opens in the staging panel) and
click the staging panel's publish button. S29 tests the modes themselves.

---

## P0: release gate

### S01 Startup, help, packaging
- [ ] Start DMHelper (first start in a clean profile): **Welcome to DMHelper!**, then **License and Data Usage** appear. Untick updates. → main window with the welcome page.
- [ ] Welcome page: **Getting Started Guide**, **User's Guide** open the new guides (v3.11.1 on the title page). **What's New** opens.
- [ ] **Open the Sample Campaign** → *DMHelper Realm* loads without an upgrade prompt: Party with 4 characters (level 1), Lair Map, *Room 19 Battle* and *Sanctum Battle*. Publish *Room 19 Battle*: Room 1 is visible with moonlight and a torch, Room 19 is black, no rats show.
- [ ] **DMHelper › Help**: Discord link, both guide buttons, **Open Logs Directory...**, **Open Backup Directory...** all work.
- [ ] **About** shows 3.11.1.
- [ ] Close the sample **without saving**.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S02 Campaign lifecycle and tree
- [ ] **Open** `C:\SmokeRun\Smoke Realm.xml`. Tree: Notes, Party (Smoke Fighter, Smoke Wizard), Adventures › Smoke Adventure › Secret Notes, World › Linked Lore, Smoke Tone A.
- [ ] Select **Adventures**, **Campaign › Map**, name `Square Map`, file `smoke-map-square.png`, **Add Fow Layer** ticked → **Create Entry**.
- [ ] Select **Adventures**, **Campaign › Map**, name `Blank Map`, no file, **Add Blank Layer** ticked with a colour of your choice, **Add Drawing Layer** ticked, **Add Fow Layer** unticked → **Create Entry**. → an empty map in that colour. **Draw** a path and a straight line → both start where you pressed, not in the top-left corner.
- [ ] Under Square Map add **Combat** `Smoke Battle` (**Select Source...** → Square Map, **Add Grid Layer** ticked, **Add Fow Layer** unticked).
- [ ] Rename *Smoke Adventure* to `Smoke Adventure 2` (<kbd>F2</kbd>). Drag *Linked Lore* under *Adventures*. **Set Icon...** on Notes → `smoke-token.png`.
- [ ] **Save As** `C:\SmokeRun\Smoke Realm 2.xml`, **Close**, reopen from **Recent Campaigns**. → same tree, names, parents, icon; the entry you had selected is selected.
- [ ] Make a change, **Close**, choose **Cancel** → still open. **Close** again, choose **No** → reopen: the change is gone.
- [ ] `Smoke Realm.xml` (the original) is unchanged (date modified).

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S03 Characters and party
- [ ] Open *Smoke Fighter*: 5e sheet. Set Name `Smoke Fighter Prime`, AC `18`, hit points `30` current / `30` max.
- [ ] Untick Smoke Wizard's tree tick box (inactive). Select **Party** → party page shows both cards.
- [ ] Add a third PC `Smoke Rogue` under Party with **Monster-based** = *Giant Rat* → stats copied.
- [ ] Save, close, reopen → values, active state and the third PC are kept; Party has exactly 3 characters.
- [ ] Party page has no **Challenge Thresholds** box; **Update All** is greyed out (no D&D Beyond characters). With D&D Beyond characters, see S25.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S04 Battle and initiative
- [ ] Open *Smoke Battle*. Smoke Fighter Prime and Smoke Rogue are on the map (active PCs only; Smoke Wizard is not).
- [ ] Map tab: **Size** `50` → grid lines match the image's lines; tokens are one square.
- [ ] **Campaign › Import** (bestiary) `smoke-bestiary.xml` (answer **Yes** to conflicts). **Monsters**: Class *Smoke Sentinel*, 2, **OK**.
- [ ] **Roll**: enter PCs 20 and 5; monsters keep their values → **OK**. Order sorted highest first; first combatant highlighted in tracker and on its token.
- [ ] **Next** × 4 → Round goes from 1 to 2 exactly once when the list wraps.
- [ ] Change a monster's initiative to 25, **Sort** → it moves to the top.
- [ ] Save, close, reopen → round, active combatant, initiatives and positions kept.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S05 Damage, conditions, resources
- [ ] Right-click a Smoke Sentinel (HP 22) → **Damage...** `5` → 17. **Heal...** `10` → 27 (5e healing can exceed max: expected).
- [ ] **Damage...** `40` → 0, *unconscious* condition shown, **Next** skips it.
- [ ] **Edit Conditions...** on a PC → tick *Poisoned* → icon shown; remove it → gone.
- [ ] Smoke Sentinel row: *Smoke Burst* 2 → use once → 1; reset → 2. Nothing refills it on Next (K7, expected).
- [ ] **DMHelper › Bestiary** › Smoke Sentinel still HP 22 (battle edits don't change the bestiary).

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S06 Grid, camera, Player's Window
- [ ] Select *Square Map*, **Publish** → Player's Window opens; all black (fog).
- [ ] Map tab **Fog of War**, **Clear** (confirm) → Player's Window shows the map; the four coloured corners and centre cross are visible.
- [ ] **Camera** group: **Camera › Select...**, drag a box around the red corner only → Player's Window shows only that area.
- [ ] Zoom and pan your own view (<kbd>Ctrl</kbd>+wheel, <kbd>Space</kbd>+drag) → Player's Window unchanged.
- [ ] Rotate clockwise → players' picture turns 90°; rotate back.
- [ ] Click in Player's Window, <kbd>F</kbd> → full screen; <kbd>Esc</kbd> → windowed. **Player's Window** button hides/shows it.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S07 Fog and privacy
- [ ] Square Map: **Fill** (Draw/Erase off, confirm) → players see black.
- [ ] Draw/Erase on; rectangle over the top-left quarter → red corner visible to players only.
- [ ] Polygon around the centre cross (click 4 corners, double-click) → cross visible.
- [ ] Circle brush, Size 3, paint a stroke → stroke revealed.
- [ ] Draw/Erase off; rectangle over the red corner → hidden again. (No undo exists, K20: don't test Ctrl+Z.)
- [ ] Add a map marker in a dark area, untick its player-visible box → not on the Player's Window. Select another entry and back, save/reopen → fog exactly as left.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S08 Tokens, layers, switching
- [ ] Smoke Battle: drag a token 3 squares, right-drag to rotate it, **Size** › Large → occupies 2×2.
- [ ] **Mark Invisible** on a monster → half see-through for you, absent for players. **Mark Visible** → back.
- [ ] Layers › **Edit Layers...** › **Add Layer...** › Tokens. Move a monster there (**Change Layer...**). Untick that layer's **Player Visibility** → monster gone from players only.
- [ ] Switch Smoke Battle → Square Map → Smoke Battle three times → no duplicate or lost tokens; positions kept.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S09 Effects
- [ ] Smoke Battle: right-click empty map → **Create Radius Effect**, Size 20, colour red → **OK**. Same for Cone, Cube, Line.
- [ ] Drag the radius over both monsters → they're highlighted. Untick **Active** → not highlighted.
- [ ] **Link Effect...** the radius to a PC; move the PC → effect follows.
- [ ] **Apply Effect...** on the cone with both monsters inside: DC 15, Damage 10, **Half Damage on Save**, **Roll**, **Apply Effect** → failures −10, successes −5.
- [ ] **Publish**: effects visible to players. Untick an effect's **Visible** → gone for players. <kbd>Delete</kbd> removes the selected effect (after confirming).

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S10 Text and publishing
- [ ] *Smoke Adventure 2*: add a heading, a bold word, a bullet list, a web link (**Hyperlink**) and a **Checkbox**.
- [ ] Click the `[[Secret Notes]]` link → *Secret Notes* opens. <kbd>Alt</kbd>+<kbd>Left</kbd> returns.
- [ ] Publish *Smoke Adventure 2* → Player's Window shows `PLAYER-SAFE-TEXT-002`, and **not** `DM SECRET`.
- [ ] *Linked Lore* shows `SMOKE-LINKED-004`. Edit `smoke-linked.md` in Notepad and save → DMHelper updates. Type in DMHelper → the file changes.
- [ ] Save/reopen → formatting kept.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S11 Local media
- [ ] *Smoke Tone A*: **Play** → 440 Hz tone; **Pause**, **Play**, **Stop**; **Volume** down; **Mute**; **Repeat** → loops.
- [ ] (Needs `smoke-video.mp4`) **Media** entry with the video, audio on, looping on → **Publish**: moves and loops on the Player's Window; your view shows a still.
- [ ] Publish Square Map, then the video, then the map → no stale video frame on the map.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S12 Save and export portability
- [ ] Select *Adventures* › **Export**: tick **Campaign File** and **Referenced Files**, name `SmokeExport`, export to empty `C:\SmokeRun\export`.
- [ ] Folder contains `SmokeExport.xml` and `smoke-map-square.png`. It does **not** contain `smoke-linked.md` (Linked Lore moved under Adventures in S02) or extra layer files (K8, expected). Note what is there: ______
- [ ] Move `export` to `C:\SmokeRun\moved`. New campaign `Import Test`; **Import** `moved\SmokeExport.xml`, Asset Directory `C:\SmokeRun\assets` → "Import completed successfully!"; Square Map shows its picture.
- [ ] Repeat three times: select Square Map, **Publish**, **Close** campaign (save), reopen → no errors.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S29 Workspace modes (PREP/PLAY)
Uses `Smoke Realm.xml`, Square Map and the Smoke Battle from S02/S04, and *Smoke Sentinel* from S19's bestiary import
(import `smoke-bestiary.xml` first if S19 hasn't run). Guide: *The workspace: PREP and PLAY*.
- [ ] No campaign open → no PREP/PLAY switch in the bottom-right corner, and only the **DMHelper** tab. Open the campaign → switch shows **PREP**; **Campaign** tab second, selected.
- [ ] PREP: select *Notes* → opens in the main area; no corner **Publish**, <kbd>Ctrl</kbd>+<kbd>P</kbd> does nothing. Ribbon tabs: **DMHelper**, **Campaign**, **Entry** only (no Tools or Legacy). Toolbox: only the **Player's Window** group.
- [ ] PREP: select Square Map → **Map** tab: View, Grid, Add, Table Display. Toolbox, in order: Player's Window (Player's Window | rotate CW, colour, rotate CCW | Overlays, Transitions, Share; all enabled), Measure Distance (Line, Path, colour, width, style), Camera (5 buttons), Fog of War (Fog of War | the rest), Draw (Draw | tool menu, colour, line type, Width, Fill, font), Actions, Party, Display, Combat (small buttons, wrapping to the panel width). **Show Party** shows the default party icon on a map without a party token.
- [ ] Tree: **Collapse** → edge tab only; click the tab → back. Unpin → tree lies over the main area; click in the main area → it closes. Pin again. Same for the toolbox (right).
- [ ] Switch to **PLAY** with Square Map selected → **Map** tab: View, Camera (5 buttons), Fog of War (a line after Fog of War), Actions, Party. Toolbox, in order: Player's Window (still all enabled), Measure Distance, Add, Draw, Grid, Table Display, Display, Combat. The drawing tool button and **Brush** open menus. Back to **PREP** → groups return. With the **Map** tab selected, both switches keep **Map** selected. The title bar shows no `*` after either switch (nothing was edited).
- [ ] Switch to **PLAY** with nothing published → main area blank in the Player's Window background colour; *Notes* moves to the staging panel (orange border).
- [ ] Staging publish button → *Notes* moves to the main area, Player's Window shows `SMOKE-NOTES-001`; staging closes (nothing was published before).
- [ ] Select Square Map → opens in staging. Zoom in on the red corner. Publish from staging → Square Map in the main area **at the same zoom**, Player's Window shows the map; *Notes* is now in staging, same panel width.
- [ ] Select Square Map in the tree → staging minimises. Drag the grip on the edge → staging opens again.
- [ ] Drag the staging edge narrower than a third of the main area → content is clipped, not squashed. **Move staging to the other side** → panel moves.
- [ ] Select the Smoke Battle → staging, initiative list hidden. **Show the initiative list** → shown; rows wider than the list scroll sideways. Hide it again, publish → battle in the main area with the list **still hidden**; publish Square Map back from staging → the battle returns to staging with the list hidden.
- [ ] Double-click *Smoke Sentinel* (or **DMHelper › Bestiary**) → bestiary page in staging, title **Bestiary**. Publish → bestiary page in the main area, Player's Window shows the monster's picture.
- [ ] <kbd>Alt</kbd>+<kbd>Left</kbd> / <kbd>Alt</kbd>+<kbd>Right</kbd> → steps through staging; the published entry is skipped. Switch to **PREP** → main area shows the selected entry; back/forward steps through the main area and skips the monster. Player's Window keeps its picture.
- [ ] Note the panel widths and the staging side, close DMHelper and restart → same layout, starts in **PREP**.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

## P1: extended

### S13 Autosave, backups, Options
- [ ] **Options**: **Autosave open campaign** on. Change Notes text to `AUTOSAVE-1`, wait 70 s, close without saving (No) → reopen: `AUTOSAVE-1` is there.
- [ ] Autosave off, change to `AUTOSAVE-2`, wait 70 s, close with No → reopen: still `AUTOSAVE-1`.
- [ ] **Help › Open Backup Directory...** → `Smoke Realm 2.xml` copy from when you opened it.
- [ ] **Recent Save Files:** 2, restart → recent list keeps 2.
- [ ] **Options › Campaign**: **Health Bars** = DM View only; open the other campaign → its setting unchanged.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S14 World map and markers
- [ ] New map `Wide Map` (`smoke-map-wide.png`). **Party › Show Party**, grid **Size** to taste, drag the token to the green corner.
- [ ] **Edit Layers...** › add a Grid. **Grid** group: **Size** `50`, **Dist.** `10`. **Line** from red to green corner centre (750 px) → about 150, shown on the map next to the line. Save/reopen → **Dist.** still 10.
- [ ] **Add Marker...** at the blue corner: title `Smoke Keep`, Encounter = *Secret Notes*, player-visible on. Another at yellow, player-visible off.
- [ ] <kbd>Ctrl</kbd>+click Smoke Keep → *Secret Notes* opens.
- [ ] Publish → Smoke Keep visible, the other not; descriptions never shown. **Show Markers** off → none.
- [ ] Save/reopen → party position, markers, Scale kept. (No travel-time feature: don't test one.)

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S15 Layer types and drawing
- [ ] Square Map › **Edit Layers...** › add Blank (red, 100×100), Image (`smoke-token.png`), Grid, Cloud Effect, Particle Effect (preset Rain).
- [ ] Reorder: Blank above the map → covers the corner; Up/Down move it. **DM Visibility** off → hidden for you only.
- [ ] **Link Visibilty to previous layer** on the Image row → follows the layer above.
- [ ] **Remove Layer...** → confirm → gone.
- [ ] Smoke Battle without a drawing layer: click **Draw** → **No Drawing Layer** asks; **No** → Draw stays off. Click **Draw** again, **Yes** → a Draw Layer at the top of the Layers dialog, Draw on. **Draw**: line, rectangle (filled), text `SMOKE-DRAW`. Select one, <kbd>Delete</kbd> → gone. Save/reopen → drawings kept.
- [ ] Map **Colorize** › Sepia › OK → tinted; picture file unchanged.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S16 Animated effects
- [ ] Smoke Battle: **Effects** › Fire, Smoke, Sparks (preset Torch), Light (Flicker on). Change one setting each → visible change on the Player's Window.
- [ ] Unpublish → last frame stays (K15); overlays keep running. Republish → animations resume.
- [ ] Save/reopen → settings kept.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S17 Health bars
- [ ] **Options › Campaign › Health Bars**: Off → no bars; DM View only → bars for you only; DM and Player Views → both.
- [ ] A damaged monster's bar is part-full; at 0 HP it's empty; healing refills it.
- [ ] Daggerheart: new campaign *Smoke DH*, adversary in a battle, mark 2 HP → bar shows 2 marked; at max → dead.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S18 Initiative variants, events, groups
- [ ] **Options › Campaign › Initiative** = D&D 2e: Sort → lowest first. Group Initiative for Players and Monsters → Roll dialog asks for two values. Group Initiative for Monsters → one monster value. No Initiative → **Roll**, **Sort**, **Lair Actions** hidden.
- [ ] Back to 5e. **Add Event** `Collapse` at 12 → **Next** reaching it shows "triggers!". **Lair Actions** → event at 20.
- [ ] Select 2 monsters › **Group Selected...** `Pack` → header with Init; **Next** visits each member. Drag a PC onto the header → joins. **Ungroup**.
- [ ] Save/reopen → active event/combatant kept (K6 fixed).

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S19 Bestiary and token editor
- [ ] Bestiary: find *Smoke Sentinel*; **New Monster** `Smoke Copy` based on it → same AC/HP. Change HP to 33.
- [ ] **Edit the current token...**: picture `smoke-token.png`, **Apply Frame**, **Apply Mask** → **OK**, save → new token shown.
- [ ] **Campaign › Export** (bestiary) → only *Smoke Copy* → file. Delete *Smoke Copy*, **Import** (bestiary) the file → it's back with HP 33, once.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S20 Spellbook and casting
- [ ] <kbd>Ctrl</kbd>+<kbd>H</kbd>: **New Spell** `Smoke Ball`: level 3, Effect Shape Radius, Size 20, colour grey. Close the spellbook.
- [ ] Smoke Battle: right-click › **Cast Spell...** › Smoke Ball → grey radius 20 named Smoke Ball.
- [ ] Reopen the spellbook → Smoke Ball saved; editing the effect in the battle didn't change the spell.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S21 Search, reference, DM screen
- [ ] <kbd>Ctrl</kbd>+<kbd>F</kbd> `Smoke` → campaign entries, the bestiary monsters and the spell. Double-click *Secret Notes* → it opens. Note anything else that opens (K13): ______
- [ ] <kbd>Ctrl</kbd>+<kbd>R</kbd> → sections and cards; a card opens its detail.
- [ ] <kbd>Ctrl</kbd>+<kbd>E</kbd> → Weapons tab lists *Longsword* with a cost; the SRD credit is at the bottom of the tab.
- [ ] DM screen per rule set: a new **DnD 5e 2024** campaign → <kbd>Ctrl</kbd>+<kbd>E</kbd> shows a *Mastery* column; a new **Daggerheart** campaign → **Primary Weapons** lists *Broadsword*; a new **DnD 2e** campaign → no **DM Screen** button, and <kbd>Ctrl</kbd>+<kbd>E</kbd> does nothing. With no campaign open, the button is hidden.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S22 Dice, tables, markets
- [ ] <kbd>Ctrl</kbd>+<kbd>D</kbd>: 2 d 6 + 3, # of rolls 10 → every result 5–15. Type `1d20-2` → note result (K12: penalty dropped): ______
- [ ] **Options › Tables Directory** → `C:\SmokeRun\tables`; <kbd>Ctrl</kbd>+<kbd>T</kbd> › Smoke Weather → result is one of `SMOKE-TABLE-A/B/C`.
- [ ] **Market Gen**: pick a location and shop, **Randomize** → list of goods; again → different.
- [ ] Reset **Tables Directory** afterwards by browsing back to the original folder.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S23 Calendar, countdown, overlays
- [ ] <kbd>Ctrl</kbd>+<kbd>K</kbd>: Smoke Realm shows 31 December 1491. **Next Day** → 1 January 1492, 07:00. Set 28 February 1492, **Next Day** → 29 February.
- [ ] **Countdown**: 0 h 0 m 5 s, **Start** → counts to 0 and stops; **Reset** → 5 s.
- [ ] Toolbox **Player's Window › Overlays**: add Counter (10), Timer (600), Fear. Publish a map → overlays on top. Counter +1 → 11. Timer play → counts down. Reorder, hide one.
- [ ] Save/reopen → date, overlays, counter 11 kept; timer not running.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S24 Soundboard
- [ ] **Add Sound** `smoke-tone-b.wav`. <kbd>Ctrl</kbd>+<kbd>G</kbd> › **New Group** `Smoke` › drag both tones in.
- [ ] Play each from the group; group volume and mute affect both; track volume only its own.
- [ ] Remove the group → tracks still in the campaign. Save/reopen → soundboard as left.
- [ ] The playing-tracks panel in the main window lists what's playing.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

## P2: conditional

### S25 Imports (needs accounts)
- [ ] D&D Beyond: public 5e character link › **Import PC** → sheet filled; **D&D Beyond Sync** updates it. Bad link → error, nothing changed.
- [ ] Import a second public character into the same party. Party page › **Update All** → both update in turn (one progress message each; a portrait question per character). **Cancel** during the first → it's skipped, the second still updates. Start again and select another entry mid-update → the rest stops, no error box.
- [ ] Hero Forge (tester key): **Load Hero Forge icon** → pick model and view → picture saved and set.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S26 Online audio (needs accounts)
- [ ] YouTube track → plays; stop works; volume works.
- [ ] Syrinscape (Windows app) link → **Play** starts it in the app.
- [ ] Syrinscape Online play link → plays/stops in the online player.
- [ ] Network off → errors are reported, DMHelper keeps working.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S27 Platforms and displays
- [ ] Repeat S01, S06–S08, S11, S12, S17 on each released package (Windows x64, Windows ARM64, macOS Apple Silicon/Intel).
- [ ] Two monitors with different scaling: Player's Window full screen on the second → no clipping; drag between monitors.
- [ ] **Table Display › Configure** › **Auto-Fit** on the table screen (or Blocked: no physical size reported); **Lock Grid** → camera can't zoom.
- [ ] Offline (network off): open Smoke Realm and run a battle → no errors.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

### S28 Recovery and support
- [ ] (Disposable data folder only) Edit `DMHelperBestiary.xml` in the data folder (add a monster), keep one table unchanged. **Options › Reset File Locations** → the message says changed files go to `backup`. → `backup` has `DMHelperBestiary_reset_<date>.xml` with your monster; the unchanged table has no backup copy; a file you added to `tables` is still there.
- [ ] Rename `smoke-map-square.png`, open Smoke Realm 2 → missing-file prompt; pick `smoke-map-wide.png` → map shows; save → remembered.
- [ ] Open a copy of Smoke Realm with a deliberately broken line (delete a `>`) → error with a line number; nothing else changed.
- [ ] **Help › Open Logs Directory...** → today's log mentions the failure.
- [ ] (Disposable profile only) Kill DMHelper during start-up (Task Manager), restart → no auto-open/update check on that start.
- [ ] **DMHelper › Updates** with network on → a result; with network off → a failure message, no crash.

Result: ☐ Pass ☐ Fail ☐ Blocked ☐ Not run · Notes:

---

## Summary

| Case | Result | Defect / note | | Case | Result | Defect / note |
|---|---|---|---|---|---|---|
| S01 | | | | S15 | | |
| S02 | | | | S16 | | |
| S03 | | | | S17 | | |
| S04 | | | | S18 | | |
| S05 | | | | S19 | | |
| S06 | | | | S20 | | |
| S07 | | | | S21 | | |
| S08 | | | | S22 | | |
| S09 | | | | S23 | | |
| S10 | | | | S24 | | |
| S11 | | | | S25 | | |
| S12 | | | | S26 | | |
| S13 | | | | S27 | | |
| S14 | | | | S28 | | |
| S29 | | | | | | |

Release rule (from the smoke spec): every P0 case passes on the release packages; no Fail in privacy (S06, S07, S10),
save/export (S02, S12) or health (S05). P2 Blocked needs a reason.
