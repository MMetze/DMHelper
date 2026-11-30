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
| K1 | **High** | Combat stats | **fixed (WP-F1)**, runtime check pending | Live statistics are never saved and are lost on battle switch |
| K2 | — | Combat ribbon | **dismissed** | Ribbon actions are *not* disconnected (audit misread the `disconnect` overload) |
| K17 | Med | Combat ribbon | **fixed (WP-F1)**, runtime check pending | Show Living/Dead/Effects/Movement toggles leak into previously visited battles |
| K3 | Med | 2e initiative | **fixed (WP-F1)**, CTest-covered | Model sort is always higher-first, so 2e order is wrong |
| K4 | Med | Combat stats | **fixed (WP-F1)**, runtime check pending | Damage logged with conflicting signs; totals cancel or invert (the "/0 per-round" part was wrong: rounds starts at 1) |
| K5 | Med | Resources | **fixed (WP-F1)**, CTest-covered | Fresh resource shows max but can't be decremented until Reset |
| K6 | Med | Events | **fixed (WP-F1)**, CTest-covered | Active initiative event is not restored on reopen |
| K7 | Info | Resources/5e | confirmed | No auto-recharge, no death-save UI |
| K8 | Med | Export | confirmed, wider | Linked text, extra layer files and battle map layers aren't exported |
| K9 | Info | Audio | doc task | Per-adapter capability differences need a table |
| K10 | Med | Spellbook | confirmed | Spellbook import/export are empty stubs |
| K11 | Med | 3.5e ruleset | confirmed | Malformed 3.5e character template; bestiary in an incompatible format |
| K12 | Low | Dice | confirmed | Roll Dice text mode silently drops negative modifiers |
| K13 | Low | Search | confirmed | Double-clicking a campaign result also fires a bestiary lookup |
| K14 | Low | Conditions | confirmed | No in-app editor for condition definitions (XML only) |
| K15 | Info | Player window | reframed | Unpublishing leaves a still of the last frame (not a "freeze" control) |
| K16 | Info | Player window | confirmed | No in-app screenshot save |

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

**User runtime checks** (K1, K4, K17 are frame/UI behaviour and not covered by the headless tests). Use the repro
steps below, which should now show the *fixed* behaviour:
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
- **Decision needed:** hide 3.5e, fix its data, or document it as experimental.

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

## Source-tree notes (not doc-blocking)
- `characterframe.cpp` and `mapvideothumbnailgrabber.cpp` are on disk but not registered in CMake. Treat them as inactive.
- CMake still references 14 archived `DMHelperShared` `.cpp` files. Recorded only; don't touch them.
- `mainwindow.cpp:582` binds **Ctrl+N to "new text entry"**. The 2020 guide documents Ctrl+N as "next combatant".
  Shortcut tables come from WP0.4, not the old guide.
