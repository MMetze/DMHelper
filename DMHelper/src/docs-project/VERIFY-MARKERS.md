# Open review markers in the guides

Generated 2027-01-01 with `python docs-project/tools/list_markers.py` (from `DMHelper/src`). Regenerate the list
rather than editing it by hand. Each marker is an HTML comment in `doc-src/`: a statement that hasn't been seen in the
running app yet. To resolve one, check it in the app, fix the text if needed, and delete the comment.

**Every item below needs you.** I've checked everything I could in my own DMHelper instance. What's left needs real
mouse and keyboard input (my posted clicks can't do drags, held keys or real focus reliably), a second screen, macOS,
an account or device, the installer, or a decision. Tags: **[user]** you on Windows, **[macOS]** a Mac, **[WP6]** the
release pages, **[K13]** a known issue.

Counts: 71 VERIFY, 0 SCREENSHOT (one added with the Shadowdark and Deathbringer rulesets) (the first pass today started at 102 VERIFY and 8 SCREENSHOT).

## First: things only you can do

1. **Re-save three `.ui` files in Qt Creator** (I opened them there earlier today): `partyframe.ui`,
   `layerseditdialog.ui`, `overlayseditdialog.ui`.
2. **Debug recent-campaigns list:** my tutorial campaign in the session scratchpad is now first in the debug build's
   **Recent Campaigns**. It pushed `C:/Program Files/DMHelper/doc/DMHelper Realm.xml` off the list. Remove it or
   reopen yours.
3. **Walk through the Getting Started tutorial once** on the real app. I followed it step by step and fixed what
   was wrong (below), but one run with a real mouse is the best final check.

## 2027-01-01, second pass: what changed

**Tutorial walkthrough** (my instance, a copy of the sample images, every step followed):

- Checked in the app: the portrait opens **Select Character Token**. The fog rectangle applies on release; with
  **Draw/Erase** off it adds fog, and **Undo** removes it. The default brush is huge on this map, so the 3–5 tip is
  right. Publishing opens the Player's Window, which follows live, and keeps a still after unpublishing. The battle
  shares the map's fog. Grid **Size** 14 lines up. Rats appear in the middle of the view. **Damage** opens **Damage
  Combatant(s)**. **Mark Known** applies to every selected rat. Reopening restores the turn and the order.
- Text fixed: make sure **Rule Template** is DnD 5e 2014 (it remembers the last one used); select **Blank
  Character** (Monster-based was the default); put away the grid sizer on the new map; pick **Giant Rat**, not
  *(Diseased)*; the hidden rats' numbers carry on from the first two (after the K30 fix); **Roll** is above the list
  on the *right*, and **Top** starts the round; the **Damage Combatant(s)** box, and 5 damage can kill a rat; reveal
  Room 19 before publishing the battle (the players saw only black); **Recent Campaigns** shows full paths.
- Five screenshots added to the tutorial. The guide got `main-window.png` (numbered call-outs) and
  `workspace-play-map-tab.png`.

**Bugs found and fixed (build passes, CTest passes, checked in the app):**

- **K31 (High): DMHelper froze** (GUI thread at 100%) while I worked on a zoomed battle. From a minidump's stack: each
  viewport resize refitted the map, and the fit itself showed or hid a scroll bar, which resized the viewport again,
  forever. Now only a resize of the view itself refits. Moving a map between staging and the main area still refits.
- **K28: the corner Layers and Publish buttons covered Next and Top** on the open initiative list. They now move to
  the left of the list while it's open.
- **K27: the Rule Template list came in a different order every run.** It's now in file order (DnD 5e 2014, 5e
  2024, 3.5e, 2e, Daggerheart).

- **K26: in PLAY, a map and a battle built on it couldn't both show the map image and fog in your view.** Fixed
  with your option (a): the battle's reference layers draw their own copy of the map's image and fog. Checked both
  ways round, plus live fog clearing and undo in both panes. Draw, video and other layer types on a map still share
  one item between the panes (details in `KNOWN-ISSUES.md`).
- **K29: the Map tab stayed after Close.** Close now removes it.
- **K30: each Add Monsters batch numbered from #1.** A new batch now carries on from the highest number already in
  the battle (*Aboleth*, then *Aboleth#2*, *Aboleth#3*). The guides no longer tell you to rename a second batch.

**Guide fixes from the app:** the battle map is on the left and the tracker on the right. **Sort** and **Clear** are
in the toolbox, not above the list. The arrow at the left of the turn controls hides the tracker. The right-click
menus differ for characters and monsters (**Rename...** is monsters only; the token menu says **Link Combatant...**
and has **Duplicate...**). Zoom buttons are now described by icon, and middle-button drag pans (from code). A
character's HP and conditions in a battle are the character's own (from code, marked for you to confirm).

## First pass (earlier today)

Checked in the app or against the `.ui` files: side-panel closing, the Layers dialog (text and tooltips fixed),
**Select Source...**, autosave of an unsaved campaign, **Add Monsters** names and placement, **Roll**, condition
menus, Colorize, translator, tables, dice, market, countdown, Player's Window options, spellbook labels and Map
Manager tags. Fixed in `.ui` files: the dead **Challenge Thresholds** box (K21) and the reversed Up/Down tooltips in the
Layers and Overlays dialogs.

### Check in the app (71)


**doc-src/getting-started/getting-started.md**

- [ ] `getting-started.md:31` (Welcome): [macOS] the guides and sample campaign are read from Contents/Resources (welcomeframe.cpp:117-120), so doc/Images presumably lands in Contents/Resources/Images. No macOS staging script is in the repo to confirm.
- [ ] `getting-started.md:63` (Create and save a campaign): [user] Ctrl+S saves while the DMHelper tab is showing. btnPreferences still carries Ctrl+S as a shortcut (ribbontabfile.ui:576), which may make the key ambiguous. If it doesn't save, drop the Ctrl+S mention here.
- [ ] `getting-started.md:128` (Add a map): [user] Ctrl+wheel zoom (mapframescene.cpp:173) and Space-drag panning (mapframe.cpp:1091) on a map.

**doc-src/ruleset/ruleset.md**

- [ ] `ruleset.md:166` (Make your own ruleset file): [user] a user ruleset whose files are all in the user's folder loads (RuleFactory::readRuleset stores _rulesetDir per template; R07 says unresolved names fall back to DnD 5e 2014). Behaviour with a duplicate ruleset name is untested.
- [ ] `ruleset.md:513` (dmhCondition): [user] dmhCondition syntax (R20: AND-joined comparisons); no shipped sheet uses it yet.

**doc-src/users-guide/00-front-matter.md**

- [ ] `00-front-matter.md:38` (About this guide): [user] Cmd vs Ctrl on macOS for the QShortcuts (Qt maps Ctrl to Cmd on macOS by default).

**doc-src/users-guide/01-install.md**

- [ ] `01-install.md:31` (Install DMHelper): [WP6] the current download packages and minimum OS versions on the download pages; the ARM64 Windows installer is published; macOS install steps (dmg?).
- [ ] `01-install.md:75` (The sample campaign): [user] what happens on Save to C:\Program Files\DMHelper\doc (likely a silent failure: doSaveCampaign returns false when the file can't be opened for writing, with only a log message).

**doc-src/users-guide/01a-workspace.md**

- [ ] `01a-workspace.md:120` (The staging panel): [user] a link followed from a text entry in PLAY opens in staging (FrameHost::linkActivated → tree selection).

**doc-src/users-guide/02-campaigns.md**

- [ ] `02-campaigns.md:56` (Save, open and close): [user] Ctrl+S saves while the DMHelper tab is showing (btnPreferences also has Ctrl+S in ribbontabfile.ui).
- [ ] `02-campaigns.md:70` (Recent campaigns): [user] auto-open happens only when the MRU list has exactly one entry (mainwindow.cpp:1438). Intended?
- [ ] `02-campaigns.md:220` (Export): [user] with Campaign File unticked, nothing is exported (exportworker.cpp:80-84). The two tooltips still mention DMClient; see the review notes.
- [ ] `02-campaigns.md:259` (Import): [user] re-importing into the same campaign updates the existing entries (ObjectImportWorker::importObject merges by ID via copyValues). The 2020 guide said this failed and needed a _baseID edit; that's no longer the case in code.
- [ ] `02-campaigns.md:275` (Where campaign files keep their pictures and sounds): [user] the missing-file prompt's buttons and wording (DMHFileReader::queryMissingFile), and that a replacement is remembered on the next save.

**doc-src/users-guide/03-characters.md**

- [ ] `03-characters.md:48` (Rule sets and character sheets): [user] a Shadowdark player checks a few converted monsters for balance.
- [ ] `03-characters.md:80` (The party page): [user] party picture undo read from code (PartyFrame::mouseReleaseEvent → UndoObjectValue on the party's own history); not yet tried in the app.
- [ ] `03-characters.md:90` (The party page): [user] Update All with two D&D Beyond characters (needs public characters; smoke S25). Cancel skips only the current character (the queue continues), selecting another entry stops the queue (PartyFrame::partyChanged -> CharacterImporter::cancelUpdate).
- [ ] `03-characters.md:125` (Character sheets): [user] +/- and Up/Down nudge (intfieldkeyhandler.cpp:46), resource track right-click Edit (R24), list Add/Remove menus (R22), on a 5e and a Daggerheart sheet.
- [ ] `03-characters.md:141` (Undoing character changes): [user] Speed field edit undo/redo checked 2026-12-31. List add/remove undo and the Ctrl+Z in a text field read from code (TemplateFrame, TemplateResourceLayout writes counters directly).
- [ ] `03-characters.md:183` (The token editor): [user] the Token Editor's zoom controls and OK flow (tokeneditdialog.cpp; R59-R61).
- [ ] `03-characters.md:204` (Import from D&D Beyond): [user] D&D Beyond import still works against the live service (Conditional; smoke S25), and the exact dialog buttons.
- [ ] `03-characters.md:217` (Hero Forge pictures): [user] Hero Forge flow and labels (characterimportheroforgedialog.cpp:118) - needs a Hero Forge account.

**doc-src/users-guide/04-text.md**

- [ ] `04-text.md:79` (Link entries together): [user] [[Name]] links (encountertextedit.cpp:588) jump on click in the editor; link targets are found anywhere in the tree, by exact name.
- [ ] `04-text.md:107` (Linked entries: text in your own files): [user] linked entry auto-reload and write-back (encountertextlinked.cpp:92-263), and the Code toggle for HTML/MD.
- [ ] `04-text.md:150` (Show text to your players): [user] publishing text, Text Width and the crawl controls on the Player's Window; Layers on a text entry.

**doc-src/users-guide/05-maps.md**

- [ ] `05-maps.md:48` (Add a map): [user] the DM view of a video map shows a still, the Player's Window plays it (M42/M65).
- [ ] `05-maps.md:160` (Measure distances): [user] an old battle with Scale > 0 and a grid shows the converted Dist. (scale x grid size / 1000, rounded).
- [ ] `05-maps.md:187` (Show the party): [user] party undo read from code (BattleFrame party setters → UndoLayerSettings; the token drag is part of the move gesture, UndoBattleMove) and checked by the smoke test (settings_undo, picture and Show Party); not yet tried in the app.
- [ ] `05-maps.md:233` (Markers): [user] marker descriptions don't appear on the Player's Window (M19: description toggle is DM-only).

**doc-src/users-guide/06-layers.md**

- [ ] `06-layers.md:84` (The Layers dialog): [user] layer add/remove/move, opacity, settings and fog settings undo read from code and checked by the smoke test (layer_undo); video sound/loop and text entry layers read from code (settings_undo checks the sound/loop values); not yet tried in the app.
- [ ] `06-layers.md:200` (Drawing): [user] draw / erase undo and redo checked 2026-12-31; Delete key and drag-move undo read from code.

**doc-src/users-guide/07-encounters.md**

- [ ] `07-encounters.md:64` (Line up the grid): [user] grid Size arrows (two clicks = one step) and Undo checked 2026-12-31 in the app; the other grid controls read from code (BattleFrame grid setters → UndoLayerSettings, merge by step name) and checked by the smoke test (settings_undo).
- [ ] `07-encounters.md:112` (Add monsters): [user] drop dialog choices Layer / Token / Monster / Cancel (battledialoggraphicsscene.cpp:1646).
- [ ] `07-encounters.md:196` (The right-click menu): [user] linked items move together (B14).
- [ ] `07-encounters.md:225` (Undoing combat changes): [user] checked 2026-12-31 in the app: Visible mark undo/redo, Next Turn undo, removing Lair Actions and undo, Show Living undo/redo (Show Dead/Effects/Movement use the same code). Roll, Top, Damage/Heal and conditions read from code; the state snapshot, merging, event removal and links are checked by the smoke test (combat_undo_state).
- [ ] `07-encounters.md:268` (Initiative rules): [user] group strategies' Roll dialog (B18: group shows PC/monster totals) and the 2e "roll each round" wording - does DMHelper prompt for it, or is it manual?
- [ ] `07-encounters.md:315` (Hidden and unknown combatants): [user] the matrix against the app, especially "Visible unticked + Known ticked" in the player initiative bar (B47: unknown placeholder, name suppressed).
- [ ] `07-encounters.md:379` (What's saved): [user] read from code (BattleDialogModelCharacter::setHitPoints and addConditionId write to the character). Check: give a character with more than 1 max HP some damage in a battle, then open the sheet.

**doc-src/users-guide/08-effects.md**

- [ ] `08-effects.md:58` (Move, rotate and edit effects): [user] effect settings undo read from code and checked by the smoke test (layer_undo); not yet tried in the app.
- [ ] `08-effects.md:61` (Move, rotate and edit effects): [user] linked effects follow the combatant when it moves (B14).
- [ ] `08-effects.md:111` (Resolve an area effect): [user] the Apply Effects dialog flow (dicerolldialogcombatants.cpp:189), the per-row advantage/disadvantage controls and their labels, and whether the dialog stays open after Apply Effect.

**doc-src/users-guide/09-player-screen.md**

- [ ] `09-player-screen.md:70` (Publish): [user] Ctrl+P acts on the central pane's entry in PLAY (publish controls belong to the central host).
- [ ] `09-player-screen.md:92` (Transitions): [user] transitions undo read from code (MainWindow::showPublishTransitions pushes on the campaign stack and gives the tree the focus); not yet tried in the app.
- [ ] `09-player-screen.md:97` (Transitions): [user] which entry types publish (text, media, party, map, battle; character?) and that the spellbook also publishes (the bestiary's Ctrl+P is in bestiarytemplatedialog.cpp:43).
- [ ] `09-player-screen.md:107` (Stop publishing): [user] overlays stay live over the still after unpublishing (the still itself checked 2027-01-01).
- [ ] `09-player-screen.md:129` (What players see, and what they don't): [user] the Visible/Known rows against the running app (battle chapter). Measuring lines checked 2026-12-30: published, distance in the initiative font.
- [ ] `09-player-screen.md:149` (The player camera): [user] Esc leaves camera select/edit mode.
- [ ] `09-player-screen.md:180` (Real-size grids for table screens): [user] Lock Grid applies to battles only; Auto-Fit depends on the monitor's reported physical size.

**doc-src/users-guide/09a-share-on-network.md**

- [ ] `09a-share-on-network.md:78` (Viewers): [user] the panel's viewer list, colours and Remove with two or more devices; the QR code opens the address on a phone camera (iPhone and Android).
- [ ] `09a-share-on-network.md:101` (The first time: allow the firewall): [user] exact wording of the Windows and macOS prompts (two prompts now: DMHelper and mediamtx); that Linux (Ubuntu with ufw on/off) needs no more than the ports.
- [ ] `09a-share-on-network.md:116` (Watching: what players do): [user] whether any browser needs a tap to start (video only, so muted autoplay should be allowed).
- [ ] `09a-share-on-network.md:139` (Pinging a spot): [user] a ping from a phone shows at the right spot on the TV, the DM view and the other viewers' pages, with pillarboxed and letterboxed windows and a rotated Player's Window; Allow viewer pings off and on; pinch zoom, one-finger pan and a ping while zoomed on Android. Verified by the user 2026-12-23 on iPhone: pings arrive, pinch zoom, pan and taps work.
- [ ] `09a-share-on-network.md:175` (Players joining): [user] join from a phone; a second phone can't take the same character; close and reopen the page (rejoins); restart DMHelper and reopen (rejoins, character suggested); Forget; Leave; pings with names on the TV and the DM view; the Join form on iPhone (keyboard, picker) and Android.

**doc-src/users-guide/10-audio.md**

- [ ] `10-audio.md:43` (YouTube): [user] YouTube playback currently works on Windows and macOS (audiotrackyoutube.cpp:335 notes a known issue).
- [ ] `10-audio.md:81` (Play a track): [user] track Repeat/Mute/Volume undo read from code (AudioTrackEdit::pushTrackValue, UndoObjectValue merging); not yet tried in the app.
- [ ] `10-audio.md:86` (Play a track): [user] the playing-tracks panel (PopupsPreviewFrame in mainwindow.ui) - where it appears and its controls.
- [ ] `10-audio.md:101` (What each kind of track can do): [user] YouTube pause (no AudioTrackYoutube::pause override found) and repeat (flag stored; replay on end?); YouTube progress display.
- [ ] `10-audio.md:116` (The soundboard): [user] soundboard group and track controls (soundboardgroupframe.cpp, soundboardtrackframe.cpp); whether group volume scales track volume.

**doc-src/users-guide/11-reference.md**

- [ ] `11-reference.md:53` (Add, change and remove monsters): [user] how actions are edited on the current monster templates (MonsterActionEditDialog vs list widgets in the template; R22).
- [ ] `11-reference.md:73` (Monster pictures and tokens): [user] online token search flow and its dependence on a web search service (BestiaryFindTokenDialog).
- [ ] `11-reference.md:88` (Share monsters): [user] exported bestiary file includes token paths but not images.
- [ ] `11-reference.md:132` (Search): [K13] double-clicking a campaign result also opens the bestiary on a monster of the same name, if there is one. Describe what the user sees once checked.
- [ ] `11-reference.md:169` (Random markets): [user] how results are shown (the market dialog can't be opened in this version; location and shop names checked against the shipped shops.xml).

**doc-src/users-guide/12-time.md**

- [ ] `12-time.md:29` (The calendar and clock): [user] month selector control and the clock-hand drag (timeanddateframe.cpp:92-114).
- [ ] `12-time.md:68` (Add and arrange overlays): [user] where overlays sit on the Player's Window (corner/edge), and whether Remove asks to confirm (M60 says no).
- [ ] `12-time.md:88` (Fear (Daggerheart)): [user] the side panel (PopupsPreviewFrame) shows overlay controls as well as playing audio, and how Fear is changed there (FearFrame, R129).

**doc-src/users-guide/13-preferences.md**

- [ ] `13-preferences.md:70` (Campaign): [user] which Campaign-tab settings apply immediately vs when the dialog closes (A08: applied in a batch).
- [ ] `13-preferences.md:81` (Your data folder and updates): [WP6] the macOS folder on a real Mac (data-files.md marks it unverified).
- [ ] `13-preferences.md:131` (Updates and privacy): [user] update check frequency (A15: weekly for releases) and the wording of the "new version" dialog.
- [ ] `13-preferences.md:177` (Troubleshooting): [user] the startup recovery guard (A13: loading flag; _recoveryMode skips first-run/update/MRU).
- [ ] `13-preferences.md:185` (Troubleshooting): [user] how to pass -clear-settings on Windows/macOS (shortcut target / Terminal), and that it shows first-start again.

### Screenshots to capture (0)


