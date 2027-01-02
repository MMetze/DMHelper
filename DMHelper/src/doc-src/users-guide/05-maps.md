# Maps and world travel {#ch-maps}

<!--
Writer brief (WP3, order 2). Rewritten 2026-12-09 for "maps are battles" (v3.1): a map is an EncounterBattle with no
token layers apart from one carrying only the party icon (EncounterBattle::isMap). Sources: newentrydialog.cpp
(createMapEntry/createMediaEntry), battleframe.cpp (party icon, markers, world map settings),
battledialoggraphicsscene.cpp (applyDistanceScale: the nearest grid's distance per square; MAP_DISTANCE_SCALE_PIXELS = 1000 for old
battles without a grid), gridconfig.cpp (distancePerSquare, default 5), battledialogmodel.cpp (old scale converted on load), layerimage.cpp (editSettings),
mainwindow.cpp (v3.0 -> v3.1 conversion message and pre-v3-1 backup), ribbontabworldmap.cpp, mapmarkerdialog.cpp.
Design record: dev/architecture/maps-are-battles.md.
Layers and fog are in ch-layers; the player camera and publishing are in ch-player-screen; battle grids in
ch-encounters.
Markers: VERIFY = read from code, not yet seen in the app.
-->

A *map* in DMHelper is any picture or video you want to look at with your players: a dungeon plan, a world map, a
city, a handout illustration, a moody video loop. This chapter covers adding maps, finding them with the Maps
manager, moving around them, measuring distances, and showing the party's travels on a world map.

Since version 3.1, a map is simply a battle with no combatants. Maps and battles open in the same view, with the same
**Map** tab and toolbox controls (see [The map controls](#workspace-map-controls)), and everything in this chapter works on battles too. In the
campaign tree a map has a map icon; as soon as you add a token layer to it (see [Layers, drawing and fog](#ch-layers))
it becomes a battle and its icon changes. For running combat, see [Building and running encounters](#ch-encounters).

## Add a map {#maps-add}

1. In the campaign tree, select the entry the map belongs under.
2. On the **Campaign** tab, click **Map**. The **New Entry** dialog opens on its map page.
3. Type a **Name**.
4. Next to **Map File (optional)**, click **Browse...** and pick an image or video file. You can also drag the file
   onto the dialog. A preview appears. To start from an empty map instead, leave the file out (see [Start with an empty
   map](#maps-blank)).
5. Tick the layers you want. You can add or remove layers later too, in [the Layers dialog](#layers-dialog).
6. Click **Create Entry**.

| Option | What it adds |
|---|---|
| **Add Blank Layer** | A plain coloured background, below everything else. Click the colour button to pick its colour, and set its **Width** and **Height**. It's ticked until you choose a map file; the size then follows the file. |
| **Add Fow Layer** | Fog of war. Ticked to start with. |
| **Add Drawing Layer** | A layer to draw lines, shapes and text on (see [Drawing](#layers-draw)). |
| **Add Grid Layer** | A grid. You fit its size when the map opens. |
| **Add Cloud Effect**, **Add Particle Effect** | Drifting cloud or mist, and rain or snow, on top of everything. |

The new map has no initiative and the initiative panel starts collapsed, since there's nobody to fight yet.

Pictures (PNG, JPEG and the other usual formats) and videos (MP4 and others that VLC can play) both work. A video
map plays on the Player's Window; in your own view you see a still frame from it.
<!-- VERIFY (user): the DM view of a video map shows a still, the Player's Window plays it (M42/M65). -->

You can also drag a picture or video file from your file manager straight onto the campaign tree. The **New Entry**
dialog opens with the file already filled in.

::: note
DMHelper doesn't copy the picture into your campaign; it remembers where the file is. Keep map files somewhere they
won't move, ideally next to your campaign file (see [Where campaign files keep their pictures and
sounds](#campaign-paths)).
:::

### Start with an empty map {#maps-blank}

You don't need a picture to make a map. For a sketch or an improvised battlefield:

1. On the **Campaign** tab, click **Map** and type a **Name**. Leave **Map File (optional)** empty.
2. Keep **Add Blank Layer** ticked and choose its colour and size. The preview shows how it will look.
3. Tick **Add Drawing Layer** if you want to draw on it. Untick **Add Fow Layer** if the players should see it all.
4. Click **Create Entry**, then use the **Draw** tools (see [Drawing](#layers-draw)).

### Media entries {#maps-media}

**Media** on the **Campaign** tab makes the same kind of entry as **Map**, but without fog of war. Use it for
things you just want to put on the players' screen: a portrait of the villain, a handout, a title card, an ambient
video. For a video, the two buttons next to **Media File** turn its sound and looping on or off.

### Replace a map's picture {#maps-edit-file}

The picture belongs to the map's image layer, so you change it there:

1. Open the **Layers** dialog (the **Layers** button next to **Publish**; see [The Layers dialog](#layers-dialog)).
2. On the image layer's row, click its settings button. A small menu opens.
3. Choose **Change Image File...** and pick the new file, or **Reload Image File** to read the same file again after
   you've edited it in another program.

The fog and everything else on the map stay as they are. If the new picture is a different size, revealed areas may
no longer line up with the rooms, so replace a picture with one of the same size when you can. The same menu has
**Colorize...** (see [Colourise a map](#layers-colorize)).

### Maps from older versions {#maps-older}

When you open a campaign from before version 3.1, DMHelper tells you its maps will be converted, and each map becomes
a battle with the same layers, markers and party token. The first time you save, a copy of the original file is put
in the backup folder with `pre-v3-1` in its name. Older versions of DMHelper can't open the converted campaign (see
[Campaigns from older versions](#campaign-versions)).

## The Maps manager {#maps-manager}

If you keep a big library of maps, the Maps manager helps you find the right one.

1. On the **DMHelper** tab, click **Maps**. The **DMHelper Map Manager** opens.
2. Next to **Location:**, click the plus button (*Browse to find another folder*) to add a folder to scan. Add as many folders as you like; DMHelper
   searches them and everything inside them.
3. Browse the folders on the left, and click a file to see a preview. Double-click a picture (or click the
   magnifier) to see it full size; press <kbd>Esc</kbd> or <kbd>Enter</kbd> to close it.

Similar file names (for example `Tavern_day.jpg`, `Tavern_night.jpg`, `Tavern_gridless.jpg`) are grouped together
so a folder of variants stays readable.

**Find a map.** Type in **Filter** to search file names and tags. Words starting with `#` only match tags, so
`#forest cave` finds files tagged *forest* with "cave" in the name. The **...** button lets you pick tags from a list,
and the clear button empties the filter.

**Tag your maps.** Select one or more files and type tags in the **Tags:** box below the preview. They're stored when
you press <kbd>Enter</kbd> or click somewhere else. With several files selected, the tags you type are *added* to each
file's own tags. **Auto Tag...** suggests tags from folder and file
names for the selected files.

**Use a map.**

- **Create Entry...** adds the selected file to your campaign as a new map (under the entry selected in the tree).
- **Add Layer...** adds the selected file as a new picture layer to the map or battle selected in the campaign tree.
  The new layer goes just above the map's existing pictures, so the grid, tokens and fog stay on top.

The list of folders and your tags are saved with DMHelper's settings, not in any campaign, and your map files are
never moved or changed. The buttons next to **Location:** also *Refresh the scan of this location* (the round arrow)
and *Remove this location from the list to scan*, which takes a folder off the list without deleting anything.

## Move around a map {#maps-navigate}

Moving around only changes *your* view. What the players see is set separately, with the player camera (see [The
player camera](#player-camera)).

| To | Do this |
|---|---|
| Zoom in or out | Hold <kbd>Ctrl</kbd> and turn the mouse wheel, or use **Zoom in** and **Zoom out** at the left of the **Map** tab (the magnifying glasses with + and −) |
| See the whole map | **Zoom to fit the entire battle** on the **Map** tab (the button with four arrows) |
| Zoom into an area | **Select an area to zoom into** on the **Map** tab (the dashed box with a magnifying glass), then drag a box |
| Move the map | Hold <kbd>Space</kbd> (or <kbd>Ctrl</kbd>) and drag, drag with the middle mouse button, or use the scroll bars |
| Stop the current tool | Press <kbd>Esc</kbd> |

DMHelper remembers where you were looking on each map.

## Measure distances {#maps-measure}

The **Measure Distance** group in the toolbox has two measuring tools:

- **Line** shows the straight-line distance between two points. Drag from one to the other.
- **Path** measures along a route. Drag along the road or river you want to follow.

The distance is shown on the map, next to the line, while you drag. Players see the line and the distance on the
Player's Window too, with the distance in the same size of text as the names in the initiative bar, however far the
camera is zoomed. The same group sets the line's **Color**, **Width** and **Style**. The lines disappear when you're
done; they aren't saved on the map.

Distances are counted in grid squares: each square is worth the grid's **Dist.** (distance per square), 5 unless you
change it. **Dist.** is in the **Grid** group, next to the grid's colour and width, and each grid keeps its own. It
has no units: use 5 for 5-foot squares, or 10 for a world map where a square is 10 miles.

A battle without a grid layer counts 5 per square of its grid size. Battles from older versions that had their own
distance **Scale** keep it: with a grid it becomes the grid's **Dist.**, without one it still counts that distance per
1,000 pixels of the picture.
<!-- VERIFY (user): an old battle with Scale > 0 and a grid shows the converted Dist. (scale x grid size / 1000, rounded). -->

## World maps and party travel {#maps-world}

Any map (or battle) can be a world map: you can show where the party is and mark places of interest.

### Show the party {#maps-party}

1. Click **Show Party** (in the **Party** group: the **Map** tab in PLAY, the toolbox in PREP). A party token appears
   on the map. **Show Party** starts off on a
   new map.
2. Use the little arrow on **Show Party** to choose the token: one of your parties' icons, the **Default Icon**, or
   **Choose icon...** for a picture of your own. The button shows the token's picture, or the default party icon while
   the map has no party token.
3. Set the grid's **Size** (in the **Grid** group) so the token looks right on the map.
4. Drag the token to wherever the party is.

The party token is an ordinary token, so its size is the size of the map's grid (the grid nearest to the selected
layer). The token sits
on a token layer; if the map has none, DMHelper adds one called **Party**. A token layer that only holds the party
token doesn't turn the map into a battle.

When the map is published, the party token shows on the Player's Window too. Its position is saved with the map.

**Undo** takes back showing or hiding the party, choosing another token picture, and dragging the token (see [Undo and
redo](#workspace-undo)).

<!-- VERIFY (user): party undo read from code (BattleFrame party setters → UndoLayerSettings; the token drag is part of the
     move gesture, UndoBattleMove) and checked by the smoke test (settings_undo, picture and Show Party); not yet tried
     in the app. -->

Moving the token is just a picture of where the party is. It doesn't move time on or track the route; use the
**Path** tool to measure a journey, and the calendar to move the date on (see [Time, counters and
overlays](#ch-time)).

### Match the scale to the map's grid {#maps-resize}

If your world map has a printed grid or hex grid, **Resize** in the **Grid** group helps you match it:

1. Click **Resize**. A see-through box with a 5 × 5 grid appears.
2. Drag the box over the map's grid, and drag its bottom-right corner until its squares match the map's squares.
3. Click the tick to accept, or press <kbd>Esc</kbd> to cancel.

This sets the map's grid scale, which in turn sets the size of the party token, markers and fog brushes, and lines up
the map's grid layer if it has one.

### Markers {#maps-markers}

Markers pin notes to places on the map: towns, dungeons, rumours, the place the dragon was last seen.

- **Add:** click **Add Marker** in the **Add** group (adds one in the middle of your view), or right-click the
  map where you want it and choose **Add Marker...**.
- **Edit:** double-click a marker, or right-click it and choose **Edit Marker...**.
- **Move:** drag it.
- **Read:** click a marker to show or hide its description.
- **Jump to the linked entry:** <kbd>Ctrl</kbd>+click the marker.
- **Delete:** right-click it and choose **Delete Marker...**, or click **Delete Marker** in its dialog. You're asked
  to confirm.

Adding, moving, editing and deleting markers can be undone (see [Undo and redo](#workspace-undo)).

The **Edit Marker** dialog has:

| Field | What it does |
|---|---|
| **Title:** | The name shown with the marker. |
| Visible to players (the tick box next to the title) | Whether players see this marker when the map is published. |
| **Icon:** | A pin, a banner, a flag, or a picture of your own. **Apply Color** tints it; **Scale** sets its size, where 100 is one grid square. |
| **Description:** | Notes shown when you click the marker. |
| **Encounter:** | An entry from your campaign to jump to with <kbd>Ctrl</kbd>+click, such as the town's notes or the dungeon's map. |

**Show Markers** in the toolbox's **Display** group shows or hides all markers. On the Player's Window, players only see markers
that are visible to players, and only while **Show Markers** is on. Descriptions are never shown to players.
<!-- VERIFY (user): marker descriptions don't appear on the Player's Window (M19: description toggle is DM-only). -->

::: tip
Use private markers as your own notes ("secret door here", "the bandits camp here on day 3"), and visible markers
for places the party knows about.
:::

## What's saved {#maps-persistence}

| Saved with the map in the campaign | Saved in DMHelper's settings | Not saved |
|---|---|---|
| The picture's location (not the picture), layers and fog, your view, the camera, the party token and its position, markers, line colours (each grid's **Dist.** is saved with its grid layer) | Maps manager folders and tags | Measuring lines, the current tool |

## Related {#maps-related}

- [Layers, drawing and fog](#ch-layers): fog of war, extra layers, colourising a map.
- [Player screen and privacy](#ch-player-screen): publishing a map, the player camera, rotating the view.
- [Building and running encounters](#ch-encounters): battle maps and grids.
