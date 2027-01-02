---
feature_slug: prep-play-layout
spec_path: DMHelper/src/dev/specs/prep-play-layout.md (moved from docs/DMHelper-Prep-Play-Layout-Spec.md, Phase 12)
created: 2026-12-05
updated: 2026-12-05 (D1–D6 answered; map→battle merge and control hub added)
arch_review_required: true
arch_review_reason: "Restructures the main window shell, merges the Map object type into Battle (campaign file format change with legacy conversion), replaces all ribbon wiring with a control hub, and introduces two independent editor hosts."
status: approved; all decisions answered (2026-12-06); ready for Phase 1
---

# Summary

Three linked changes, done in this order:

1. **Merge maps into battles.** A battle is a map with tokens and an initiative list, so `Map` becomes a legacy
   class kept only to read old files. That's the same pattern already used for `MonsterClass` and `Character`.
   - The initiative list becomes hideable.
   - Every map-only feature moves into battles.
   - When a campaign loads, each `<map>` is converted into a battle. It keeps the same id, so every reference to it
     still works.
2. **Control hub.** All ribbon ↔ editor wiring moves out of `MainWindow` into small "control" objects. Any source
   can trigger a control: the ribbon, a shortcut, the toolbox, or the staging header. Editors connect and
   disconnect themselves, so the ribbon can switch between editors.
3. **Prep/Play layout** as specified:
   - three-state side panels;
   - the mode switch;
   - two independent editor hosts (central pane + fully editable staging);
   - a publish swap that exchanges the two;
   - one back/forward history shared by both modes;
   - a bestiary view inside staging.

Doing 1 and 2 before 3 matters. After the merge there is one map-like editor instead of two. That removes the
battle-view tab switching in `connectBattleView`, and the second editor host (step 3) then needs no wiring code of
its own.

# Decisions

| # | Decision (2026-12-05) |
|---|---|
| D1 | Staging has full editing, so there are two complete, independent editor hosts. |
| D2 | Publishing continues in Prep. Prep has no publish controls. Editing the published entry in Prep shows live to the players. |
| D3 | Panel states and sizes are saved per user. The app always starts in Prep. Staging can be on the left (from the tree) or the right (from the toolbox). Default: right. |
| D4 | One shared back/forward history. It changes the central pane in Prep and staging in Play. Entries that cannot be shown in the current mode are skipped. |
| D5 | 150 ms `OutCubic` slide animation, with an option to turn it off. |
| D6 | Toolbars stay as they are. A monster double-click opens the bestiary dialog in Prep, and a bestiary view in staging in Play. |
| D7 | Maps merge into battles, with a legacy conversion for `<map>`. The initiative list becomes hideable. All map features become available in battles. |
| D8 | The ribbon is rewired through a general control/proxy layer, with minimal visual change to the ribbon. |
| M1 | Losing map data when an older version opens a converted file is acceptable. The campaign file version is bumped so that older DMHelper versions **refuse** to open the new file (see "Legacy conversion"). |
| M2 | Adding a combatant never changes initiative visibility. The DM-side initiative panel collapses to a small edge tab. The player-window initiative display (currently a global Options setting) becomes a **per-battle** setting, independent of whether the DM-side panel is shown. |
| M3 | A battle with **no token layers** is shown with the map icon, and the New Entry dialog keeps offering "Map". Internally, a map is a battle without token layers. |
| UI | Claude may edit `.ui` files **for this session only** (not a general approval). |

# Part A — Merge maps into battles

## Findings: how close they already are

- **Both are layer-based.** `Map` and `BattleDialogModel` each own a `LayerScene`. `Map::inputXML` already turns
  pre-layer map files into layers. Colorize already lives on `LayerImage` (`setFilter`/`setApplyFilter`).
- **Coupling is contained:** `Map*` and `CampaignType_Map` appear in about 14 files. These include:
  - `mapfactory`, `mapframe`, `publishglmaprenderer`, `map`;
  - `mapselectdialog`, `newentrydialog`, `campaigntreemodel`, `campaigntreeitem`;
  - `campaignexporter`, `exportworker`, `objectimportworker`, `exportdialog`;
  - `layerreference`, `battledialogmodel`, `publishglbattlevideorenderer`, `mainwindow`.
- **`LayerReference` already handles both** `CampaignType_Map` and `CampaignType_Battle`. If a converted map keeps
  its UUID and its layer ids, existing references resolve without any change.
- **Older battles can still point at a `Map`:** `BattleDialogModel::_map`/`_previousMap`, which is read from a
  `mapID` attribute in `inputXML`. `PublishGLBattleVideoRenderer::initializeBackground` and `BattleFrame` (around
  line 5759) still read `_model->getMap()`. Whether that path still works has to be checked (A1). It needs a
  layer-based replacement before `Map` can become read-only.
- **`EncounterBattle` derives from `EncounterText`,** so battles already carry text. Maps don't, and converted
  maps simply start with empty text.

## Feature parity: what maps have that battles lack

| # | Map feature (where it lives today) | Battle today | Work |
|---|---|---|---|
| P1 | **Party icon**: party, alternate icon, show, position, scale (`Map`, `MapFrame`, `RibbonTabWorldMap`, `PublishGLMapRenderer::createPartyToken`) | None | Party properties move onto `BattleDialogModel`. A party-icon item goes into the battle scene, and a party token into `PublishGLBattleRenderer`. |
| P2 | **Party icon dragged from the player window** (`MapFrame::publishWindowMouse*`) | `BattleFrame` has publish-window mouse handling for other uses | Extend the `BattleFrame` handlers. |
| P3 | **Map markers**: add, edit, delete, show/hide, link to an entry → `encounterSelected`, plus undo (`UndoMarker`, `MapMarkerDialog`, `MapMarkerGraphicsItem`, renderer `createMarkerTokens`) | None | A marker list on `BattleDialogModel` (serialised with the battle), marker items in the battle scene, marker tokens in the battle renderer, and `encounterSelected` on `BattleFrame`. |
| P4 | **Colorize** (`MapFrame::colorize` → `MapColorizeDialog` → first `LayerImage`) | None | Port it to `BattleFrame`, working on the selected image layer (or failing that, the first). Add a ribbon button. |
| P5 | **Edit map file** (`MapFrame::editMapFile`: replace the media of the selected image or video layer) | Only "Reload map" | Port it to `BattleFrame`. Add a ribbon button and a tree context menu entry. |
| P6 | **Distance line colour, type and width saved per map** | Distance tools exist, saved elsewhere | Check where battles keep them and save them per battle (A2). |
| P7 | **Map scale** (`mapScale`, distance units) | Grid scale | Check whether `mapScale` means anything beyond the grid scale. If it does, keep it (A2). |
| P8 | **Audio track + play on open** (`Map::_playAudio`) | `EncounterBattle` has an audio track | Check auto-play for battles and add the `playAudio` flag (A2). |
| P9 | **Blank map** (`mapColor`, `mapSize`, `MapBlankDialog`) | `LayerBlank` exists | Convert to a `LayerBlank` of that colour and size (A2). |
| P10 | **Map background colour / camera rect / map rect** | Battles have their own | Copy them across directly. |
| P11 | **Polygon FoW brush, map edit mode, zoom 1:1, "move" mode, undo action** | `BattleFrameMapDrawer` already has a polygon brush | Check each one in the parity pass (A2). Port whatever is missing. |
| P12 | **Media entries** (New Entry → Media creates a `Map` holding one image/video layer) | — | Media and Map presets in the New Entry dialog create battles with the initiative hidden. |
| P13 | **Map Manager**: create map / add map layer | — | Create battles instead. |
| P14 | **Map select dialog** (lists `Map`s for picking layers) | — | Also list battles. |
| P15 | **Export/import of single map objects** | — | `<map>` imports go through the converter. Exports write `<battle>`. |

## Initiative: two independent settings per battle (M2)

1. **DM-side initiative panel: collapsible.**
   - The combatant/initiative panel in `BattleFrame` can collapse to a small edge tab and be restored by clicking
     the tab. This uses the same edge-tab look as the Part C side panels.
   - Saved per battle as `BattleDialogModel::_initiativePanelCollapsed`. Default: expanded for new battles,
     collapsed for maps (new or converted).
   - It is purely a view setting. It never changes what players see, and adding combatants never changes it.
2. **Player-window initiative display: per battle.**
   - Today `OptionsContainer::_initiativeType` (`InitiativeType_None / _Image / _ImageName / _ImagePCNames`) is a
     global setting, pushed into `BattleFrame::setInitiativeType`.
   - It becomes a property `BattleDialogModel::_initiativeType`, saved per battle.
   - The global Options value stays, but only as **the default for new battles**.
   - A battle file with no saved value takes the global value when it loads, so existing battles look the same as
     before.
   - Maps (new or converted) default to `InitiativeType_None`.
   - The renderer reads the value from the model instead of from the frame.
   - Control: an initiative display selector on the Battle ribbon tab (on/off at minimum, ideally the full type
     list).
   - The Options dialog label changes to "Default initiative display for new battles".
   - The initiative scale stays global (V2).

## Map = battle without token layers (M3)

- **Tree icon:**
  - a battle with no `LayerType_Tokens` layer shows the map icon (`:/img/data/icon_contentmap.png`);
  - otherwise it shows the battle icon;
  - a custom icon chosen by the user always wins;
  - the icon is updated when layers are added or removed.
- **New Entry dialog:** keeps the Map (and Media) choices. They create a battle with no token layer, the panel
  collapsed and the player initiative set to None.
- **Adding a combatant or effect to a battle with no token layer** creates a token layer on demand, so the entry
  becomes a battle and its icon changes. This makes investigation item A3 (does `BattleFrame` assume a token
  layer exists?) a requirement: battles **without** token layers must be fully supported everywhere.

## Legacy conversion

- **Object level, after loading** (not a rewrite of the raw XML), so all of `Map`'s existing legacy parsing is
  reused:
  - `MapFactory` still creates a `Map` from `<map>`.
  - After the campaign's `postProcessXML`, `LegacyMapConverter::convert(Campaign*)` walks the tree. Each `Map` is
    replaced by an `EncounterBattle` with:
    - the **same UUID, name, icon and position in the tree**, and the same children re-parented;
    - the `LayerScene` layers moved across with their ids unchanged;
    - the P1, P3, P6–P10 properties copied;
    - no token layer, initiative panel collapsed, player initiative set to None.
  - The campaign is then marked dirty.
- **Older battles that point at a map** through `mapID` are resolved by the same pass: the referenced map's layers
  are copied in as layers (A1).
- The same converter runs on single-object imports (`objectimportworker`).
- **Campaign file version bump (M1):**
  - `dmversion.h` `CAMPAIGN_MINOR_VERSION` goes from 0 to 1, making files **3.1**.
  - `Campaign::isVersionCompatible` already refuses a newer minor version within the same major version, so 3.0
    builds will refuse to open 3.1 files.
  - Today the upgrade warning dialog (`mainwindow.cpp` ~2173) and the automatic backup on first save (~1862)
    only trigger when the **major** version is lower. Both are generalised to compare (major, minor), which
    produces a `pre-v3.1` backup and a warning that explains maps are now battles.
  - Decided: **3.1** (V1).
- **What's removed afterwards:**
  - `MapFrame`, `PublishGLMapRenderer`, `RibbonTabMap` (its colorize and edit-file buttons move to Battle Map)
    and the `CampaignType_Map` branches in `setRibbonToType`/`newEncounter`.
  - `Map` and `MapFactory` stay as read-only legacy classes.
- **Ribbon after the merge (minimal change):** a battle shows the Battle, Battle Map, Battle View and World Map
  tabs.

## Phase 3 results (2026-12-06), for review

### A1. Battles linked to a `Map` (`mapID`) and the battle video renderer

- **`BattleDialogModel::_map` is set only from the `mapID` attribute on load.** Nothing else calls `setMap` apart
  from clearing it.
- **The link only matters for very old battles** saved before layers existed (no `<layer-scene>`). For those, the
  model builds `LayerReference` layers pointing at the map's layers (`battledialogmodel.cpp` ~147).
- **Current files still write `mapID`** (`internalOutputXML` ~1099), so the old value is carried forward forever.
- **`PublishGLBattleVideoRenderer` is dead code.** `BattleFrame::_isVideo` is only ever set to `false`
  (`updateMap`), so that renderer is never created and its `getMap()->getFileName()` call never runs.
- **The `_mapDrawer->getMap()` call** in `battleframe.cpp` ~5635 is only compiled for 32-bit Windows, so it is
  dead too.
- **`exportdialog.cpp` ~345** adds the linked map to an export.
- **For the converter:**
  - clear `_map` and `_previousMap` on every battle;
  - stop writing `mapID` once it is null;
  - leave the dead video renderer alone (separate cleanup, not this change);
  - drop the export reference, since references are covered by `LayerReference` below.

### A2. Feature parity, checked line by line (`MapFrame`/`Map`/`PublishGLMapRenderer` against `BattleFrame`/`BattleDialogModel`/`PublishGLBattleRenderer`)

| # | Map feature | Battle today | Verdict / action |
|---|---|---|---|
| P1 | Party icon (party, alternate icon, show, position, scale), its scene item and its player-window token | Missing | **Port.** Model properties on `BattleDialogModel`; a party-icon item in `BattleFrame`; a party token in `PublishGLBattleRenderer`; World Map ribbon wiring to `BattleFrame`. |
| P2 | Dragging the party icon on the player window (`MapFrame::publishWindowMouse*`) | `BattleFrame` has these handlers, gated on `_isPublishing` | **Port** into the existing handlers. |
| P3 | Markers: add, edit, delete, show/hide, link to an entry (`encounterSelected`), marker tokens on the player window | Missing | **Port.** Marker list on `BattleDialogModel`, scene items, renderer tokens, an `encounterSelected` signal on `BattleFrame`. |
| P4 | Colorize | The filter already lives on `LayerImage`, is saved with the layer and is drawn by every renderer; only the command is missing | **Port the command only:** `MapColorizeDialog` on the selected image layer, otherwise the first one. Converted maps keep their colours with no work. |
| P5 | Edit map file (replace the media of the selected image or video layer) | Missing. *Correction (Phase 4):* the battle ribbon's "Reload map" button is labelled **Refresh** and only reloads the battle's own map image. The pick-a-map function (`BattleFrame::createNewBattle`) is not connected to anything, so no rename is needed. | **Ported** `editMapFile` to `BattleFrame` (ribbon "Edit File" + tree context menu). "Refresh" unchanged. |
| P6 | Distance line colour, type and width saved per map | Same tools, but the values are only held by the ribbon for the session | **Port:** three attributes on `BattleDialogModel`, pushed to the ribbon when the battle is activated (small). |
| P7 | Map scale (`mapScale`, units for distance measuring) | Distance scale comes from the grid layer or the layer-scene scale. The ribbon's distance-scale control is only wired to maps. | **Port** as a per-battle distance scale, used when set (a world map without a grid). Wire the ribbon control to battles. |
| P8 | Audio track + `playAudio` | `EncounterBattle` has its own audio track | **No behaviour to port.** Nothing plays a map's track (it is only exported). The converter copies the track id onto the battle and drops `playAudio`. |
| P9 | Blank map colour and size | `LayerBlank` | **Legacy only.** New blank maps already use `LayerBlank`, and `mapColor`/`mapSize` are only read and copied. Drop them. |
| P10 | Background colour, camera rect, map rect | Present | **Copy** in the converter. |
| P11 | Polygon FoW brush, erase/smooth/size, fill/reset/clear FoW, pointer, draw, camera, distance, free distance, grid resize, edit layers | Present (`BattleFrameMapDrawer`, `BattleFrame`) | **Nothing to port.** `MapFrame::zoomOne` (never wired), `undoPaint` (empty stub) and `getUndoAction` (never called) are dropped. |
| P12 | Map/Media presets in New Entry | — | Create a battle with the same layers and no token layer (Phase 5). |
| P13 | Map Manager: create map, add map layer | — | Create a battle (Phase 5). |
| P14 | Map select dialog (used by "Reload map" and New Entry → battle from a map) | — | List battles. Never reference a **token** layer from another battle (Phase 5). |
| P15 | Export/import of single objects, campaign exporter, tree tooltip (map file name) | — | `<map>` imports go through the converter. Exports write `<battle>`. The tooltip shows the first image/video layer's file for battles without token layers. |

### A3. Battles without token layers

They are already safe:
- all token-layer code iterates a list or null-checks `getPriority(LayerType_Tokens)`;
- the renderer does the same;
- adding a combatant already asks **"No token layer has been created for this battle. Would you like to create
  one?"** (`battleframe.cpp` ~5559).

M3's "creates a token layer on demand" therefore uses that **existing prompt**. Nothing new is needed beyond the
icon rule.

### A4. Giving the new battle the map's id, and moving children and layers

- **Ids:** `DMHObjectBase::setID` is *protected*, and it lives in the archived `DMHelperShared`, which must not
  be changed. `EncounterBattle` can call it as a subclass. Plan: `friend class LegacyMapConverter;` in
  `EncounterBattle`, with the converter calling `setID(map->getID())` before the map is removed. No change to
  `DMHelperShared`.
- **Children:** `addObject()` re-parents. The converter also copies `_row`, `_expanded`, `_iconFile` and the
  name, and puts the battle in the map's place under the same parent.
- **Layers:** they are *moved* (not copied) from the map's `LayerScene` into the battle model's. This needs a
  take-without-delete on `LayerScene` (to check in Phase 5). Each moved token-free layer keeps its id and object,
  so pointers stay valid.
- **`LayerReference` (important):** battles created from a map ("Reload map" / New Entry → battle from a map)
  hold `LayerReference`s whose `_referenceObject` points at the `Map` object resolved at load time. The converter
  must point every such reference at the new battle (new `LayerReference::replaceReferenceObject(old, new)`).
  Otherwise deleting the `Map` leaves them pointing at a deleted object. The battle branch of
  `LayerReference::postProcessXML` already resolves the next load correctly.

## Investigation items before coding Part A (answered above)

- **A1.** Is `BattleDialogModel::_map` (the `mapID` link) still created by current files, or only by very old
  ones? What does `PublishGLBattleVideoRenderer` need instead of `getMap()->getFileName()`? The video layer
  probably supplies it.
- **A2.** A line-by-line parity check of `MapFrame` against `BattleFrame` covering P6–P11. The result goes into
  this plan as a checked list before any code is removed.
- **A3.** Does `BattleFrame` assume a token layer exists? Converted maps have none, so one may need to be created
  on demand.
- **A4.** `CampaignObjectBase`: confirm how to give a new object an existing id and how to move children between
  objects. If there's no clean way to do this, add a narrowly scoped helper used only by the converter.

# Part B — Control hub (replacing the 281 ribbon references)

## Proposal

The codebase already uses this idea once: `PublishButtonProxy` sits between the publish buttons and whichever
frame is active. The proposal is to make that the general pattern.

- **`ControlHub`** owns one **control object per area**:
  - `TextControls`, `BattleControls` (combat and tokens), `BattleMapControls` (grid, FoW, brush, colorize, edit
    file), `BattleViewControls` (zoom, camera, pointer, draw, distance), `WorldMapControls` (party, markers) and
    `AudioControls`;
  - plus the existing `PublishButtonProxy`, renamed `PublishControls`.
- Each control object is a plain `QObject` with:
  - **command slots** that any source can call (`zoomIn()`, `setBrushSize(int)`, `setGridColor(QColor)`). Each
    one emits a matching **command signal**.
  - **state** setters, getters and `…Changed` signals (`setFowEditActive(bool)`, `fowEditActive()`,
    `fowEditActiveChanged(bool)`). These keep the **current value**, so a newly connected view (a second ribbon,
    the toolbox, the staging header) can show it at once, and a newly bound editor can take it over.
- **The ribbon is wired to the control objects once,** at startup, in `RibbonMain`/the ribbon tabs (or a small
  `RibbonControlWiring` helper). The ribbon tabs themselves don't change.
- **Editors wire themselves:** a new pair of virtuals on `CampaignObjectFrame`,
  `bindControls(ControlHub*)` and `unbindControls()`. Each frame connects to the controls it uses and stores the
  `QMetaObject::Connection`s. On binding it pushes its current state into the controls, which replaces a separate
  "sync ribbon state" step.
- **`MainWindow` keeps exactly one job:** `controlHub->setActiveFrame(frame)` whenever the active editor changes.
  This is what makes the two-host design (Part C) cheap.

## Alternatives considered

- **A `QAction` registry.** This gives button state, shortcuts and enablement for free. But a lot of the ribbon
  carries values (brush size, grid scale and angle, colours, layer lists), which would need `QVariant` data and
  custom signals anyway.
  - Possible hybrid: control objects can expose a `QAction` for their simple toggle and trigger commands later,
    for shortcuts and menus.
  - Not part of this change.
- **A string-keyed generic command bus.** This is the most flexible, but loses compile-time checking. With about
  200 connections, typos would turn into silent failures. Not recommended.

# Part C — Prep/Play layout

The design is unchanged from the previous revision, simplified by Parts A and B. Key points:

- **`WorkspaceFrame` + `SidePanelFrame`:**
  - the tree (left) and an empty toolbox (right);
  - each can be collapsed to an edge tab, overlaid on the central pane, or pinned as a column;
  - built as custom overlay child widgets, not `QDockWidget`s (docks cannot overlay the central widget or clip
    their contents);
  - states saved in `OptionsContainer`.
- **Mode:**
  - enum `WorkspaceMode_Prep/Play` in `dmconstants.h`;
  - a `ModeSwitch` widget at the bottom-right of the status bar;
  - the app always starts in Prep;
  - Prep hides the publish controls (`PublishControls` disabled and its views hidden).
- **`FrameHost` (×2):**
  - Each host is a `CampaignObjectFrameStack` with its own instance of every frame, plus an embedded
    `BestiaryTemplateDialog` page and a blank page in the player background colour.
  - Instance-level connections live inside the host: options, navigation signals, `registerRenderer`, and
    player-window size signals.
  - Player-window mouse input goes only to the host that is publishing.
  - An object is active in at most one host at a time.
- **Active host:**
  - Prep: always the central host.
  - Play: whichever host the DM last clicked, shown with a highlighted border. `ControlHub::setActiveFrame` follows
    it.
  - In Play, the ribbon's publish on/off toggle only affects the central host. New content is published with
    staging's own Publish button.
- **Staging overlay:**
  - left or right, with a "swap side" button;
  - a drag handle on its inner edge, width from 0 to 95% of the central pane;
  - content width = max(panel width, 30% of the central pane), sitting against the inner edge and clipped at the
    outer edge;
  - ~~shrinks to a 10% peek after Publish~~ keeps its place and size after Publish (user decision 2026-12-13).
- **Publish swap:**
  - Re-parent H1 and H2 between the central slot and the staging slot, without deactivating anything. Camera, zoom,
    selection and tool state survive on both sides.
  - Selecting the published entry in Play minimises staging.
  - The last published entry is kept when publishing is turned off.
- **History:**
  - `CampaignTreeActiveStack` is generalised to typed entries (campaign object / bestiary), one shared list.
  - `navigate(step)` sends the result to central (Prep) or staging (Play), skipping entries that cannot be shown.
  - A re-entrancy guard, pruning on delete, and clearing on campaign close.
- **Renderer handover audit:** when a frame loses the player window it must drop its renderer pointer and clear
  `_isPublishing`. `BattleFrame` already listens to the renderer's `deactivated` signal; `EncounterTextEdit`
  needs checking.

# Phases

Every phase ends with `cmake --build --preset windows-debug` passing and a manual check against a regression
checklist. Phases marked **(no behaviour change)** must leave the app working exactly as before.

| # | Phase | Contents | Done when |
|---|---|---|---|
| 1 | Side panels — **tested OK 2026-12-06, including the follow-up fixes.** Fixes: both panels collapsed at startup and whenever no campaign is open (saved layout restored on campaign open), square 24×24 edge tabs, one pin on/off toggle instead of overlay+pin buttons, battle view no longer zooms out on resize (`BattleFrame::fitViewToMapRect`), a sliding pinned panel overlays the central pane and resizes it once at the end of the slide (fixes the jitter over battles). | `workspaceframe`, `sidepanelframe` (no own `.ui`: the header buttons and edge tabs live in `mainwindow.ui`, because a promoted container cannot also have its own `.ui`), `mainwindow.ui` restructure, edge tabs, animation and on/off option (`chkPanelAnimations`), persistence (`OptionsContainer` left/right panel state, open state and width). Early check that overlays draw correctly over battle and video views. | Spec acceptance items 1–3. The tree's drag/drop, context menu and popups frame work in all three states. |
| 2 | Mode framework — **tested OK 2026-12-06.** Follow-ups built: switch track and active label purple in PREP, green in PLAY; panel header order is now collapse then pin. | Enum `WorkspaceMode_*`, `modeswitch` (custom-painted, added to the status bar in code because Designer cannot place status-bar widgets), `MainWindow::setWorkspaceMode()`, publish controls hidden in Prep (`RibbonMain::setPublishVisible`, Ctrl+P ignored, bestiary dialog publish frame hidden). | Acceptance item 4. Always starts in Prep. Publishing continues across switches. |
| 3 | Map→battle: investigation — **done 2026-12-06, awaiting your review** (see "Phase 3 results") | A1–A4 answered. Parity checklist P1–P15 confirmed in this plan. | You've reviewed the checklist. |
| 4 | Map→battle: battle gains map features — **in progress 2026-12-06.** Built: 4a initiative per battle (collapsible DM panel `btnCollapseInitiative`/`btnShowInitiative`, ribbon "Initiative" display menu, Options value is now only the default), 4b map icon for battles without token layers, 4c Change file / reload file / colorize are **layer-level** (user decision 2026-12-06): the layer settings button of image layers opens Change Image File…, Reload Image File, Colorize…; video layers offer Change Video File…, Reload Video File. Battle Map ribbon Refresh/Edit File/Colorize and the battle tree "Edit File..." are removed (the map ribbon keeps its own until Phase 5). Video player objects are released in `playerGLUpdate` (GL context) and recreated. 4d distance line style + distance scale per battle (scale shown on the ribbon for battles; 0 = grid). 4e party icon (P1, P2) — **the party icon is a token on a token layer and scales with that layer like all other tokens (user decision 2026-12-06)**: stored on `LayerTokens` (`party`/`partyalticon`/`showparty`/`partyX`/`partyY`, centre position), DM item `MapPartyIconItem`, player token drawn by the layer; goes onto the token layer that already has it, else the selected token layer, else the first, else a new "Party" token layer on top; the World Map ribbon now also shows for battles (its scale = the grid scale of the selected layer's grid); draggable on the player window. A token layer that only holds the party icon does not count as a token layer for the map icon. 4f markers (P3): `BattleDialogModel` marker list + `showMarkers`, `<markers>` XML as on maps, DM items via `UndoMarker`, battle scene context menu Add/Edit/Delete Marker, ctrl-click opens the linked entry, player-window marker images in `PublishGLBattleRenderer`; `MapMarkerDialog` takes any campaign entry. **Built 2026-12-06.** Test round 1 (2026-12-06): items 2, 4, 5 pass; items 1, 3 and 6 fixed: (1) collapse button moved to the initiative panel's top-left, and the "show initiative" tab now lives in the workspace's right edge column under the toolbox tab (`WorkspaceFrame::addEdgeTab`, `btnInitiativeEdgeTab` in `mainwindow.ui`, `BattleFrame::initiativePanelCollapsedChanged`); it stays in the outer edge column when the toolbox is open (user decision); (3) deleting a token layer now removes and deletes its combatants and effects (`BattleDialogModel::handleLayerRemoved`, frame drops the widget on `combatantRemoved`); (6) selecting a party on the World Map ribbon crashed with infinite signal recursion (`BattleFrame::setParty` echoed `partyChanged` back to the ribbon), the echo is removed. Icons for the edge tabs and initiative options are in `src/todos`. Round 2: fixes 1/3/6 pass, items 7 and 8 pass. Item 9 failed: markers were added at scale 0 (invisible) because `LayerScene::_scale` is 0 for a battle that was never saved and reloaded; markers now use `BattleFrame::getMarkerFullSize()` (grid nearest the selected layer, else the default grid size). Round 3: item 9 passes. Item 10 failed: Ctrl+press on a marker (not selectable) was routed to the map-pan handler; `BattleDialogGraphicsScene::getMouseHandler` now leaves marker clicks alone. Item 11 and blurry markers: the size was applied three times (image shrunk to 10×icon scale, group scaled up, player pixmap painted scaled but not enlarged, so it was clipped). Now `MapMarkerGraphicsItem` takes a *full size* (scene units at icon scale 100), renders the icon once at 2× its scene size, never scales the group, and the player renderers scale the pixmap back by `getGraphicsItemPixmapScale()`. Battle markers: icon scale 100 = one grid square (new markers default to 100). Old maps keep their look (full size = 40 × party scale). **Phase 5 converter:** a map marker's new icon scale = old icon scale × 40 × party scale / grid scale. Also added: an open unpinned panel closes on a click elsewhere in the workspace (`WorkspaceFrame::updateOutsideClickFilter`). Items 10–11 and the panel behaviour to re-test. | Battles without token layers fully supported (A3), collapsible initiative panel, per-battle player initiative display, map icon when there are no token layers, party icon, markers, colorize, edit file, P6–P11 gaps, renderer support. Maps still exist. | Every P-item works on a **new** battle without token layers. Existing battles look the same as before (they inherit the global initiative display). |
| 5 | Map→battle: conversion + removal — **5c built 2026-12-08 (build and ctest pass, user to test): removed `mapframe` (+`.ui`), `mapframescene`, `publishglmaprenderer`, `ribbontabmap` (+`.ui`) from the tree and `CMakeLists.txt` (the stale `DMHelper.pro` was left alone). `MainWindow::connectBattleView()` now connects the View and World Map ribbons to `BattleFrame` once at startup (the map/battle switching and `connectWorldMapRibbon` are gone); the `CampaignType_Map` ribbon case and the tree's map "Edit File..." action are removed. `Map`, `MapFactory` and `LegacyMapConverter` stay to read old files. 5b tested OK 2026-12-08 (Map Manager Add Layer was disabled by a stale selection check, fixed; its button look comes from `frame`'s unscoped stylesheet, changed by the user in Designer). 5b built 2026-12-08 (build compiles; link blocked by a running DMHelper, user to test): New Entry Map and Media create a battle with the picture layer (plus FoW for Map) and no token layer, initiative None and the panel collapsed (`NewEntryDialog::createMapBattle`); `MapSelectDialog` lists every battle with a picture (`EncounterBattle::getMapMediaLayer/getMapFileName/getMapPreviewImage`) except the entry itself; New Entry → Combat → Select Source references the chosen battle's layers except token layers, and a reference in the source is followed to the original layer; Map Manager Create Entry makes a map-battle and Add Layer adds to the selected map or battle, above its topmost picture layer; the tree tooltip shows the picture file for map-battles (`CampaignTreeModel::updateToolTip`, refreshed when a battle turns into a map or back). Unused `BattleFrame::createNewBattle`/`selectRelatedMap` removed. 5a tested OK 2026-12-08 (opening, maps, saving). Found: a pre-3.1 build opened a 3.1 file as an empty campaign (and its save/autosave would overwrite it), because `Campaign::inputXML` silently stops on an unsupported version; a major bump would not help. Fixed with the user's approval: the campaign element is written as `<campaign-v3>` (old builds then report "Unable to find the campaign entry" and stop), all readers use `Campaign::findCampaignElement`, and this build refuses newer files up front (`Campaign::isVersionSupported`); decision record `dev/architecture/campaign-file-version.md`. Import/export postponed by the user (`todos`). Phase 4 passed 2026-12-07. Split into 5a (conversion, built 2026-12-07), 5b (presets, Map Manager, map select), 5c (removal, only after 5a passes).** 5a: `LegacyMapConverter::convert(root)` runs after `postProcessXML` in `MainWindow::openCampaign` (campaign marked dirty if anything was converted) and on the import campaign in `ObjectImportWorker::doWork` (converted battles' image/video layer files are imported like the map file was). Per map: new `EncounterBattle` with the map's id (`friend class LegacyMapConverter`), name, row, expanded, icon, audio track and children; model gets background colour, map rect, camera rect, distance line colour/type/width, distance scale = `mapScale`, show markers, initiative None, panel collapsed; layers *moved* with the new `LayerScene::takeLayer` (no `layerRemoved`), scene scale = party scale, selection kept; markers moved and rescaled (icon scale × 40 × party scale ÷ grid scale); party or alternate icon on a new top "Party" `LayerTokens` (map top-left position + half the icon = centre); `LayerReference::replaceReferenceObject` repoints references in all battles; `BattleDialogModel::clearLegacyMap` drops every `mapID` link (old battles keep the map's layers through their references, which now point at the battle). Map deleted only after the battle is in its place. `LayerScene::connectLayer` now also connects a reference's `referenceDestroyed`. Version 3.1 (`dmversion.h`); `Campaign::isVersionOlder`/`isLoadedVersionOlder`; the open warning and the first-save backup (`<name>_pre-v3-1.xml`, no dot because `backupFile` splits at the first dot) compare major and minor, and the warning explains that maps become battles. Not handled: importing a map onto an existing entry with the same id (the battle's `copyValues` does not copy the model). | `LegacyMapConverter`, version 3.1 with the generalised warning and backup, import path, Map/Media presets, Map Manager, map select. Remove `MapFrame`, `PublishGLMapRenderer`, `RibbonTabMap`. | Test campaigns with old maps (layered, pre-layer, blank, video, with party and markers, referenced by `LayerReference`, battles with `mapID`) open, convert, look the same, save, and reopen. A 3.0 build refuses the saved file. |
| 6 | Control hub (no behaviour change) — **built 2026-12-09 (build and ctest pass, user to test with 7–8).** Deviation: no separate control-object classes; the ribbon tabs themselves are the controls. `ControlHub` (`controlhub.h/.cpp`) owns the tabs and the publish proxy; `showControlsForType` replaces `setRibbonToType`; `setActiveFrame` unbinds/binds editors (`CampaignObjectFrame::bindControls/unbindControls/refreshControls`, connections kept with `addControlConnection`); `setPublishFrame` binds the publish strip separately, to the central pane only. `connectBattleView`, `battleModelChanged` and all ribbon members are gone from `MainWindow`. Renderer fixes: `EncounterTextEdit` now listens to `deactivated`; `BattleFrame::publishClicked` detaches an old renderer before taking a new one (no button flicker). | `ControlHub` + control objects, ribbon wired to them, frames get `bindControls`/`unbindControls`, the 281 `MainWindow` references and `connectBattleView` removed. | Every ribbon control drives its editor, and every editor's state shows on the ribbon (checklist per tab). |
| 7 | Frame hosts (no behaviour change) — **built 2026-12-09, untested.** `FrameHost` (`framehost.h/.cpp`) builds and owns the editor frames of one `CampaignObjectFrameStack`, with `activateObject/deactivateObject/showPage`, a `BLANK_PAGE` (player background colour, `PublishWindow::getBackgroundColor`/`backgroundColorChanged`) and `setControlsActive`. Two hosts: central (`publishHost`) and staging. No debug "switch host" action: staging (Phase 8) exercises the second host. Player-window input follows the registered renderer, which only the publishing frame registers. | `FrameHost` extracted, H2 created hidden, renderer handover audit, player-window input routed to the publishing host only. | Prep behaves exactly as before. A debug "switch host" action shows H2 working with full ribbon control. |
| 8 | Staging + Play routing — **built 2026-12-09, untested.** `stagingpanelframe` (+`.ui`, hand-written with the user's permission for that session; to be re-saved in Designer): handle drag, minimise, swap side, active border, content keeps 30% of the central width and is clipped at the outer edge; side and width saved in `OptionsContainer`. `PlayModeController`: Prep routes everything to the central host; Play shows the published entry (or the blank page) centrally and tree selections in staging; selecting the published entry minimises staging; a click in a pane makes it the active (ribbon-bound) host. Staging Publish button disabled until Phase 9; last-published is not tracked yet (Play with nothing published shows the blank page). | `stagingpanelframe` (+`.ui`), left/right, sizing and clipping, active-host indicator, tree selection → staging, blank page, player background getter. | Acceptance items 6–8 and 10, plus editing in staging for every type. |
| 9 | Publish swap — **tested OK 2026-12-12, with the follow-up rounds (space items, initiative buttons replacing the edge tab, combatant rows) passed 2026-12-13.** Built 2026-12-12: staging Publish (`PlayModeController::publishStaged`) re-parents the two stacks (`StagingPanelFrame::replaceStack`, `WorkspaceFrame::setCentralPane`) and swaps the hosts' roles (`FrameHost::setPublishHost`); frames cache their publish state (`CampaignObjectFrame::emitPublishState`) for the new central pane; 10% peek; last-published id kept by the controller (cleared on campaign close, which also un-swaps so the welcome page is in the centre). 4f was already in Phase 8. | Host swap, 10% peek, 4f, last-published. | Acceptance items 11–12. No state lost on either side after a swap. |
| 10 | Shared history — **built 2026-12-13, untested.** `CampaignTreeActiveStack` holds typed entries (object or monster) with a showable check set by `MainWindow`: in Play the published entry is skipped (it is already in the centre) and monsters are only shown in Play; deleted entries (and their children) are pruned in `removeCurrentItem`; an `_navigating` guard stops back/forward from pushing; `refresh()` re-evaluates the buttons on mode change and on publish. | Typed entries, routing by mode, skip rule, guard, pruning. | Acceptance items 9 and 13, plus history across mode switches. |
| 11 | Bestiary in staging — **built 2026-12-13, untested.** `FrameHost::BESTIARY_PAGE` (-2) embeds `BestiaryTemplateDialog` as a widget (lazy template load, `setMonsterUITemplate`); in Play `openMonster`/`openBestiary` show it in staging and push the monster on the history, in Prep the dialog opens as before. Staging Publish publishes the monster image without a pane swap (`FrameHost::publishMonster` → `publishMonsterImage`). The bestiary is written when the page is hidden (`dialogClosed` → `bestiaryClosed` → `writeBestiary`). | Embedded bestiary page per host, `openMonster` branch, save on deactivate. | Prep: dialog. Play: staging. Edits are saved and the image publishes. |
| 12 | Docs — **done 2026-12-19:** workspace chapter `doc-src/users-guide/01a-workspace.md` (#ch-workspace), `01-install.md`/`02-campaigns.md`/`09-player-screen.md` updated for PREP/PLAY, decision record `dev/architecture/workspace-modes.md`, spec moved to `dev/specs/prep-play-layout.md` (status note added), smoke case S29 in `docs-project/smoke/manual-checklist.md` + `smoke-spec.md` (P0) + pointer in `testdata/smoke/README.md`, feature rows A24–A28; docs build, check 0 errors/0 warnings. **Maps part done 2026-12-09:** `05-maps.md` rewritten for maps-are-battles, `06-layers.md`/`01-install.md`/`02-campaigns.md` updated, `dev/architecture/maps-are-battles.md` added; docs build, check 0 errors/0 warnings. Workspace-modes docs wait for Phases 9–11. | Decision records (`dev/architecture/workspace-modes.md`, `maps-are-battles.md`), spec moved to `dev/specs/`, user guide in `doc-src/`, smoke checklist in `testdata/smoke`. | Docs build and pass the check script. |
| 13 | Ribbon simplification — **built 2026-12-29 (build and ctest pass; Map tab and toolbox checked in the app in PREP and PLAY), user to test.** One **Map** tab replaces View/Map/Combat/World Map; `ControlGroupManager` moves the old tab classes' widgets between the Map tab (`RibbonTabMap`) and titled toolbox groups (`ToolboxGroupFrame`, `FlowLayout`) by category ALWAYS/PREP/PLAY/NEVER. Publish strip removed (toolbox Player's Window group; Publish via corner, staging, Ctrl+P). Tools tab removed (tools on DMHelper, Search on Campaign), Legacy hidden, Undo/Redo under the tree (hidden). Camera and brush menus; Sort/Clear and Statistics in the Combat group. Distance per square per grid (`GridConfig`, default 5) replaces the battle distance scale; height measuring, distance readout and World Map scale/resize removed. Combatant icon 32×32; BattleFrame margins 0. Docs, decision record, S29 and coverage A29 updated. Edited `.ui` files need a Designer re-save. | Builds; user confirms the layout in PREP and PLAY; text ribbon optimisation next. |

Phases 1–2 do not depend on 3–7 and could be done in parallel with them, but the plan keeps one subsystem at a
time.

# Open questions

None. Answered 2026-12-06:
- **V1:** the campaign file version becomes **3.1**.
- **V2:** the player initiative scale stays **global**.

# Risks

- **The file-format conversion (Phase 5) is the only step that can lose user data.**
  - Mitigations: backup before the first save, a broad set of test campaigns, and a converter that never deletes
    the `Map` until the battle has been built successfully. A `Map` that fails to convert is kept as-is, logged,
    and still opened by the legacy path until removal.
  - Removing `MapFrame` is therefore the very last step of Phase 5.
- **Phases 6–7 re-plumb about 200 connections.** A missed one shows as a dead button; one made twice shows as an
  action happening twice. Checked against per-tab checklists.
- **Renderer handover:** a dangling renderer pointer would crash. Covered by the Phase 7 audit.
- **Resources:** two live battle editors mean two graphics scenes, and a video battle in both hosts means two
  libvlc decoders. Measured in Phase 8. If it's too heavy, video is paused in the host that isn't publishing.
- **Ribbon focus confusion in Play:** to be tried with you in Phase 8 before Phase 9 builds on it.
- **`mainwindow.cpp` size:** Play logic goes into `PlayModeController`, and the control wiring leaves
  `MainWindow` entirely.
- **No automated UI tests:** the history logic, the sizing math and the converter's property mapping are kept
  free of widgets so they could be unit-tested.

# Files

**New** (each `.h` + `.cpp`, added to `CMakeLists.txt` in the same change):
- Part A: `legacymapconverter`
- Part B: `controlhub`, plus `textcontrols`, `battlecontrols`, `battlemapcontrols`, `battleviewcontrols`,
  `worldmapcontrols` and `audiocontrols`. Final grouping to be decided in Phase 6; they could share one file pair.
- Part C: `workspaceframe`, `sidepanelframe`, `modeswitch`, `framehost`, `stagingpanelframe` (+`.ui`),
  `playmodecontroller`

**Removed** (Phase 5): `mapframe` (+`.ui`), `publishglmaprenderer`, `ribbontabmap` (+`.ui`).

**`.ui` edits** (allowed this session; each one to be reviewed by you in Designer):
- `mainwindow.ui`
- the Options dialog (animation toggle)
- `battleframe.ui` (initiative hide)
- `ribbontabbattlemap.ui` (colorize, edit file)
- `ribbontabbattle.ui` (initiative toggle)
- `newentrydialog.ui` (only if the presets need it)
