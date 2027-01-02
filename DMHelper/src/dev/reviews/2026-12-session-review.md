# Independent review of the 2026-12-06 to 2026-12-31 session changes

Reviewer: independent agent, 2027-01-01. The files were read as they are on disk. I used no git and did not build or run
the app. Line numbers are approximate.

**Status, 2027-01-01:** findings 1–5 were checked against the code, confirmed, and fixed. After the fixes the debug
build is clean and ctest passes: 139 checks, and `layer_undo` now covers finding 4.
- Finding 1: `LayerScene::releaseDetachedLayersGL`.
- Finding 2: `MainWindow::deleteCampaign` clears the undo history first, and `LayerTokens::_campaign` is a `QPointer`.
- Finding 3: `MainWindow::releaseTreeObject` stops publishing an entry below the removed one, with
  `PublishWindow::setRenderer(nullptr)` as the fallback.
- Finding 4: `UndoLayerAttach::takeObjects`.
- Finding 5: `EncounterTextEdit::createPublishDocument` loads the pictures on the GUI thread, and the copy has no
  resource provider.

Findings 6 and 7 were fixed the same day:
- Finding 6: `EncounterTextEdit::clearUndoHistory` keeps a history that holds layer steps, and
  `UndoTextDocument::invalidateSteps` makes the old text steps stale, so they are skipped.
- Finding 7: `StandardHandleInheritanceBlock` sets the handles back after `QProcess::start`. The stop timer kills and
  reports without waiting on the GUI thread. `stopBlocking` doesn't wait again once the process was reported stuck, and
  the runner leaves a stuck `QProcess` to the system.

The findings are ranked with the most severe first. "Confirmed" means I traced the code path end to end. "Plausible"
means the mechanism is real but I did not prove that a user can reach the trigger.

---

## 1. A removed layer keeps a dangling pointer to the old player renderer; undoing the removal can crash

- **Severity:** crash
- **Confidence:** confirmed (code path traced; not run)
- **Where:**
  - `layerscene.cpp` `LayerScene::detachLayer` (~375-403)
  - `undolayer.cpp` `UndoLayerAttach::attach` (~170-189)
  - `layerscene.cpp` `insertLayer` (~246-270)
  - `layer.cpp` `Layer::dmInitialize` (~183)
  - `layerimage.cpp` `applyPosition` (~152-167). The same `_scene->` pattern is in:
    - `layerfow.cpp` ~257
    - `layervideo.cpp` ~157 and ~321
    - `layergrid.cpp` ~144
    - `layerblank.cpp` ~115
    - `layerdraw.cpp` ~494-560
  - `layertokens.cpp` `_glScene`

**Defect.** `detachLayer` leaves the layer's player-side objects alone on purpose ("Its player side objects stay with
it"). These include `_imageGLObject`, `_fowGLObject`, the tokens and `_scene`, which is a `PublishGLScene*` that points
into the renderer (`PublishGLBattleRenderer::_scene` is a member). The renderer's `cleanupGL` calls
`LayerScene::playerGLUninitialize()`, and that function only visits layers that are still in `_layers`. A detached
layer is not visited, so it keeps:
- `playerIsInitialized() == true`;
- GL ids from the old renderer;
- `_scene` pointing at a renderer that `deleteOnDeactivation()` has deleted.

**What happens on undo.** `UndoLayerAttach::attach` calls `insertLayer`/`appendLayer`, and these call
`layer->dmInitialize(_dmScene)`. `Layer::dmInitialize` then calls `applyPosition(_position)`. Because `_imageGLObject`
is non-null, `LayerImage::applyPosition` runs `_scene->getSceneRect()` on the freed renderer.

When the entry is later published again, `LayerScene::playerGLPaint` skips `playerGLInitialize` for this layer,
because `playerIsInitialized()` is true. So the layer is never bound to the new renderer:
- `_scene` and `_glScene` stay dangling for good.
- `LayerDraw` uses `_scene->getSceneRect()` whenever a drawing is added.
- `LayerTokens` builds new tokens with `_glScene`.

**Failure scenario:**
1. Publish a map or battle with an image layer.
2. In Edit Layers, remove the image layer. This is now undoable.
3. Publish a different entry, or close the Player's Window. The battle renderer is deleted.
4. Go back to the battle and press Ctrl+Z. The removal is undone, `dmInitialize` runs, `applyPosition` runs, and the
   code reads freed memory.
5. After that, every position change, drawing or new token on that layer reads freed memory.

**Side effect.** When the step finally deletes the detached layer, its GL objects are freed with no current context
(`PublishGLBattleBackground` guards on `currentContext()`), so the textures leak.

**Fix direction.**
- On detach, either null the layer's player pointers and force a player re-initialise on re-attach, or queue the layer
  for `playerGLUninitialize()` in the renderer's next `paintGL`.
- Also have `cleanupGL` release detached layers that the entry's steps still hold.

---

## 2. The campaign is deleted before its undo history, so deleted entries are destroyed after their campaign

- **Severity:** crash
- **Confidence:** plausible (traced for one member; other raw pointers likely)
- **Where:**
  - `mainwindow.cpp` `MainWindow::deleteCampaign` (~1936-1967)
  - `undocampaignobject.cpp` `UndoTreeAttach::~UndoTreeAttach` (~162)
  - `layertokens.cpp` `cleanupDM` (~1529-1539) and `resolveCampaign` (~1949)

**Defect.** `deleteCampaign` runs `delete oldCampaign` first and only then runs
`_controlHub->getCampaignUndoStack()->clear()`. Every entry that was deleted from the tree during the session is held,
detached, by an `UndoTreeAttach`, and its destructor runs after the campaign and everything in it are gone.

One confirmed member that breaks: `LayerTokens::_campaign` is a raw `Campaign*`.
- It is set by `resolveCampaign()`, which `dmInitialize`, `playerGLInitialize` (~586) and `getParty()` all call.
- It is cleared only in `cleanupDM()`.
- `~LayerTokens` calls `cleanupDM()`, which runs `disconnect(_campaign, &Campaign::tokenHealthBarModeChanged, …)` on
  the pointer if it is non-null.

**Failure scenario:**
1. A battle's token layer still has `_campaign` set when it is detached. For example, the player side resolved it
   after the DM pane closed the battle, or a world map's party icon went through `getParty()`.
2. The DM deletes that battle from the tree.
3. The DM closes the campaign or quits.
4. `~UndoTreeAttach` runs, then `~EncounterBattle`, `~BattleDialogModel`, `clearLayers`, `~LayerTokens` and
   `cleanupDM`. The last step calls `disconnect()` on the freed `Campaign`.

Before this session a deleted entry was destroyed at once, while its campaign was alive. The undo design introduced
this ordering.

**Fix direction.**
- Clear the campaign undo stack, and drop any open frames' entry stacks, before `delete oldCampaign`.
- Also make `LayerTokens::_campaign` a `QPointer`.

---

## 3. Deleting a parent entry does not stop publishing its child; the renderer later uses freed memory

- **Severity:** crash, and wrong behaviour straight away
- **Confidence:** plausible (path traced)
- **Where:**
  - `mainwindow.cpp` `MainWindow::releaseTreeObject` (~1185-1191)
  - `publishglbattlerenderer.h:117` (raw `BattleDialogModel* _model`)

**Defect.** `releaseTreeObject` cancels publishing only when `publishId == object->getID()`. The panes are released
with `isSameOrBelow` in `PlayModeController::releaseObject`, but the publish check has no equivalent.

**Failure scenario.** The DM publishes a battle, then deletes the folder or adventure that contains it.
- **Straight away:** the pane closes, but the Player's Window keeps showing the deleted, detached battle. The Publish
  button state no longer matches.
- **Later:** once that `UndoTreeAttach` is pushed out of the 50-step campaign history, the battle and its model are
  deleted. The renderer still holds raw `_model` and `_encounter` pointers and does not listen for destruction, so the
  next `paintGL` uses freed memory.

**Fix direction.** Cancel publishing when the published object is the removed entry or any entry below it, using the
same `isSameOrBelow` test.

---

## 4. Detaching a token layer deletes its tokens, so undoing "Add Layer" can silently destroy tokens

- **Severity:** data loss
- **Confidence:** mechanism confirmed; no confirmed everyday trigger
- **Where:**
  - `layerscene.cpp` `detachLayer` (~392 `emit layerRemoved`)
  - `battledialogmodel.cpp` `BattleDialogModel::handleLayerRemoved` (~516-549)
  - `undolayer.h` (the class comment)

**Defect.** `detachLayer` emits `layerRemoved`, and `BattleDialogModel::handleLayerRemoved`, which is connected to it,
runs `delete` on every combatant and effect still on a token layer. `undolayer.h` says "the very same layer (with its
fog, drawings or tokens) comes back". That is false for tokens.

Only `LayersEditDialog::removeLayer` is safe, because its macro step runs `UndoBattleObjects` first and empties the
layer. Any other detach of a non-empty token layer destroys the tokens permanently, and redo brings back an empty layer:
- undo of an `UndoLayerAttach::Mode_Add` (Edit Layers "Add Tokens", `validateTokenLayerExists`, the party layer);
- any future `Mode_Remove` caller.

This happens whenever an object on the new layer has no live Add step above it in the history. For example, its
`UndoBattleObjects` went obsolete, it arrived by an unrecorded path, or it was added while a `Guard` was active.

**Fix direction.**
- Either don't let `handleLayerRemoved` delete objects for a detach (a separate signal, or a flag), or have
  `UndoLayerAttach` detach and keep the layer's objects itself, as the dialog's macro does.
- Correct the header comment either way.

---

## 5. The text crawl worker thread calls methods of a GUI widget

- **Severity:** wrong behaviour / possible crash
- **Confidence:** plausible
- **Where:**
  - `encountertextedit.cpp` `createPublishDocument` (~1024-1037)
  - `publishgltextrenderer.cpp` `startPreparation` (~709-753)

**Defect.** The published clone gets
`setResourceProvider([browser](url){ return browser ? browser->loadResource(...) : QVariant(); })`. The step-4 worker
thread lays out the clone and draws it (`layoutDocument`, `drawStripImage`). `QTextDocument::resource()` calls the
provider for every image the clone can't load itself, which means relative paths resolved by the browser's search
paths, and missing images every time.

So the worker thread:
- dereferences a `QPointer<TextBrowserMargins>` that the GUI thread can clear or delete at any moment (`QPointer` is
  not safe across threads);
- runs `QTextBrowser::loadResource`, which reads the widget's private `currentURL` and `searchPaths` while the GUI
  thread may be changing the browser's document or source.

The provider result isn't cached (`cachedResources` is only filled by `loadResource`), so this happens on every layout
and on every strip drawn.

The rest of the thread hand-off is sound:
- the generation counter;
- `moveToThread` from the owning thread in both directions;
- document ownership in the destructor, `cleanupGL`, the pending-document path and `finishPreparation`;
- textures made only in `paintGL`.

**Fix direction.** Resolve the image resources on the GUI thread before the job starts. One way is to copy the
browser's search paths and base URL into the clone (`setBaseUrl`, `addResource` for the images it uses), and then use
no provider that touches the widget.

---

## 6. Reloading a text entry wipes its whole undo history, including layer removals, which then become permanent

- **Severity:** wrong behaviour, with minor data loss
- **Confidence:** confirmed
- **Where:**
  - `encountertextedit.cpp` `setHtml` (~439-445, `clearUndoHistory()`)
  - `clearUndoHistory` (~1178-1186)
  - `editLayers` (~715-727)

**Defect.** A text entry's stack holds both the text steps and, through `editLayers`, the layer steps. `setHtml` calls
`clearUndoHistory()`, which runs `undoStack->clear()` on the whole stack. `setHtml` is reached from:
- `setTranslated` (the translate toggle);
- `setCodeView`;
- `updateEncounter` (the linked-file watcher);
- `readEncounter` whenever the kept document isn't reusable, which is any time it was left modified or in code view.

Clearing deletes any `UndoLayerAttach` that holds a detached layer.

**Failure scenario:**
1. In a text entry, remove a layer with Edit Layers.
2. Toggle Translate or Code View, or let the linked file change on disk.
3. The layer is now gone for good. Undo shows nothing to undo.

**Fix direction.** When the document is reloaded, remove only the `UndoTextDocument` steps, or keep the layer steps in
a stack owned by the entry (as battles do) rather than by the per-entry document.

---

## 7. The MediaMTX fix changes the app's own standard handles for good, and shutdown can block twice

- **Severity:** minor
- **Confidence:** confirmed
- **Where:** `mediamtxprocess.cpp`:
  - `stopStandardHandleInheritance` (~62-73), called from `MediaMtxQProcessRunner::start` (~115)
  - `reportSurvivedStop` (~637)
  - `stopBlocking` (~391-415)
  - the `_stopTimer` lambda (~201-209)

**Defects:**
- `SetHandleInformation(…, HANDLE_FLAG_INHERIT, 0)` is applied to the process's own stdin, stdout and stderr, and never
  undone. Any later child started with forwarded channels (for example `QProcess::ForwardedChannels`, or a helper that
  expects to inherit the console) gets invalid standard handles. Its output is lost silently.
- After a "survived stop", the runner still reports `isRunning()`. So `~MediaMtxProcess` → `stopBlocking()` runs
  `requestStop`, `wait(grace)`, `kill`, `wait(grace)` again on the GUI thread at exit.
- The timer lambda already blocks the GUI thread in `waitForFinished(_stopGraceMs)` during a normal session.

**Fix direction.**
- Clear the inherit flag only around `_process->start()` and restore it afterwards, or start the process with
  `bInheritHandles` limited to QProcess's own pipes.
- Skip the blocking wait in `stopBlocking` once the Error/survived state has been reported.

---

## Areas checked and found sound

- **`UndoSupport`:**
  - `push` with `Guard` runs and deletes the step without recording it (checked for every Add and Remove step type);
  - `isPushing`;
  - the entry stack as a child of the entry. Destruction order is safe in both orders, because all step references
    are `QPointer` and detached objects have no QObject parent.
- **Steps that own objects.** No double delete in:
  - `UndoBattleObjects` (entries are `QPointer`, and `owned` is tracked);
  - `UndoBattleDraw`;
  - `UndoBattleMarker` (the deferred `cleanupMarkerItem` is behind a `QPointer`, and the timer's context is the marker);
  - `UndoBattleEffectEdit` (owns its clones);
  - `UndoTreeAttach` (it is the only owner while the entry is detached);
  - token-layer removal as a macro (undo runs the children in reverse, so the layer comes back before its objects).
- **Dropping the oldest step at the 50-step limit** deletes only detached objects. `UndoBattleFow::~` →
  `releaseBackup` by serial is safe if the layer is gone (`QPointer`).
- **Fog (`LayerFow`, `UndoFowBase`):**
  - tiles are backed up before painting;
  - budget eviction works oldest first;
  - undo replays from the last Fill, or from the start, when there is no backup;
  - `dropBackups` runs on `initialize` (resize) and on `applySettings`;
  - the tile encode/decode size checks hold;
  - the undo index is interpreted correctly (`index()-1` during `undo()`).
- **`LayerScene::detachLayer` / `UndoLayerAttach`:** the remembered index falls back to append when it is out of
  range, and `UndoLayerOrder` checks its bounds. The issues found are finding 1 (player state) and finding 4 (tokens),
  not the index.
- **Combat watcher:**
  - the queued `commitCombatChange` has the frame as context, so it is dropped if the frame dies;
  - `_combatRestModel` is a `QPointer` and is checked against `_model`;
  - `setBattle` commits before switching;
  - `Guard` stops steps from being recorded during undo;
  - the `CombatActionScope` depth logic works;
  - `recordAddedObject` / `flushAddedObjects` use `QPointer` for the model, the stack and the objects;
  - `BattleCombatState::restore` filters out combatants that have gone.
- **Signal wiring:**
  - `_modelControlConnections` are released in `bindModelControls` and `unbindControls`;
  - every frame drops `_undoIndexConnection` on an entry change;
  - `ControlHub::setActiveFrame` unbinds, rebinds and rewires `undoStackChanged`;
  - the `QUndoGroup` stacks remove themselves when destroyed;
  - `_frameUndoStack` is a `QPointer`;
  - the `PlayModeController` swap lambda uses a `QPointer` for the entry;
  - `handleRendererDeactivated` checks the sender.
- **Per-entry documents (`EncounterTextEdit`):**
  - `QTextEdit::setDocument` does not delete documents whose parent is the browser (only the control's own), so the
    ownership is right;
  - eviction never removes the entry being shown;
  - deleting an evicted stack removes it from the `QUndoGroup`, and `ControlHub` holds it through a `QPointer`;
  - the `indexChanged` lambda is safe with stale indices.
- **`LegacyMapConverter`:**
  - the battle is built completely before anything is taken from the map;
  - markers have no parent and move cleanly;
  - layers move with `takeLayer`, which emits no `layerRemoved`;
  - the map's links are cleared before `delete map`;
  - the ID is kept, so links still resolve.
- **Rotation:** `rotatedScreenProjection` applies `R·O`, rotating in NDC, and is correct at 90/270 with transposed
  sizes. `updateInitiative` runs from the GL paths only.
- **Crawl renderer:** the thread and lifetime handling is sound apart from finding 5.

## Areas not reached (budget)

- `mainwindow.cpp`:
  - `setupUndoRedo`;
  - `showPublishTransitions`;
  - the Ctrl+Z routing between the tree stack and the frame stack (`setCampaignUndoActive`).
- `framehost.cpp` and `stagingpanelframe.cpp` beyond the lambdas; `workspaceframe.cpp`.
- `ControlGroupManager`: whether a reparented ribbon widget can outlive its controller or be used by it at shutdown (I
  read it only briefly).
- `campaign.cpp` version writing; `objectimportworker.cpp`; `newentrydialog.cpp`; `mapselectdialog.cpp`.
- The caches (`layerimage`, `layervideo`, `layerparticle`, the `publishbuttonribbon` icon cache) and whether they go
  stale.
- `charactertemplateframe` / `templateobject` `restoreStoredValue`; `partyframe`; `audiotrackedit` value steps.
- The `.ui` files the scripts edited, and theme/dark mode.
- The network share UI; `entryswitchprofiler` cost when it is off; `unselectedpixmap`; `combatantwidget` painting.
- macOS-specific paths.
