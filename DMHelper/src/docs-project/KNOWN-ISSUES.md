# Known issues that constrain the documentation

Originally from the Copilot source audit (2026-10-11). **Re-verified statically by Claude on 2026-11-30 (WP0.2)**
against the current tree. "Confirmed" means the code was re-read and the defect is real. It does **not** mean it was reproduced
at runtime. Repro steps are given for the user to run.

Until an issue is resolved, the guide must either avoid the behaviour or state the limitation, and smoke cases
must not "pass" by accepting it. Product fixes are separate, user-approved tasks (decision **D3**).

Status: `open` · `confirmed` · `dismissed` · `fixed (<task>)`.

## Summary

| ID | Sev | Area | Status | One line |
|---|---|---|---|---|
| K1 | **High** | Combat stats | **fixed (WP-F1)**, user-verified in app 2026-11-30 | Live statistics are never saved and are lost on battle switch |
| K2 | — | Combat ribbon | **dismissed** | Ribbon actions are *not* disconnected (audit misread the `disconnect` overload) |
| K17 | Med | Combat ribbon | **fixed (WP-F1)**, user-verified in app 2026-11-30 | Show Living/Dead/Effects/Movement toggles leak into previously visited battles |
| K3 | Med | 2e initiative | **fixed (WP-F1)**, CTest-covered | Model sort is always higher-first, so 2e order is wrong |
| K4 | Med | Combat stats | **fixed (WP-F1)**, user-verified in app 2026-11-30 | Damage logged with conflicting signs; totals cancel or invert (the "/0 per-round" part was wrong: rounds starts at 1) |
| K5 | Med | Resources | **fixed (WP-F1)**, CTest-covered | Fresh resource shows max but can't be decremented until Reset |
| K6 | Med | Events | **fixed (WP-F1)**, CTest-covered | Active initiative event is not restored on reopen |
| K7 | Info | Resources/5e | confirmed | No auto-recharge, no death-save UI |
| K8 | Med | Export | confirmed, wider | Linked text, extra layer files and battle map layers aren't exported |
| K9 | Info | Audio | doc task | Per-adapter capability differences need a table |
| K10 | Med | Spellbook | confirmed | Spellbook import/export are empty stubs |
| K11 | Med | 3.5e ruleset | **fixed (WP-F2)**, CTest-covered | Malformed 3.5e character template; bestiary in an incompatible format |
| K12 | Low | Dice | confirmed | Roll Dice text mode silently drops negative modifiers |
| K13 | Low | Search | confirmed | Double-clicking a campaign result also fires a bestiary lookup |
| K14 | Low | Conditions | confirmed | No in-app editor for condition definitions (XML only) |
| K15 | Info | Player window | reframed | Unpublishing leaves a still of the last frame (not a "freeze" control) |
| K16 | Info | Player window | confirmed | No in-app screenshot save |
| K18 | Low | 2e / Daggerheart data | confirmed (found in WP-F2) | Some bestiary values in integer/dice fields aren't numbers, so they load as 0 |
| K19 | Low | New battle | confirmed (found in WP2, from code) | The Combat page's **Grid Size** is ignored when the battle uses an existing map |
| K20 | Info | Undo | fixed 2026-12-31 (all plan phases: text entries, campaign tree, battle/map objects, fog, drawings, combat state, character sheets, layers, effect, grid and party settings, party picture, sound tracks, transitions) | Undo/Redo (under the tree, Ctrl+Z/Ctrl+Y) cover all of these; not undoable by design: ruleset change, calendar/countdown, soundboard, things outside the campaign |
| K21 | Low | Party page | **fixed 2026-12-05** (code; box removed from `partyframe.ui` 2027-01-01) | **Challenge Thresholds** always showed 0, and **Update All** did nothing |
| K22 | **Med** | Options | **fixed 2026-12-05**, CTest-covered | **Reset File Locations** said "None of your current files will be deleted" but overwrote user data without a backup |
| K23 | Low | Ruleset registry | **fixed 2026-12-05**, CTest-covered | `combatantDone` in `ruleset.xml` was ignored: the reader looked for `combatantdone` |
| K25 | **Med** | Battle view | **fixed 2026-12-05** (build-checked; user re-test pending) | Opening a battle before its map image loaded set an infinite zoom: Qt assertion in Debug builds, a garbage map rect in Release |
| K24 | **Med** | Linux packaging | **fixed 2026-12-05** (build scripts; Linux CI build passed; runtime test on Linux pending) | Linux shipped libvlc core build 38629 with plugins from snap build 36688; libvlc rejects plugins built for another core |
| K26 | Med | PLAY panes | **fixed 2027-01-01** (option a, DM-side mirrors for image and fog layers; build-checked, seen in the app) | A map and a battle built on it, shown in the two PLAY panes at once: one pane loses the map image and fog (your view only) |
| K27 | Low | New Campaign | **fixed 2027-01-01** (build-checked, seen in the app) | **Rule Template** list order changed from run to run |
| K28 | Low | Battle view | **fixed 2027-01-01** (build-checked, seen in the app) | The corner **Layers**/**Publish** buttons covered the open initiative list's **Next** and **Top** |
| K29 | Low | Ribbon | **fixed 2027-01-01** (build-checked, seen in the app) | The **Map** ribbon tab stays visible after **Close** |
| K30 | Low | Add Monsters | **fixed 2027-01-01** (build-checked, seen in the app) | Each batch numbers from #1, so two batches of one monster give repeated names (*Giant Rat#1* twice) |
| K31 | **High** | Battle view | **fixed 2027-01-01** (build-checked; refits seen in the app; the hang itself not reproduced on demand) | DMHelper froze (GUI thread at 100%) when a fit put a map right at the edge of needing a scroll bar |

## Combat

### WP-F1 fixes (2026-11-30): what changed
Built clean (windows-debug, ARM64) after each fix. CTest `health-resources` passes 30/30, including 4 new
`combat_*` checks in `SmokeTestRunner::checkCombatModel`. A mutation check confirmed that those 4 checks fail
against the old K3/K5/K6 behaviour.

| ID | Change | Files |
|---|---|---|
| K5 | `getResourceCount` returns the definition's max when no per-instance counter exists yet, matching the display | `battledialogmodelmonsterbase.cpp` |
| K17 | Filter connections are stored in `_battleModelFilterConnections` and disconnected on every model change. The no-op `disconnect(_ribbonTabBattle)` was removed | `mainwindow.h/.cpp` |
| K6 | `activeId` restore falls back to the initiative-event list | `battledialogmodel.cpp` |
| K3 | New virtual `RuleInitiative::initiativeValueGoesFirst` (default higher-first; 2e lower-first), used by the model sort. `BattleFrame::newRound()` re-sorts when the ruleset re-rolled initiative (2e rolls each round), and `next()` then starts the round with whoever is now first | `ruleinitiative.h/.cpp`, `ruleinitiative2e.h/.cpp`, `battledialogmodel.cpp`, `battleframe.h/.cpp` |
| K4 | One producer: `registerCombatantDamage` ignores the caller's number and logs the **actually applied** change, measured from HP against a per-combatant last-seen value (`_loggedHitPoints`), so duplicate reports log once. Only damage is logged; heals are no longer counted as negative "dealt". The stored sign is negative, which is the convention `BattleDialogLogView` and older saves use | `battleframe.h/.cpp` |
| K1 | The frame uses the model-owned logger (`BattleDialogModel::getLogger()` non-const) and no longer creates or deletes one. The logger emits `eventLogged`, which the model forwards as `dirty()` | `battledialoglogger.h/.cpp`, `battledialogmodel.h/.cpp`, `battleframe.cpp` |

**User runtime checks: all passed (user, in app, 2026-11-30).** K1, K4 and K17 are frame/UI behaviour and not covered by
the headless tests. The checks were:
1. **K1:** statistics and round count survive leaving and returning to a battle, and save/reopen.
2. **K4:** damage via the context menu, the template sheet, and the effect save-roller each count once, and as a positive
   "taken". Healing doesn't reduce anyone's "dealt".
3. **K17:** the battle A/B Show Dead test no longer leaks.
4. **K3 (2e campaign):** at the round wrap after the re-roll dialog, the lowest total acts first.

**Pre-existing, left alone (out of scope):** the existing token path in `BattleDialogModel::inputXML` calls
`setActiveCombatant`, which emits `dirty()` during load, against the CLAUDE.md rule. The new event branch follows the same path
for consistency. A separate small fix could set `_activeCombatant` directly during load.

**K1 — High — Live combat statistics are not the saved statistics.** *confirmed*
- `BattleFrame::setModel` creates its own `new BattleDialogLogger(this)` (`battleframe.cpp:4485`). `newRound` and
  `registerCombatantDamage` write to it (`:5219`, `:3997`), and `clearBattleFrame` deletes it (`:5518`).
- `BattleDialogModel::_logger` is loaded and saved (`battledialogmodel.cpp:73`, `:1094`), but `getLogger()` is
  const and nothing writes to it during play.
- Result: statistics and the round counter reset whenever you leave the battle, a saved file never records them, and
  statistics saved by older versions are never displayed.
- **Repro:** start a battle, press Next through 2 rounds, damage a monster, and open Statistics (populated). Click another
  tree item, return, and open Statistics (empty; rounds 0). Save and reopen: still empty.
- **Doc while open:** describe Statistics as "current session only, resets when you leave the battle", or omit it.

**K2 — dismissed.** `MainWindow::battleModelChanged` (`mainwindow.cpp:3059`) calls the unqualified
`disconnect(_ribbonTabBattle)`. Inside a QObject member function this resolves to
`QObject::disconnect(const QObject* receiver, const char* method = nullptr) const`, which removes connections
*from MainWindow to* the ribbon. The ribbon→frame action connections made at `mainwindow.cpp:564–580` survive.
**Quick runtime check for the user:** visit battle A, then another item, then battle A again, and press Add Monster; it should work.

**K17 — Med — Filter toggles leak across battles.** *confirmed (new, found during K2 review)*
- Each time a battle model is shown, `mainwindow.cpp:3067–3070` connects the ribbon's
  showLiving/showDead/showEffects/showMovement signals to that model. These connections are never removed (see K2).
- After visiting battles A and B, toggling Show Dead in B also calls `A->setShowDead()`, which emits `dirty()` on A.
  Revisiting a battle adds duplicate connections, which is harmless but leaky.
- **Repro:** in battle A turn Show Dead off; open battle B and turn Show Dead on; return to A, and Show Dead is on.
- **Doc while open:** nothing user-facing needed beyond "filters are per battle". Fix recommended.

**K3 — Med — 2e initiative sorted the wrong way.** *confirmed*
- `BattleDialogModel::sortCombatants` (`battledialogmodel.cpp:995–996`) returns `ia > ib` whenever effective
  initiatives differ. `RuleInitiative2e::CompareCombatants` (lower first, `ruleinitiative2e.cpp:131`) is only
  consulted for ties and same-group pairs.
- **Doc while open:** don't document 2e ordering. S05/S18 must fail on it.

**K4 — Med — Damage accounting conflicts.** *confirmed*
- Statistics compute `taken -= damage` and `dealt -= damage` (`battledialoglogview.cpp:50–53`), so the expected
  convention is negative for damage.
- Context-menu damage/heal → `applyCombatantHPChange(-dmg)` → logs a negative value (correct)
  (`battleframe.cpp:3038, 3877`).
- Template-frame HP edit → `CombatantTemplateFrame::updateData` logs `previous − current`, which is positive for
  damage (`combatanttemplateframe.cpp:156–158`). This shows as negative.
- Effect save-roller → `BattleCombatantWidget::applyDamage` logs `+damage` (`battlecombatantwidget.cpp:85`). This
  shows as negative.
- When an open template frame also observes a context-menu change, both producers fire and the entries cancel.
- Per-round damage divides by `rounds` with no zero guard (`battledialoglogview.cpp:62`).
- All damage is attributed to the *active* combatant (by design, per the 2020 guide).
- **Doc while open:** same as K1. Don't document statistics numbers.

**K5 — Med — Fresh resource counter can't be spent.** *confirmed*
- The display falls back to the definition max when no counter exists (`combatanttemplateadapter.cpp:241`).
- Decrement reads `getResourceCount()`, which defaults to `0` (`battledialogmodelmonsterbase.cpp:250`), so
  `current > 0` fails (`combatanttemplateframe.cpp:537`).
- **Repro:** add a monster whose template defines a per-round resource (e.g. legendary-style). Its counter shows max,
  and pressing − does nothing. Press Reset, then − works.
- **Doc while open:** "Press Reset once before first use", or fix first (a one-line fix in `getResourceCount`'s default).

**K6 — Med — Active initiative event not restored.** *confirmed*
- `activeId` is written for any active combatant (`battledialogmodel.cpp:1092`), but on load it is searched for only
  among token-layer combatants (`:191–204`). Initiative events live in `_initiativeEvents` (`:93–103`).
- **Repro:** add an event, Next until it is active, save, reopen. A different combatant is active.

**K7 — Info — No automatic recharge or death saves.** *confirmed*
- `BattleDialogModelMonsterBase::resetResources` and the `BattleDialogEventResetResources` class have no callers.
  `RuleHealth5e::hasDeathSaves()` (`rulehealth5e.cpp:56`) has no consumer.
- **Doc:** manual counters and the per-resource Reset button only. Never promise recharge or death-save tracking.

## Campaign / export

**K8 — Med — Export doesn't carry all dependencies.** *confirmed, wider than first reported*
- `ExportWorker::exportObjectAssets` (`exportworker.cpp:94–169`) copies only the map's primary file
  (`Map::getFileName`), combatant/character and party icons, text-entry images, local audio files, and battle effect
  images (incl. child effects).
- **Not copied:** linked-text source files (`CampaignType_LinkedText: // TODO: Markdown`, `:163`); additional map
  layer files (image/video/token layers); battle map/layer images.
- Battle cross-reference export (audio track, referenced combatants) is commented out (`campaignexporter.cpp:100`).
- **Doc:** the portability chapter lists exactly what's carried. Users must copy linked files and layer media manually.
  S12 asserts the limitation.
- Also re-check the 2020 guide's claim "importing into the same campaign fails, edit `_baseID`" before repeating it.

**K9 — Info — Audio adapters differ.** *doc task*: build a capability matrix (local file / URL / YouTube /
Syrinscape) in the WP3 audio chapter from `audiotrack*.cpp` and the soundboard.

## Rules, libraries, tools

**K10 — Med — Spellbook import/export are stubs.** *confirmed*: `MainWindow::exportSpellbook` and
`importSpellbook` are empty (`mainwindow.cpp:2904–2912`), and `spellbook.cpp:257` has "TODO: add spell import".
Check in WP0.4 whether any visible button is wired to them. If so, recommend hiding it in Designer.

**K11 — Med — 3.5e ruleset data is broken.** *confirmed*
- `ruleset.xml` lists "DnD 3.5e".
- `resources/character3-5e.xml` has **57 lines of stray text after `</dmh:template>`** (line 123 of 183): a raw skill list.
- `bestiary/DMHelperBestiary3-5e.xml` is ISO-8859-1 with a `<monsters><monster><family>…` structure. Every other
  bestiary is `<root><bestiary majorversion="2" minorversion="3"><monster …>`.
- The 3.5e entry has no conditions or spellbook, and the Ruleset & Templates guide doesn't list 3.5e at all.
- **Decision (D7):** fix the data.

**WP-F2 fix (2026-11-30).** Build clean; CTest 37/37.
- `resources/character3-5e.xml`: removed the 60 lines after `</dmh:template>` (an unused scratch list of skill display
  names; the `.ui` uses the lowercase keys). Before the fix, Qt rejected the file ("Extra content at end of document"),
  so the 3.5e character sheet could not load its template.
- `bestiary/DMHelperBestiary3-5e.xml`: converted by script to `<root><bestiary majorversion="2" minorversion="3">`
  with one attribute per template field (UTF-8; same version as the other shipped bestiaries). The original is
  ASCII-only, so no characters changed. All 681 monsters were verified field by field against the source.
  - Copied verbatim: name, size, speed, family, altname, type, descriptor, `dmh:initiativeMod`, base_attack, grapple,
    attack, full_attack, space, reach, special_attacks/qualities/abilities, saves, skills, feats, bonus/epic feats,
    environment, organization, challenge_rating, treasure, alignment, advancement, level_adjustment.
  - `armor_class`: the leading number (the template field is an integer; `"37 (+7 Dex…)"` would load as 0). The full
    text, including touch and flat-footed AC, goes in the new string field `armor_class_detail`.
  - `hit_dice`: the dice part (`38d10`). `hit_points`: the "(N hp)" average. The full text goes in the new
    `hit_dice_detail`. Fractional HD (16 tiny creatures, e.g. Bat `1/4 d8 (1 hp)`) become `Nd1` so they roll exactly
    the listed hp. Psicrystal ("as master's HD") keeps the template default 1d8.
  - Str…Cha are combined into the existing `abilities` field as `Str 35, Dex 25, Con -, …`.
  - Dropped: the `initiative` text (`+7 (Dex)`), which `dmh:initiativeMod` already carries.
  - Source error fixed: Ettercap's full attack was tagged as a second `<attack>`; it is now `full_attack`.
- `resources/monster3-5e.xml`: added string fields `armor_class_detail` and `hit_dice_detail`. **They have no widget
  yet**, so they're stored but not shown (see the Designer note below).
- `MonsterClassv2::convertSizeToCategory`: Fine and Diminutive map to Tiny, and Colossal+ to Colossal (15 monsters).
  These sizes previously fell to "Unknown", which draws as a Medium token.
- New CTest checks in `SmokeTestRunner::checkRulesetData`:
  - `ruleset_data_<name>` for every ruleset in `ruleset.xml`: its template, UI, spellbook, conditions and bestiary
    files exist and parse the way the app reads them, the bestiary is `<root><bestiary>` with a compatible major
    version, and it contains named monsters.
  - `ruleset_data_3_5e_monster_fields`: pins Anaxim's AC, HP, HD and initiative.
  - Mutation-checked: with the old files in the build output, `ruleset_data_DnD_3_5e` fails on both defects.
- **For the user:**
  - *Designer (optional):* add QLineEdits named `armor_class_detail` and `hit_dice_detail` to
    `resources/ui/monster3-5e.ui` to show the full AC and HD text.
  - *Existing installs:* release builds read ruleset data from AppData. **Superseded by the general data-file rules
    (2026-12-01)** in [`dev/architecture/data-files.md`](../dev/architecture/data-files.md).
    - `character3-5e.xml` and `monster3-5e.xml` are app-owned templates, so the first start of the new version
      replaces them (any differing copy goes to `backup/`). This closes the earlier gap where an old
      `monster3-5e.xml` lacked the `*_detail` fields.
    - `DMHelperBestiary3-5e.xml` is user data, so it is replaced only if it can't be loaded
      (`retireUnloadableCoreData`; backup as `backup/<name>_unloadable_<timestamp>.xml`).
  - *Runtime check (migration):* with a release-style setup, put the original bestiary
    (`C:\Users\turne\AppData\Local\Temp\claude\f7da112c900cb118\10dd7abb-dff9-4d3d-b63e-cf4376670977\scratchpad\DMHelperBestiary3-5e.original.xml`)
    into `%APPDATA%\DMHelper` as `DMHelperBestiary3-5e.xml`, start the app, and check that it moves to `backup\` and
    the 3.5e bestiary loads.
  - *Runtime check:* new 3.5e campaign → Bestiary shows 681 monsters; Anaxim shows AC 37, HD 38d10; adding one to a
    battle gives rolled HP and initiative +7; a Diminutive creature's token is tiny; a 3.5e character sheet opens.
- **Decided:** 3.5e ships without conditions or a spellbook, the same as 2e. The docs must say so. The Ruleset &
  Templates guide entry for 3.5e is WP4.

**K18 — Low — Non-numeric values in typed bestiary fields (2e, Daggerheart).** *confirmed (found during WP-F2)*
- `QString::toInt` turns any value that isn't a whole number into 0, even `5 (10)`. `Dice` takes the first `NdX` it
  finds anywhere in the text (Ant rolls the warrior's 3d8). With no `NdX`, a plain integer becomes a fixed value and
  anything else becomes `---`, which rolls 0.
- DnD 2e (`DMHelperBestiary2e.xml`): 20 `armor_class` (e.g. Bugbear `5 (10)`), 21 `thac0` (e.g.
  `1-2 HD: 19<br>3 HD: 17`), 15 `hit_dice` (e.g. Ant `Worker: 2<br>Warrior: 3d8`). These are mostly multi-variant
  monsters.
- Daggerheart: 2 `attack` values (e.g. `+2d4`).
- Effect: those monsters show AC 0 / THAC0 0 in battle, and some roll the wrong variant's HP or 0.
- **Options:** split the variants into separate monsters, keep a numeric value plus a `*_detail` string (as done for
  3.5e), or change those template fields to strings. **Doc while open:** mention that multi-variant 2e entries need
  their numbers entered by hand.

**K19 — Low — Combat page Grid Size ignored for battles on an existing map.** *confirmed from code (found during WP2)*
- `NewEntryDialog::createBattleEntry` (`newentrydialog.cpp:535–537`) uses the typed **Grid Size** only when the size
  guess is unset or exactly `STARTING_GRID_SCALE` (100). With **Select Source...** the guess is the map's scale
  (`:481`), and a new map's scale comes from the image DPI (`:1156`): 96 for a 96 DPI image. So the typed value is
  silently dropped, and the grid layer (and the tokens, which follow the nearest grid) are 96 px.
- Example: the Getting Started map (`LairoftheNecromancer.jpg`, 14 px squares) gets a 96 px grid.
- **Workaround (used in Getting Started):** after creating the battle, set **Size** on the battle's **Map** tab, or fit
  the grid with the grid sizer.
- **Fix options:** always honour the field when **Add Grid Layer** is ticked, or pre-fill the field from the map's
  scale and honour whatever the user leaves in it.
- Related: the map fog brush is `map scale × Size / 10` pixels (`mapframe.cpp:1545`), so on a 96-scale map the default
  brush is about 192 px. That's by design, but large on small maps.

**K12 — Low — Roll Dice drops negative modifiers.** *confirmed*
- `Dice` itself parses and prints `NdX-b` correctly (`dice.cpp:191–210`, `:80–98`).
- `DiceRollDialog::rollOnce` adds the bonus only when it is `> 0` (`dicerolldialog.cpp:158`). Text-mode `1d20-2`
  rolls as `1d20`, and the expression splits on `+` only.
- The structured Bonus field's validator is 0–100 (`:99`), so it can't take a negative at all.
- **Doc while open:** only show positive modifiers in dice examples.

**K13 — Low — Global search double-click fall-through.** *confirmed*: `globalsearchframe.cpp:167` has no
`break` after `campaignObjectSelected`, so a `monsterSelected(name)` follows. The user sees the campaign object plus a
spurious bestiary lookup for the same name. Check what this looks like at runtime before documenting search.

**K14 — Low — No condition-definition editor.** *confirmed*: `Conditions::add/modify/removeCondition` have no
callers outside the class. Campaign-level overrides exist only as XML deltas
(`Conditions::applyDeltas/outputDeltas`). `ConditionsEditDialog` assigns conditions to combatants; it doesn't
define them. **Doc:** condition definitions go in the Ruleset & Templates guide (§5.3, §7.4).

## Maps / player window

**K15 — Info — Unpublish leaves a still frame.** *reframed*: there is no "freeze" control (no
freeze/frozen strings in any `.cpp` or `.ui`). When the player renderer is cleared, `PublishGLFrame::setRenderer(nullptr)`
grabs the last framebuffer and keeps showing it as a static image with overlays hidden (`publishglframe.cpp:68–73`).
**Doc:** "Unpublishing keeps the last image on the player screen. Publish something else or close the player window
to clear it." *(Verify in the app.)*

**K16 — Info — No in-app screenshot save.** *confirmed*: there's no save path for `grabFramebuffer`. Point users to OS
screenshot tools.

**K20 — Info — No user-reachable undo.** *confirmed from code (found during WP3)*
- **2026-12-31, partly fixed:** text entries have undo. The Undo/Redo buttons under the campaign tree (`mainwindow.ui`
  `btnUndo`/`btnRedo`, shown while a campaign is open) and <kbd>Ctrl</kbd>+<kbd>Z</kbd>/<kbd>Ctrl</kbd>+<kbd>Y</kbd> act
  on `ControlHub`'s `QUndoGroup`, whose active stack is the active frame's (`dev/architecture/undo.md`). Only
  `EncounterTextEdit` provides a stack so far. The points below still hold for everything else.
- **2026-12-31 (later):** the campaign tree has undo too: add, delete (no confirmation unless the entry has entries
  below it), drag-move, rename and icon, on `ControlHub`'s campaign stack, active while the tree has the focus
  (`undocampaignobject.cpp`). Every history is limited to 50 steps. Plan for the rest: `dev/plans/global-undo.md`.
- **2026-12-31 (phase 2):** battles and maps have undo for what's on the map: move/turn (one step per mouse gesture),
  add, duplicate, remove and Apply & Delete for tokens and effects, add/move/edit/delete for markers
  (`undobattle.cpp`, the battle's own stack from `UndoSupport::getEntryStack`). Not covered: initiative-event removal,
  links between objects (dropped on removal, not restored), effect settings, combat state, layers, fog and drawing.
- **2026-12-31 (phase 3):** fog and drawings have undo on the same battle stack. Fog: `UndoBattleFow` steps the
  layer's own action stack (still the saved fog), one step per stroke/rectangle/polygon/Clear/Fill, floor at load;
  `LayerFow` keeps compact tile backups (only while undoable) so undo needn't replay. Drawings: draw, erase, Delete key, drag-move
  (`UndoBattleDraw`, `UndoBattleMove`); `LayerDraw`'s own unused stack is gone. Fog settings changes and layers are still
  not undoable.
- **2026-12-31 (phase 4):** combat state has undo on the battle stack: a watcher in `BattleFrame` compares a snapshot
  after each change and pushes `UndoBattleCombat` (turns and rounds, Roll/Sort, damage/healing, conditions,
  visible/known/done, initiative values, monster resources, group names/initiatives), one named step per action.
  Initiative events can be removed and added with undo; removed objects come back at their initiative place and with
  their links. Character sheets have undo (`UndoTemplateValue` via `TemplateFrame`, the character's own stack). Not
  covered: moved distance, grouping, sheet-side values in tracker rows, sheet tick-box counters and conditions.
- **2026-12-31 (phase 5):** layers have undo on the battle stack (`undolayer.cpp`): add, remove (the same layer comes
  back; a token layer with its tokens and effects), reorder, the Layers dialog's row values, and each layer type's
  settings, fog colour/texture included. **Change Layer...** and effect settings have undo too (`undobattle.cpp`).
  Not covered: video sound/loop buttons, the selected layer, text entries' layers, grid and party settings (phase 6).
- **2026-12-31 (phase 6):** grid and party token settings (battle stack, `UndoLayerSettings` from the `BattleFrame`
  setters, merging), the party token drag, video sound/loop, a text entry's layers (on its text history), the party
  picture, a sound track's Repeat/Mute/Volume, and the campaign's publish transitions (campaign stack). All plan phases
  are built. Not covered by design: the selected layer, ruleset change, calendar/countdown, the soundboard, things
  outside the campaign.
- `RibbonTabCampaign` hides **Undo**/**Redo** ("Todo: add a proper undo/redo behavior", `ribbontabcampaign.cpp:34–38`),
  and nothing connects `undoClicked`/`redoClicked`.
- ~~`LayerFow` and `LayerDraw` keep `QUndoStack`s, but no UI calls `undo()`/`redo()`.~~ Fixed in phase 3 (above).
- ~~Removing a layer can't be undone either (it asks for confirmation).~~ Fixed in phase 5 (above); the confirmation
  stays only for a token layer holding objects (a text entry's Layers dialog has undo since phase 6).
- **Doc:** undo is described per chapter (workspace, text, campaigns, characters, maps, layers/fog/drawing,
  encounters, effects); the appendix lists what's still missing. The 2026-12-01 Getting Started draft said
  "Campaign › Undo"; corrected in WP3.
- **Fix options:** all phases of `dev/plans/global-undo.md` are built. The hidden Campaign tab buttons can be
  removed from the `.ui` (the buttons under the tree replace them).

**K21 — Low — Party page stubs.** *confirmed from code*
- `PartyFrame::calculateThresholds` has the summing loop commented out ("HACK", `partyframe.cpp:304–318`), so
  **Easy / Medium / Hard / Deadly** always show 0. The per-character `getXPThreshold` only exists on the legacy
  `Character` class.
- The **Update All** (D&D Beyond bulk sync) handler body is commented out (Copilot C15).
- **Doc:** the Ch3 party section says both don't work yet. **Fix options:** compute thresholds from the ruleset
  (5e only) or hide the box and the Update All link in Designer.
- **Fixed 2026-12-05 (user decision: remove thresholds, make Update All work):**
  - `PartyFrame::calculateThresholds` and its calls removed; nothing in code refers to `lblEasy`…`lblDeadly` any more.
    **User (Designer):** delete `frameThresholds` from `partyframe.ui`.
  - `PartyFrame::updateAll` collects every party member with a D&D Beyond ID and hands them to one
    `CharacterImporter::updateCharacters`, which updates them one after the other. The button is disabled while it
    runs and re-enabled when the importer deletes itself; `partyChanged` (another entry selected, campaign closed)
    calls the new `CharacterImporter::cancelUpdate` (clears the queue, aborts the request).
  - Importer bugs fixed on the way: after a character's avatar download the network handler stayed on
    `imageReplyFinished`, so the *next* character's JSON would have been parsed as an image; now restored. A cancelled
    request (Cancel button or `cancelUpdate`) no longer shows an error box. `_character` is a `QPointer`, and a reply for
    a character deleted mid-update is ignored instead of being imported as a new character.
  - Not automatable (needs D&D Beyond): manual smoke S25.

**K22 — Med — Reset File Locations overwrites user data despite its warning.** *confirmed from code (found during WP3)*
- The confirmation (`OptionsDialog::resetFileLocations`, `optionsdialog.cpp:665–668`) says: "All file paths will be
  reset to their default locations. None of your current files will be deleted, but if default files do not exist,
  they will be created."
- `OptionsContainer::resetFileSettings` (`optionscontainer.cpp:1183–1200`) then calls `getDataDirectory(..., true)` for
  `tables`, `ui` and `Images`, and `copyCoreData(..., true)` for `DMHelperBestiary*`, `monster*`, `character*`,
  `conditions*` and `spell*`. `spell*` matches `spellbook.xml` too. With `overwrite = true` the user copies are
  removed and replaced, with no backup.
- So a user who edited the default bestiary, spellbook or tables loses those edits, after being told nothing would be
  deleted. The behaviour itself is recorded as intentional-but-under-review in `dev/architecture/data-files.md`; the
  misleading message is the defect.
- **Doc:** Ch13 warns plainly and tells users to copy the data folder first.
- **Fix options (user decision):** (a) route the reset through `installAppFile` with a backup tag (`_reset_`), like the
  version refresh; (b) at least correct the message; (c) only reset the *paths* and leave files alone.
- **Fixed 2026-12-05 (option a + message):** `getDataDirectory` and `copyCoreData` install through the new
  `OptionsContainer::installAppFiles` → `installAppFile` with the tag `reset` (identical files skipped, differing user
  copies moved to `backup/` or `backup/<dir>/`, a copy that can't be backed up is left in place, user-added files
  untouched). The confirmation now says files are replaced and changed ones go to `backup`. CTest
  `data_install_reset_backs_up_user_data`. Rules updated in `dev/architecture/data-files.md`.

**K23 — Low — `combatantDone` in ruleset.xml is never read.** *confirmed from code (found during WP4)*
- `RuleFactory::readRuleset` reads `attribute("combatantdone")` (`rulefactory.cpp:237`); `ruleset.xml` and
  `Ruleset::outputXML` use `combatantDone` (`ruleset.cpp:162`, `:819`). XML attribute names are case-sensitive, so the
  registry value is always false.
- No visible effect today (every shipped entry is `0`), but a custom ruleset with `combatantDone="1"` silently doesn't
  work. **Fix:** read `combatantDone` (optionally fall back to the lower-case name). Doc: the Ruleset guide says it's
  ignored.
- **Fixed 2026-12-05:** `readRuleset` reads `combatantDone`, falling back to `combatantdone`. Shipped behaviour is
  unchanged (all entries are `0`). CTest `ruleset_registry_combatant_done`; the Ruleset guide is updated.

**K25 — Med — Infinite zoom when a battle opens before its map image.** *confirmed from a crash dump, fixed 2026-12-05*
- Repro (Debug build): open the user's `video test.xml`; the first combat (video map) is selected on load. The log shows
  "invalid map rect … zooming the map to fit all content" before "Initializing battle map image", then
  `ASSERT: "value - FP(minimal) > FP(-1)"` in `qnumeric.h` (stack: `BattleDialogGraphicsView` paint →
  `QGraphicsScenePrivate::drawSubtreeRecursive` → `QRectF::toAlignedRect`).
- Cause: `BattleFrame::zoomFit` divided the viewport size by `_scene->width()/height()`, which are 0 while the scene is
  still empty, and `setScale` put the infinite scale into the view transform and, via `storeViewRect`, into the
  model's map rect (so a Release build could save a garbage map rect).
- Fix: `zoomFit` returns while the scene or viewport has no size (the fit after the image loads does the zoom);
  `setScale` ignores non-finite or non-positive scales. Not covered by a headless test (needs the battle view).

## Build / packaging

**K24 — Med — Linux VLC plugins don't match the bundled libvlc core.** *confirmed from files (found 2026-12-05 while
planning Share on network)*
- `vlclinux/libvlccore.so.9.0.0` (and `libvlc.so.12.0.0`), linked and bundled by `build-linux.sh` and
  `dmh-build-linux.yml`, are build `4.0.0-dev-38629-gb5757a20da`. That is the same commit as the Windows and macOS
  builds (VideoLAN nightlies of 2026-08-20).
- Both scripts copy the plugins from snap `vlc_4.0.0-dev-36688-g3462acc0a9_amd64.snap` (nightly-snap 20260420-0440),
  which is about 1,900 commits older.
- libvlc loads only plugins built for its own core. Mismatched plugins can be skipped, which means missing decoders or
  video output, or can fail in subtle ways. Not reproduced at runtime yet.
- **Repro (Linux):** start the AppImage with `VLC_VERBOSE=2` (or check DMHelper's log for `[libvlc]` lines) and open a
  video map. Look for plugin load or ABI errors, or for "no suitable decoder/vout module".
- **Fix:** take the plugins (and core) from one build. Either the snap or Linux artifact for `b5757a20`, or move all
  Linux VLC files to one newer snap. Then regenerate `plugins.dat` with that build's `vlc-cache-gen`. Share on network
  needs the matching `stream_out_transcode`, `stream_out_udp`, `stream_out_rtp` and `mux_ts` plugins too (see
  `dev/plans/mediamtx-network-share.md`).
- **Fixed 2026-12-05 (user asked for it):** `dmh-build-linux.yml` and `build-linux.sh` now use
  `nightly-snap/20260820-0422/vlc_4.0.0-dev-38629-gb5757a20da_amd64.snap` (SHA-512 matched VideoLAN's `SHA512SUM`;
  SHA-256 `91703895…cc44cc` pinned and checked in both). Its `libvlccore.so.9.0.0` and `libvlc.so.12.0.0` are
  byte-identical to `vlclinux/`, and it contains the Share on network plugins (`stream_out_transcode`,
  `stream_out_udp`, `stream_out_rtp`, `mux_ts`) and a `plugins.dat`. No binaries were committed. The CI AppImage
  copies `libvlc`/`libvlccore` from the snap, so they now match the headers it is built against as well.
  `build-linux.sh` caches the snap per VLC build (`~/.cache/dmhelper/vlc-snap-<build>`) instead of `~/squashfs-root`,
  so an old extracted snap is no longer reused. The Linux CI build passed (2026-12-05, reported by the user). Still
  to do: a runtime test on Linux (`todos`: "Share on network - manual validation").
- Related hygiene: `.github/workflows/populate-vlc-macos.yml` still points at tarball `4f465d43` and writes to
  `bin-macos/` and `bin-macos-arm/`. The shipped folders are `bin-macos64/` and `bin-macosarm/` (build `b5757a20`), so
  the workflow can't reproduce the current macOS files.

## Found in the 2027-01-01 tutorial walkthrough

### K26: a map and its battle in the two PLAY panes at once
- **Seen:** PLAY, *Room 19 Battle* (built on *Lair Map*) published in the main area. Selecting *Lair Map* in the tree
  stages it, and the main area's battle then shows only its grid and tokens: the map image and fog are gone. The
  staged map looks right. The Player's Window is not affected (it draws through its own GL objects).
- **Cause:** a battle built on a map holds `LayerReference`s, which pass `dmInitialize`/`dmUninitialize` to the map's
  own layers. A layer has one DM graphics item, so it can only be in one scene. Staging the map runs
  `BattleFrame::replaceBattleMap()` → `cleanupBattleMap()` → `dmUninitialize()` on the map's layers, which deletes
  the item the main area was showing, then creates a new one in the staging scene. It also happens the other way
  round (battle staged while the map is in the main area) and when either pane later lets go of its entry. Seen in
  the tutorial's order: publish *Lair Map*, then stage and publish *Room 19 Battle*: the battle in the main area shows
  only grid and tokens, while the Player's Window is right.
- **Impact:** your view only; no data loss and no crash found (each layer deletes only its own item and clears the
  pointer). Opening the entry again brings the image back (seen: back in PREP, *Lair Map* showed normally).
- **Fix options:** (a) a `LayerReference` gets its own DM-side items for the image and fog layers, fed from the
  referenced layer; (b) layers remember the scene they were put in, and a pane only uninitializes layers in its own
  scene, so the first pane keeps the image and the second shows the entry without it; (c) when one pane is given an
  entry that shares layers with the other pane's, it re-initializes the other pane when it lets go. Before 2026-12
  only one entry was shown at a time, so this came with the staging panel.
- **Fixed with (a), user decision 2027-01-01:**
  - `Layer` has two new virtuals, `dmCreateMirror(scene)` and `dmDestroyMirror(item)`. By default they return nullptr
    and do nothing.
  - `LayerImage` and `LayerFow` implement them. They keep a list of extra DM items in other scenes: a
    `QGraphicsPixmapItem` on the same pixmap, or a `FowGraphicsItem` on the same `_cachedImage`. Opacity, position,
    size, image changes and fog updates (`dispatchFowUpdate`) go to every item. The layer deletes any mirrors still
    left in its destructor.
  - `LayerReference::dmInitialize` asks for a mirror first. It falls back to sharing the real layer's item only when
    the layer type has none. `dmUninitialize` releases its mirror, and passes on to the real layer only if this
    reference put that layer's item in its scene. That second rule matters because `BattleFrame` cleans up before it
    sets up: without it, the battle's first clean-up removed the map's item from the other pane. `applyOrder` and
    `applyLayerVisibleDM` act on the mirror. The reference drops its mirror when it's deleted, cleared or pointed at
    another layer.
  - **Checked in the app:** the tutorial's *Lair Map* and *Room 19 Battle* in both PLAY panes, both ways round. Both
    show the map image and fog. Clearing the map's fog, and undoing that, updated both panes at once. Switching
    PREP/PLAY, reselecting entries and closing the campaign caused no crash.
  - **Still shared:** the other layer types (draw, video, tokens, effect, grid, blank) have no mirror, so a reference
    to one of them still moves its one item between panes. Tokens and effects are normally the battle's own layers,
    not references. A map with a draw or video layer shown next to its battle would still lose that layer in one
    pane.

### K27 to K31
- **K27 fixed:** `RuleFactory::getRulesetNames()` returned the keys of a `QHash`, so the **Rule Template** list came
  in a different order each run. The factory now keeps a `_rulesetOrder` list in file order (shipped rulesets,
  then the user's); `getRulesetTemplates()` uses the same order. Since 2027-01-01 the **New Campaign** dialog
  always opens on `DEFAULT_RULESET_NAME` (`MainWindow::newCampaign()`). The last ruleset used is still saved: it
  sets up the bestiary frame at startup.
- **K28 fixed:** `WorkspaceFrame::setCornerClearWidget()` names a widget the corner buttons must stay clear of.
  `MainWindow::updateInitiativeButtons()` passes the central battle's open initiative panel
  (`BattleFrame::getInitiativePanel()`), so the buttons sit to its left, and it passes nullptr when the list is
  collapsed or another entry is shown.
- **K29 fixed:** after **Close**, the **Map** tab stayed in the ribbon until something else changed the tabs.
  `ControlHub::setCampaignOpen(false)` now also calls `showControlsForType(DMHelper::CampaignType_Base)`, which
  takes the entry-specific tabs away. Checked in the app: after **Close** only the **DMHelper** tab is left.
- **K31 fixed:** my instance froze during the walkthrough (battle in PREP, zoomed in, then clicks in the toolbox's
  **Camera** group). A minidump's stack (read with dbghelp and the PDB):
  viewport `Resize` → `BattleFrame::eventFilter` → `fitViewToMapRect()` → `setMapCursor()` →
  `BattleFrameMapDrawer::setScale()` → `createCursor()`, called once from the event loop, not recursive. The values on
  the stack: map rect 607 × 798, viewport 767 × 780, fitted scale 0.9724. At that scale the map just needs a
  horizontal scroll bar; the bar takes about 25 px of height, the next fit gives about 0.94, the map then fits and the
  bar goes, and so on forever. Every viewport resize refitted, including the ones the fit's own scroll bars caused.
  Fix: `_fittedViewportSize` became `_fittedViewSize`, the `QGraphicsView`'s outer size (scroll bars don't change
  it). The viewport `Resize` filter and `storeViewRect()` refit only when that changes. Checked afterwards: a map still
  refits when it moves to the staging panel and back to the main area. Dump and scripts were in the session
  scratchpad (`dmhelper-hang-1.dmp`, `dumpstack.py`, `symbolize.ps1`).
- **K30 fixed:** `BattleFrame` named a batch `baseName#1..n` without looking at names already in the battle.
  `highestMonsterNumber()` (`battleframe.cpp`) now finds the highest number in use for that name (a plain
  `baseName` counts as 1). `addMonsterFinished` starts at the next number, and also numbers a single monster when the
  name is already taken. Checked in the app: *Aboleth*, then a batch of two, gave *Aboleth#2* and *Aboleth#3*. The
  guides' advice to give a second batch its own name is gone.

## Source-tree notes (not doc-blocking)
- `characterframe.cpp` and `mapvideothumbnailgrabber.cpp` are on disk but not registered in CMake. Treat them as inactive.
- CMake still references 14 archived `DMHelperShared` `.cpp` files. Recorded only; don't touch them.
- `mainwindow.cpp:582` binds **Ctrl+N to "new text entry"**. The 2020 guide documents Ctrl+N as "next combatant".
  Shortcut tables come from WP0.4, not the old guide.
