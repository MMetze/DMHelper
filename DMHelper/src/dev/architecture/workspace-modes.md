# Workspace modes: PREP and PLAY

Status: decided 2026-12-05 to 2026-12-17, implemented in Prep/Play plan Phases 1–11
([../plans/prep-play-layout.md](../plans/prep-play-layout.md)). Spec:
[../specs/prep-play-layout.md](../specs/prep-play-layout.md). Maps merging into battles, decided in the same plan, has
its own record: [maps-are-battles.md](maps-are-battles.md).

## Decision

- **One workspace, two modes.** PREP and PLAY share the main window's structure: campaign tree (left), central pane,
  toolbox (right), ribbon. PLAY changes what the central pane means and adds the staging panel. The PREP/PLAY switch
  (`ModeSwitch`) is in the status bar, hidden while no campaign is open. The app always starts in PREP, and closing,
  opening or creating a campaign returns to PREP. The mode is not saved.
- **Side panels.** The tree and the toolbox each have three states: collapsed (edge tab), overlay (over the central
  pane, closed by an outside click) and pinned (own column), with a Collapse button and one Pin toggle. Width and open
  state are user settings (`OptionsContainer`). The toolbox holds the Player's Window group and the map control groups
  not in the ribbon (see Ribbon simplification below). The overlays/sounds list (`PopupsPreviewFrame`) is under the tree.
- **PREP** (D2): the central pane shows the selected entry for editing. Nothing can be published (corner Publish and
  bestiary publish are hidden, Ctrl+P does nothing), but whatever is published stays published. The Player's Window
  controls in the toolbox stay available.
- **PLAY:** the central pane shows the published entry, or the last published entry when publishing is off, or a blank
  page in the Player's Window background colour when nothing has been published. Everything opened goes to the
  staging panel; selecting the published entry minimises staging.
- **Two editor hosts** (D1). Each pane has its own complete set of editor frames (`FrameHost`), so staging has full
  editing. The ribbon is bound to the pane the DM last clicked (`ControlHub` + `PlayModeController::eventFilter`); the
  publish controls always belong to the central pane. The staging panel's border shows when the ribbon is bound to it.
- **Layer buttons per pane** (2026-12-22, user request). Layer selection and the Layers dialog are not publish
  controls. Each pane has its own `LayerMenuButton` (the central pane's corner
  button, in PREP and PLAY, and the staging header button), shown while its entry has layers. Its `FrameHost` binds it
  to that host's current frame only, so the selected layer and the dialog are independent per pane. The buttons stay
  with their panes: the publish swap exchanges them between the hosts (`FrameHost::setLayerButton`).
- **Staging panel.** Resizable from 95% of the central pane down to nothing; below 30% of the central width the
  content keeps that width and is clipped at the outer edge. Side (default left) and open width are user settings.
  Header: title, initiative button (battle with a collapsed list only), layers (entry with layers only), Publish, swap
  side, minimise.
- **Publish swap.** Publish in staging swaps the panes' places and roles without closing either editor
  (`PlayModeController::swapHosts` moves the frame stacks): the staged entry is published in the centre, the
  previously published entry moves to staging, which keeps its place and size (no 10% peek: user decision
  2026-12-13). Animated by `PublishSwapOverlay` (snapshots swap, keeping their aspect ratio, then the real swap and
  publish run under the overlay, then it fades); gated by the "Animate side panels" option (D5).
- **Monsters** (D6). In PREP a monster opens in the bestiary dialog; in PLAY it opens on a bestiary page in staging.
  Publishing a staged monster swaps the bestiary page into the centre like an entry and publishes its image
  (2026-12-17). The tree's publish marker is not changed, since a monster is not an entry.
- **Initiative list in staging.** A battle activated in staging starts with its DM initiative list collapsed, as a
  view-only state that doesn't touch the battle's saved state (`BattleFrame::setInitiativeViewOverride`). In a swap
  the state moves with the battle (`moveInitiativeViewState`): going to the centre, it becomes the saved state. The
  list takes at most 40% of a narrow pane, never less than its header; rows scroll sideways
  (`BattleFrame::limitInitiativeWidth`). None of this changes the player-window initiative display (M2).
- **Ribbon simplification** (2026-12-29, user request: simplify). The publish strip is gone; Publish is the corner
  button, the staging header and Ctrl+P (`RibbonMain::clickPublish`, PLAY only). One `PublishButtonRibbon` (never
  shown itself) provides the toolbox's **Player's Window** group: Player's Window | rotate CW, colour, rotate CCW |
  Overlays, Transitions, Share (2026-12-30). Only its Publish depends on the entry; the window, rotation and colour
  controls are always enabled (they were disabled with Publish on the PREP/PLAY switch). The Tools tab is gone (its tools are on the DMHelper tab, Search on the Campaign tab, the
  table display locks with the map controls); the Legacy tab is hidden (dice and calendar keep Ctrl+D/Ctrl+K; battle
  Statistics, Market Gen, Countdown and YouTube have no entry point; Statistics was in the Combat group until the
  user moved it back, 2026-12-31: "it doesn't work well"); Undo/Redo sit under the tree, shown while a campaign is
  open and acting on the active pane's entry (text entries only so far, 2026-12-31: [undo.md](undo.md)). View, Map, Combat and World Map merge into one **Map** tab. `ControlGroupManager` moves the
  widgets of the old tab classes (which keep all signals and slots, so editor wiring is unchanged) into the Map tab
  (`RibbonTabMap`) or titled toolbox groups (`ToolboxGroupFrame`, `FlowLayout`, small 26 px buttons) by category:
  ALWAYS (ribbon: View), PREP (ribbon in PREP, toolbox in PLAY: Grid, Add, Table Display), PLAY (the reverse: Camera,
  Fog of War, Actions, Party), NEVER (toolbox: Measure Distance, Draw, Display, Combat; Draw moved here with all its
  settings, 2026-12-30). A nullptr in a group's items is a separator line; a group's first `leadCount` items are its
  lead (toolbox: on the left of a line, the rest wrapping to its right; ribbon: a line after them): Draw and Fog of
  War lead with their on/off button. The toolbox order is set per mode (`setToolboxOrder`, user decision
  2026-12-30): PREP Player's Window, Measure Distance, Camera, Fog of War, Draw, Actions, Party, Display, Combat;
  PLAY Player's Window, Measure Distance, Add, Draw, Grid, Table Display (not in the user's list, placed after Grid),
  Display, Combat. Clicking Draw on an entry without a drawing layer offers to add one at the top
  (`BattleFrame::validateDrawLayerExists`); No leaves Draw off. The fog brushes and the six drawing tools are one menu
  button each; the five camera buttons stay separate (user decision, 2026-12-29). The Drawing Tools dialog
  (`LayerDrawToolDialog`) is gone: `RibbonTabBattleView` holds the drawing settings and sends them to each
  `BattleFrame`'s `LayerDrawEngine` (`LayerDrawToolSettings`); settings a tool doesn't use are ignored, not disabled.
  Measuring (Line, Path) is with the measuring line's style in Measure Distance. Removed: the distance readout (the distance is drawn on the map), height
  in measuring, the battle-wide distance scale (replaced by each grid's distance per square, `GridConfig`, default 5;
  old scales convert on load when there is a grid), the World Map scale and resize (the grid's size and Resize do
  the same). The Campaign tab is only shown while a campaign is open (`ControlHub::setCampaignOpen`). The editor
  tabs (Map, Entry, Track) are removed and re-added as the active pane changes, which made Qt select another tab
  on a PREP/PLAY switch: `ControlHub` remembers whether the DM last chose an editor tab (ignoring Qt's own changes
  during `showControlsForType`) and selects the shown editor tab again.
- **Text controls** (user decision 2026-12-31). The same scheme for text entries: each group has a context
  (`ControlGroupManager::Context_Map` / `Context_Text`) with its own ribbon tab (a second `RibbonTabMap`, labelled
  with `RibbonTabText`'s window title, "Entry"), and toolbox groups show only while their context is active
  (`setActiveContext`). ALWAYS: Animation (Animation, Speed, Play/Pause, Rewind). NEVER: Font (font, size, colour),
  Style (B/I/U | alignment; split from Font because the flow layout has no line break), Text Width, Edit (Paste Rich,
  Hyperlink, Checkbox), Tools (Translate or Code). `RibbonTabText` is now a hidden logic owner like the map tab
  classes. Play on an unpublished text publishes it first, by the publish button's route (`FrameHost::publishRequested`:
  the publish controls for the publish pane, `PlayModeController::publishStaged` for staging), then starts the
  animation (`EncounterTextEdit::_playWhenPublished`); in PREP nothing is published, so Play does nothing.
- **History** (D4). One back/forward history for both modes (`CampaignTreeActiveStack`): PREP cycles the central pane
  and skips monsters; PLAY cycles staging, includes monsters and skips the published entry. Deleted entries are
  dropped.

## Why

New users found the all-in-one window overwhelming, and DMs at the table need to look things up and prepare the next
scene without disturbing what the players see. Two modes of one window, rather than two tools, keep one set of entries
and one way of working, and the staging panel gives PLAY a private workbench next to the published view.

## User-facing summary

DMHelper has two modes, switched in the bottom-right corner. In PREP you open and edit entries in the main area; there
is nothing to publish. In PLAY the main area shows what your players see, and anything you open goes to the staging
panel beside it, where you can edit it as usual. Publish in the staging panel swaps the two: the staged entry is
published in the main area and the previous one moves to staging. Monsters open in staging in PLAY and publish the same
way. Back and forward step through the main area in PREP and the staging panel in PLAY. The tree and the toolbox can be
pinned, laid over the main area or collapsed; their widths, and the staging panel's side and width, are remembered.
With a map or battle selected, the Map tab has the controls for the current mode and the toolbox has the rest; the
toolbox always has the Player's Window controls.

## Code

`mainwindow.cpp` (`setWorkspaceMode`, `openMonster`, `openBestiary`, `updateInitiativeButtons`,
`updatePublishCornerButton`, history check), `playmodecontroller.h/.cpp`, `framehost.h/.cpp`, `controlhub.h/.cpp`,
`workspaceframe.h/.cpp`, `sidepanelframe.h/.cpp`, `stagingpanelframe.h/.cpp/.ui`, `publishswapoverlay.h/.cpp`,
`modeswitch.h/.cpp`, `campaigntreeactivestack.h/.cpp`, `layermenubutton.h/.cpp`, `battleframe.cpp` (initiative view state and width),
`optionscontainer.cpp` (panel and staging settings), `controlgroupmanager.h/.cpp`, `ribbontabmap.h/.cpp/.ui`,
`toolboxgroupframe.h/.cpp/.ui`, `flowlayout.h/.cpp`, `ribbonmain.cpp`, `gridconfig.cpp` (distance per square). User guide: `doc-src/users-guide/01a-workspace.md`. Smoke: S29 in
`docs-project/smoke/manual-checklist.md`.
