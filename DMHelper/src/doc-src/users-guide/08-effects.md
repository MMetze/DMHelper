# Effects, spells and presentation {#ch-effects}

<!--
Writer brief (WP3, order 6). Written 2026-12-05 from the B inventory (B37-B44), R71-R84 and code:
battledialoggraphicsscene.cpp (background and effect menus), battledialogeffectsettings*.ui, dicerolldialogcombatants.ui,
spellbooktemplatedialog.ui. Labels from ui-labels.md.
Constraints: K10 - spellbook import/export are not implemented; don't document them.
Markers: VERIFY = read from code, not yet seen in the app.
-->

Effects are the shapes and animations you place on a battle map: a fireball's blast radius, a cone of cold, a wall
of fire, a campfire's glow, a summoned creature's picture. This chapter covers placing and editing effects,
resolving saving throws for everything caught in an area, and setting up spells so they place their own effects.

## Add an effect {#effects-add}

On a battle, either:

- click **Effects** in the **Actions** group (the **Map** tab in PLAY, the toolbox in PREP) and choose the kind of
  effect, or
- right-click an empty part of the battle map and choose one of the **Create ... Effect** items. The effect appears
  where you clicked.

| Effect | What it's for |
|---|---|
| **Radius** | Spheres and circles: *fireball*, *darkness*, an aura. |
| **Cone** | Cones: *burning hands*, a dragon's breath. |
| **Cube** | Cubes and squares: *thunderwave*, a pit. |
| **Line** | Lines: *lightning bolt*, a wall. |
| **Smoke** | Animated smoke or fog clouds. |
| **Fire** | Animated flames. |
| **Sparks** | Animated sparks, with presets such as a torch, arcane sparks or a forge strike. |
| **Light** | A glowing, optionally flickering light. |

The effect's settings open straight away. If you click **Cancel**, the effect stays on the map with its default
settings; delete it if you didn't want it.

You can also add pictures and videos to a battle as objects: **Add Object** in the **Add** group (or **Add Image
Object...** on the background's right-click menu) for a picture, and **Add Video Object...** for a video. Use them
for things that sit on the map: a wagon, a statue, a portal, a swirling vortex.

## Move, rotate and edit effects {#effects-edit}

- **Move**: drag the effect with the left mouse button.
- **Rotate**: drag it with the *right* mouse button. Or type a **Rotation** in its settings.
- **Edit**: double-click it, or right-click it and choose **Edit Effect...**. If you've selected several effects of the
  same kind, you edit them all at once.
- **Duplicate**: right-click it and choose **Duplicate...**, or click **Duplicate** in the **Actions** group.
- **Delete**: press <kbd>Delete</kbd> (or <kbd>Backspace</kbd>), or right-click and choose **Delete Effect...**.
  You're asked to confirm.
- **Attach to a token**: right-click it and choose **Link Effect...**, then pick a combatant. The effect then moves
  with that combatant, which is perfect for an aura or a light carried by a character. **Unlink Effect** detaches it.

**Undo** takes back adding, duplicating, moving, rotating and deleting effects, including **Apply & Delete Effect**
(see [Undo and redo](#workspace-undo)). Changes made in an effect's settings are one step too, for all the effects
you edited at once.

<!-- VERIFY (user): effect settings undo read from code and checked by the smoke test (layer_undo); not yet tried in the app. -->


<!-- VERIFY (user): linked effects follow the combatant when it moves (B14). -->

### Effect settings {#effects-settings}

Every effect has:

| Setting | What it does |
|---|---|
| **Name** | Shown when you hover over the effect. |
| **Visible** | Untick to hide the effect from players. Handy for a trap only you should see. |
| **Active** | While ticked, combatants inside the effect are highlighted. Untick it to keep the shape on the map without highlighting anyone. |
| **Size** (or **Radius**) | In feet. |
| **Width** | In feet, for lines and objects. |
| **Rotation** | In degrees. |
| **Color**, **Opacity** | The colour and how see-through it is. |

The animated effects have extra settings:

- **Smoke**: **Density**, **Center Color** and **Edge Color**, **Billow Factor**, **Wind Direction** and **Wind
  Strength**.
- **Fire**: **Intensity**, **Dark Color** (edges) and **Light Color** (centre), **Flicker Speed**.
- **Sparks**: **Presets**, **Particle Count**, **Glow Radius** and **Glow Opacity**, **Arc Falloff** (sparks fall
  back down), **Fade Distance**, **Spark Speed**, **Wind Direction** and **Wind Strength**.
- **Light**: **Gradient Type** (how the light fades towards the edge), **Flicker Enabled**, **Flicker Frequency** and
  **Dim Amplitude**.

Video objects have **Play Audio**, and under **Video Effects** they can make a colour channel or a chosen
**Transparent Color** see-through, and be tinted with **Colorize**.

Animations play on the Player's Window. Check them there: your own view shows a simpler outline.

## Resolve an area effect {#effects-apply}

When a fireball goes off, DMHelper can roll everyone's saving throw and apply the damage:

1. Place the effect so it covers the targets.
2. Right-click the effect and choose **Apply Effect...**. The **Apply Effects** dialog lists every combatant inside it.
3. Under **Roll**, set up the saving throw: the dice (normally 1d20) and modifier, the **Target DC**, and the **Check
   Type** (for example a Dexterity saving throw). Each combatant's own modifier is taken from their sheet. Tick
   **Include Dead** if dead combatants should be listed too.
4. Click **Roll**. Each combatant's result is shown, with successes and failures marked. You can untick a combatant to
   leave them out, or use their advantage or disadvantage buttons to roll again for them.
5. Under **Damage**, type the **Damage:**, or roll it with the dice next to it. Tick **Half Damage on Save** if
   successful saves take half damage (otherwise they take none).
6. Apply the result:
   - **Apply Effect** applies the damage to those who failed (and half to those who succeeded, if ticked).
   - **Apply Conditions...** applies conditions to those who failed.
   - **Apply & Delete Effect** applies the damage and removes the effect from the map.

If nobody is inside the effect, DMHelper tells you so.
<!-- VERIFY (user): the Apply Effects dialog flow (dicerolldialogcombatants.cpp:189), the per-row advantage/disadvantage
     controls and their labels, and whether the dialog stays open after Apply Effect. -->

There's no automatic attack roll against Armor Class: for attacks, roll with **Roll Dice** (see [Dice](#ref-dice)) and
use **Damage...** on the target.

## Spells {#effects-spells}

The **spellbook** holds spell descriptions, and each spell can say what effect to put on the map when it's cast.

### Cast a spell {#effects-cast}

In a battle, right-click the map where the spell goes and choose **Cast Spell...**, or click **Cast Spell** in the
**Actions** group, then pick the spell. DMHelper places the spell's shape (and its picture, if it has one) on the map,
named after the spell.

Casting places the effect only: it doesn't roll attacks, use up spell slots or deal damage by itself. To resolve it,
use **Apply Effect...** as above. If the spell lists conditions, they're ready to apply in that dialog.

### The spellbook {#effects-spellbook}

Open the spellbook with **Spellbook** on the **DMHelper** tab, or <kbd>Ctrl</kbd>+<kbd>H</kbd>.

- Find a spell by typing its name, or step through the spells with the arrow buttons (or the <kbd>Left</kbd> and
  <kbd>Right</kbd> keys).
- **New Spell** adds a spell. **Delete Spell** removes the current one, after you confirm.
- Edit the spell's details: **Level:**, **School:**, **Casting Time:**, **Range:**, **Components:**, **Duration:**,
  **Classes:**, **Ritual:** and **Description**.
- **Rolls:** holds the dice the spell uses (for example `8d6`), and **Effect Conditions (CSV):** the conditions it
  applies, both as comma-separated lists.

Under **Effect**, choose the shape the spell places when it's cast:

- **Effect Shape**: **None**, **Radius**, **Cone**, **Cube**, **Line** or **Object**;
- **Size:** in feet;
- whether the shape is active, its colour and **Opacity**;
- a picture (token) to show with it: type a file name or click **...**, and rotate it with the arrow buttons.

Changes are saved to the spellbook file when you close the spellbook window. The spellbook is shared by all your
campaigns that use it; it isn't part of any one campaign.

The D&D 5e (2014 and 2024) rule sets come with a spellbook. The 2e, 3.5e, Daggerheart, Shadowdark and Deathbringer
rule sets don't.

::: note
There's no button to import or export a whole spellbook. To share spells, include them in a campaign export (see
[Share content between campaigns](#campaign-export)), or copy the spellbook file itself (see [Your data folder and
updates](#data-folder)).
:::

## What's saved {#effects-persistence}

Effects and objects (with their positions, sizes, rotations and settings) are saved with the battle. Pictures and
videos used by objects stay where they are on your computer. Spells are saved in the spellbook file.

## Related {#effects-related}

- [Building and running encounters](#ch-encounters)
- [Layers, drawing and fog](#ch-layers): cloud and particle layers for weather over a whole map.
- [Reference and preparation tools](#ch-reference): the bestiary and dice.
