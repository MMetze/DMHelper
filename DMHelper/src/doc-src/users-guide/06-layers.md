# Layers, drawing and fog {#ch-layers}

<!--
Writer brief (WP3, order 3). Written 2026-12-05 from the M inventory (M04, M36-M55, M66) and code:
layermenubutton.cpp + framehost.cpp (per-pane layer buttons, 2026-12-22; was the publish ribbon), layerseditdialog.cpp (layer types, remove confirm), ribbontabmap.cpp (Clear/Fill
label), mapframe.cpp (fill/clear confirm, undo stubs), battleframe.cpp (Draw offers to add a Drawing Layer at the top, 2026-12-30; Enter applies
polygon). Labels from ui-labels.md.
Constraints: no fog undo (K20). Don't describe the disabled GPU video path (LAYERVIDEO_USE_OPENGL).
Markers: VERIFY = read from code, not yet seen in the app.
-->

Maps and battles are built from **layers**, stacked like sheets of acetate: a background picture at the bottom, then
perhaps a grid, the tokens, some falling snow, and the fog of war on top. This chapter explains the layer stack,
each kind of layer, fog of war, drawing, and colourising a map.

## The layer stack {#layers-stack}

Each editor pane has its own **Layers** button, shown while its entry has layers. The button shows the selected layer's
icon.

- **The central pane:** in the pane's top-right corner, in PREP and PLAY, next to the corner **Publish** button.
- **Staging (PLAY):** in the staging header, next to its **Publish** button.

Each button works only on the entry in its own pane. Picking a layer in staging doesn't change the selected layer of
the entry in the central pane, and the other way round. When a publish swap changes the panes' places, each button
stays where it is and shows the layers of the entry that is now in its pane. The button works in two ways:

- **Click the arrow** to see the layers of that pane's map or battle, top layer first. Pick a layer to make it the
  *selected* layer. Fog, grid and drawing tools work on the layer of their kind nearest the selected one, which only
  matters when a map has more than one fog, grid or drawing layer.
- **Click the button** (or choose **Edit Layers...** at the bottom of the list) to open the **Layers** dialog for that
  pane's entry.

<!-- VERIFY: per-pane layer buttons (LayerMenuButton, bound by FrameHost); clicking the button opens the Layers dialog. -->

### The Layers dialog {#layers-dialog}

Each row is one layer, with the top layer first. In a row you can:

- rename the layer by editing its name;
- show or hide it, either for both views at once (**Combined DM/Player Visibility**) or separately for your view
  (**DM Visibility**) and the players' (**Player Visibility**);
- tick **Link Visibilty to previous layer** so that it shows and hides along with the layer above it;
- change its **opacity** (how see-through it is);
- move and resize it with **X:**, **Y:**, width and height, with the lock button keeping its proportions;
- open its settings, for the layer types that have them.

The buttons along the side:

| Button | What it does |
|---|---|
| **Add Layer...** | Adds a new layer. You pick the type (see below). |
| **Remove Layer...** | Removes the selected layer, after you confirm. There's no undo. |
| **Move Layer upwards/backwards**, **Move Layer downwards/forewards** | Moves the selected layer up or down the stack. |
| **Scale the layer to fit the scene** and the three buttons next to it | Resize the selected layer: stretch it to the scene, fit it inside the scene, cover the scene, or go back to its original size. |

The scene's overall width and height are shown at the bottom.
<!-- VERIFY: direction of the Up/Down buttons (whether "up" means towards the top of the list / in front). -->

Changes in the Layers dialog take effect straight away; there's no **Cancel**. Close the dialog with **Close**.

::: tip
Hiding a layer for players only is a quick way to keep a secret. A layer with a hidden trapdoor, a "night" version
of the map or a second floor can sit in the stack, visible to you and hidden from the players until you need it.
:::

### Kinds of layer {#layers-types}

| Layer | What it is | Settings |
|---|---|---|
| **Image** | A picture. | Position, size, opacity. Its settings button offers **Change Image File...**, **Reload Image File** and **Colorize...** (below). |
| **Video** | A video file. Players see it play; you see a still frame. Its row has buttons to turn its sound and looping on or off. | Sound, looping. |
| **Effect Video** | A video used as an effect, such as flames or mist laid over the map. Parts of it can be made see-through. | **Video Effect Settings**: make a colour channel or a chosen colour transparent, and **Colorize** it. |
| **FoW** | Fog of war. | Fog colour or texture (see [Fog settings](#fog-settings)). |
| **Tokens** | The tokens of a battle: characters, monsters and effects, and the party token of a world map. Adding a token layer to a map turns it into a battle. | Position. |
| **Grid** | A square, hex or isometric grid. | Set in the **Grid** group (see [Building and running encounters](#ch-encounters)). |
| **Blank** | A plain coloured rectangle, for an empty battlefield or a backdrop. | Colour and size. |
| **Cloud Effect** | Drifting cloud, smoke or mist. | **Effect Layer Settings**: size, thickness, direction, speed, how fast it changes (**Morph**), colour. |
| **Particle Effect** | Rain, snow or other falling particles. | **Particle Layer Settings**: a **Preset** (rain or snow), then count, speed, direction, drop angle, length, opacity, width, movement and colour. |
| **Drawing Layer** | Lines, shapes and text you draw yourself. | See [Drawing](#layers-draw). |

Cloud and particle effects move on the Player's Window. In your view they're shown still, so they don't get in your
way while you work.

A battle built on an existing map uses **reference layers**: links to the map's own layers, shown with a link icon.
They show the same picture and the same fog as the map. You can hide them, but not move or resize them; change the
original map instead.

## Fog of war {#fog}

Fog of war hides the parts of a map your players haven't explored. On the Player's Window fog is solid; in your view
it's see-through, so you can still read the map underneath.

A map gets fog when you create it with **Add Fow Layer** ticked. To add fog later, add a **FoW** layer in the Layers
dialog.

### Reveal and hide {#fog-tools}

The fog tools are in the **Fog of War** group, for a map or a battle. It's in the **Map** tab in PLAY and in the
toolbox in PREP (see [The map controls](#workspace-map-controls)):

1. Click **Fog of War** to start editing fog.
2. Check **Draw/Erase**. When it's on (the default), the tools **remove** fog. When it's off, they **add** fog back.
3. Pick a tool from the **Brush** menu:
   - **Circle Brush** and **Square Brush** paint freehand while you drag. **Size** sets how
     big they are, and **Smooth** gives them soft edges.
   - **Rectangle Select**: drag a rectangle.
   - **Polygon**: click the corners of an area one by one, then double-click,
     right-click or press <kbd>Enter</kbd> to finish. Press <kbd>Esc</kbd> to give up on the shape.
4. Click **Fog of War** again when you're done.

To clear or cover everything at once, use the big button at the end of the fog tools. It's called **Clear** while
**Draw/Erase** is on and **Fill** while it's off. Either way, DMHelper asks you to confirm. You can also right-click
the map and choose **Clear Fog of War**.

The brush size scales with the map: the brush is roughly **Size** tenths of a map square across, where the square
size comes from the map's grid or scale. On a small map the default brush can be very large, so start with a small
**Size**.
<!-- VERIFY: brush width = map scale x Size / 10 px (mapframe.cpp:1545). Polygon finish by Enter works on maps as well
     as battles (battleframe.cpp:1933 is battle-only; mapframe handles double-click/right-click). -->

::: warning
There's no undo for fog. If you reveal too much, turn **Draw/Erase** off and paint the fog back. Players only see
the result if the map is published, so experiment with **Publish** off.
:::

### Fog settings {#fog-settings}

Open the FoW layer's settings from its row in the Layers dialog. **Fog of War Layer Settings** has:

- **Fog of War Color**: the colour players see.
- **Texture**: a picture to use instead of a flat colour, such as parchment, clouds or stone, with its **Scale**.
- **Use Transparent Background**: if the texture has see-through parts, they stay see-through instead of being filled
  with fog.

### What the players see {#fog-players}

The players see the fog exactly as it is when the map is published, and every change you make while it's published
shows up straight away. A battle built on a map shares that map's fog, so revealing a room on the map reveals it in
the battle too, and the other way round.
<!-- VERIFY: shared fog between a map and a battle that references it (LayerReference). -->

## Drawing {#layers-draw}

You can draw lines, shapes and notes on any map or battle, for example to mark a collapsed tunnel, an area of
difficult terrain, or a spell's wall, or to sketch a whole map on a blank layer.

1. Click **Draw** in the toolbox's **Draw** group. It's the pencil on the left, in both modes. If the map or battle
   has no drawing layer yet, DMHelper asks **No Drawing Layer**: click **Yes** to add one at the top of the layers.
   You can also add a **Drawing Layer** yourself in the Layers dialog, or tick **Add Drawing Layer** when you create
   the map.
2. Pick a tool from the drawing tool menu, to the right of **Draw**: **Path** (freehand), **Straight Line**,
   **Ellipse**, **Rectangle**, **Text** (**T**) or **Eraser**. The button shows the tool you picked.
3. Set the drawing colour, line type and **Width** beside it. For rectangles and ellipses, tick **Fill** and pick a
   fill colour. For text, pick the font and its size. Settings that don't apply to the tool are ignored.
4. Draw on the map. For text, click where it goes and type it in.
5. Click **Draw** again to stop.

Drawings are separate objects: you can select and move them, and press <kbd>Delete</kbd> to remove the selected one.
The **Eraser** removes whole drawings, not parts of them. Click on or just next to a drawing with the rubber end of the
pencil. Drawings are saved with the map or battle.

::: note
**Draw** needs a drawing layer. If you click **No** when DMHelper offers to add one, **Draw** stays off.
:::

## Colourise a map {#layers-colorize}

**Colorize** changes the colours of a picture layer without touching the file: turn a daytime village into dusk, age
a map to sepia, or darken a dungeon.

1. In the **Layers** dialog, click the settings button on the picture layer's row and choose **Colorize...**. The
   **DM Helper Colorize** dialog shows the original and the result.
2. Pick one of the **Presets**: Sepia, Greyscale, Darkness or Morning. Or mix your own with the **R**, **G** and **B**
   values.
3. Optionally, tick **Overlay** to lay a colour over the whole map, and set its **Opacity**.
4. Click **OK** to apply it, or **Reset** to go back to the original colours.

The colour settings are saved with the layer; the picture file itself never changes. Each picture layer has its own. Videos are colourised with an
**Effect Video** layer's settings instead.
<!-- VERIFY: Colorize dialog accept button label (OK?) and preset names (mapcolorizedialog.cpp:21). -->

## What's saved {#layers-persistence}

Layers, their order, visibility, opacity, position and settings, the fog (everything you've revealed or covered),
drawings and colour settings are saved with the map or battle. The current tool, and which tool you used, aren't.
Picture and video files stay where they are on your computer: the campaign only remembers where they are.

## Related {#layers-related}

- [Maps and world travel](#ch-maps)
- [Building and running encounters](#ch-encounters): battle grids and the grid controls.
- [Player screen and privacy](#ch-player-screen): what players see and when.
