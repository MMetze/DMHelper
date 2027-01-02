# Undo and redo

Status: decided and implemented 2026-12-31 for text entries (user: "build out the text first undo functionality...
we will add the general version immediately afterwards"). The general version extends this design; it doesn't
replace it: decided the same day (`dev/plans/global-undo.md`, user decisions U1–U7), campaign tree, battle/map objects, fog,
drawings, combat state, character sheets, layers, effect settings, grid and party settings, party picture, sound
track settings and campaign transitions built (all plan phases).

## Decision

- **One Undo/Redo for the whole window, acting on the pane the DM works in.** `ControlHub` owns a `QUndoGroup`. Its
  active stack is the active frame's undo history (`CampaignObjectFrame::getUndoStack`): the same frame the editor
  controls are bound to (`ControlHub::setActiveFrame`). A frame announces a new history with
  `CampaignObjectFrame::undoStackChanged` (via the protected `setUndoStack`), for example when it opens another entry,
  and nullptr when it has none.
- **The controls.** `MainWindow::setupUndoRedo` wires the `btnUndo`/`btnRedo` buttons under the campaign tree (shown
  while a campaign is open, sized like Back/Forward) and window shortcuts for `QKeySequence::Undo`/`Redo` to the
  group. The tooltips name the next step (`QUndoCommand` text).
- **One history per entry, per editor.** Each editor frame keeps the histories of the entries it shows. The two panes
  (central and staging) have separate editors (`FrameHost`), so separate histories. Histories are not saved and end
  with the campaign (the frame drops an entry's history when the entry object is destroyed).
- **Text entries.** `EncounterTextEdit` gives each recently shown entry its own `QTextDocument` (swapped into the one
  `TextBrowserMargins`), so the document's own undo history survives switching entries. `UndoTextDocument::track` adds
  one `UndoTextDocument` command to the entry's `QUndoStack` for every undo step the document adds
  (`QTextDocument::undoCommandAdded`); the commands only step the document's history. So that the two histories never
  drift apart, everything that undoes goes through the stack: `TextBrowserMargins` routes the undo/redo keys and the
  context menu's Undo/Redo to it.
  - A document is shown again on return only if all its edits were stored and the entry's text is unchanged;
    otherwise it is loaded again. Loading (`setHtml`: entry switch with a stale document, external change of a linked
    file, Translate, Code) starts a new text history; the `[[link]]` formatting done while loading is not an undo step.
    A history of text steps only is cleared. If it also holds layer steps (Edit Layers; a removed layer lives only in
    its step), it stays: `UndoTextDocument::invalidateSteps` marks the old text steps stale (a generation property on
    the document), and a stale step does nothing, goes obsolete and passes the Undo or Redo on to the next step
    (queued), so one key press is still one visible change. (Fixed 2027-01-01 after the independent review: a reload
    used to clear the whole history and delete removed layers for good.)
  - The 20 most recently shown entries keep their documents (`ENTRY_DOCUMENT_LIMIT`).
  - The Player's Window gets a clone of the document (`createPublishDocument`), so laying it out never adds undo steps.
- **The campaign tree** (2026-12-31, plan phases 0–1). `ControlHub` also owns a campaign stack
  (`getCampaignUndoStack`), active while the tree has the focus (`MainWindow::handleFocusChanged`: focus in the tree →
  campaign stack, focus in a `CampaignObjectFrame` → the frame's stack, anything else keeps the choice). Tree steps give
  the tree the focus (`MainWindow::showTreeChange`), so Ctrl+Z right after one undoes it.
  - The last step decides too: `UndoSupport::push` tells `ControlHub` (`setPushObserver` → `handleStepPushed`) which
    history got a step, and a step on the campaign stack or on the active frame's stack makes that one active. Ribbon
    and toolbox controls never move the focus into the entry, so without this Ctrl+Z after them undid a tree step (fixed
    2027-01-01 after the second review).
  - Cleared in `MainWindow::deleteCampaign`, before the campaign is deleted: the entries its steps keep may still refer
    to it (fixed 2027-01-01 after the first review).
- **Keys** (`MainWindow::setupUndoRedo`, `eventFilter`):
  - The Ctrl+Z / Ctrl+Y shortcuts do nothing while a mouse button is held: a drag on the map is recorded when it ends
    and the map holds on to the item under the mouse, so undoing in the middle of it could delete that item, or break
    the fog history (the stroke is on the layer's stack before its proxy is on the battle's). Fixed 2027-01-01.
  - A field that takes the keys itself (`QLineEdit`, a spin box, `QTextEdit`, `QPlainTextEdit`; character sheets,
    the combat tracker, the toolbox) keeps them while it has typing of its own to undo or redo; with none, the
    application event filter leaves the keys to the window's shortcut, so they act on the entry's history. The text
    editor passes them to the history itself (`TextBrowserMargins`). Fixed 2027-01-01.
- Steps (`undocampaignobject.cpp`):
  - `UndoTreeAttach` adds or deletes an entry. A deleted entry is detached (`removeObject`) and kept alive by the step,
    so undo re-attaches the very same object at the same row; the step deletes it when it leaves the history.
    Detaching emits `campaignObjectDestroyed` for the entry and everything below it, so watchers behave as before the
    change (a battle drops a deleted character's combatant; undo doesn't give it back). The delete confirmation is
    only asked for entries with tree entries below them (user decision U6).
  - `UndoTreeMove` records a drag in the tree (`CampaignTreeModel::objectDropped`, pushed once the drop is done).
  - `UndoObjectValue` (generic: id, setter, old and new value) for rename and icon.
  - `CampaignObjectBase::removeObject` now disconnects the object from its old parent, like `addObject`, so a
    re-attached entry doesn't report changes twice.
- **Battles and maps: what's on the map** (2026-12-31, plan phase 2). The history belongs to the battle entry, not to
  the frame: `UndoSupport::getEntryStack(battle)` (a `QUndoStack` child of the entry, made on first use), set by
  `BattleFrame::setBattle`. So it follows the battle between the panes and across entry switches, and ends with the
  campaign. Steps (`undobattle.cpp`) hold their objects by `QPointer` (the same objects come back, not copies):
  - `UndoBattleMove`: positions and rotations before and after one mouse gesture. `BattleDialogGraphicsScene` emits
    `mouseGestureStarted`/`mouseGestureFinished` at the top of its press and release handlers; the frame snapshots every
    token, effect and marker on the press and pushes what differs on the release (`handleGestureStarted`/`Finished`).
    No per-item hooks, so every way of moving (drag, right-drag rotation, linked objects, snapping) is covered. Linked
    objects move each other, so a step places in passes until everything is where it belongs.
  - `UndoBattleObjects`: adds or removes tokens and effects. Removed objects are detached from their token layer
    (`LayerTokens::removeCombatant`/`removeEffect`, which don't delete) and owned by the step until it leaves the
    history; re-attached to the same layer (or the first token layer) and group. Adds made in one go (several monsters,
    a duplicated selection) become one step: `BattleFrame::recordAddedObject` collects them until the event loop runs
    (`flushAddedObjects`). Removal goes through `BattleFrame::removeObjectsUndoable` (token **Remove**, the scene's
    effect delete, now a signal `effectsRemoveRequested`, and Apply & Delete).
    - Since phase 4 the step also handles **initiative events** (detached with `BattleDialogModel::takeInitiativeEvent`,
      which doesn't delete; re-added with `appendInitiativeEvent`; adding one is recorded by
      `BattleFrame::recordAddedInitiativeEvent`), puts every object back at its **initiative-list index**
      (`restoreOrder`, lowest index first, `moveCombatant`), and keeps the **links**: at detach it notes what the object
      followed and which tokens/effects followed it, clears its own link while the layer still handles the
      connection, and hands the followers to what it followed (as deleting does); attach links everything back
      (`restoreLinks`, newest removal first).
  - `UndoBattleMarker` (add/delete; `BattleDialogModel::takeMarker` detaches without deleting) and
    `UndoBattleMarkerEdit` (the marker's data before and after its dialog). A marker that comes back gets its graphics
    item from `BattleFrame::syncMarkerItems` (on `markersChanged`).
  - After any step, `BattleFrame::handleUndoIndexChanged` rebuilds the initiative list if it no longer matches the model.
- **Battles and maps: fog** (2026-12-31, plan phase 3). `LayerFow`'s own `QUndoStack` stays the fog data: every action
  up to `index()` is saved (no limit), actions below the last done fill are skipped (`challengeUndoStack`, worked out
  again on every save, so undoing a fill saves the actions before it again; it used to keep them flagged). The
  battle stack gets one proxy step per action, `UndoBattleFow`, pushed by `BattleFrame::handleFowActionAdded` on
  `BattleFrameMapDrawer::fowActionAdded` (brush strokes at mouse release, since the path is pushed to the layer at the
  press). The proxy calls the layer stack's `undo()`/`redo()` only while its action is the layer's last done (or next)
  one, else it goes obsolete. Loaded actions have no proxy, so fog from earlier sessions can't be undone (user
  decision U2).
  - **Fast undo:** an action painted live (`UndoFowBase::redo`, `UndoFowPath::addPoint`, between
    `LayerFow::beginLiveAction`/`endLiveAction`) keeps the 128 px tiles of `_imageFow` it paints over, taken before
    the paint (`backupRegion` in each `paintFoW*`; not while `_batchProcessing`). `undoPaint` pastes them back. Fills
    keep none: their undo replays from the last fill before them (`applyPaintTo(target, startIndex)`). Backups stay
    valid after a replay because replay is deterministic.
  - **Backups are small** (changed 2026-12-31 after the user pointed out that raw tiles fill memory fast): every fog
    pixel is the fog colour at some alpha, so `UndoFowBase::encodeTile` keeps a tile of one value as that value (the
    usual case: a stroke over plain fog or plain reveal), and other tiles as an alpha → pixel table plus one alpha byte
    per pixel, zlib level 1. Exact; a tile where alpha doesn't decide the pixel falls back to compressed raw pixels.
    Smoke check `fow_undo_backups`: a stroke across a 900×600 fog keeps 600 bytes, a cover stroke over soft edges
    about 6 KB (raw tiles: about 1.6 MB).
  - **Backups live only while undoable:** `UndoBattleFow`'s destructor (the step leaves the 50-step history) calls
    `LayerFow::releaseBackup`. Steps and actions are matched by `UndoFowBase::getSerial`, not by pointer, so a new
    action at a deleted one's address is never mistaken for it. Safety budget `FOW_UNDO_BACKUP_BUDGET_BYTES` (32 MB of
    compressed backups per layer), oldest dropped first (the action then undoes by replay). Dropped on `initialize`
    (new image) and on a settings change (`applySettings`).
  - A settings change replays the actions (`applyPaintTo(index)`) instead of refilling the image, which used to lose
    the revealed areas until the next load. Since phase 5 it is undoable (below) and marks the battle dirty (it never
    did before, so a colour change alone wasn't saved).
- **Battles and maps: drawings** (2026-12-31, plan phase 3). `LayerDraw` no longer has a stack (its
  `UndoDrawAddObject` stack was never reachable). `LayerDrawEngine` emits `objectAdded` after a drawing is finished and
  `objectsRemoveRequested` for the eraser and the Delete key; `BattleFrame` pushes `UndoBattleDraw` (add or remove;
  removed drawings are owned by the step and re-inserted at their index). With nothing connected (the smoke tests) the
  engine removes and deletes them itself. Removing a drawing from `LayerDrawState` also removes its DM graphics item
  (`LayerDraw::handleObjectRemoved`); it's recreated when the drawing comes back. Moving drawings is part of
  `UndoBattleMove` (the gesture snapshot includes every drawing on every drawing layer).
- **Battles: combat state** (2026-12-31, plan phase 4). Not one hook per action but a **watcher with snapshots**, like
  the gesture snapshot for moves: there are too many ways to change combat values (tracker widgets, context menu,
  dialogs, rules, the template rows) to wrap each.
  - `BattleCombatState` (`undobattle.h`) captures per combatant: initiative, shown/known/done, the override hash
    (minus `dmh:moved`), hit points, conditions, and for monsters the legendary count and resource counters; plus
    the initiative order, the active combatant and each group's name and initiative. `reduce(before, after)` keeps
    only what differs among combatants present in **both** (adding and removing combatants is `UndoBattleObjects`'
    business; an active-combatant change that involves a combatant in only one of the states is dropped).
    `restore` sets overrides first, then the typed setters where values differ, hit points last (depending on the
    ruleset they're an override already), then the order (`setSortPosition` + `sortCombatantsBySortValue`, only the
    remembered combatants' places are refilled), then the active combatant.
  - `BattleFrame` keeps a **rest snapshot** (`_combatRest`, taken on `setBattle`). `scheduleCombatCheck` (model
    `dirty`, `activeCombatantChanged`, `initiativeOrderChanged`, `combatantListChanged`, `groupChanged`, and per
    combatant `conditionsChanged`, monster `dataChanged`/`resourceCountChanged`) queues one `commitCombatChange`;
    it compares rest with now, pushes `UndoBattleCombat` (after the fact: the first redo does nothing) if anything
    differs, and makes now the rest. Ignored while a step runs.
  - **Names:** `CombatActionScope` around Roll, Sort, Top, Next, Damage, Heal and Edit Conditions names the step and
    keeps everything the action changes in one step, also across its dialogs (a check queued meanwhile waits for the
    scope to end); earlier pending changes are committed first under their own name. Inner scopes (Roll calls Sort)
    join the outer one. Without a scope the name comes from the change ("Change Hit Points of %1", "Reorder
    Initiative"...).
  - **Merging:** unnamed steps that change the same fields of the same single combatant within
    `UndoSupport::MERGE_WINDOW_MS` merge (spin box arrows); back to the start → obsolete.
  - `handleUndoIndexChanged`: after an undo/redo (not a push, `UndoSupport::isPushing`) it re-syncs the tracker
    (`syncCombatWidgets`: order, active flags, widgets and token icons) and takes the rest snapshot again. After a
    push the rest is taken again only if no combat check is waiting and no action is running.
  - Not covered: the moved distance, grouping/ungrouping (dissolving deletes the group), and values in tracker rows
    that belong to the monster/character sheet (`CombatantTemplateFrame` has no undo stack). A character's hit
    points live on the `Characterv2`, so a combat undo changes the sheet too.
- **Character sheets** (2026-12-31, plan phase 4). `TemplateFrame::handleEditBoxChange`, `handleAddResource` and
  `handleRemoveResource` record the key's stored value before and after (`TemplateObject::getStoredValue` /
  `restoreStoredValue`: the raw `QVariant`, so booleans and lists survive; a list entry's field records the whole list)
  into `getTemplateUndoStack()` (default nullptr: the bestiary, spellbook and combatant rows stay as they were).
  `CharacterTemplateFrame` returns the character's entry stack (not while it fills its fields, `_reading`) and shows
  the values again after an undo/redo. `UndoTemplateValue` (in `templateframe.cpp`) merges edits of the same field
  within `MERGE_WINDOW_MS` (typing in a text panel). Not covered: tick-box counters (`TemplateResourceLayout` writes
  directly), conditions, pictures, D&D Beyond sync.
- **Battles and maps: layers and effect settings** (2026-12-31, plan phase 5). On the battle's entry stack; steps in
  `undolayer.cpp` and `undobattle.cpp`.
  - `UndoLayerAttach` adds or removes a layer. A removed layer is **detached** (`LayerScene::detachLayer`: like
    `removeLayer` but no `aboutToDelete`, no delete; DM items are uninitialised) and kept by the step; undo re-inserts
    the same layer at its index. The step deletes it (`aboutToDelete` + `deleteLater`) when it leaves the history while
    detached.
    - Player GL objects: they belong to the renderer of the moment, which may be deleted (another entry published, the
      Player's Window closed) before the layer comes back. So `detachLayer` lists a layer that has them, and the scene
      releases them at its next GL call (`LayerScene::releaseDetachedLayersGL`, from `playerGLPaint` and
      `playerGLUninitialize`). A layer put back before that, with the same renderer, keeps them. (Fixed 2027-01-01
      after the independent review: undoing a removal after the renderer changed used freed memory.)
    - Tokens: the battle deletes the tokens and effects still on a removed token layer
      (`BattleDialogModel::handleLayerRemoved`, which also runs for a detach). So `UndoLayerAttach` takes them off
      first, in an inner `UndoBattleObjects` it owns, and puts them back after the layer (`takeObjects`; fixed
      2027-01-01: undoing the addition of a token layer deleted the tokens put on it since).
    Removing a token layer in the Layers dialog is one parent `QUndoCommand` with two children: `UndoBattleObjects`
    (remove the objects; done first, undone last) and `UndoLayerAttach`, whose own inner step then finds no objects. Adds are recorded in the
    Layers dialog, `MainWindow::handleAddMapLayer` and the layers the frame offers or makes
    (`BattleFrame::recordAddedLayer`: image file, party layer, token layer, drawing layer).
  - `UndoLayerOrder`: the Layers dialog's up/down buttons (`LayersEditDialog::moveSelectedLayer`).
  - Row properties (name, visibility, link, opacity, position, size): a **watcher** in `LayersEditDialog`, like the
    combat watcher. `_propertyRest` (a `LayerProperties` per layer, taken in `readScene` and after each step) is
    compared with now in a queued `commitPropertyChanges` after any of the frame's change signals, and on `done` and in
    the destructor. `UndoLayerProperties` holds a list of (layer, before, after), so a link that hides several layers
    is one step. Single-layer steps that change only opacity, only position or only size merge within
    `MERGE_WINDOW_MS` (`MergeId_LayerProperties`); back to the start → obsolete.
  - Layer settings: `Layer::getSettingsState`/`restoreSettingsState` (a `QVariantMap`; default empty) per type: blank
    colour, effect and particle values, fog colour/texture/scale (`LayerFow::applySettings` replays the fog and drops
    its backups), image file and colorize filter, video file, effect-video transparency and colorize.
    `LayersEditDialog::editLayerSettings` (the row's settings button now emits `LayerFrame::settingsRequested`) takes
    the state before and after `editSettings` and pushes `UndoLayerSettings` if they differ. Chosen instead of the
    plan's `clone()` because clones copy far more than the dialog changes (fog actions, images).
  - `UndoBattleChangeLayer`: **Change Layer...** moves tokens/effects (replaces `moveCombatantToLayer` and
    `moveEffectToLayer`); notes each object's layer, initiative index and links before moving, and undo puts all three
    back (the move itself used to drop the followers' links).
  - `UndoBattleEffectEdit`: `BattleDialogGraphicsScene::editItem` emits `effectsAboutToBeEdited`/`effectsEdited` around
    the dialog for every effect it edits; `BattleFrame` keeps clones before and after (`effectSignature`, the effect's
    XML, decides whether anything changed). Apply uses the effect's own `getEffectEditor()->copyValuesFromSettings` from
    the clone (the object video effect, which has no editor for that, uses its setters), then tip and item rotation.
  - `BattleFrame::handleUndoIndexChanged` also re-sends the layer list (`setLayers`) after an undo/redo.
  - Since phase 6 a video layer's sound and loop buttons are row properties too (`LayerProperties::playAudio`/`looping`,
    `Field_Audio`; the dialog watches `LayerFrame::playAudioChanged`/`loopingChanged`), and a text entry's Layers
    dialog gets the entry's text history (`EncounterTextEdit::editLayers`), so its layer steps sit between the text
    steps. The selected layer is not undoable: it's a choice of where to work, like view state.
- **Grid, party token and other entries' settings** (2026-12-31, plan phase 6).
  - **Grid and party token** (battle entry stack): ribbon/toolbox changes go through `BattleFrame` setters
    (`setGridScale`, `setGridAngle`, `setGridType`, `setXOffset`, `setYOffset`, `setGridWidth`, `setGridColor`,
    `setSnapToGrid`, `setGridDistance`; `setParty`, `setPartyIcon`, `setShowParty`), which take the layer's
    `getSettingsState` before the change and call `recordLayerSettings` after: an `UndoLayerSettings` with a step name
    and `mergeable` set, so steps of the same layer and name within `MERGE_WINDOW_MS` merge (`MergeId_LayerSettings`;
    back to the start → obsolete). Nothing is pushed when nothing changed, so the ribbon showing a value (its echo)
    adds no step. `LayerGrid::getSettingsState` = the whole `GridConfig`; `LayerTokens::getSettingsState` = party id,
    picture and Show Party. The grid sizer goes through `setGridScale` (one step). A battle without a grid layer keeps
    its scene scale outside the history. Turning on Show Party where there's no token layer adds a **Party** layer: that
    is its own step (Add Layer) before the Show Party step. `handleUndoIndexChanged` re-sends the grid config to the
    ribbon, re-applies the measuring scale and calls `applyWorldMapSettings` (the one place that tells the ribbon the
    party state).
  - **Display filters** (battle entry stack, found in the app check): **Show Living**, **Show Dead**, **Show Effects**
    and **Movement** are saved battle settings (they mark the campaign changed). `bindModelControls` routes the
    buttons to `BattleFrame::setDisplayFilter`, which pushes an `UndoObjectValue` on the battle's model (its setter
    applies the value when pushed); the model's `show*Changed` signals set the buttons, so an undo shows on them.
    The initiative display type on the Player's Window stays out (Player's Window state).
  - **Party token drag:** part of the move gesture (`UndoBattleMove::addPartyIcon`, positions from
    `LayerTokens::getPartyPosition`, applied with `setPartyPosition`).
  - **Party picture** (party entry stack, `PartyFrame`): `UndoObjectValue` on the party itself (lookup by the party's
    own id works because `getObjectById` matches the object it's called on). The frame reloads the picture on
    `indexChanged`.
  - **Sound track** (track entry stack, `AudioTrackEdit`): **Repeat**, **Mute**, **Volume** from the Track tab are
    `UndoObjectValue` steps (`pushTrackValue`); volume steps are mergeable (one slider drag, `MergeId_ObjectValue`).
    Volumes on the same slider step (`VOLUME_SLIDER_STEPS`) count as equal, and the ribbon now rounds instead of
    truncating, so showing a volume (0.57 → 56 before) neither changes the track nor adds a step. The frame re-sends
    the values to the ribbon after an undo/redo. The soundboard's own controls are not covered.
  - **Campaign transitions** (campaign stack): `MainWindow::showPublishTransitions` pushes an `UndoObjectValue` (type
    and duration as one list) and gives the tree the focus, like tree steps, so the next Undo acts on it.
  - `UndoObjectValue` can merge (`setMergeable`: same entry, same name, within the window).
  - Not covered (by design or left out): ruleset change (rebuilds templates), calendar/time and countdown (Legacy),
    the soundboard, a battle's measuring line colour/width/style, scene scale of a battle without a grid.
- **Rules for every step** (`undosupport.h`): every history has `UndoSupport::HISTORY_LIMIT` = 50 steps (user decision
  U7; create stacks with `UndoSupport::createStack`); push with `UndoSupport::push`, never while a step runs
  (`UndoSupport::Guard`, set in each step's undo/redo; a step pushed then is only run, not kept); steps find objects by
  id or guarded pointer and become obsolete if they're gone; steps are created where the DM acts (UI handlers), never in model setters,
  `inputXML` or replay. Steps that merge use an id from `UndoSupport::MergeId` and `MERGE_WINDOW_MS`.
- **Not covered:** see each section's list, and the plan's "Not undoable (by design)":
  [dev/plans/global-undo.md](../plans/global-undo.md) (decided 2026-12-31; all phases built the same day).

## User-facing summary

Undo and Redo (the arrows under the campaign tree, Ctrl+Z and Ctrl+Y) act on the campaign tree while it has the focus
or after a change in the tree (add, delete, move, rename, icon, publish transitions), and otherwise on the entry in the
pane you're working in, including right after a change made with the toolbox or the ribbon. They wait while a mouse
button is held. In a field with no typing of its own to undo, Ctrl+Z acts on the entry too.
Inside entries they undo changes to text entries (and their animation's layers), and on battles and maps the tokens,
effects, markers and party token (move, turn, add, remove, marker edits), the fog (each stroke, shape, Clear and Fill
since the campaign was opened) and drawings (draw, erase, delete, move), the layers (add, remove, reorder, the Layers
dialog's row values, layer and fog settings), the grid and party token settings, and effect settings; on battles the
combat (turns, rolls and sorting, damage and healing, conditions, marks, initiative events, Change Layer); on
character sheets the fields and list entries; the party picture; and a sound track's Repeat, Mute and Volume. Each
entry keeps its own history while DMHelper runs, so you can switch entries and come back to undo. Every history keeps
50 steps.

## Code

`undosupport.cpp`, `undocampaignobject.cpp`, `undobattle.cpp`, `battleframe.cpp` (`setBattle`, `handleGesture*`,
`recordAddedObject`, `flushAddedObjects`, `removeObjectsUndoable`, `handleCombatantRemove`, `handleApplyEffect`,
`addMarker`, `editMapMarker`, `deleteMapMarker`, `syncMarkerItems`, `handleUndoIndexChanged`, `handleFowActionAdded`,
`handleDrawObjectAdded`, `handleDrawObjectsRemoveRequested`, `scheduleCombatCheck`, `commitCombatChange`,
`CombatActionScope`, `resetCombatRest`, `syncCombatWidgets`, `recordAddedInitiativeEvent`, `recordAddedLayer`,
`handleItemChangeLayer`, `handleEffectsAboutToBeEdited`, `handleEffectsEdited`, `recordLayerSettings`,
`getCurrentGridLayer`, the grid and party setters), `layergrid.cpp` and `layertokens.cpp` (`getSettingsState`),
`partyframe.cpp` (`setParty`, `mouseReleaseEvent`), `audiotrackedit.cpp` (`pushTrackValue`), `ribbontabaudio.cpp`
(`setVolume`), `mainwindow.cpp` (`showPublishTransitions`), `encountertextedit.cpp` (`editLayers`), smoke check
`settings_undo`, `undolayer.cpp`,
`layerseditdialog.cpp` (`moveSelectedLayer`, `addLayer`, `removeLayer`, `editLayerSettings`, `commitPropertyChanges`),
`layerscene.cpp` (`detachLayer`), `getSettingsState`/`restoreSettingsState` in `layerblank.cpp`, `layereffect.cpp`,
`layerparticle.cpp`, `layerfow.cpp` (`applySettings`), `layerimage.cpp`, `layervideo.cpp`, `layervideoeffect.cpp`
(`applyEffectSettings`), smoke check `layer_undo`, `templateframe.cpp`
(`UndoTemplateValue`, `recordTemplateChange`), `templateobject.cpp` (`getStoredValue`, `restoreStoredValue`),
`charactertemplateframe.cpp` (`getTemplateUndoStack`, `handleUndoIndexChanged`), `battleframemapdrawer.cpp` (`fowActionAdded`),
`layerfow.cpp` (`undoPaint`, `beginLiveAction`, `backupRegion`, `enforceBackupBudget`, `restoreBackup`,
`challengeUndoStack`, `editSettings`), `undofowbase.cpp`, `undofowpath.cpp` (`addPoint`), `layerdraw.cpp`
(`handleObjectRemoved`, `findObjectToErase`, `getSelectedObjects`), `layerdrawengine.cpp` (`removeObjects`,
`commitActiveObject`),
`battledialoggraphicsscene.cpp` (`mousePressEvent`, `mouseReleaseEvent`, `deleteItem`), `battledialogmodel.cpp`
(`takeMarker`, `takeInitiativeEvent`), smoke checks `fow_undo_backups` and `combat_undo_state`,
`controlhub.cpp` (`setActiveFrame`, `setActiveUndoStack`, `setCampaignUndoActive`), `campaignobjectframe.cpp`
(`getUndoStack`, `setUndoStack`), `mainwindow.cpp` (`setupUndoRedo`, `handleFocusChanged`, `updateUndoRedoToolTips`,
`enableCampaignMenu`, `removeCurrentItem`, `addNewObjectToTarget`, `releaseTreeObject`, `showTreeChange`,
`handleTreeObjectDropped`, `handleTreeItemChanged`, `deleteCampaign`), `campaigntreemodel.cpp` (`dropMimeData`),
`undotextdocument.cpp`,
`textbrowsermargins.cpp` (`keyPressEvent`, `contextMenuEvent`), `encountertextedit.cpp` (`showEntryDocument`,
`rememberEntryDocument`, `removeEntryDocument`, `setHtml`, `updateAnchors`, `storeEncounter`).
User guide: `doc-src/users-guide/04-text.md` (Undo and redo), `01a-workspace.md` (Undo and redo), `05-maps.md`
(Markers), `06-layers.md` (Undoing layer changes, Undoing fog, Drawing), `07-encounters.md` (Undoing combat changes), `03-characters.md`
(Undoing character changes, The party page), `08-effects.md` (Move, rotate and edit effects), `07-encounters.md`
(Line up the grid), `05-maps.md` (Show the party), `10-audio.md` (Play a track), `09-player-screen.md` (Transitions).
