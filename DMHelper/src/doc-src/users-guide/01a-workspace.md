# The workspace: PREP and PLAY {#ch-workspace}

<!--
Writer brief (Prep/Play plan Phase 12). Written 2026-12-19 from code: modeswitch.cpp, mainwindow.cpp
(setWorkspaceMode, openMonster, openBestiary, updateInitiativeButtons, updatePublishCornerButton), playmodecontroller.cpp,
framehost.cpp, stagingpanelframe.ui/.cpp, sidepanelframe.cpp, workspaceframe.cpp, mainwindow.ui (tooltips), and the
decision record dev/architecture/workspace-modes.md (take wording from its user-facing summary).
Smoke: S29.
-->

DMHelper's main window works in two modes. **PREP** is for preparing the game: you open entries and edit them.
**PLAY** is for running it at the table: the main area shows what your players see, and you look things up and get the
next scene ready in a **staging panel** beside it. The campaign tree, the ribbon and your entries are the same in both
modes. Only what the main area shows changes, and the staging panel exists only in PLAY.

## Switch between PREP and PLAY {#workspace-modes}

The switch is in the bottom-right corner of the window: **PREP** on the left, **PLAY** on the right. Click it to change
modes. It's only there while a campaign is open.

DMHelper always starts in PREP, and closing, opening or creating a campaign returns to PREP.

| | PREP | PLAY |
|---|---|---|
| The main area shows | The entry you selected, for editing | The published entry |
| Selecting an entry in the tree | Opens it in the main area | Opens it in the staging panel |
| Publishing | Not possible | The corner **Publish** button, the staging panel and <kbd>Ctrl</kbd>+<kbd>P</kbd> |
| Map controls | Preparation controls in the **Map** tab, play controls in the toolbox | Play controls in the **Map** tab, preparation controls in the toolbox |
| Monsters (bestiary) | Open in the **Bestiary** window | Open in the staging panel |
| Back and forward | Step through the main area | Step through the staging panel |

Switching to PREP doesn't stop publishing. Whatever is on the Player's Window stays there, and sharing on the network
keeps running.

## The side panels {#workspace-panels}

The campaign tree is on the left. The **toolbox** on the right has the **Player's Window** controls and, while a map or
battle is selected, the map controls that aren't in the ribbon (see [The map controls](#workspace-map-controls)). Each
side panel has two buttons in its header:

- **Collapse** (*Collapse the campaign tree to a tab on the window edge*) hides the panel. A small tab stays on the
  window edge. Click the tab to bring the panel back.
- **Pin** (*Pinned: the campaign tree has its own column. Unpinned: it is shown on top of the central pane*). Pinned,
  the panel has its own column next to the main area. Unpinned, it's drawn on top of the main area and doesn't take
  any room from it; clicking anywhere else in the main area closes it to its edge tab again (clicks on the ribbon
  don't).


Drag a panel's inner edge to change its width. DMHelper remembers each panel's width and whether it's pinned.

The panels slide in and out. If you'd rather they switched instantly, untick **Animate side panels** in **Options**.
The same option turns the staging panel's slide and the publish animation on and off.

## The map controls {#workspace-map-controls}

While a map or a battle is selected, its controls are split between the **Map** tab of the ribbon and the toolbox, in
named groups. What's in the ribbon depends on the mode: the controls you need now are in the ribbon, the others wait
in the toolbox. Toolbox buttons are smaller; hover over one for its name.

| Group | Controls | Where |
|---|---|---|
| **View** | **Pointer**, **Zoom in**, **Zoom out**, **Zoom to fit the entire battle**, **Select an area to zoom into** | Always the first group in the **Map** tab |
| **Grid** | **Grid** type, **Resize**, **Size** and **Angle**, the shift sliders, grid **Color** and **Width**, **Dist.** (the distance per grid square, see [Measure distances](#maps-measure)), **Snap** | **Map** tab in PREP, toolbox in PLAY |
| **Add** | **Add PC**, **Monsters**, **Add NPC**, **Add Object**, **Add Event**, **Add Marker** | **Map** tab in PREP, toolbox in PLAY |
| **Table Display** | **Lock Ratio**, **Lock Grid**, **Configure** (see [Real-size grids for table screens](#player-grid-lock)) | **Map** tab in PREP, toolbox in PLAY |
| **Camera** | **Move and edit the camera rectangle**, and the four camera presets: whole map, current zoom, visible area, select an area (see [The player camera](#player-camera)) | **Map** tab in PLAY, toolbox in PREP |
| **Fog of War** | **Fog of War**, **Draw/Erase**, **Smooth**, **Brush** (a menu: circle, square, rectangle or polygon), the brush **Size**, **Fill** | **Map** tab in PLAY, toolbox in PREP |
| **Actions** | **Cast Spell**, **Effects**, **Duplicate** | **Map** tab in PLAY, toolbox in PREP |
| **Party** | **Show Party**, with the party menu | **Map** tab in PLAY, toolbox in PREP |
| **Measure Distance** | **Line**, **Path**, and the measuring line's **Color**, **Width** and **Style** (see [Measure distances](#maps-measure)) | Always in the toolbox |
| **Draw** | **Draw**, the drawing tool menu, and the drawing colour, line type and width, fill and font (see [Drawing](#layers-draw)) | Always in the toolbox |
| **Display** | **Show Living**, **Show Dead**, **Show Effects**, **Movement**, **Show Markers** | Always in the toolbox |
| **Combat** | **Initiative** (how the initiative order is shown on the Player's Window; the button's picture shows the current choice), **Lair Actions**, **Sort**, **Clear** | Always in the toolbox |

The toolbox's **Player's Window** group is always at the top, whatever is selected, with **Measure Distance** under
it. The other groups follow in an order that suits the mode:

- **PREP**: Camera, Fog of War, Draw, Actions, Party, Display, Combat.
- **PLAY**: Add, Draw, Grid, Table Display, Display, Combat.

In the **Draw** and **Fog of War** groups, the button that turns the tool on (**Draw**, **Fog of War**) is on the left,
with a line after it, and the tool's settings are to its right.

Text entries work the same way: the **Entry** tab of the ribbon has only the **Animation** group (**Animation**,
**Speed**, **Play**, **Rewind**), and the editing tools are always in the toolbox, under **Player's Window**, in the
groups **Font**, **Style**, **Text Width**, **Edit** and **Tools** (see [Format text](#text-format)).

![PLAY with a battle published: the Map tab, the battle's initiative list and the toolbox](images/workspace-play-map-tab.png)

## PREP: prepare your game {#workspace-prep}

In PREP, DMHelper works like an ordinary editor. Select an entry in the campaign tree and it opens in the main area,
with the matching ribbon tabs (see [The ribbon tabs](#install-ribbon)). There's nothing to publish in PREP, so the
corner **Publish** button is hidden and <kbd>Ctrl</kbd>+<kbd>P</kbd> does nothing. The **Player's Window** controls in
the toolbox still work: you can open the Player's Window, rotate it or share it.

The top-right corner of the main area has a **Layers** button while the open entry has layers (a map, a battle or a
text). Click it to edit the layers, or use its arrow to choose the selected layer (see [The layer
stack](#layers-stack)).

## PLAY: run the game {#workspace-play}

### The main area {#workspace-play-main}

In PLAY, the main area always shows the **published** entry: the map, battle or handout on the Player's Window. You
can still work in it: reveal fog, move tokens, run the battle.

- If you stop publishing, it keeps showing the last entry you published.
- If nothing has been published yet, it's blank, in the Player's Window's background colour.

The top-right corner of the main area has a **Publish** button, the same as <kbd>Ctrl</kbd>+<kbd>P</kbd>: click it again
to stop publishing (see [Publish](#publish)). Next to it, the **Layers** button
works on the layers of the published entry, as in PREP.

### The staging panel {#workspace-staging}

Anything you open in PLAY opens in the staging panel, beside the main area: an entry selected in the campaign tree, a
monster from the bestiary, a link followed from a text. Use it to look things up or to set up the next scene while
the players look at the current one. You can edit everything in the staging panel just as in PREP.
<!-- VERIFY (user): a link followed from a text entry in PLAY opens in staging (FrameHost::linkActivated → tree selection). -->


The ribbon works on the pane you last clicked in. The staging panel has an orange border while the ribbon is working
on it.

The staging panel's title bar shows the staged entry's name, and these buttons:

| Button (tooltip) | What it does |
|---|---|
| **Show the initiative list** | Only for a battle with its initiative list hidden: shows it again. |
| **Layers** | Only for an entry with layers: click to edit the staged entry's layers; use the arrow to choose its selected layer. It doesn't change the main area's entry. |
| **Publish the staged entry to the player's window** | Publishes the staged entry (see below). |
| **Move staging to the other side** | Moves the panel between the left and right of the main area. |
| **Minimise staging** | Slides the panel out of the way. |

Drag the panel's inner edge to change its width, from almost covering the main area down to nothing. Below about a
third of the main area's width, the panel's content stops shrinking and slides off the edge instead, so it's never
squashed. When the panel is minimised, a small grip stays on the edge; drag it to bring the panel back. Opening
another entry brings it back too.

Selecting the published entry in the tree minimises the staging panel, because that entry is already in the main area.

DMHelper remembers which side the staging panel is on and how wide it is. It starts on the left.

### Publish from the staging panel {#workspace-publish}

Click **Publish the staged entry to the player's window** and the two panes swap places:

1. The staged entry moves to the main area and is published.
2. The entry that was published before moves into the staging panel, which keeps its place and size.

Both entries stay open as they were: the map's zoom, the selected tokens and the initiative list come along. A short
animation shows the two changing places. It follows the **Animate side panels** option.

If nothing was published before, the staging panel closes after the swap.

### Monsters {#workspace-monsters}

In PLAY, the bestiary opens in the staging panel instead of its own window: from **Bestiary** on the **DMHelper** tab, by
double-clicking a monster in a battle, or with back and forward. You can edit the monster there as usual.

Click the staging panel's publish button to publish the monster's picture. The bestiary page swaps into the main area
like an entry. A monster isn't a campaign entry, so the campaign tree doesn't mark it as published.

### Battles in the staging panel {#workspace-initiative}

A battle opened in the staging panel starts with its initiative list hidden, so the map gets the room. Click **Show
the initiative list** in the staging panel's title bar to show it. In a narrow staging panel the list takes at most
about two fifths of the width; wider rows scroll sideways.

When a battle swaps panes, its initiative list stays shown or hidden as it was. Hiding the list never changes the
initiative bar on the Player's Window (see [Battle display options](#player-battle-options)).

## Back and forward {#workspace-history}

The back and forward arrows (<kbd>Alt</kbd>+<kbd>Left</kbd> and <kbd>Alt</kbd>+<kbd>Right</kbd>) share one history in
both modes:

- In PREP they step through the entries shown in the main area. Monsters in the history are skipped, because they
  open in their own window in PREP.
- In PLAY they step through the staging panel, monsters included. The published entry is skipped, because it's
  already in the main area.

Deleted entries drop out of the history.

## Undo and redo {#workspace-undo}

The **Undo** and **Redo** arrows next to back and forward (<kbd>Ctrl</kbd>+<kbd>Z</kbd> and <kbd>Ctrl</kbd>+<kbd>Y</kbd>)
are there while a campaign is open. What they act on depends on where you last clicked, or what you last changed: a
change made with the toolbox or the ribbon counts for the entry you're working on. They do nothing while you hold a
mouse button down (in the middle of a drag). In a text field with nothing of its own to undo, <kbd>Ctrl</kbd>+<kbd>Z</kbd>
acts on the entry too.

- **The campaign tree:** adding, deleting, moving, renaming and changing the icon of entries (see
  [Remove entries](#campaign-remove)), and the campaign's publish **Transitions** (see [Transitions](#publish-transitions)).
- **An entry in the main area or the staging panel:** changes to that entry. In this version that's:
  - text entries, including the layers of their animation (see [Undo and redo](#text-undo));
  - on battles and maps, what you place on the map: moving or turning tokens, effects, markers and the party token,
    adding and removing tokens and effects, editing effects, moving tokens to another layer, and adding, editing and
    deleting markers. One drag is one step, however many things it moved;
  - on battles and maps, the layers: adding, removing and moving them, the changes you make in their rows in the
    Layers dialog, and their settings (see [Undoing layer changes](#layers-undo));
  - on battles and maps, the grid settings (see [Line up the grid](#battle-grid)) and the party token: **Show Party**
    and its picture (see [Show the party](#maps-party));
  - on battles and maps, fog of war: each brush stroke, rectangle, polygon, **Clear** and **Fill** is one step (see
    [Undoing fog](#fog-undo));
  - on battles and maps, drawings: drawing, erasing, deleting and moving them;
  - on battles, the combat: turns and rounds (**Next**, **Top**), rolling and sorting initiative, damage and
    healing, conditions, the Visible, Known and Done marks, initiative values, monster resources, and adding or
    removing initiative events, and the **Display** buttons (see [Undoing combat changes](#battle-undo));
  - characters: changes you make on the character sheet (see [Undoing character changes](#character-undo));
  - parties: the party picture (see [The party page](#characters-party-page));
  - sound tracks: **Repeat**, **Mute** and **Volume** on the **Track** tab (see [Play a track](#audio-play)).

  For other entries and other changes the arrows stay greyed out.

Each history keeps your last 50 steps. The arrows' tooltips name the next step. A battle or map keeps its history
when you switch to another entry, or move it between the main area and the staging panel, until you close the
campaign.

## What's saved {#workspace-persistence}

| In DMHelper's settings (all campaigns) | Not saved |
|---|---|
| Side panel widths and pinning; the staging panel's side and width; **Animate side panels** | The mode (DMHelper always starts in PREP); what's in the staging panel; the history; undo histories |

Whether a battle's initiative list is hidden in the main area is saved with the battle.
