# Building and running encounters {#ch-encounters}

<!--
Writer brief (WP3, order 5). Written 2026-12-05 from the B inventory (B01-B52, corrected for the WP-F1 fixes K1, K3,
K4, K5, K6, K17) and code: battleframe.cpp (context menus, Top/Next), battledialoggraphicsscene.cpp (background
menu, Ctrl+wheel), combatantdialog.ui, ruleinitiative*.cpp (strategy names), newentrydialog.cpp (K19).
Constraints: K7 - no automatic recharge or death saves. No shortcut for Next. 2e: lower first. K20 - combat-state
undo since 2026-12-31 (BattleFrame combat watcher, UndoBattleCombat); not moved distance, grouping, sheet-side values.
Grid settings undo since phase 6 (2026-12-31); Display filter buttons undo (BattleFrame::setDisplayFilter) same day.
Effects and spells are in ch-effects.
Markers: VERIFY = read from code, not yet seen in the app.
-->

A *battle* is a map with tokens on it and an initiative tracker beside it. This chapter covers setting up a battle,
adding combatants, running initiative and rounds, tracking hit points, conditions and resources, and the battle's
statistics. Area effects and spells have their own chapter, [Effects, spells and presentation](#ch-effects).

## Set up a battle {#battle-new}

1. In the campaign tree, select where the battle belongs (often under the map or adventure it's part of).
2. On the **Campaign** tab, click **Combat**. The **New Entry** dialog opens on its combat page.
3. Type a **Name**.
4. Choose the **Combat Source**, the map the battle takes place on:
   - **Select Source...** picks a map or battle that's already in your campaign. The new battle *shares* its pictures
     and fog, so anything revealed there is revealed in the new battle too. Tokens are never shared: the new battle
     gets its own. The top of its list also has **Load New Map Image...** and **Create Blank Map...**.
   - **Browse...** picks a picture or video file.
5. Tick **Add Fow Layer** for fog of war on the battle. (Leave it unticked when you've picked a map that already has
   fog.)
6. Tick **Add Grid Layer** for a grid, and set the **Grid Size** in pixels.
7. Click **Create Entry**.

The battle opens with every **active** character from your parties already on the map, near the middle. (To leave
someone out, untick them in the campaign tree before creating the battle; see [Parties and
characters](#ch-characters).)

### Line up the grid {#battle-grid}

A grid sizer (a see-through box with a 5 × 5 grid) appears in the top-left corner of a new battle:

- Drag it over a part of the map with printed squares, then drag its bottom-right corner until its squares match the
  map's. Click the tick, or press any key other than <kbd>Esc</kbd>, to accept. The grid and the tokens snap to that
  size.
- Click the cross, or press <kbd>Esc</kbd>, if you'd rather set the grid by hand.

You can bring the sizer back any time with **Resize** in the **Grid** group (the **Map** tab in PREP, the toolbox in
PLAY). The same group has the rest of the grid settings:

| Control | What it does |
|---|---|
| **Grid** | The grid type: square, hex, isometric square or isometric hex. |
| **Size** | The size of a grid square in map pixels. Larger numbers mean larger squares. Tokens size themselves to match. |
| **...** next to **Size** | Works the size out from how many squares fit across the map. |
| **Angle** | The angle of an isometric grid. |
| **H-Shift**, **V-Shift** | Slide the grid sideways or up and down to line it up with the map. |
| **Color**, **Width** | How the grid lines look. |
| **Dist.** | The distance one grid square stands for when you measure, 5 unless you change it (see [Measure distances](#maps-measure)). |
| **Snap** | Snaps tokens to the grid when you move them. |
| **Refresh** | Reloads the battle's map. |

**Undo** takes back grid changes, including the sizer's (see [Undo and redo](#workspace-undo)). Clicking the arrows of
the same box several times in a row, or typing a number, is one step.

<!-- VERIFY (user): grid Size arrows (two clicks = one step) and Undo checked 2026-12-31 in the app; the other grid controls
     read from code (BattleFrame grid setters → UndoLayerSettings, merge by step name) and checked by the smoke test
     (settings_undo). -->

::: note
When the battle uses a map from your campaign, the **Grid Size** you type in the **New Entry** dialog is ignored,
and the grid starts at the map's own scale (often 96). Set **Size** in the **Grid** group afterwards, or use the grid
sizer. (K19)
:::

The fog of war tools work on battles as described in [Fog of war](#fog).

## Add combatants {#battle-combatants}

The **Add** group (the **Map** tab in PREP, the toolbox in PLAY) and the right-click menu on an empty part of the
battle map add combatants:

| Button | Right-click menu | Adds |
|---|---|---|
| **Add PC** | **Add PC...** | A character from one of your parties who isn't in the battle yet. |
| **Monsters** | **Add Monsters...** | Monsters from the bestiary. |
| **Add NPC** | **Add NPC...** | A character who isn't in a party. |
| **Add Object** | **Add Image Object...** | A picture placed on the map: a cart, a statue, a summoned creature (see [Effects, spells and presentation](#ch-effects)). |

### Add monsters {#battle-monsters}

**Monsters** opens the **Add Monsters** dialog:

1. Choose the **Class:** (start typing the monster's name). The **...** button opens it in the bestiary.
2. Set the **Number of Monsters:**.
3. Under **Override Values**, optionally:
   - give them a **Name:** (when you add more than one, they're numbered automatically: *Goblin#1*, *Goblin#2*...).
     A later batch with the same name carries on from the highest number already in the battle, and a single monster
     added to a battle that already has one with its name gets the next number too;
   - set their **Hit Points:**, or leave it blank for rolled hit points, or tick **Use Average HP**;
   - keep **Use Random Initiative** ticked to roll their initiative now, or untick it and type an **Initiative:**;
   - tick **Sort Initiative** to re-sort the tracker straight away;
   - tick **Use Random Tokens** if the monster has several pictures and you want a mix;
   - set **Visible** and **Known** (see [Hidden and unknown combatants](#battle-hidden));
   - change the **Size** in squares;
   - choose the **Layer:** if the battle has more than one token layer.
4. Click **OK**.

The new tokens appear in the middle of your view, each one a little down and to the right of the one before, so drag
them where they belong.

You can also drag a picture file onto the battle map. DMHelper asks whether to use it as a **Layer**, a **Token** (an
image object) or a **Monster**. **Monster** asks for a name and creates a new bestiary entry with that picture.
<!-- VERIFY (user): drop dialog choices Layer / Token / Monster / Cancel (battledialoggraphicsscene.cpp:1646). -->

### Copy and duplicate {#battle-duplicate}

- <kbd>Ctrl</kbd>+<kbd>C</kbd> and <kbd>Ctrl</kbd>+<kbd>V</kbd> copy the selected monsters and paste copies in the middle
  of your view, keeping their positions relative to each other.
- **Duplicate** in the **Actions** group, or **Duplicate...** on a token's right-click menu, duplicates the selected
  monsters.

Characters can't be duplicated: each character appears in a battle at most once.

## The battle screen {#battle-screen}

The battle map is on the left. On the right is the **initiative tracker**: one row per combatant, in initiative order,
with their hit points, conditions and the details your rule set shows. Each value has a small icon in front of it;
hover over a value to see what it is. Above the list is a row of turn controls (icon buttons; hover over one to see its
name):

| Button | What it does |
|---|---|
| **Roll** | Opens the **Roll Initiative!** dialog to enter everyone's initiative, then sorts the list. |
| **Next** | Ends the current turn and moves to the next combatant. |
| **Top** | Starts a new round at the top of the order. |
| **Countdown** | Time left for the current turn. Only shown if **Show Countdown Timer** is on; it's off unless you turn it on (see [Battle display options](#player-battle-options)). |

**Sort** (sort the list by initiative) and **Clear** (clear everyone's **Done** mark, only shown if the campaign uses
it) are in the toolbox's **Combat** group.

In each row, the small buttons next to the picture mark the combatant **Visible** (eye) and **Known** (question mark), and the
button at the end marks them **Done** for this round. A highlighted button means the mark is on.

You can hide the tracker to give the map more room: click the arrow at the left end of the turn controls. To bring it
back, use the dice button (the same picture as
**Roll**): for the battle in the main area, it's in the top-right corner of the map (next to the corner **Publish**
button in **PLAY** mode); for a battle in the staging panel,
it's in the panel's title bar, next to the publish button.

In Daggerheart, the second row of each combatant shows the hit points, stress and damage thresholds. You can change
the hit points and stress you've marked, but their maximums are fixed during a battle. The thresholds are shown as
major | severe.

Moving around the battle map works as on any map: hold <kbd>Ctrl</kbd> and turn the mouse wheel to zoom, hold
<kbd>Space</kbd> and drag to move, and use the map controls for zoom buttons, the player camera, measuring and the
pointer (see [The map controls](#workspace-map-controls)) (see [Maps and world travel](#ch-maps) and [The player camera](#player-camera)).

### Select and move tokens {#battle-tokens}

- **Click** a token or a tracker row to select it. The token and the row are highlighted together.
- **Select several**: drag a box around tokens, or <kbd>Ctrl</kbd>+click or <kbd>Shift</kbd>+click rows.
- **Move**: drag a token. With **Movement** on (in the toolbox's **Display** group), a circle shows how far it can move this turn,
  and the distance it has moved is counted. This is a guide only; DMHelper doesn't stop a token going further.
- **Rotate**: drag a token with the *right* mouse button.
- **Details**: click a row to see the combatant's actions and traits; click an action to read it in full.
  Double-click a row or token to open the full monster or character sheet.

In battles that measure movement by distance, the right-click menu's **Movement Mode** lets you choose walking,
flying, swimming and so on for the selected combatants, or set a **Custom...** speed.

### The right-click menu {#battle-context-menu}

Right-click a token or a tracker row for these actions. If you right-click one of several selected combatants, the
action applies to all of them.

| Action | What it does |
|---|---|
| **Activate** | Makes this combatant's turn the current turn. |
| **Damage...**, **Heal...** | Subtracts or adds hit points. |
| **Edit Conditions...** | Sets conditions (see [Conditions](#battle-conditions)). |
| **Mark Visible** / **Mark Invisible** | Shows or hides the combatant on the Player's Window. |
| **Mark Known** / **Mark Unknown** | Lets them take turns and be seen, or not (see below). |
| **Size** | Changes the token size, from Tiny to Colossal. |
| **Movement Mode** | Chooses the movement mode or a custom speed. |
| **Rename...** | Renames a monster in this battle only (monsters only; characters keep their names). |
| **Select Token...** | Picks a different picture for this battle only, or **Custom...** for your own. |
| **Group Selected...**, **Remove from Group**, **Ungroup All** | Groups (see [Groups](#battle-groups)). |
| **Link Item...**, **Unlink Item** | Links this token to another token or effect so they move together. |
| **Change Layer...** | Moves the token to another token layer (only with more than one). |
| **Remove** | Takes the combatant out of this battle. The character or bestiary entry isn't deleted. |

Each menu shows only the choices that apply: **Mark Visible** or **Mark Invisible**, **Mark Known** or **Mark
Unknown**, **Unlink Item** only for a linked token, and so on. On a token on the map, the menu calls the link items
**Link Combatant...** and **Unlink Combatant**, and adds **Duplicate...** (which copies monsters only; see [Copy and
duplicate](#battle-duplicate)).

<!-- VERIFY (user): linked items move together (B14). -->


<kbd>Delete</kbd> removes selected *effects*, never combatants; use **Remove** for those.

### Undoing combat changes {#battle-undo}

Clicked **Next** once too often, or damaged the wrong goblin? **Undo** takes it back (see
[Undo and redo](#workspace-undo)). In a battle you can undo:

- moving, turning, adding and removing tokens. A token that comes back keeps its hit points, conditions and
  initiative, gets its place in the initiative order back, and is linked again to the tokens and effects it was
  linked with;
- **Change Layer...**: the tokens go back to their layer, their place in the initiative order and their links;
- turns and rounds: **Next** and **Top**, and making a combatant's turn the current one;
- **Roll** and **Sort**: everyone's initiative and the order go back as they were;
- damage and healing, conditions, the **Visible**, **Known** and **Done** marks, initiative values and monster
  resources;
- adding and removing initiative events such as Lair Actions;
- the **Display** buttons **Show Living**, **Show Dead**, **Show Effects** and **Movement**.

Each action is one step, named after it in the arrows' tooltips: **Next Turn**, **Roll Initiative**, **Damage**
and so on. Clicking a spin box's arrows several times in a row, or changing the same value again within a moment,
is one step.

Undo doesn't take back the distance a token has moved this turn, grouping and ungrouping, or other values you edit
in a tracker row that come from the monster's or character's sheet. A character's hit points are part of the
character, so undoing damage to a character changes the character sheet too.

<!-- VERIFY (user): checked 2026-12-31 in the app: Visible mark undo/redo, Next Turn undo, removing Lair Actions and undo,
Show Living undo/redo (Show Dead/Effects/Movement use the same code).
Roll, Top, Damage/Heal and conditions read from code; the state snapshot, merging, event removal and links are
checked by the smoke test (combat_undo_state). -->

While the battle is published, the Player's Window follows every undo and redo straight away.

## Initiative and turns {#battle-initiative}

### Roll initiative {#battle-roll}

1. Click **Roll**. The **Roll Initiative!** dialog lists everyone who's alive: characters first, then monsters.
2. Type in your players' rolls. Monsters already have values from when they were added; change them if you like.
3. Click **OK**. The tracker is sorted into the new order. Rolling doesn't move the turn: the combatant whose turn it
   was keeps it.

**Cancel** leaves everyone's initiative and the order as they were, but still clears the **Done** marks.

### Take turns {#battle-turns}

Click **Next** at the end of each turn. DMHelper moves to the next combatant, skipping anyone who's dead or unknown.
After the last combatant, it starts the next round at the top. **Top** jumps back to
the top and starts a new round straight away. To give the turn to someone specific, right-click them and choose
**Activate**.

There's no keyboard shortcut for **Next**. (<kbd>Ctrl</kbd>+<kbd>N</kbd> creates a new text entry.)

You can change anyone's initiative at any time by editing the number in their row, or drag rows into a different
order. Click **Sort** to put the list back in initiative order.

### Initiative rules {#battle-initiative-rules}

The campaign's **Initiative** rule (chosen when you create the campaign, and changeable in **Options**) decides how
initiative works:

| Rule | How it works |
|---|---|
| **D&D 5e Standard Initiative** | Highest goes first. Ties go to the higher initiative modifier. |
| **D&D 2e Standard Initiative** | *Lowest* goes first. Roll again each round if you play that way. |
| **Group Initiative for Players and Monsters** | Two rolls: one for the party and one for the monsters. |
| **Group Initiative for Monsters** | Each character rolls; the monsters share one roll. |
| **No Initiative** | No rolling or sorting; use the list in whatever order you like. **Roll**, **Sort** and **Lair Actions** are hidden. |

<!-- VERIFY (user): group strategies' Roll dialog (B18: group shows PC/monster totals) and the 2e "roll each round" wording -
     does DMHelper prompt for it, or is it manual? -->

### The Done tick box {#battle-done}

If the campaign has **Show a checkbox for whether a combatant has been active this round** turned on, each row has a
**Done** tick box. It's ticked when a combatant's turn starts, and you can tick it by hand for tables that don't act
in strict order. **Clear** unticks everyone; so does a new round.

### Groups {#battle-groups}

Groups keep a pack of wolves or a squad of guards together in the tracker.

- Select the combatants, right-click and choose **Group Selected...**, then name the group.
- A group has a header row with its name, its own initiative (**Init:**), an arrow to collapse or expand it, and
  **Visible** (eye) and **Known** (question mark) buttons, like a combatant's, that set all its members at once. Rule sets without initiative,
  like Daggerheart, have no **Init:** box.
- Drag a row onto a group's header to add it to the group; drag it out to remove it.
- Right-click a group's header to **Rename Group...** or **Ungroup**.

Each member still takes its own turn: **Next** steps through the members one by one.

### Events and lair actions {#battle-events}

**Add Event** in the **Add** group adds a reminder row to the tracker: give it a name and an initiative (20 is the
default). When **Next** reaches it, DMHelper pops up a message that it *triggers*. Use events for lair actions, a
collapsing ceiling, reinforcements arriving or a spell running out. An event's **Active** button (the smiling face; highlighted means active) turns it on or off. An
inactive event's text is greyed out, but you can still edit it.

**Lair Actions** in the toolbox's **Combat** group adds (or removes) a ready-made "Lair Actions" event at initiative 20.

Events are reminders only: they don't do anything to the battle by themselves.

## Hidden and unknown combatants {#battle-hidden}

Every combatant has two tick boxes, **Visible** and **Known**:

| | **Known** ticked | **Known** unticked |
|---|---|---|
| **Visible** ticked | Normal: on the players' screen, takes turns. | Not on the players' screen; skipped by **Next**; darkened in your view. |
| **Visible** unticked | Takes turns, but hidden from players: invisible, or just around the corner. Half see-through in your view. | Hidden and skipped. |

Use **Known** for monsters the party hasn't met yet, like the ambushers in the rafters: they're on your map, ready to go,
but don't take turns or appear until you tick **Known** (or right-click them and choose **Mark Known**). Use
**Visible** for monsters the party knows about but can't see right now.

On the players' initiative bar, a known but invisible combatant shows as an anonymous placeholder.
<!-- VERIFY (user): the matrix against the app, especially "Visible unticked + Known ticked" in the player initiative bar
     (B47: unknown placeholder, name suppressed). -->

## Hit points, conditions and resources {#battle-health}

### Damage and healing {#battle-damage}

- Right-click a combatant (or several) and choose **Damage...** or **Heal...**, then type the amount.
- Or edit the hit points directly in the combatant's row.

**Damage...** never takes hit points below 0 (in D&D). In D&D 5e, **Heal...** can take a combatant above their
maximum, so watch out for that. In Daggerheart, damage counts up towards the maximum and stops there.

When a combatant drops to 0 hit points, it's marked **unconscious**, and dead monsters are skipped by **Next**.
**Show Dead** and **Show Living** in the toolbox's **Display** group show or hide dead and living combatants in the tracker.

::: note
DMHelper doesn't track death saving throws, and doesn't recharge abilities automatically at the start of a turn or
after a rest. Keep track of those yourself. (K7)
:::

### Health bars {#battle-health-bars}

Tokens can show a health bar. Set this per campaign in **Options**, on the **Campaign** tab, under **Health Bars**:
**Off (default)**, **DM View only**, or **DM and Player Views**.

### Conditions {#battle-conditions}

- Right-click one or more combatants and choose **Edit Conditions...**. Tick the conditions they have and click
  **OK**. The new set replaces the old one on every selected combatant.
- Or right-click a condition icon in a combatant's row for **Remove** *(condition)*, **Clear all conditions** and
  **Add condition...**. Right-clicking the empty space next to the icons goes straight to the list of conditions to
  add.

The list of conditions comes from the campaign's rule set. The 2e, 3.5e, Shadowdark and Deathbringer rule sets don't
have conditions. To change the list, see the *Ruleset & Templates* guide.

### Limited-use abilities {#battle-resources}

Monsters with limited-use abilities (*3/day*, *Recharge 5–6*, legendary actions) show them as counters in their row.
Click the minus button to use one, and the reset button to restore the full count. Counters don't reset on their own.

## Statistics {#battle-statistics}

**Battle Statistics** isn't on the ribbon or in the toolbox in this version. DMHelper still keeps the statistics, and this
section describes the window for when it returns: damage taken and dealt by each character and each monster, damage per
round, total damage for the party and the enemies, the number of rounds, and the total **Experience** for the monsters
in the battle.

Damage is credited to whoever's turn it is when it's dealt. The statistics are saved with the battle. Combatants you've
removed from the battle drop out of the statistics.

## What's saved {#battle-persistence}

Everything about the battle is saved with the campaign: combatants and their positions, hit points, conditions,
counters, initiative and order, groups, events, the current round and whose turn it is, effects, layers, fog, the grid
and the camera, and the statistics.

Not saved: what's selected, the current tool, the turn countdown and anything you've copied with
<kbd>Ctrl</kbd>+<kbd>C</kbd>.

A monster's hit points and conditions belong to that battle; they don't change the bestiary. A *character's* hit
points and conditions are the character's own: damage, healing and conditions in a battle change the character
sheet too, and carry over to the next battle.
<!-- VERIFY (user): read from code (BattleDialogModelCharacter::setHitPoints and addConditionId write to the
     character). Check: give a character with more than 1 max HP some damage in a battle, then open the sheet. -->


## Related {#battle-related}

- [Effects, spells and presentation](#ch-effects)
- [Player screen and privacy](#ch-player-screen): what players see during a battle.
- [Parties and characters](#ch-characters) and [Reference and preparation tools](#ch-reference): the bestiary.
