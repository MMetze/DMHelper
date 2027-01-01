# Player screen and privacy {#ch-player-screen}

<!--
Writer brief (WP3, order 4). Written 2026-12-05 from the M inventory (M26, M29-M32, M35, M56-M59), A08/A09, and
code: publishbuttonribbon.cpp, publishwindow.cpp (F/Esc), publishglframe.cpp (still frame, K15),
battleframe.cpp (camera, ratio lock), optionsdialog.cpp (initiative/token/health-bar choices), layertokens.cpp.
Constraints: K15 - unpublishing leaves a still of the last frame. K16 - no in-app screenshot. No display picker.
Markers: VERIFY = read from code, not yet seen in the app.
-->

DMHelper has two windows: yours, with all your notes, tools and secrets, and the **Player's Window**, which shows only
what you choose to show. This chapter explains how to put things on the Player's Window, how to control exactly what
players see, and how to set the window up on a second screen or a table TV.

## The Player's Window {#player-window}

The **Player's Window** group is always at the top of the toolbox, in both modes (see [The workspace: PREP and
PLAY](#ch-workspace)). Whatever is published stays on the Player's Window when you switch to **PREP**. Its controls
always work, whatever is selected and in either mode. From left to right:

| Control | What it does |
|---|---|
| **Player's Window** | Shows or hides the Player's Window. It doesn't change what's published. |
| **Rotate the published image clockwise** / **counter-clockwise**, with **Set the background color for the Player's Window** between them | The rotate buttons turn the players' picture by a quarter turn, for a TV lying flat on the table with players on several sides. Everything on the Player's Window turns together: the overlays stay in their corner of the turned picture, and on a map or battle so does the initiative bar, with the measured distance next to its line. All of them read the same way as the picture, including published portraits. The colour is the one around the edges when the picture doesn't fill the window. |
| **Overlays** | Counters and timers on top of the Player's Window (see [Overlays](#time-overlays)). |
| **Transitions** | How the Player's Window changes to a newly published entry (see [Transitions](#publish-transitions)). |
| **Share** | Shares the Player's Window on your local network (see [Share on network](#ch-share)). |

Publishing itself is in the main area and the staging panel (see below). The **Layers** button is there too: each pane has its own, in the main area's top-right corner and in the
staging header (see [The layer stack](#layers-stack)).

### Put the window on the right screen {#player-window-screen}

DMHelper doesn't have a setting for which screen the Player's Window uses. Move it the usual way:

1. Click **Player's Window** to open it.
2. Drag it onto your second monitor, TV or projector.
3. Click inside it and press <kbd>F</kbd> to make it fill that screen. Press <kbd>F</kbd> again, or <kbd>Esc</kbd>,
   to go back to a normal window.

Some set-ups that work well:

- **A second monitor facing the players**, or a TV on the wall. The classic set-up.
- **A TV lying flat on the table**, with miniatures on top. Use the rotate buttons so the map faces the right way,
  and see [Real-size grids for table screens](#player-grid-lock).
- **A projector** pointing at the table or a wall.
- **Phones and tablets at the table**: players can watch the Player's Window in their web browser over your Wi-Fi.
  See [Share on network](#ch-share).
- **Online play**: share the Player's Window in your video call or streaming software (for example OBS) instead of
  sharing your whole screen.

::: warning
When you share your screen online, share *only the Player's Window*. If you share the whole desktop, players see your
DM view too, with its notes, hidden monsters and see-through fog.
:::

## Publish {#publish}

1. Switch to **PLAY** mode with the switch in the bottom-right corner.
2. Select the entry you want to show in the campaign tree: a map, a battle, a text entry, a media entry, a party. It
   opens in the staging panel.
3. Click the staging panel's publish button (**Publish the staged entry to the player's window**). The entry moves to
   the main area and is published. If the Player's Window isn't open yet, it opens.

In **PLAY** mode there's a **Publish** button in the top-right corner of the main area (or press
<kbd>Ctrl</kbd>+<kbd>P</kbd>). It works on the entry in the main area. It stays on
(highlighted) while that entry is published. While it's on, the Player's Window follows along: reveal fog, move a
token or scroll the text, and players see it straight away. Click it to stop publishing, and again to publish the
main area's entry once more.
<!-- VERIFY (user): Ctrl+P acts on the central pane's entry in PLAY (publish controls belong to the central host). -->

When you publish the entry in the staging panel, it swaps places with the main area: the main area shows the
newly published entry, and the staging panel keeps its place and size, now holding the entry that was published
before. A short animation shows the two changing places. It follows the **Animate side panels** option in
**Options**.

### Transitions {#publish-transitions}

By default the Player's Window changes straight to the newly published entry. To soften the change, click
**Transitions** in the toolbox's **Player's Window** group and choose a **Transition**:

- **None**: the new entry appears straight away.
- **Crossfade**: the previous entry fades into the new one.
- **Fade through black**: the previous entry fades to black, then the new one fades in.
- **Wipe**: the new entry is uncovered from left to right.

**Duration** sets how long the transition takes. The transition is saved with the campaign. Overlays stay on top
throughout. There is no transition when you stop publishing, or when the Player's Window showed nothing before.

Changing the transition is a step in the campaign's history, like changes to the campaign tree: **Undo** right after it
takes it back (see [Undo and redo](#workspace-undo)).
<!-- VERIFY (user): transitions undo read from code (MainWindow::showPublishTransitions pushes on the campaign stack and gives
     the tree the focus); not yet tried in the app. -->

You can also publish a monster's or spell's picture from the bestiary or spellbook with <kbd>Ctrl</kbd>+<kbd>P</kbd>
while that window is open.
<!-- VERIFY (user): which entry types publish (text, media, party, map, battle; character?) and that the spellbook also
     publishes (the bestiary's Ctrl+P is in bestiarytemplatedialog.cpp:43). -->

### Stop publishing {#publish-stop}

Click **Publish** again to turn it off. The Player's Window then **keeps showing the last picture** as a still image:
it doesn't go blank, and further changes (fog, tokens) are no longer sent. To blank it, hide the Player's Window with
the **Player's Window** button, or publish something neutral, like a title card media entry.

Overlays (counters and timers) keep running on top of the still picture. (K15)
<!-- VERIFY (user): overlays stay live over the still after unpublishing (the still itself checked 2027-01-01). -->

::: tip
Make a **Media** entry with your campaign's logo or a "Taking a break" picture, and publish it between scenes.
:::

## What players see, and what they don't {#player-privacy}

| Thing | Your view | Players' view |
|---|---|---|
| Fog of war | See-through veil | Solid (colour or texture) |
| Layers | Shown if **DM Visibility** is on | Shown if **Player Visibility** is on |
| Map markers | All markers, with descriptions | Only markers visible to players, without descriptions, and only while **Show Markers** is on |
| Combatants with **Visible** unticked | Half see-through | Hidden |
| Combatants with **Known** unticked | Darkened | Hidden, and left out of the turn order |
| Health bars on tokens | Depends on the campaign's **Health Bars** option | Only with **DM and Player Views** |
| Monster names and stats | Yes | Only names in the initiative bar, depending on **Published Initiative Style** |
| Measuring lines | Yes | Yes, with the distance in the same size of text as the initiative bar's names |
| Selection boxes | Yes | No |
| The pointer | No | Yes, while **Pointer** is on |
| Campaign notes, text you haven't published | Yes | No |

<!-- VERIFY (user): the Visible/Known rows against the running app (battle chapter). Measuring lines checked 2026-12-30: published, distance in the initiative font. -->

Before a session, publish each map once with no one looking and check the Player's Window. It's the easiest way to
catch a layer that's visible to players by mistake.

## The player camera {#player-camera}

For maps and battles, players don't have to see the whole picture. The **player camera** is a rectangle that marks
the part of the map that's published. You see it as an outline on your map. The camera controls are in the
**Camera** group (the **Map** tab in PLAY, the toolbox in PREP):

| Button (tooltip) | What it does |
|---|---|
| **Move and edit the camera rectangle** | Lets you drag the rectangle, or its edges and corners, to change what players see. Click again when you're done. |
| **Set the camera rectangle to cover the whole map** | Shows the whole map. |
| **Match the camera rectangle to the current zoom** | Copies your current view: players see what you see right now. It doesn't keep following you afterwards. |
| **Match the camera rectangle to the visible parts of the map** | Fits the camera around everything that's been revealed from the fog. |
| **Select an area for the camera** | Drag a box to set the camera. |

The camera is saved with each map and battle, so each one reopens with the players' view you last set.
<!-- VERIFY (user): Esc leaves camera select/edit mode. -->

Your own zoom and scrolling never change the players' view; only the camera does. That means you can zoom right in to
read a room's notes while players keep looking at the whole floor.

### The pointer {#player-pointer}

Click **Pointer** at the left of the **Map** tab, or press <kbd>A</kbd> with the map or battle selected, to show a pointer on
the Player's Window wherever your mouse is. Use it to show the players exactly which door you mean. Press
<kbd>A</kbd> again to turn it off. You can choose your own pointer picture in **Options** (**Pointer Image:**).

## Real-size grids for table screens {#player-grid-lock}

If your players put miniatures on a TV lying on the table, you want the battle grid's squares to be exactly the size
of a miniature's base on the screen, whatever the zoom. The grid lock does that.

1. In the **Table Display** group (the **Map** tab in PREP, the toolbox in PLAY), click **Configure**. The **Configure Locked Grid** dialog opens.
2. Drag the dialog onto the table screen (where you'd put the Player's Window), and click **Fullscreen** so it fills
   the screen.
3. Set the **Grid Type** and adjust **Grid Size** until the squares on the screen match your miniatures' bases (one
   inch, usually). **Auto-Fit** calculates it from the screen's reported size, if the screen reports it.
4. Close the dialog.
5. Click **Lock Grid** in the same group.

With **Lock Grid** on, published battles are shown at that fixed scale: the camera keeps its size, and you can only
move it around, not zoom it. The four camera preset buttons, which would change its size, are greyed out.

**Lock Ratio**, in the same group, is a lighter option: it keeps the camera rectangle the same shape as the Player's
Window, so the picture is never squashed or letterboxed.

These settings are saved in DMHelper's settings, not in a campaign, because they describe your table, not your game.
<!-- VERIFY (user): Lock Grid applies to battles only; Auto-Fit depends on the monitor's reported physical size. -->

## Battle display options {#player-battle-options}

Some choices about what players see in battles are in **Options** (on the **DMHelper** tab), under **Player's Window
Presentation**. They apply to all campaigns:

| Option | Choices |
|---|---|
| **Default Published Initiative Style:** | The initiative bar on the Player's Window: **No Initiative**, **Icons Only**, **Icons and All Names** (the default), or **Icons and PC Names Only** (monsters show only their picture). |
| **Initiative Scale:** | How big the initiative bar is. |
| **Combatant Token Style:** | Which combatants get tokens on the Player's Window: **No Tokens**, **Monsters Only**, **Characters Only**, or **Characters and Monsters** (the default). The others are on your view only. |
| **Show Countdown Timer** and **Duration** | A countdown for each turn on the Player's Window, to keep things moving. Off by default. **Duration** is in seconds (15 by default). **Countdown Frame:** sets its picture. |
| **Pointer Image:**, **Selection Icon:**, **Active Icon:**, **Combatant Frame:** | Your own pictures for the pointer, the selection marker, the marker on the active combatant, and the frame around tokens. |

Health bars are set per campaign: in **Options**, on the **Campaign** tab, **Health Bars** is **Off (default)**,
**DM View only**, or **DM and Player Views**.

## Screenshots {#player-screenshots}

DMHelper doesn't have a button to save a picture of the Player's Window. Use your computer's own screenshot tool
(on Windows, <kbd>Win</kbd>+<kbd>Shift</kbd>+<kbd>S</kbd>; on a Mac, <kbd>Cmd</kbd>+<kbd>Shift</kbd>+<kbd>4</kbd>).
(K16)

## What's saved {#player-persistence}

| With the campaign | In DMHelper's settings | Not saved |
|---|---|---|
| Each map's and battle's camera and background colour; layer visibility; marker visibility; the campaign's **Health Bars** option | Initiative and token styles, countdown, pointer and icons, **Lock Grid**, **Lock Ratio** and the grid configuration | What's published, the rotation, where the Player's Window is and whether it's full screen |

## Related {#player-related}

- [Layers, drawing and fog](#ch-layers)
- [Building and running encounters](#ch-encounters): Known and Visible combatants.
- [Text, notes, handouts and linked content](#ch-text): publishing text and scrolling crawls.
- [Time, counters and overlays](#ch-time): overlays on the Player's Window.
