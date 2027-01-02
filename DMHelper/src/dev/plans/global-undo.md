# Plan: general undo and redo

Status: decided 2026-12-31 (user agreed to every recommendation in U1–U6; U7 changed to **50 steps for every
history**). Phases 0–1 built 2026-12-31 (see `dev/architecture/undo.md`): the guard, the 50-step limit, the campaign
stack with focus routing, `UndoObjectValue`, and the tree steps (add, delete, move, rename, icon). Deviations from the
text below: the per-entry `UndoRegistry` and `UndoSnapshot` come with the phases that first need them (2 and 5), and
the debug self-check is still to do. Phases 2, 3, 4, 5 and 6 built 2026-12-31 (`undobattle.cpp`, `layerfow.cpp`,
`templateframe.cpp`, `undolayer.cpp`; see each phase for deviations): all phases are built. Builds on the text undo decided and built on 2026-12-31
([dev/architecture/undo.md](../architecture/undo.md)): one Undo/Redo, the `QUndoGroup` in `ControlHub`, and frames
that hand over a stack with `CampaignObjectFrame::setUndoStack`. This plan adds commands and stack owners, not a new
design.

## Short answer: how much does this touch?

It touches every **user action entry point**, not every model class. Commands are created where the DM's intent is
known: frame slots, the battle scene's mouse release, the tree, and dialog OK buttons. Model setters, `inputXML`,
fog replay, network input and the Player's Window stay unchanged, and commands call the same setters the UI calls
today. So `dirty()`, `changed()` and publishing keep working without changes.

Rough size: 60–80 call sites across about 10 files (`BattleFrame` is most of them), 10–12 new command classes and
one registry. Two existing choke points keep the count down:
- `TemplateFrame` (`handleEditBoxChange`, `handleAddResource`, `handleRemoveResource`): every character and combatant
  sheet edit, for every ruleset, goes through three functions.
- `CampaignObjectBase::removeObject` already detaches an entry without deleting it, so undoing a delete can put back
  the exact live object.

Each phase below ships on its own, and the tooltips say which steps can be undone.

## Rules for every command

1. **Push only from user intent.** Never from model setters, `inputXML`/`postProcessXML`, fog replay, undo/redo
   themselves, network or timers. That's what stops loading or undoing from adding steps.
2. **Refer to objects by id** (`QUuid` for campaign objects, combatants and effects, layers and draw objects) and look them
   up when the command runs. Never keep raw pointers: entries get deleted and restored, and frames swap entries.
   A missing object makes the command a no-op (`setObsolete(true)`).
3. **One gesture = one step.** Push on mouse release or `editingFinished` with the before and after values. Spin
   boxes and sliders merge (`QUndoCommand::id` + `mergeWith`, same target and field). Compound actions (add 4
   monsters, delete with children, group operations) use `beginMacro`/`endMacro`.
4. **Re-entry guard.** A static `UndoGuard` flag is set while a command runs. Pushing while it's set is ignored, and
   asserts in debug builds.
5. **Undo marks the campaign dirty.** No attempt to work out a clean state across several stacks (U5).
6. **History limit** per stack via `setUndoLimit` (U7), **except fog**, whose stack is its saved data (see Fog).

## Command kinds

| Kind | Covers | Memory per step |
|---|---|---|
| `UndoValueChange` (object id, setter, before/after `QVariant`, merge id) | names, colours, HP, initiative, conditions, visible/known/done, grid, layer opacity/visibility, effect properties, marker edits | bytes |
| `UndoTemplateValue` (object id, key, list index, before/after) | all character and combatant sheet fields in every ruleset, resource add/remove | bytes–KB |
| `UndoMoveObjects` (ids + old/new positions) | token, effect and marker drags, multi-select | bytes per item |
| `UndoDetachObject` (keeps the detached live object; deletes it when the command is destroyed while not attached) | tree delete and add, combatant/effect/layer add and remove | the object itself (already in memory before the delete) |
| `UndoSnapshot` (XML before/after of one object, via the same serialisation as saving) | dialogs that change many things at once (layer settings, grid config, legacy edit dialogs) | KB |
| existing: `UndoTextDocument`, fog actions, `UndoDrawAddObject` | text, fog, drawing | see below |

## Where the stacks live (decision U1)

- **Recommended: per-entry stacks plus one campaign stack** (the direction already taken).
  - New `UndoRegistry` (owned by `ControlHub`): `QHash<QUuid, QUndoStack*>` by entry id. Battles, maps, characters
    and so on get their stack from it when their frame shows them. Most recently used, capped like text
    (`ENTRY_DOCUMENT_LIMIT`). Stacks for objects that no longer exist are dropped.
  - Text keeps its per-editor stacks (the documents belong to the editor).
  - A **campaign stack** for tree operations (add, delete, rename, move). It's active while the tree has focus.
    Delete moves focus to the tree, so Ctrl+Z right after a delete undoes it.
- Alternative: **one linear history for the whole campaign**, where undo first jumps to the entry the step belongs
  to. Easier to explain, but `QUndoStack` can't remove steps from the middle. When a text entry reloads, or an entry is
  deleted, its old steps would have to stay behind as dead no-ops, and with two panes undo would jump between them.
  Not recommended.

## Phases

### 0. Foundation
- `UndoRegistry`, the campaign stack and the routing in `ControlHub` (frame stack, or campaign stack while the tree has
  focus).
- `UndoGuard`, `UndoValueChange`, `UndoDetachObject`, `UndoSnapshot`.
- Debug self-check: serialise the entry, undo all, redo all, serialise again and compare the XML (a menu action in
  debug builds only). This catches most command bugs mechanically.
- Docs: `undo.md` rules section, user guide "Undo and redo" grows per phase.

### 1. Tree (highest value: it prevents data loss)
- Delete (`MainWindow::removeCurrentItem`): `removeObject` + `UndoDetachObject` keeps the subtree. Undo re-attaches it
  at the same parent and row, so links, party membership and combatant references (all by id) work again.
  The existing release from panes, publish and history stays as it is.
- Add entry (undo = detach), rename, drag and move (old parent and row).
- U6: drop the "Are you sure?" question once delete can be undone?

### 2. Battle map objects
- Drags via `BattleDialogGraphicsScene::itemMouseUp` (old positions saved on press) → `UndoMoveObjects`.
- Add and remove combatants, effects, objects and markers (`UndoDetachObject`; the graphics items are recreated from
  the model the way loading does). Marker add, edit, move and delete.
- **Built 2026-12-31, with these deviations:** moves are taken per mouse gesture (scene press/release signals and a
  snapshot of every object), not from `itemMouseUp`, so effects, rotation, linked objects and markers are covered by
  the same step. No `UndoRegistry`: the history is a `QUndoStack` child of the battle entry
  (`UndoSupport::getEntryStack`), found again whenever the battle is shown. Removed objects are detached from their
  layer and kept, so the layer re-creates their items on re-attach (no snapshot needed). Left out: initiative-event
  removal, links between objects (dropped on removal), effect settings, and moving objects between layers (phase 5).

### 3. Fog and drawing (biggest technical risk, see below)
- Fog: split the saved action list from undo, back up the pixels under each stroke, set an undo floor at load, and fix
  `challengeUndoStack`.
- Drawing: `LayerDraw` already keeps its objects separate from its `QUndoStack`. Hand that stack to the battle's stack
  (or proxy it like text), and add a command for erase (`takeObject`, which currently has none).
- **Built 2026-12-31, with these deviations:** the fog's action list is *not* split from its stack. The layer stack
  stays the saved data (no limit), and the battle stack holds proxy steps (`UndoBattleFow`) that step it, like text;
  loaded actions have no proxy, which is the floor. The pixel backups are 128 px tiles per live-painted action, kept
  compact (one value for a plain tile, compressed alpha otherwise) and released when the step leaves the history, with
  a 32 MB safety budget **per fog layer** (not across all layers); fills keep none and undo by replay from the
  previous fill.
  `challengeUndoStack` fixed (only done actions, flags reset every save). Extra fix: changing fog settings replays the
  actions instead of losing the revealed areas. Drawing: `LayerDraw`'s stack is removed rather than handed over;
  `UndoBattleDraw` covers draw, erase and the Delete key, and drawing moves joined `UndoBattleMove`. The
  `undodrawaddobject.*` files were unused and are deleted (2026-12-31).

### 4. Combat state
- `UndoTemplateValue` at the three `TemplateFrame` functions: every ruleset's combatant and character fields at once.
- Visible, known, done, initiative values, sort, group operations, conditions.
- U3: turn and round advance (a small snapshot: order, active combatant, round).
- Initiative-event removal (Lair Actions etc.; phase 2 left it on the old, permanent path).
- Links (added 2026-12-31 after phase 2): `UndoBattleObjects` records the links to and from a removed object and
  restores them on undo (the layer's `objectRemoved` drops them today).
- **Built 2026-12-31, with these deviations:** combat state isn't one command per action but a watcher in
  `BattleFrame` that compares a snapshot (`BattleCombatState`) after each change and pushes `UndoBattleCombat` with
  only what differs; named action scopes (Roll, Sort, Top, Next, Damage, Heal, Edit Conditions) make one step per
  action. The round counter isn't part of it (it's only in the logger). `UndoTemplateValue` is only active for
  **character sheets** (`getTemplateUndoStack`); in tracker rows the combat values are covered by the watcher and the
  sheet-side values are not undoable; bestiary and spellbook dialogs are unchanged. It records the raw stored value
  (`TemplateObject::getStoredValue`), so a list entry's field records its whole list. Group operations are left out
  (dissolving a group deletes it); only group names and initiatives are undone. Initiative events and links are in
  `UndoBattleObjects`, which also puts objects back at their initiative-list index. Smoke check
  `combat_undo_state`.

### 5. Layers
- Add, remove, reorder, visibility, opacity (`UndoValueChange`). The layer settings dialog uses `UndoSnapshot`, built on
  the existing `Layer::clone()`.
- Moving a token or effect to another layer (`BattleFrame::moveCombatantToLayer`/`moveEffectToLayer`).
- Effect settings (added 2026-12-31 after phase 2): the effect's dialog, as a before/after snapshot like the layer
  settings dialog.
- Fog settings (colour, texture): left out of phase 3. A snapshot here must also replay the fog
  (`LayerFow::editSettings` does it).
- **Built 2026-12-31, with these deviations:** no `UndoValueChange` for the row values: a watcher in
  `LayersEditDialog` compares a snapshot of every layer's row values (`LayerProperties`) after each change and pushes
  `UndoLayerProperties` (opacity, position and size steps of one layer merge). No `UndoSnapshot`/`clone()` for
  settings: each layer type reports and restores just its dialog's values (`Layer::getSettingsState` /
  `restoreSettingsState`), because a clone copies far more (fog actions, images). Removed layers are detached and kept
  by the step (`LayerScene::detachLayer`), like the tree's entries; a token layer with objects is removed together
  with them in one step, and only that case still asks to confirm (U6 in spirit). Fog settings now mark the battle
  dirty. `moveCombatantToLayer`/`moveEffectToLayer` are replaced by `UndoBattleChangeLayer`, which also restores
  the initiative index and links. Effect settings: `UndoBattleEffectEdit` keeps clones before and after the scene's
  `editItem`. Fixed on the way: `UndoBattleObjects` noted the initiative index of each removed token after the earlier
  ones were already gone, so undoing a removal of several tokens put them back out of order. Smoke check `layer_undo`.

### 6. Other editors
- Party, audio track properties, map grid config, campaign settings (transitions). Ruleset change stays out (it
  rebuilds templates).
- **Built 2026-12-31**, deviations: grid and party token settings use phase 5's `UndoLayerSettings` (new
  `LayerGrid`/`LayerTokens::getSettingsState`, a step name, merging) from the `BattleFrame` setters instead of a new
  command; the party token drag joined the move gesture. The party entry's only own value is its picture
  (members are tree entries). Audio: Repeat, Mute, Volume on the Track tab (not the soundboard); the volume slider's
  truncation (which changed a track's volume just by showing it) fixed by rounding. Campaign settings: only the publish
  transitions exist as such; they go on the campaign stack. Also done: the phase 5 leftovers (video sound/loop as row
  properties, a text entry's Layers dialog on the entry's text history); the selected layer is declared view state.
  Smoke check `settings_undo`. Left out: a battle's measuring line style, calendar/countdown (Legacy).
  Added after the in-app check: the battle's Display filter buttons (Show Living/Dead/Effects, Movement), which were
  saved data without a step (`BattleFrame::setDisplayFilter`).

## Not undoable (by design)

Publishing and the Player's Window, view state (zoom, scroll, staging, panels, the selected layer; U4 for the camera rectangle), playback
(audio, video, animation), dice rolls, anything outside the campaign (bestiary, spellbook, options, ruleset files),
exports and other file writes, and opening or closing a campaign (all histories end).

## Performance and memory

Most steps are tiny: an id and two values. 100 steps per entry across 20 entries is well under a megabyte.
There are three real risks:

1. **Fog replay (CPU, current code).** `LayerFow::undoPaint` replays every action from the start
   (`applyPaintTo(index - 1)`: fill the whole image, then every stroke). On a large map with a few hundred strokes
   that's hundreds of milliseconds in release, and seconds in debug, for each Ctrl+Z. Fix:
   - **Stroke undo:** copy the pixels under the stroke's bounding box before applying it (`QImage::copy(rect)`).
     Undo pastes them back, at a cost proportional to the stroke size.
   - **Fill undo:** replay from the previous fill only (a fill covers everything, the same rule `challengeUndoStack`
     uses).
   - **Memory budget:** backups count against a fixed limit (named constant, e.g. 128 MB across all fog layers).
     Over the limit, the oldest backups are dropped and those steps fall back to replay.
   - **Why not whole-image checkpoints:** a 4096×4096 map is 64 MB per copy, and an 8192×8192 map is 256 MB.
2. **Fog history is saved data (correctness).**
   - The fog stack is what gets saved: only the actions up to the current index are written. So a history limit would
     delete saved fog: never set one on it.
   - History loaded from the file would let Ctrl+Z reach back into last week's fog. Recommended floor: steps loaded
     from the file can't be undone (U2).
   - **Bug to fix before exposing fog undo:** `challengeUndoStack` starts at `index()`, the first undone action. If the
     DM undoes a fill, it marks the strokes before that fill as covered, and the next save silently drops them.
     It must start at `index() - 1`.
   - Cleaner long-term: the layer keeps its own action list and applied count, and the battle stack gets lightweight
     proxy steps (like `UndoTextDocument`).
3. **Deleted entries held for undo (memory).** Undoing a delete keeps the detached object alive, at the same memory
   it used before the delete. Pictures, videos and sounds are referenced by path, not loaded into the object.
   Battles do hold their fog image while initialised, so deleting a big battle keeps its fog image until the step
   leaves the history. Acceptable, and bounded by the campaign stack's limit.

Smaller costs:
- `UndoSnapshot` serialises an object twice per dialog OK: milliseconds, rare.
- Re-creating graphics items when restoring removed combatants: about what opening the battle costs, per item.
- Drags must not push on every mouse move (rule 3).

## Decisions for the user

- **U1** Stack scope: per entry + campaign stack for the tree (recommended), or one linear history?
- **U2** Fog from earlier sessions: not undoable, with a floor at load (recommended), or undoable?
- **U3** Next turn / next round undoable? (Recommended: yes.)
- **U4** Camera rectangle (DM's region of interest): not undoable (recommended; it's view state).
- **U5** Undo back to the saved state doesn't remove the `*` (recommended: keep it simple).
- **U6** Drop the delete confirmation once delete can be undone? (Recommended: keep it only for entries with children.)
- **U7** History limit per stack: 100 steps (recommended)?
