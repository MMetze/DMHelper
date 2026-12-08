# Maps and world travel {#ch-maps}

<!--
Writer brief (WP3, order 2). Written 2026-12-05 from the M inventory (M01-M20, M24, M27-M35) and code:
newentrydialog.cpp (createMapEntry/createMediaEntry), mapframescene.cpp (context menu, Ctrl+wheel),
ribbontabworldmap.cpp, mapmarkerdialog.cpp, mapframe.cpp (ruler scale /1000). Labels from ui-labels.md.
Layers and fog are in ch-layers; the player camera and publishing are in ch-player-screen; battle grids in
ch-encounters.
Markers: VERIFY = read from code, not yet seen in the app.
-->

A *map* in DMHelper is any picture or video you want to look at with your players: a dungeon plan, a world map, a
city, a handout illustration, a moody video loop. This chapter covers adding maps, finding them with the Maps
manager, moving around them, measuring distances, and showing the party's travels on a world map.

Fog of war and extra layers (a second image, a grid, rain or snow) are in the next chapter, [Layers, drawing and
fog](#ch-layers). Battles use maps too; see [Building and running encounters](#ch-encounters).

## Add a map {#maps-add}

1. In the campaign tree, select the entry the map belongs under.
2. On the **Campaign** tab, click **Map**. The **New Entry** dialog opens on its map page.
3. Type a **Name**.
4. Next to **Map File**, click **Browse...** and pick an image or video file. You can also drag the file onto the
   dialog. A preview appears.
5. Leave **Add Fow Layer** ticked if you want fog of war (you can always add it later), or untick it.
6. Click **Create Entry**.

Pictures (PNG, JPEG and the other usual formats) and videos (MP4 and others that VLC can play) both work. A video
map plays on the Player's Window; in your own view you see a still frame from it.
<!-- VERIFY: the DM view of a video map shows a still, the Player's Window plays it (M42/M65). -->

You can also drag a picture or video file from your file manager straight onto the campaign tree. The **New Entry**
dialog opens with the file already filled in.

::: note
DMHelper doesn't copy the picture into your campaign; it remembers where the file is. Keep map files somewhere they
won't move, ideally next to your campaign file (see [Where campaign files keep their pictures and
sounds](#campaign-paths)).
:::

### Media entries {#maps-media}

**Media** on the **Campaign** tab makes the same kind of entry as **Map**, but without fog of war. Use it for
things you just want to put on the players' screen: a portrait of the villain, a handout, a title card, an ambient
video. For a video, the two buttons next to **Media File** turn its sound and looping on or off.

### Replace a map's picture {#maps-edit-file}

To swap the picture for a new version (say you've redrawn the dungeon), select the map, click **Edit File** on the
**Map** tab (or right-click the map and choose **Edit File...**), and pick the new file. The fog and everything else
on the map stay as they are.

If the new picture is a different size, revealed areas may no longer line up with the rooms. Replace a picture
with one of the same size when you can.

## The Maps manager {#maps-manager}

If you keep a big library of maps, the Maps manager helps you find the right one.

1. On the **Tools** tab, click **Maps**. The **DMHelper Map Manager** opens.
2. Next to **Location:**, click the folder button to add a folder to scan. Add as many folders as you like; DMHelper
   searches them and everything inside them.
3. Browse the folders on the left, and click a file to see a preview. Double-click a picture (or click the
   magnifier) to see it full size; press <kbd>Esc</kbd> or <kbd>Enter</kbd> to close it.

Similar file names (for example `Tavern_day.jpg`, `Tavern_night.jpg`, `Tavern_gridless.jpg`) are grouped together
so a folder of variants stays readable.

**Find a map.** Type in **Filter** to search file names and tags. Words starting with `#` only match tags, so
`#forest cave` finds files tagged *forest* with "cave" in the name. The **...** button lets you pick tags from a list,
and the clear button empties the filter.

**Tag your maps.** Select one or more files and type tags in the tag box below the preview. With several files
selected, the tags you type are *added* to each file's own tags. **Auto Tag...** suggests tags from folder and file
names for the selected files.

**Use a map.**

- **Create Entry...** adds the selected file to your campaign as a new map (under the entry selected in the tree).
- **Add Layer...** adds the selected file as a new picture layer to the map or battle selected in the campaign tree.
  The new layer goes just above the map's existing pictures, so the grid, tokens and fog stay on top.

The list of folders and your tags are saved with DMHelper's settings, not in any campaign, and your map files are
never moved or changed. **Remove** (the folder button with the minus) takes a folder off the list without deleting
anything.
<!-- VERIFY: the tag edit box location and how tags are committed (Enter or leaving the box, mapmanagerdialog.cpp:670);
     the folder add/remove/refresh buttons' icons. -->

## Move around a map {#maps-navigate}

Moving around only changes *your* view. What the players see is set separately, with the player camera (see [The
player camera](#player-camera)).

| To | Do this |
|---|---|
| Zoom in or out | Hold <kbd>Ctrl</kbd> and turn the mouse wheel, or use the zoom buttons on the **View** tab |
| See the whole map | **Zoom to fit the entire battle** on the **View** tab (the button with four arrows) |
| Zoom into an area | **Select an area to zoom into** on the **View** tab, then drag a box |
| Move the map | Hold <kbd>Space</kbd> (or <kbd>Ctrl</kbd>) and drag, or use the scroll bars |
| Centre the view | Right-click the map and choose **Center View** |
| Stop the current tool | Press <kbd>Esc</kbd> |

<!-- VERIFY: the View tab zoom buttons have no text labels (tooltips "Zoom in", "Zoom out", "Zoom to fit the entire
     battle", "Select an area to zoom into"); describe them by icon once screenshots exist. Middle-button drag pans
     too (M28). -->

DMHelper remembers where you were looking on each map.

## Measure distances {#maps-measure}

The **View** tab has two measuring tools:

- **Line** shows the straight-line distance between two points. Drag from one to the other.
- **Path** measures along a route. Drag along the road or river you want to follow.

The distance appears in the box on the ribbon while you drag. **Color**, **Width** and **Style** change how the
measuring line looks. The lines disappear when you're done; they aren't saved on the map.

On a map, distances use the map's **Scale**, also on the **View** tab: it's the distance that **1,000 pixels** of
the map picture represent. For example, if your world map is 4,000 pixels wide and 800 miles across, 1,000 pixels is
200 miles, so set **Scale** to `200`. The scale has no units; use whatever your map uses.

In battles, distances come from the grid instead (see [Building and running encounters](#ch-encounters)).
<!-- VERIFY: the Scale explanation (mapframe.cpp:1677: length x scale / 1000); Path needs a Scale above 0. -->

## World maps and party travel {#maps-world}

Any map can be a world map. When a map is selected, the **World Map** tab lets you show where the party is and mark
places of interest.

### Show the party {#maps-party}

1. Click **Show Party** on the **World Map** tab. A party token appears on the map.
2. Use the little arrow on **Show Party** to choose the token: one of your parties' icons, the **Default Icon**, or
   **Choose icon...** for a picture of your own.
3. Set the token's **Scale** so it looks right on the map.
4. Drag the token to wherever the party is.

When the map is published, the party token shows on the Player's Window too, and you (or a player at a touch
screen) can drag it there as well. Its position is saved with the map.

Moving the token is just a picture of where the party is. It doesn't move time on or track the route; use the
**Path** tool to measure a journey, and the calendar to move the date on (see [Time, counters and
overlays](#ch-time)).
<!-- VERIFY: dragging the party token in the Player's Window moves it (mapframe.cpp:723). -->

### Match the scale to the map's grid {#maps-resize}

If your world map has a printed grid or hex grid, **Resize** on the **World Map** tab helps you match it:

1. Click **Resize**. A see-through box with a 5 × 5 grid appears.
2. Drag the box over the map's grid, and drag its bottom-right corner until its squares match the map's squares.
3. Click the tick to accept, or press <kbd>Esc</kbd> to cancel.

This sets the size of the party token and of fog brushes to match the map, and lines up the map's grid layer if it
has one.

### Markers {#maps-markers}

Markers pin notes to places on the map: towns, dungeons, rumours, the place the dragon was last seen.

- **Add:** click **Add Marker** on the **World Map** tab (adds one in the middle of your view), or right-click the
  map where you want it and choose **Add Marker...**.
- **Edit:** double-click a marker, or right-click it and choose **Edit Marker...**.
- **Move:** drag it.
- **Read:** click a marker to show or hide its description.
- **Jump to the linked entry:** <kbd>Ctrl</kbd>+click the marker.
- **Delete:** right-click it and choose **Delete Marker...**, or click **Delete Marker** in its dialog. You're asked
  to confirm, and there's no undo.

The **Edit Marker** dialog has:

| Field | What it does |
|---|---|
| **Title:** | The name shown with the marker. |
| Visible to players (the tick box next to the title) | Whether players see this marker when the map is published. |
| **Icon:** | A pin, a banner, a flag, or a picture of your own. **Apply Color** tints it; **Scale** sets its size. |
| **Description:** | Notes shown when you click the marker. |
| **Encounter:** | An entry from your campaign to jump to with <kbd>Ctrl</kbd>+click, such as the town's notes or the dungeon's map. |

**Show Markers** on the **World Map** tab shows or hides all markers. On the Player's Window, players only see markers
that are visible to players, and only while **Show Markers** is on. Descriptions are never shown to players.
<!-- VERIFY: marker descriptions don't appear on the Player's Window (M19: description toggle is DM-only). -->

::: tip
Use private markers as your own notes ("secret door here", "the bandits camp here on day 3"), and visible markers
for places the party knows about.
:::

## What's saved {#maps-persistence}

| Saved with the map in the campaign | Saved in DMHelper's settings | Not saved |
|---|---|---|
| The picture's location (not the picture), layers and fog, your view, the camera, the party token and its position, markers, the measuring **Scale**, line colours | Maps manager folders and tags | Measuring lines, the current tool |

## Related {#maps-related}

- [Layers, drawing and fog](#ch-layers): fog of war, extra layers, colourising a map.
- [Player screen and privacy](#ch-player-screen): publishing a map, the player camera, rotating the view.
- [Building and running encounters](#ch-encounters): battle maps and grids.
