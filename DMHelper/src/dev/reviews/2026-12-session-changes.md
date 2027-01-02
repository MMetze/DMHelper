# Changes made 2026-12-06 to 2026-12-31: list for independent review

This file lists every change an AI agent made to `DMHelper/src` in one long working session (2026-12-06 to
2026-12-31). It is for a separate reviewer who looks for bugs and crashes in those changes. Nothing here has been
committed. The working tree holds all of it.

Compiled 2026-12-31 from the session transcript, its 26 compaction summaries and its tool log. The tool log covers
changes made through the Edit and Write tools. Changes made by scripts are listed in
[Script-made changes](#script-made-changes). Line numbers are approximate: they come from the time of the change and
have moved since.

## Ground rules for the reviewer

- **No git.** `CLAUDE.md` forbids every git action, read-only ones included (status, diff, log, blame). Read the
  files as they are now. Where this list says something was removed, look for the code that replaced it.
- **The rules the code must follow** are in `CLAUDE.md`. These matter most for a bug hunt:
  - OpenGL calls only in functions with "GL" in the name.
  - libvlc callbacks run on VLC's thread and must not touch Qt GUI objects.
  - `dirty()` means unsaved data changed; `changed()` is visual only. Never emit `dirty()` in a constructor or
    `inputXML()`.
  - No magic numbers: named constants at the top of the `.cpp`.
  - `*.ui` files are edited in Qt Designer only. Several were changed by script in this session (listed below)
    and then re-saved by the user in Qt Designer.
- **Build** (from `DMHelper/src`, in PowerShell; `windows-debug` is an ARM64 preset):

  ```powershell
  $vs='C:\Program Files\Microsoft Visual Studio\18\Community'
  Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
  Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=arm64 -host_arch=arm64' | Out-Null
  & "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build --preset windows-debug
  & "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe" --test-dir ../out/build/windows-debug --output-on-failure --timeout 300
  ```

  `LNK1168` at link time means a DMHelper.exe is running; it is not a code error.
- **Last known state (2026-12-31, late):** the debug build is clean; ctest passes (one test that runs 139 smoke
  checks; the report is `out/build/windows-debug/health-resources.json`). The docs build and check report 0 errors
  and 0 warnings.
- **Test data:** the campaigns in the user's `testdata` folder are version 3.0. Opening one offers to convert it,
  and autosave then rewrites it. Test on copies.

## Where to look hardest

These are the places where a crash or data loss is most likely. Each links to its section below.

1. **Text crawl preparation off the GUI thread** ([details](#crawl-renderer)).
   - `PublishGLTextRenderer` moves a `QTextDocument` to a worker `QThread`, lays it out and paints strip images
     there, then moves it back.
   - Check:
     - whether `QTextDocument` layout and painting with fonts and images is safe off the GUI thread here;
     - the generation counter that drops stale results;
     - who deletes a document in every path (destructor, `cleanupGL`, a new document arriving mid-job,
       `finishPreparation`);
     - that `paintGL` is the only place textures are made.
2. **Undo steps that own detached objects** ([details](#general-undo-phases-06)).
   - Removed tokens, effects, markers, layers, tree entries and drawings are kept alive by the undo step and deleted
     by its destructor while detached.
   - Check:
     - double deletes (the step and a parent both own an object);
     - use after free when a battle, campaign or layer is closed or deleted while its stack still holds steps;
     - `QPointer` use and null checks;
     - what happens when the 50-step limit drops the oldest step.
3. **`LayerScene::detachLayer`** and `UndoLayerAttach`: a layer removed without `aboutToDelete`, then
   re-inserted at a remembered index that may no longer be valid.
4. **Fog backups** (`LayerFow`, `UndoFowBase`, `UndoBattleFow`): tile backups, budget eviction, replay from the
   last Fill, `releaseBackup` by serial when a step is destroyed.
5. **Combat snapshot watcher** (`BattleFrame::scheduleCombatCheck` / `commitCombatChange` with
   `BattleCombatState`): a queued commit that may run after the model or a combatant is gone; recursion while undo
   restores state; Guard scoping.
6. **Signal wiring when switching entries.** These include `_modelControlConnections`, `_undoIndexConnection`
   (several frames), `ControlHub` bind and unbind, and the `FrameHost` / `PlayModeController` publish swap.
   - Check that every connection is dropped when the frame changes entry.
   - Check that lambdas capturing `this` or a model pointer can't outlive them.
7. **Map → battle conversion** (`LegacyMapConverter`, campaign file version 3.1): older campaign files are
   converted on load. Check the failure paths and that nothing is lost or left pointing at removed objects.
8. **Player window rotation** ([details](#rotation)): new projection code in the GL renderers.
9. **MediaMTX** (`mediamtxprocess.cpp`): Windows standard handles are made non-inheritable at sidecar start, and
   there is a new "survived stop" error state.
10. **Per-entry text documents** (`EncounterTextEdit`): each entry keeps its own `QTextDocument` and undo stack, up
    to `ENTRY_DOCUMENT_LIMIT` (20). Check eviction while a document is published or its stack is the active one in
    the `QUndoGroup`.

## Deleted files

All were also removed from `CMakeLists.txt`.

| Files | When | Replaced by |
|---|---|---|
| `mapframe.cpp/.h/.ui`, `mapframescene.cpp/.h` | 12-09 (phase 5c) | Maps are battles now (`BattleFrame`) |
| `publishglmaprenderer.cpp/.h` | 12-09 | `PublishGLBattleRenderer` |
| `ribbontabmap.cpp/.h/.ui` (the old one) | 12-09 | Battle ribbon tabs; a new `ribbontabmap` was created on 12-29 (below) |
| `layerdrawtooldialog.cpp/.h/.ui` | 12-29 | Draw tool settings in the View ribbon (`LayerDrawToolSettings`) |
| `undodrawaddobject.cpp/.h` | 12-31 | `UndoBattleDraw` in `undobattle.cpp` |

Check that no code still refers to these names. Also check that nothing loads the removed `.ui` forms at runtime.

## New files

All `.cpp`/`.h` files below are in `CMakeLists.txt`.

| File(s) | Purpose |
|---|---|
| `legacymapconverter.cpp/.h` | Converts old Map entries into battles on campaign load (file version 3.1) |
| `networkshareframe.cpp/.h/.ui`, `shareqrdialog.cpp/.h/.ui` | Network share options page and QR code dialog |
| `controlhub.cpp/.h` | Owns the ribbon tabs; binds them to the active frame; owns the campaign undo stack and the `QUndoGroup` |
| `framehost.cpp/.h` | One set of editor frames per pane (central and staging) |
| `stagingpanelframe.cpp/.h/.ui` | The sliding staging panel in PLAY mode |
| `playmodecontroller.cpp/.h` | PREP/PLAY switching; which entry is central and which is staged |
| `entryswitchprofiler.cpp/.h` | Timing tool, enabled by `--profile-entries` in `main.cpp` |
| `ribbontablegacy.cpp/.h/.ui` | Legacy ribbon tab (Battle Statistics and older tools) |
| `flowlayout.cpp/.h` | Wrapping layout for ribbon groups |
| `toolboxgroupframe.cpp/.h/.ui` | A titled ribbon group |
| `controlgroupmanager.cpp/.h` | Reparents ribbon groups into the toolbox and orders them, with separators and leads |
| `ribbontabmap.cpp/.h/.ui` (new, 12-29) | Map tab in the simplified ribbon |
| `undosupport.cpp/.h` | `HISTORY_LIMIT` 50, `Guard`, `push`, `getEntryStack`, merge ids, `isPushing` |
| `undocampaignobject.cpp/.h` | `UndoObjectValue`, `UndoTreeAttach`, `UndoTreeMove`, `UndoTreeTarget` |
| `undobattle.cpp/.h` | Battle steps: move, add/remove objects, markers, fog, drawings, combat state, layer change, effect edit |
| `undolayer.cpp/.h` | Layer add/remove, order, properties and settings steps |
| `undotextdocument.cpp/.h` | Text entry undo step wrapping the document's own undo |
| `resources/ui/combatant5e.ui`, `combatant-daggerheart.ui` | Combatant templates, regenerated |
| `data/icon_initiativenone.png`, `icon_initiativeicons.png`, `icon_initiativenames.png`, `icon_initiativepcnames.png` (each also in `data/dark/`) | Four initiative display icons, in `.qrc` |
| `dev/architecture/undo.md`, `dev/architecture/player-window-text.md`, `dev/plans/global-undo.md` | Decision records and plan |
| `docs-project/VERIFY-MARKERS.md` | List of open review markers in the guides |

## Script-made changes

These were made by Python or PowerShell scripts in the scratchpad, so they don't appear in the file table at the
end. The scripts are gone; the results are in the tree.

- **Parchment background removed (12-13).**
  - The parchment stylesheet was stripped from about 112 `.ui` files.
  - Matching palette blocks were removed from 10 `.cpp` files, after `setupUi` (for example `aboutdialog.cpp`,
    `characterframe.cpp`).
  - The parchment images were removed from the `.qrc`.
  - `BattleDialogGraphicsView::drawBackground` was removed.
- **Ribbon compaction (12-13).** All ribbon `.ui` files were compacted (button sizes, tooltips prefixed with group
  labels).
- **Ribbon restructure (12-29).** `restructure_ribbon_ui.py` rewrote `ribbon*.ui`, `publishbuttonribbon.ui`,
  `mainwindow.ui` and `battleframe.ui` into toolbox groups.
- **Extra vertical layouts removed (12-31).**
  - `unwrap_vbox.py` removed 78 single-button `QVBoxLayout` wrappers from 11 files: `publishbuttonribbon.ui` and
    the 10 `ribbontab*.ui` files (audio, battle, battlemap, battleview, campaign, file, legacy, text, tools,
    worldmap).
  - The user re-saves these in Qt Designer.
- **Dark icons (12-14/15).** 241 icons in `data/dark/` were regenerated.
- **Initiative icons (12-31).** Four new PNGs in `data/` and `data/dark/`, added to the `.qrc`.
- **Profiler includes (12-12).**
  - `#include "entryswitchprofiler.h"` was inserted into `templatefactory.cpp`, `combatanttemplateframe.cpp` and
    `combatantwidget.cpp`.
  - `EntrySwitchProfiler::Scope` lines were inserted into `framehost.cpp`.
- **Plists (12-14, approved by the user).** `NSRequiresAquaSystemAppearance` was removed from the plists in
  `bin-macos64/` and `bin-macosarm/`.

Risk: the `.ui` edits were made outside Qt Designer. If the user hasn't re-saved one yet, it may still contain
layout leftovers: an empty layout, a dangling spacer or a duplicate object name. The `uic` build catches only some
of these.

## Changes by area

Areas are in rough date order.

### Battle frame, initiative panel and workspace (12-06 to 12-12)

- **`battleframe.cpp/.h`**
  - Party setters.
  - The initiative panel collapses (`limitInitiativeWidth`, `moveInitiativeViewState`).
  - `combatantgroupwidget` gains `setInitiativeVisible`.
- **`workspaceframe.cpp/.h`**
  - Edge tabs and a corner button (`setCornerButton`, `setCornerButtonAvailable`, `updateCornerButton`).
  - `setStagingPanel`.
  - `updateLayout` passes the central rect to the staging panel.
  - `updateStacking` raises staging.
- **`battledialogmodel.cpp`:** `handleLayerRemoved`.
- **Map markers:** a scale fix and oversampling for crisp marker images.
- **`unselectedpixmap.cpp`:** a crash fix for rotated, antialiased token pixmaps (12-12).
- **`combatantwidget.cpp/.h`**
  - The stylesheet was replaced by a custom `paintEvent`: active, selected and hover tints, an accent bar and a
    separator.
  - Rows are now transparent.
- **`templatefieldformat`:** separator support. The combatant templates were regenerated.

### Map → battle merge (phases 5a–5c, 12-08 and 12-09)

- **`legacymapconverter.cpp/.h`** (new): converts Map entries into battles.
- **Campaign file version 3.1:**
  - the new root element `campaign-v3`;
  - `findCampaignElement` for reading old and new files;
  - check the version handling in `campaign.cpp` and `mainwindow.cpp`.
- **`layerscene.cpp`:** `takeLayer`.
- **`layerreference.cpp`:** `LayerReference::replaceReferenceObject`.
- **`objectimportworker.cpp`:** handles the new structure.
- **`encounterbattle.cpp/.h`:** map media methods.
- **`mapselectdialog.cpp`:** rewritten.
- **`newentrydialog.cpp/.h`:**
  - `createMapBattle`: Map and Media entries are battles with a picture layer (plus FoW for Map), no token layer
    and initiative None;
  - `_referenceMap` is now an `EncounterBattle*`;
  - blank maps can be created from New Entry (12-30).
- **`mainwindow.cpp`:**
  - the Map frame, Map ribbon and `connectBattleView` were removed;
  - `closeCampaign` returns to PREP;
  - a default party icon.
- **`mapmarkergraphicsitem.cpp/.h`, `layerblank.cpp`:** references to `MapFrame` and `PublishGLMapRenderer` were
  removed.

### Network share UI (12-08 and 12-09)

- **`optionsdialog`:** a share tab.
- **`publishbuttonribbon`:** share state.
- **New:** `networkshareframe`, `shareqrdialog`; a share menu.
- **`publishbuttonproxy`:** caches state.
- **`mediamtxprocess`:** see [MediaMTX hang fix](#mediamtx-hang-fix-12-31).

### PREP/PLAY layout and control hub (12-09 to 12-19)

- **New `controlhub`, `framehost`, `stagingpanelframe`, `playmodecontroller`.** Their behaviour is described in
  `dev/architecture/workspace-modes.md` and `dev/specs/prep-play-layout.md`.
- **`campaignobjectframe.cpp/.h`:**
  - `bindControls` / `unbindControls` / `refreshControls` / `addControlConnection`;
  - the signal `setLayers`;
  - the virtual `layerSelected`.
- **`encountertextedit.cpp/.h`:**
  - binds the text ribbon;
  - `connectRenderer` / `disconnectRenderer` / `handleRendererDeactivated`;
  - fixed a disconnect after the pointer was set to null in `publishClicked`.
- **`battleframe.cpp/.h`:**
  - `bindControls` / `unbindControls` / `bindModelControls` / `releaseModelControls`, with `_modelControlConnections`;
  - `handleRendererDeactivated` (checks the sender);
  - `publishClicked` deregisters the old renderer.
- **`audiotrackedit`:** `bindControls` / `refreshControls`.
- **`publishwindow`:** `getBackgroundColor` and the signal `backgroundColorChanged`.
- **`optionscontainer`:**
  - staging side and width (`stagingSide`, `stagingWidthFraction`);
  - countdown defaults;
  - `getSettingsFile` reinstalls a missing standard data file.
- **`mainwindow.cpp/.h`:**
  - Removed: all `_ribbonTab*` members, `_battleFrame`, `_characterFrame`, `_encounterTextEdit`,
    `activateObject`, `deactivateObject` and `setRibbonToType`.
  - Added: `_controlHub`, `_centralHost`, `_stagingHost`, `_stagingPanel` and `_playController`.
  - Tree selection goes through `showObject`; removing an entry goes through `releaseObject`.
- **Publish swap (12-12):** `campaignobjectframe`, `framehost`, `stagingpanelframe` and `playmodecontroller`. The
  staged entry and the published entry change places.
  - `publishswapoverlay` gains `fitRect`.
  - `peekPanel` was removed: staging keeps its place and size after Publish.
- **Phase 10:** `campaigntreeactivestack` was rewritten.
- **Phase 11:** a bestiary page in `framehost` and `playmodecontroller`. Monsters swap in `playmodecontroller`
  (12-29).

Risks:
- A frame bound to the hub while its entry is deleted.
- `releaseObject` deactivating the wrong pane.
- The renderer `deactivated` signal arriving after a frame switched entries.

### Performance work (12-13)

- **`entryswitchprofiler`** (new) and `main.cpp` `--profile-entries`. Profile scopes were added in many files.
  They do nothing unless profiling is on; check that they cost nothing when it is off.
- **Caches:**
  - `layerimage`, `layervideo` and `layerparticle`;
  - `Layer::resourceIcon`;
  - the `publishbuttonribbon` icon cache.

  Check stale cache entries after a file changes or a layer is edited.
- **`layerfow::dmInitialize`:** changes.

### Theme and dark mode (12-14 and 12-15)

- **`dmhstyle` (DMHStyle):**
  - `themedPixmap`;
  - polishes label pixmaps;
  - excludes the DMHelper logo icons on the File tab.
- **`themediconengine`:** the logo exclusion.
- **Colours:** the `campaigntree` palette; the `campaigntreeitem` publishing colour; a dark rollover colour.
- **`stagingpanelframe`:** defaults to the left side.
- **`soundboardgroupframe`:** the expand icon.

### Ruleset quick reference (12-13)

- **`rulefactory`:** `RulesetTemplate::_quickRef`, read from `quickref=""` in `resources/ruleset.xml` (set for 5e
  2014 and 2024).
- **`ruleset`:** `getQuickRefFile`.
- **`quickref`:** `readQuickRef(file)` reloads only when the file changes.
- **`mainwindow`:** `readQuickRef` runs on `campaignLoaded` and on `rulesetChanged`, and `openQuickref` returns
  early when there is no data.
- **`ribbontabtools`:** `setReferenceVisible`.

### Ribbon simplification (phase 13, 12-29 and 12-30)

- **New classes:** `flowlayout`, `toolboxgroupframe`, `controlgroupmanager` and the new `ribbontabmap`.
- **Rewritten:** `ribbontabtools`, `ribbontabfile`, `ribbontabcampaign`, `ribbontabbattleview`,
  `ribbontabbattlemap`, `ribbontabbattle`, `ribbontabworldmap` and `ribbonmain`.
- **`RibbonFrame`:** `RIBBON_BUTTON_SIZE`, `getCompactRibbonHeight` and `setStandardButtonSize`. `setButtonSizeOnly`
  was removed.
- **`controlhub`:** groups, `setCampaignOpen`, the editor tab and `getLegacyControls`. `getPublishRibbon` was
  removed.
- **Toolbox (12-30):** separators, lead areas, group order and a compact mode in `controlgroupmanager` and
  `toolboxgroupframe`.
- **`publishbuttonribbon`:** always enabled.
- **Battle Statistics** moved to the Legacy tab (12-31).
- **Grid:**
  - `gridconfig` gains `distancePerSquare`;
  - `battledialogmodel` converts the legacy distance setting;
  - the scene gains `applyDistanceScale`, and the mouse handler `setDistanceScale`;
  - `battleframe` gains `setGridDistance` plus the Sort and Clear buttons.
- **Drawing:**
  - the battle view's draw tool settings, through `layerdrawengine` `LayerDrawToolSettings` (replaces the deleted
    dialog);
  - `battleframe::validateDrawLayerExists` offers to create a Draw layer.
- **`effectline`:** removed a `registerChange` call that marked the battle dirty on open.
- **Other:** the world map default icon; Import/Export Bestiary disabled without a campaign; the active tab is kept
  when switching PREP/PLAY.

Risk: `ControlGroupManager` reparents widgets that a `.ui` file created. Check the ownership when tabs or frames are
destroyed, and check that no widget is parented twice or left dangling.

### Rotation of the Player's Window (12-30)

- **`publishglrenderer`:** `rotatedSize` and `rotatedScreenProjection`.
- **`publishglbattlerenderer`:**
  - the initiative list is rotated and positioned;
  - `paintLineTextGL` draws the distance text at a readable size.
- **`publishgloverlayrenderer`:** rotation.
- **`publishglframe`:** changes.
- **`publishglimagerenderer`:** a rotation constructor.
- **Portrait rotation plumbing:** `charactertemplateframe`, `partyframe`, `bestiarytemplatedialog`, `framehost`,
  `encountertextedit`, `mainwindow` and `publishwindow`. Overlays turn with portraits too.

Risks:
- GL calls outside GL-named functions.
- Projection maths at 90/270 degrees with odd sizes.
- The initiative list not showing at all; this happened once on 12-30 and was fixed.

### Text ribbon, text undo and crawl (12-31)

- **Text ribbon:**
  - `Context_Text` and `_textTab`;
  - `ribbonframetext` and `ribbontabtext` getters;
  - `ribbontabtext::isPasteRich`.
- **`encountertextedit`:**
  - the signal `publishRequested` and `_playWhenPublished`;
  - per-entry documents and undo stacks (`ENTRY_DOCUMENT_LIMIT` 20);
  - `editLayers` passes the undo stack;
  - an `indexChanged` lambda that emits `setLayers` for non-text steps.
- **`undotextdocument`** (new).
- **`campaignobjectframe`:** `setUndoStack` and the signal `undoStackChanged`.
- **`controlhub`:** the `QUndoGroup`.
- **`textbrowsermargins`:** changes.
- **`mainwindow`:**
  - `setupUndoRedo` (buttons, Ctrl+Z / Ctrl+Y, tooltips);
  - the buttons are shown only while a campaign is open.
- **`publishglimage`:** the `premultiplied` flag. `getUploadFormat` returns `RGBA8888_Premultiplied` when it is
  set.

#### Crawl renderer

- **`publishgltextrenderer.cpp/.h`** were rewritten in steps 1–3:
  - layout once;
  - strip textures;
  - per-refresh movement only.
- **Step 4 (the latest change)** prepares a new document off the GUI thread:
  - `setTextDocument`: if the renderer is initialised and has a valid layout and an encounter, it starts a job, or
    queues the document as `_pendingDocument` if a job is running. Otherwise it waits for any job, drops the
    results and sets `_document` directly.
  - `startPreparation`:
    - builds a `PreparedText`;
    - moves the document to a new `QThread`;
    - the thread lays out the document, scales `textPos`, draws the needed strip images, then moves the document
      back to the renderer's thread;
    - `finished` connects through a lambda that checks `_prepareGeneration`.
  - `handlePreparationFinished`:
    - waits for and deletes the thread;
    - if a document is pending, drops this result and starts again;
    - otherwise stores `_prepared`, which `paintGL` adopts with `adoptPrepared`. Textures are uploaded only there.
  - `finishPreparation` (destructor, direct sets): waits, deletes the thread, bumps the generation and deletes the
    job's document.
  - `cleanupGL` calls `adoptPreparedDocumentOnly`.
- The decision record is `dev/architecture/player-window-text.md`.

Check:
- A `QTextDocument` with images or resources from `QTextDocument::loadResource` on the worker.
- Font database use off the GUI thread.
- `moveToThread` called from a thread that doesn't own the object: the worker moves it back itself, which is
  allowed only from the object's current thread.
- The destructor running while a `finished` signal is queued.

### General undo (phases 0–6, 12-31)

All steps go through `UndoSupport::push`. Inside a `Guard` it applies the command without recording it. Each entry
has its own stack (`getEntryStack`, a child `QUndoStack` named `dmh-entry-undo`); the campaign tree has one stack in
`ControlHub`. All stacks are limited to 50 steps.

- **Phases 0–1, campaign tree:**
  - `UndoTreeAttach` removes or restores an entry at its row. `MainWindow` implements `UndoTreeTarget`
    (`releaseTreeObject`, `showTreeChange`).
  - `UndoTreeMove` undoes a drag and drop; `campaigntreemodel` emits `objectDropped`.
  - `UndoObjectValue` handles renames and icons.
  - `campaignobjectbase::removeObject` now disconnects the object from its old parent.
  - `deleteCampaign` clears the campaign stack.
  - Risks:
    - a removed entry being published or open in a pane;
    - characters restored by undo don't return to their battles (documented);
    - `announceRemoval` emits `campaignObjectDestroyed` for an object that is not destroyed.
- **Phase 2, battle objects and markers** (`undobattle`):
  - `UndoBattleMove` uses gesture snapshots from the scene's `mouseGestureStarted`/`Finished`.
  - `UndoBattleObjects` handles add and remove. Combatants and effects are detached from their layer and owned by
    the step.
  - `UndoBattleMarker` and `UndoBattleMarkerEdit`. `BattleDialogModel::takeMarker` defers `cleanupMarkerItem`
    behind a `QPointer`.
  - In `BattleFrame`: `recordAddedObject` / `flushAddedObjects` batch the add steps, `removeObjectsUndoable`, and
    `handleUndoIndexChanged` rebuilds widgets.
  - The scene's `effectsRemoveRequested` replaces direct deletes.
- **Phase 3, fog and drawings:**
  - **Fog:**
    - `LayerFow` backs up 128 px tiles before painting (`backupRegion`), within a 32 MB budget.
    - `UndoFowBase` stores the tiles compressed (uniform, alpha plane or raw).
    - Undo restores the backup, or replays from the last Fill.
    - `challengeUndoStack` was fixed, and `editSettings` replays the actions.
    - `UndoBattleFow` proxies a fog action on the battle stack by serial; its destructor calls `releaseBackup`.
  - **Drawings:**
    - `UndoBattleDraw` takes and inserts objects at their indices.
    - `LayerDraw` lost its own undo stack. `LayerDrawEngine` emits `objectAdded` / `objectsRemoveRequested`, or
      removes the objects itself if nothing is connected (the smoke test relies on that).
- **Phase 4, combat state:**
  - `BattleCombatState` captures initiative, flags, overrides, HP, conditions, monster counters, order, active
    combatant and groups.
  - `UndoBattleCombat` merges small changes to one combatant.
  - `BattleFrame` watches model signals, commits on a queued call, and names actions with `CombatActionScope`
    (Roll, Sort, New Round, Next Turn, Damage, Heal, Edit Conditions).
  - Initiative events are removed through `takeInitiativeEvent`, so undo can restore them.
  - Links between objects are restored.
  - Character sheet fields: `TemplateFrame` `UndoTemplateValue`, `TemplateObject::getStoredValue` /
    `restoreStoredValue`, and `CharacterTemplateFrame` re-reads the sheet on undo.
- **Phase 5, layers:**
  - `LayerScene::detachLayer`.
  - `Layer::getSettingsState` / `restoreSettingsState`, implemented in `layerblank`, `layereffect`,
    `layerparticle`, `layerfow` (`applySettings`, which now emits `dirty`), `layerimage`, `layervideo` and
    `layervideoeffect` (`applyEffectSettings`).
  - `undolayer`: Attach, Order, Properties (merged) and Settings.
  - `LayersEditDialog`: a property watcher, a commit in `done()` and the destructor, and removing a token layer
    as a grouped step with its objects.
  - `LayerFrame` emits `settingsRequested`.
  - `UndoBattleChangeLayer` replaces `moveCombatantToLayer` / `moveEffectToLayer`.
  - `UndoBattleEffectEdit`: effect settings are compared as XML signatures and restored from clones.
  - `BattleFrame::recordAddedLayer` covers layers created implicitly.
  - `mainwindow::handleAddMapLayer` pushes a step.
- **Phase 6, settings:**
  - Grid settings through `LayerGrid` state and `BattleFrame::recordLayerSettings` (mergeable), with step names
    per setter.
  - Party token state through `LayerTokens`; party icon moves in `UndoBattleMove`.
  - Video sound and looping through `LayerProperties` `Field_Audio`.
  - `UndoObjectValue` is mergeable.
  - Audio track Repeat, Mute and Volume (`audiotrackedit::pushTrackValue`). `ribbontabaudio` rounds the volume
    instead of truncating it.
  - Party picture (`partyframe`).
  - Publish transitions (`mainwindow::showPublishTransitions`).
- **Display filters (latest):**
  - `BattleFrame::setDisplayFilter(DisplayFilter, bool)` makes Show Living, Dead, Effects and Movement undoable
    with `UndoObjectValue` on the model.
  - The model's `show*Changed` signals update `RibbonTabBattle`, through `_modelControlConnections`.
- **Smoke tests added** (`smoketestrunner.cpp`): `fow_undo_backups`, `combat_undo_state`, `layer_undo`,
  `settings_undo`.
- **Records:** `dev/architecture/undo.md` (decision), `dev/plans/global-undo.md` (plan, 50 steps).

Check across all phases:
- A step referring to an object by raw pointer after the entry was closed. Stacks are children of their entry, so
  they die with it; check the order of destruction.
- `handleUndoIndexChanged` doing work while `isPushing()`.
- Merge windows (`MERGE_WINDOW_MS`) merging steps from different objects.
- An undo while a mouse gesture is in progress.
- Fog replay after the backup was evicted.
- Undo during PLAY while the battle is published.

### MediaMTX hang fix (12-31)

- **`mediamtxprocess.cpp`:**
  - `stopStandardHandleInheritance()` (Windows only) clears `HANDLE_FLAG_INHERIT` on the standard handles at the
    start of `MediaMtxQProcessRunner::start`, so the sidecar can't keep ctest's pipes open.
  - If the process survives `kill`, `reportSurvivedStop()` sets the Error state and the message and keeps the PID
    file.
- **`smoketestrunnerstream.cpp`:** the fake runner gains `stuck`; new check `stream_sidecar_stuck_stop`.
- **Spec:** `dev/specs/mediamtx-network-share.md`.

Check: changing the app's own standard handles globally could affect other child processes that expect to inherit
them, such as libvlc helpers.

## Docs and records changed

These are not code, but the reviewer may want them for intent:
- **`doc-src/users-guide/`:** `01a-workspace`, `02-campaigns`, `03-characters`, `04-text`, `05-maps`, `06-layers`,
  `07-encounters`, `08-effects`, `09-player-screen`, `10-audio`, `90-appendices`; also `doc-src/getting-started`
  and `doc-src/ruleset`.
- **`dev/architecture/`:** `README.md`, `undo.md`, `player-window-text.md`, `workspace-modes.md`.
- **`dev/plans/`:** `global-undo.md`, `prep-play-layout.md`.
- **`dev/specs/`:** `prep-play-layout.md` (moved from `docs/`), `mediamtx-network-share.md`.
- **`docs-project/`:** `KNOWN-ISSUES.md` (K20), `VERIFY-MARKERS.md`, and the smoke-test list.
- **`testdata/smoke/`:** one file.
- The generated `doc/` folder was rebuilt by `doc-src/build_docs.py`, not edited by hand.

## Known gaps and untested paths

- **The crawl worker** was tested once in the app, with an animated text entry edited while it scrolled. Not
  tested:
  - documents with images;
  - very large documents;
  - switching entries quickly during a job;
  - closing the Player's Window during a job.
- **macOS** builds and runs were not tested in this session. This includes the plist change, rotation and the
  theme.
- **Undo with the 50-step limit full**, and undo across a save and reload: stacks are not saved, by design.
- **Network share stage 2** (players joining as PCs) was built before this session's undo work, and no device test
  has happened since.
- The single `QObject::disconnect` nullptr warning at startup was seen and not investigated.
- 102 VERIFY markers and 8 SCREENSHOT markers in the guides are claims not yet checked in the app. See
  `docs-project/VERIFY-MARKERS.md`.

## All repository files changed through the edit tools

This table is generated from the session's tool log. Paths are relative to `DMHelper/src`.
- **Edits** counts edit operations; **Writes** counts whole-file writes.
- The table does not include changes made by scripts (above) or files deleted by shell commands. The table shows
  only `mapframe.cpp` and `publishglmaprenderer.cpp` as deleted; for every deletion, see [Deleted files](#deleted-files).

### bin-macos64/ (1)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `bin-macos64/Info.plist` | 2 | 0 | 2026-12-14 | exists |

### bin-macosarm/ (1)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `bin-macosarm/Info.plist` | 2 | 0 | 2026-12-14 | exists |

### dev/ (11)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `dev/architecture/README.md` | 10 | 0 | 2026-12-08 | exists |
| `dev/architecture/campaign-file-version.md` | 2 | 2 | 2026-12-08 | exists |
| `dev/architecture/maps-are-battles.md` | 2 | 2 | 2026-12-09 | exists |
| `dev/architecture/player-window-text.md` | 2 | 2 | 2026-12-31 | exists |
| `dev/architecture/undo.md` | 84 | 2 | 2026-12-31 | exists |
| `dev/architecture/workspace-modes.md` | 16 | 2 | 2026-12-19 | exists |
| `dev/plans/global-undo.md` | 41 | 1 | 2026-12-31 | exists |
| `dev/plans/mediamtx-network-share.md` | 4 | 0 | 2026-12-08 | exists |
| `dev/plans/prep-play-layout.md` | 22 | 0 | 2026-12-06 | exists |
| `dev/specs/mediamtx-network-share.md` | 2 | 0 | 2026-12-31 | exists |
| `dev/specs/prep-play-layout.md` | 2 | 0 | 2026-12-19 | exists |

### doc-src/ (17)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `doc-src/getting-started/getting-started.md` | 14 | 0 | 2026-12-12 | exists |
| `doc-src/ruleset/ruleset.md` | 4 | 0 | 2026-12-12 | exists |
| `doc-src/users-guide/01-install.md` | 12 | 0 | 2026-12-19 | exists |
| `doc-src/users-guide/01a-workspace.md` | 40 | 1 | 2026-12-19 | exists |
| `doc-src/users-guide/02-campaigns.md` | 24 | 0 | 2026-12-19 | exists |
| `doc-src/users-guide/03-characters.md` | 6 | 0 | 2026-12-31 | exists |
| `doc-src/users-guide/04-text.md` | 28 | 0 | 2026-12-31 | exists |
| `doc-src/users-guide/05-maps.md` | 13 | 1 | 2026-12-08 | exists |
| `doc-src/users-guide/06-layers.md` | 28 | 0 | 2026-12-29 | exists |
| `doc-src/users-guide/07-encounters.md` | 51 | 0 | 2026-12-08 | exists |
| `doc-src/users-guide/08-effects.md` | 4 | 0 | 2026-12-31 | exists |
| `doc-src/users-guide/09-player-screen.md` | 28 | 0 | 2026-12-12 | exists |
| `doc-src/users-guide/09a-share-on-network.md` | 16 | 0 | 2026-12-08 | exists |
| `doc-src/users-guide/10-audio.md` | 8 | 0 | 2026-12-29 | exists |
| `doc-src/users-guide/11-reference.md` | 4 | 0 | 2026-12-13 | exists |
| `doc-src/users-guide/13-preferences.md` | 10 | 0 | 2026-12-08 | exists |
| `doc-src/users-guide/90-appendices.md` | 18 | 0 | 2026-12-30 | exists |

### docs-project/ (4)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `docs-project/KNOWN-ISSUES.md` | 44 | 0 | 2026-12-31 | exists |
| `docs-project/feature-coverage.csv` | 4 | 0 | 2026-12-29 | exists |
| `docs-project/smoke/manual-checklist.md` | 14 | 0 | 2026-12-19 | exists |
| `docs-project/ui-labels.md` | 4 | 0 | 2026-12-29 | exists |

### src code (224)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `audiotrackedit.cpp` | 10 | 0 | 2026-12-09 | exists |
| `audiotrackedit.h` | 6 | 0 | 2026-12-09 | exists |
| `battledialoggraphicsscene.cpp` | 15 | 0 | 2026-12-06 | exists |
| `battledialoggraphicsscene.h` | 5 | 0 | 2026-12-31 | exists |
| `battledialoggraphicsview.cpp` | 2 | 0 | 2026-12-13 | exists |
| `battledialoggraphicsview.h` | 2 | 0 | 2026-12-13 | exists |
| `battledialogmodel.cpp` | 22 | 0 | 2026-12-06 | exists |
| `battledialogmodel.h` | 10 | 0 | 2026-12-06 | exists |
| `battledialogmodeleffect.cpp` | 6 | 0 | 2026-12-13 | exists |
| `battledialogmodeleffect.h` | 2 | 0 | 2026-12-13 | exists |
| `battledialogmodeleffectline.cpp` | 4 | 0 | 2026-12-29 | exists |
| `battledialogmodeleffectshape.cpp` | 2 | 0 | 2026-12-29 | exists |
| `battleframe.cpp` | 290 | 0 | 2026-12-06 | exists |
| `battleframe.h` | 82 | 0 | 2026-12-06 | exists |
| `battleframemapdrawer.cpp` | 10 | 0 | 2026-12-31 | exists |
| `battleframemapdrawer.h` | 4 | 0 | 2026-12-31 | exists |
| `bestiarytemplatedialog.cpp` | 4 | 0 | 2026-12-13 | exists |
| `bestiarytemplatedialog.h` | 4 | 0 | 2026-12-13 | exists |
| `campaign.cpp` | 8 | 0 | 2026-12-06 | exists |
| `campaign.h` | 6 | 0 | 2026-12-06 | exists |
| `campaignobjectbase.cpp` | 2 | 0 | 2026-12-31 | exists |
| `campaignobjectbase.h` | 2 | 0 | 2026-12-31 | exists |
| `campaignobjectframe.cpp` | 11 | 1 | 2026-12-09 | exists |
| `campaignobjectframe.h` | 13 | 1 | 2026-12-09 | exists |
| `campaigntree.cpp` | 10 | 0 | 2026-12-13 | exists |
| `campaigntree.h` | 2 | 0 | 2026-12-14 | exists |
| `campaigntreeactivestack.cpp` | 1 | 1 | 2026-12-13 | exists |
| `campaigntreeactivestack.h` | 1 | 1 | 2026-12-13 | exists |
| `campaigntreeitem.cpp` | 2 | 0 | 2026-12-14 | exists |
| `campaigntreemodel.cpp` | 10 | 0 | 2026-12-08 | exists |
| `campaigntreemodel.h` | 4 | 0 | 2026-12-08 | exists |
| `charactertemplateframe.cpp` | 8 | 0 | 2026-12-30 | exists |
| `charactertemplateframe.h` | 6 | 0 | 2026-12-30 | exists |
| `combatantgroupwidget.cpp` | 8 | 0 | 2026-12-12 | exists |
| `combatantgroupwidget.h` | 2 | 0 | 2026-12-12 | exists |
| `combatantrolloverframe.cpp` | 10 | 0 | 2026-12-13 | exists |
| `combatantrolloverframe.h` | 2 | 0 | 2026-12-13 | exists |
| `combatanttemplateframe.cpp` | 4 | 0 | 2026-12-12 | exists |
| `combatantwidget.cpp` | 6 | 0 | 2026-12-13 | exists |
| `combatantwidget.h` | 2 | 0 | 2026-12-13 | exists |
| `combatantwidgetbase.cpp` | 4 | 0 | 2026-12-12 | exists |
| `combatantwidgetbase.h` | 2 | 2 | 2026-12-12 | exists |
| `conditionseditdialog.cpp` | 4 | 0 | 2026-12-13 | exists |
| `controlgroupmanager.cpp` | 63 | 1 | 2026-12-29 | exists |
| `controlgroupmanager.h` | 36 | 1 | 2026-12-29 | exists |
| `controlhub.cpp` | 68 | 1 | 2026-12-09 | exists |
| `controlhub.h` | 27 | 1 | 2026-12-09 | exists |
| `dmconstants.h` | 2 | 0 | 2026-12-13 | exists |
| `dmhstyle.cpp` | 26 | 2 | 2026-12-13 | exists |
| `dmhstyle.h` | 9 | 1 | 2026-12-13 | exists |
| `dmversion.h` | 2 | 0 | 2026-12-06 | exists |
| `encounterbattle.cpp` | 4 | 0 | 2026-12-08 | exists |
| `encounterbattle.h` | 6 | 0 | 2026-12-06 | exists |
| `encountertextedit.cpp` | 70 | 0 | 2026-12-09 | exists |
| `encountertextedit.h` | 18 | 0 | 2026-12-09 | exists |
| `entryswitchprofiler.cpp` | 77 | 1 | 2026-12-12 | exists |
| `entryswitchprofiler.h` | 19 | 1 | 2026-12-12 | exists |
| `fearframe.cpp` | 4 | 0 | 2026-12-13 | exists |
| `flowlayout.cpp` | 1 | 1 | 2026-12-29 | exists |
| `flowlayout.h` | 3 | 1 | 2026-12-29 | exists |
| `framehost.cpp` | 34 | 2 | 2026-12-09 | exists |
| `framehost.h` | 23 | 1 | 2026-12-09 | exists |
| `gridconfig.cpp` | 12 | 0 | 2026-12-29 | exists |
| `gridconfig.h` | 4 | 0 | 2026-12-29 | exists |
| `initiativeeventwidget.cpp` | 10 | 0 | 2026-12-12 | exists |
| `initiativeeventwidget.h` | 2 | 0 | 2026-12-12 | exists |
| `layer.cpp` | 6 | 0 | 2026-12-13 | exists |
| `layer.h` | 6 | 0 | 2026-12-13 | exists |
| `layerblank.cpp` | 6 | 0 | 2026-12-31 | exists |
| `layerblank.h` | 4 | 0 | 2026-12-31 | exists |
| `layerdraw.cpp` | 18 | 0 | 2026-12-31 | exists |
| `layerdraw.h` | 10 | 0 | 2026-12-31 | exists |
| `layerdrawengine.cpp` | 14 | 0 | 2026-12-29 | exists |
| `layerdrawengine.h` | 3 | 1 | 2026-12-29 | exists |
| `layereffect.cpp` | 4 | 0 | 2026-12-31 | exists |
| `layereffect.h` | 2 | 0 | 2026-12-31 | exists |
| `layerfow.cpp` | 34 | 0 | 2026-12-13 | exists |
| `layerfow.h` | 10 | 0 | 2026-12-31 | exists |
| `layerframe.cpp` | 2 | 0 | 2026-12-31 | exists |
| `layerframe.h` | 2 | 0 | 2026-12-31 | exists |
| `layergrid.cpp` | 4 | 0 | 2026-12-31 | exists |
| `layergrid.h` | 2 | 0 | 2026-12-31 | exists |
| `layerimage.cpp` | 20 | 0 | 2026-12-13 | exists |
| `layerimage.h` | 8 | 0 | 2026-12-13 | exists |
| `layerparticle.cpp` | 10 | 0 | 2026-12-13 | exists |
| `layerparticle.h` | 8 | 0 | 2026-12-13 | exists |
| `layerreference.cpp` | 2 | 0 | 2026-12-06 | exists |
| `layerreference.h` | 2 | 0 | 2026-12-06 | exists |
| `layerscene.cpp` | 14 | 0 | 2026-12-06 | exists |
| `layerscene.h` | 4 | 0 | 2026-12-06 | exists |
| `layerseditdialog.cpp` | 18 | 0 | 2026-12-31 | exists |
| `layerseditdialog.h` | 2 | 0 | 2026-12-31 | exists |
| `layertokens.cpp` | 4 | 0 | 2026-12-31 | exists |
| `layertokens.h` | 2 | 0 | 2026-12-31 | exists |
| `layervideo.cpp` | 10 | 0 | 2026-12-13 | exists |
| `layervideo.h` | 4 | 0 | 2026-12-13 | exists |
| `layervideoeffect.cpp` | 4 | 0 | 2026-12-31 | exists |
| `layervideoeffect.h` | 4 | 0 | 2026-12-31 | exists |
| `legacymapconverter.cpp` | 1 | 1 | 2026-12-06 | exists |
| `legacymapconverter.h` | 1 | 1 | 2026-12-06 | exists |
| `main.cpp` | 20 | 0 | 2026-12-12 | exists |
| `mainwindow.cpp` | 212 | 0 | 2026-12-06 | exists |
| `mainwindow.h` | 28 | 0 | 2026-12-06 | exists |
| `map.cpp` | 4 | 0 | 2026-12-06 | exists |
| `mapframe.cpp` | 4 | 0 | 2026-12-06 | **deleted** |
| `mapmanagerdialog.cpp` | 6 | 0 | 2026-12-08 | exists |
| `mapmanagerdialog.h` | 4 | 0 | 2026-12-08 | exists |
| `mapmarkergraphicsitem.cpp` | 12 | 0 | 2026-12-06 | exists |
| `mapmarkergraphicsitem.h` | 6 | 0 | 2026-12-06 | exists |
| `mapselectdialog.cpp` | 3 | 1 | 2026-12-08 | exists |
| `mapselectdialog.h` | 1 | 1 | 2026-12-08 | exists |
| `mediamtxprocess.cpp` | 10 | 0 | 2026-12-31 | exists |
| `mediamtxprocess.h` | 4 | 0 | 2026-12-31 | exists |
| `modeswitch.cpp` | 8 | 0 | 2026-12-13 | exists |
| `networksharecontroller.cpp` | 4 | 0 | 2026-12-08 | exists |
| `networksharecontroller.h` | 2 | 0 | 2026-12-08 | exists |
| `networkshareframe.cpp` | 5 | 1 | 2026-12-08 | exists |
| `networkshareframe.h` | 6 | 2 | 2026-12-08 | exists |
| `newentrydialog.cpp` | 10 | 0 | 2026-12-08 | exists |
| `objectimportworker.cpp` | 8 | 0 | 2026-12-06 | exists |
| `optionscontainer.cpp` | 12 | 0 | 2026-12-12 | exists |
| `optionscontainer.h` | 2 | 0 | 2026-12-12 | exists |
| `optionsdialog.cpp` | 12 | 0 | 2026-12-08 | exists |
| `optionsdialog.h` | 2 | 0 | 2026-12-08 | exists |
| `overlayfear.cpp` | 6 | 0 | 2026-12-13 | exists |
| `overlayframe.cpp` | 2 | 0 | 2026-12-14 | exists |
| `overlayrenderer.cpp` | 10 | 0 | 2026-12-30 | exists |
| `overlayrenderer.h` | 2 | 0 | 2026-12-30 | exists |
| `partyframe.cpp` | 10 | 0 | 2026-12-30 | exists |
| `partyframe.h` | 4 | 0 | 2026-12-30 | exists |
| `playmodecontroller.cpp` | 29 | 1 | 2026-12-09 | exists |
| `playmodecontroller.h` | 15 | 1 | 2026-12-09 | exists |
| `publishbuttonproxy.cpp` | 10 | 0 | 2026-12-08 | exists |
| `publishbuttonproxy.h` | 8 | 0 | 2026-12-08 | exists |
| `publishbuttonribbon.cpp` | 39 | 0 | 2026-12-08 | exists |
| `publishbuttonribbon.h` | 16 | 0 | 2026-12-08 | exists |
| `publishglbattlerenderer.cpp` | 34 | 0 | 2026-12-06 | exists |
| `publishglbattlerenderer.h` | 10 | 0 | 2026-12-30 | exists |
| `publishglframe.cpp` | 4 | 0 | 2026-12-30 | exists |
| `publishglimage.cpp` | 10 | 0 | 2026-12-31 | exists |
| `publishglimage.h` | 4 | 0 | 2026-12-31 | exists |
| `publishglimagerenderer.cpp` | 2 | 0 | 2026-12-30 | exists |
| `publishglimagerenderer.h` | 2 | 0 | 2026-12-30 | exists |
| `publishglmaprenderer.cpp` | 2 | 0 | 2026-12-06 | **deleted** |
| `publishglrenderer.cpp` | 4 | 0 | 2026-12-30 | exists |
| `publishglrenderer.h` | 4 | 0 | 2026-12-30 | exists |
| `publishgltextrenderer.cpp` | 55 | 0 | 2026-12-31 | exists |
| `publishgltextrenderer.h` | 18 | 1 | 2026-12-31 | exists |
| `publishswapoverlay.cpp` | 8 | 0 | 2026-12-17 | exists |
| `publishswapoverlay.h` | 2 | 0 | 2026-12-17 | exists |
| `publishwindow.cpp` | 2 | 0 | 2026-12-30 | exists |
| `publishwindow.h` | 2 | 0 | 2026-12-30 | exists |
| `quickref.cpp` | 6 | 0 | 2026-12-13 | exists |
| `quickref.h` | 2 | 0 | 2026-12-13 | exists |
| `ribbonframe.cpp` | 2 | 2 | 2026-12-13 | exists |
| `ribbonframe.h` | 4 | 0 | 2026-12-13 | exists |
| `ribbonframetext.cpp` | 8 | 0 | 2026-12-13 | exists |
| `ribbonframetext.h` | 4 | 0 | 2026-12-31 | exists |
| `ribbonmain.cpp` | 12 | 2 | 2026-12-13 | exists |
| `ribbonmain.h` | 10 | 2 | 2026-12-13 | exists |
| `ribbontabaudio.cpp` | 8 | 0 | 2026-12-13 | exists |
| `ribbontabbattle.cpp` | 18 | 0 | 2026-12-13 | exists |
| `ribbontabbattle.h` | 2 | 0 | 2026-12-13 | exists |
| `ribbontabbattlemap.cpp` | 12 | 0 | 2026-12-13 | exists |
| `ribbontabbattlemap.h` | 2 | 0 | 2026-12-30 | exists |
| `ribbontabbattleview.cpp` | 15 | 1 | 2026-12-13 | exists |
| `ribbontabbattleview.h` | 5 | 1 | 2026-12-29 | exists |
| `ribbontabcampaign.cpp` | 12 | 0 | 2026-12-13 | exists |
| `ribbontabcampaign.h` | 2 | 0 | 2026-12-13 | exists |
| `ribbontabfile.cpp` | 13 | 0 | 2026-12-13 | exists |
| `ribbontabfile.h` | 3 | 0 | 2026-12-29 | exists |
| `ribbontablegacy.cpp` | 1 | 1 | 2026-12-13 | exists |
| `ribbontablegacy.h` | 3 | 1 | 2026-12-13 | exists |
| `ribbontabmap.cpp` | 1 | 1 | 2026-12-29 | exists |
| `ribbontabmap.h` | 3 | 1 | 2026-12-29 | exists |
| `ribbontabtext.cpp` | 10 | 0 | 2026-12-09 | exists |
| `ribbontabtext.h` | 10 | 0 | 2026-12-09 | exists |
| `ribbontabtools.cpp` | 15 | 5 | 2026-12-13 | exists |
| `ribbontabtools.h` | 9 | 3 | 2026-12-13 | exists |
| `ribbontabworldmap.cpp` | 8 | 0 | 2026-12-13 | exists |
| `ruleinitiativegroup.cpp` | 2 | 0 | 2026-12-14 | exists |
| `ruleinitiativegroupmonsters.cpp` | 2 | 0 | 2026-12-14 | exists |
| `shareqrdialog.cpp` | 5 | 1 | 2026-12-08 | exists |
| `shareqrdialog.h` | 1 | 1 | 2026-12-08 | exists |
| `sidepanelframe.cpp` | 2 | 0 | 2026-12-13 | exists |
| `smoketestrunner.cpp` | 49 | 0 | 2026-12-08 | exists |
| `smoketestrunner.h` | 9 | 0 | 2026-12-31 | exists |
| `smoketestrunnerstream.cpp` | 8 | 0 | 2026-12-31 | exists |
| `soundboardgroupframe.cpp` | 8 | 0 | 2026-12-14 | exists |
| `soundboardgroupframe.h` | 4 | 0 | 2026-12-14 | exists |
| `soundboardtrackframe.cpp` | 4 | 0 | 2026-12-13 | exists |
| `spell.cpp` | 2 | 0 | 2026-12-13 | exists |
| `spellbooktemplatedialog.cpp` | 2 | 0 | 2026-12-13 | exists |
| `stagingpanelframe.cpp` | 83 | 1 | 2026-12-09 | exists |
| `stagingpanelframe.h` | 29 | 1 | 2026-12-09 | exists |
| `templatefieldformat.cpp` | 8 | 0 | 2026-12-12 | exists |
| `templatefieldformat.h` | 4 | 0 | 2026-12-12 | exists |
| `templateframe.cpp` | 8 | 0 | 2026-12-31 | exists |
| `templateframe.h` | 4 | 0 | 2026-12-31 | exists |
| `templateobject.cpp` | 4 | 0 | 2026-12-31 | exists |
| `templateobject.h` | 2 | 0 | 2026-12-31 | exists |
| `textbrowsermargins.cpp` | 6 | 0 | 2026-12-31 | exists |
| `textbrowsermargins.h` | 2 | 2 | 2026-12-31 | exists |
| `themediconengine.cpp` | 7 | 1 | 2026-12-13 | exists |
| `themediconengine.h` | 3 | 1 | 2026-12-13 | exists |
| `toolboxgroupframe.cpp` | 2 | 2 | 2026-12-29 | exists |
| `toolboxgroupframe.h` | 2 | 2 | 2026-12-29 | exists |
| `undobattle.cpp` | 76 | 1 | 2026-12-31 | exists |
| `undobattle.h` | 41 | 1 | 2026-12-31 | exists |
| `undocampaignobject.cpp` | 5 | 1 | 2026-12-31 | exists |
| `undocampaignobject.h` | 3 | 1 | 2026-12-31 | exists |
| `undofowbase.cpp` | 5 | 3 | 2026-12-31 | exists |
| `undofowbase.h` | 2 | 2 | 2026-12-31 | exists |
| `undofowpath.cpp` | 2 | 0 | 2026-12-31 | exists |
| `undolayer.cpp` | 11 | 1 | 2026-12-31 | exists |
| `undolayer.h` | 8 | 2 | 2026-12-31 | exists |
| `undomarker.cpp` | 2 | 0 | 2026-12-06 | exists |
| `undomarker.h` | 2 | 0 | 2026-12-06 | exists |
| `undosupport.cpp` | 14 | 1 | 2026-12-31 | exists |
| `undosupport.h` | 12 | 1 | 2026-12-31 | exists |
| `undotextdocument.cpp` | 2 | 2 | 2026-12-31 | exists |
| `undotextdocument.h` | 2 | 2 | 2026-12-31 | exists |
| `workspaceframe.cpp` | 48 | 0 | 2026-12-06 | exists |
| `workspaceframe.h` | 22 | 0 | 2026-12-06 | exists |

### src other (4)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `CMakeLists.txt` | 40 | 0 | 2026-12-06 | exists |
| `resources.qrc` | 4 | 0 | 2026-12-31 | exists |
| `themediconengine.json` | 1 | 1 | 2026-12-13 | exists |
| `todos` | 20 | 0 | 2026-12-06 | exists |

### src/*.ui (12)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `battleframe.ui` | 8 | 0 | 2026-12-06 | exists |
| `combatantwidgetbase.ui` | 1 | 1 | 2026-12-12 | exists |
| `encountertextedit.ui` | 2 | 0 | 2026-12-13 | exists |
| `initiativeeventwidget.ui` | 4 | 0 | 2026-12-12 | exists |
| `mainwindow.ui` | 14 | 0 | 2026-12-06 | exists |
| `optionsdialog.ui` | 4 | 0 | 2026-12-08 | exists |
| `publishbuttonribbon.ui` | 2 | 0 | 2026-12-13 | exists |
| `ribbontabbattlemap.ui` | 8 | 0 | 2026-12-30 | exists |
| `ribbontabbattleview.ui` | 4 | 0 | 2026-12-13 | exists |
| `ribbontabmap.ui` | 1 | 1 | 2026-12-29 | exists |
| `stagingpanelframe.ui` | 15 | 1 | 2026-12-09 | exists |
| `toolboxgroupframe.ui` | 1 | 1 | 2026-12-29 | exists |

### testdata/ (1)
| File | Edits | Writes | First change | Now |
|---|---|---|---|---|
| `testdata/smoke/README.md` | 2 | 0 | 2026-12-19 | exists |
