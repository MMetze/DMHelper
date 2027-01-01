<!--
Writer brief (WP2). A 20-30 minute tutorial. Storyline and sample assets kept from the 2020 guide (WP0.1 verdict):
the "DMHelper Realm" campaign, the Lair of the Necromancer map and the character art that ship in doc/Images.
The synthetic "Smoke Realm" data stays with the smoke tests (WP5b).
Voice: friendly and plain (D9). Labels from docs-project/ui-labels.md (re-harvested 2026-12-01, after F3).
Markers for the user's walkthrough:
  VERIFY: behaviour read from code but not yet seen in the running app.
  SCREENSHOT: a picture worth adding once the walkthrough passes.
Keep the {#gs-...} anchors stable; the User Guide links to them.
-->

# Welcome {#gs-welcome}

Thanks for trying DMHelper! In the next 20 to 30 minutes you'll build a small adventure and run its first fight.
Along the way you'll meet the parts of DMHelper you'll use every session:

- the **campaign tree**, where your adventure lives;
- **maps** with **fog of war**, so players only see what they've explored;
- **battles**, with tokens, initiative and hidden monsters;
- the **Player's Window**, the screen your players look at.

The adventure is a classic: the party falls through a trapdoor in a cemetery and lands in the *Lair of the
Necromancer*. A couple of giant rats are waiting for them. A few more are hiding.

**What you need**

- DMHelper, installed and started.
- The sample pictures that come with DMHelper. On Windows they're in `C:\Program Files\DMHelper\doc\Images`. On a
  Mac they're inside the app: in **Applications**, right-click DMHelper, choose **Show Package Contents**, and open
  `Contents/Resources/Images`.
  <!-- VERIFY (macOS): the guides and sample campaign are read from Contents/Resources (welcomeframe.cpp:117-120), so
       doc/Images presumably lands in Contents/Resources/Images. No macOS staging script is in the repo to confirm. -->

::: tip
A second monitor or a TV is handy for the players' view, but you don't need one for this tutorial. You can try
everything on one screen.
:::

The first time you start DMHelper it shows **Welcome to DMHelper!**, then **License and Data Usage**, which asks
whether it may check for updates and gather anonymous usage data. Choose whatever you're comfortable with; it doesn't
affect anything in this tutorial.

# Create and save a campaign {#gs-campaign}

A *campaign* is one file that holds everything for your game: characters, maps, notes, battles and sounds.

1. On the **DMHelper** tab of the ribbon at the top of the window, click **New**.
2. In the **New Campaign** dialog, type the **Campaign Name**: `DMHelper Realm`.
3. Leave **Rule Template** on **DnD 5e 2014**, the one every new campaign starts with. This picks the character sheets, the bestiary and the initiative rules for the campaign. The other choices (2024 rules, 3.5e, 2e, Daggerheart) work the same way in this tutorial.
4. Click **OK**.

The campaign tree on the left now shows four entries that every new campaign starts with: **Notes**, **Party**,
**Adventures** and **World**.

![The campaign tree of a new campaign](images/campaign-tree-new.png)

Save straight away, so you have a file to come back to:

5. Click **Save** on the **DMHelper** tab (or press <kbd>Ctrl</kbd>+<kbd>S</kbd>).
6. Pick a folder you'll remember and click **Save**.

<!-- VERIFY (user): Ctrl+S saves while the DMHelper tab is showing. btnPreferences still carries Ctrl+S as a shortcut
     (ribbontabfile.ui:576), which may make the key ambiguous. If it doesn't save, drop the Ctrl+S mention here. -->

::: note
DMHelper also saves automatically (you can turn this off in **Options**), but saving by hand at the end of a step
never hurts.
:::

# Add your party {#gs-party}

Your players' characters belong in a **party**. Your campaign already has one, called **Party**.

1. In the campaign tree, click **Party** to select it. New entries always go *under the selected item*, so this
   step matters.
2. Go to the **Campaign** tab and click **Character**. The **New Entry** dialog opens with **New Character (PC/NPC)**
   already chosen.
3. Type the **Name**: `Aroc`.
4. Select **Blank Character**.
5. Click the portrait picture, then pick `Aroc-the-grey.png` from the sample pictures folder.
6. Click **Create Entry**.

![The New Entry dialog for a character, with a portrait chosen](images/new-entry-character.png)

Aroc now appears under **Party**, and his character sheet opens on the right. You can fill in as much of the sheet
as you like; for this tutorial the name and portrait are enough.

7. Select **Party** again and add a second character the same way: `Immarel`, with `Immarel-the-magnificent.png`.

::: tip
Characters in a party join every new battle automatically. That's why they live under **Party** rather than
somewhere else in the tree.
:::

# Write the adventure {#gs-adventure}

Most DMs keep their notes and read-aloud text next to their maps. In DMHelper these are **text entries**.

1. Select **Adventures** in the campaign tree.
2. On the **Campaign** tab, click **Entry**.
3. Type the **Name**: `Lair of the Necromancer`, then click **Create Entry**.
4. The new entry opens in the editor on the right. Type a few lines, for example:

   > The trapdoor gives way and you tumble into the dark. You land on cold, damp stone. Somewhere ahead, something
   > squeaks.

The toolbox on the right has the usual formatting tools: bold, italics, colours, fonts and more.

# Add a map {#gs-map}

1. Select **Lair of the Necromancer** in the campaign tree, so the map goes under it.
2. On the **Campaign** tab, click **Map**.
3. Type the **Name**: `Lair Map`.
4. Next to **Map File (optional)**, click **Browse...** and pick `LairoftheNecromancer.jpg` from the sample pictures folder.
5. Leave **Add Fow Layer** ticked. That's the fog of war.
6. Click **Create Entry**.

The map opens with a dark veil over it. That's the fog: in your view it's see-through so you can still read the
map, but your players will see solid black until you clear it. A see-through grid sizer box also appears in the
top-left corner; you won't need it for this map, so click the cross in its top-right corner to put it away.

![The Lair Map with the fog veil in your view](images/lair-map-fog.png)

To look around, hold <kbd>Ctrl</kbd> and turn the mouse wheel to zoom, and hold <kbd>Space</kbd> while you drag to
move the map. The zoom buttons are at the left of the **Map** tab too. Zooming and moving only change your view, never the map
or what your players see.
<!-- VERIFY (user): Ctrl+wheel zoom (mapframescene.cpp:173) and Space-drag panning (mapframe.cpp:1091) on a map. -->

# Clear the fog {#gs-fog}

The party has landed in Room 1 (near the bottom of the map, in the middle). Let's reveal it.

1. With **Lair Map** selected, find the **Fog of War** group in the toolbox on the right. (If the toolbox is
   collapsed, click its tab on the right-hand edge of the window. In PLAY mode the fog tools move to the **Map** tab.)
2. Click **Fog of War** to start editing the fog.
3. Check that **Draw/Erase** is on (it is by default). On means you're *removing* fog.
4. Click **Brush** and choose **Rectangle Select**.
5. Drag a rectangle over Room 1. The fog disappears from that area.
6. Click **Fog of War** again to stop editing.

![The toolbox's Fog of War group, with the rectangle brush selected](images/fog-group.png)

Revealed too much? Click **Undo** under the campaign tree to take the rectangle back. You can also paint fog back:
click **Draw/Erase** so it's off, and the same tools now *add* fog. Turn **Draw/Erase** back on to carry on
revealing.

::: tip
The round and square brushes paint fog away freehand, and **Size** sets how big they are. On this small map the
brushes start out large, so try a **Size** of 3 to 5. **Clear** removes all the fog at once. When **Draw/Erase** is
off, the same button is called **Fill** and covers the whole map again. Both ask you to confirm first.
:::

# Show the map to your players {#gs-publish}

The **Player's Window** is what your players see. It's worth checking it on your own before anyone else is looking.

1. Switch to **PLAY** with the switch in the bottom-right corner. **Lair Map** opens in the staging panel beside the
   main area. (PLAY is the mode for running the game; see the *User's Guide* for more.)
2. Click the staging panel's publish button (**Publish the staged entry to the player's window**). The map moves to
   the main area, and the Player's Window opens.
3. Look at it: Room 1 is visible and everything else is black. That's exactly what your players will see.
4. While the map is published, the Player's Window follows along. Clear more fog and it updates straight away.
5. Click **Publish** in the main area's top-right corner (or press <kbd>Ctrl</kbd>+<kbd>P</kbd>) to stop publishing,
   then switch back to **PREP**.

![Your view and the Player's Window side by side, with Room 1 revealed](images/dm-and-player-window.png)

When you play for real:

- Drag the Player's Window onto your second screen or TV.
- Click inside it and press <kbd>F</kbd> to make it fill the screen. Press <kbd>F</kbd> or <kbd>Esc</kbd> to go back.
- **Player's Window**, next to **Publish**, shows or hides the window without changing what's published.

::: warning
When you stop publishing, the Player's Window keeps showing the last picture. Close it (or publish something else)
if you need the players' screen to go blank.
:::

# Run a battle {#gs-battle}

The party explores, opens a creaky door and steps into Room 19 (bottom right of the map). Time for a fight.

## Set up the battle

1. Select **Lair of the Necromancer** in the campaign tree.
2. On the **Campaign** tab, click **Combat**.
3. Type the **Name**: `Room 19 Battle`.
4. Next to **Combat Source**, click **Select Source...** and choose **Lair Map**. The battle uses your map, *and its
   fog*, so anything you've already revealed stays revealed.
5. Tick **Add Grid Layer**.
6. Untick **Add Fow Layer**. You don't need a second layer of fog: the map's own fog comes along.
7. Click **Create Entry**.

The battle opens with your two characters standing in the middle of the map, and a see-through grid sizer box in
the top-left corner. The sizer is for maps whose square size you don't know: you drag and stretch it until its
5 × 5 squares sit on top of the map's squares, then click its tick. This map's squares are exactly 14 pixels, so
there's a quicker way:

8. Click the cross in the sizer's top-right corner (or press <kbd>Esc</kbd>) to put it away.
9. Click the **Map** tab (the one that appears with the battle) and set **Size** to `14` in the grid controls.

The grid now lines up with the squares drawn on the map, and the tokens shrink to one square each.

![The battle with the grid lined up and the two characters](images/battle-grid.png)

<!-- Writer note: the Grid Size field on the Combat page is ignored when the source is an existing map (see
     KNOWN-ISSUES K19), so the tutorial sets the size afterwards. -->

10. Drag Aroc and Immarel into Room 19. If the **Movement** button (in the toolbox's **Display** group) is on, you'll see how far
    each one can move while you drag.

## Add the monsters

1. On the **Map** tab, click **Monsters**.
2. Set **Class** to `Giant Rat` and **Number of Monsters** to `2`. As you type, a list of matching monsters pops
   up: pick **Giant Rat**, not *Giant Rat (Diseased)*.
3. Leave **Visible** and **Known** ticked, and click **OK**.
4. The two rats appear in the middle of your view, one slightly below and right of the other. Drag them somewhere in
   Room 19.

Now for the rats the party hasn't spotted yet:

5. Click **Monsters** again. Choose `Giant Rat` and `3`, and this time **untick Known**. Click **OK**. The numbers
   carry on from the first two rats: *Giant Rat#3*, *Giant Rat#4* and *Giant Rat#5*.

Unknown monsters look darker in your view, players can't see them, and they don't take turns yet. Tuck them in a
corner of the room.

## Fight!

1. Click **Roll** (the dice button above the combatant list, on the right of the map). The **Roll Initiative!**
   dialog lists everyone.
2. Type in your players' initiative rolls. The rats already have rolled values. Click **OK**.

DMHelper sorts the list into turn order, highest first. Rolling doesn't move the turn, so:

3. Click **Top** (the button next to **Next**; hover over the buttons to see their names) to start the first round
   with whoever is at the top of the list.
4. Click **Next** to end a turn and move to the next combatant. After the last one, a new round starts at the top.
5. Aroc hits a rat. Right-click that rat's token and choose **Damage...**. In the **Damage Combatant(s)** box, enter
   `5` and click **OK**. Giant rats don't have many hit points, so this may be enough to finish one off; it then
   leaves the list.
6. Round 2: the other rats join in. Select the three dark rats (drag a box around them, or <kbd>Ctrl</kbd>+click),
   right-click one of them and choose **Mark Known**. They take turns from now on, and your players can see them.

To show the battle to your players, first reveal Room 19: the battle shares the map's fog, and so far only Room 1 is
clear. Use **Fog of War** and the rectangle brush in the battle, the same as on the map. Then switch to **PLAY** and
publish the battle from the staging panel, the same as with the map. Players see the revealed parts of the map, the
characters and the known rats, but not the hidden ones. The initiative order is shown on the Player's Window too.

::: tip
If you only want players to see part of the battle map, use the **Camera** controls (in the toolbox in PREP, on the
**Map** tab in PLAY) to choose the area that's published.
:::

# Save, close and reopen {#gs-save}

1. Click **Save** on the **DMHelper** tab.
2. Click **Close**. DMHelper goes back to its welcome page.
3. Under **Recent Campaigns**, click your campaign. The list shows each campaign's full file path, so look for the
   one ending in `DMHelper Realm.xml` in the folder you chose.

Everything is back: the party, the adventure text, the map with Room 1 revealed, and the battle exactly where you
left it, down to whose turn it is.

# Where to go next {#gs-next}

You've covered the core of running a session with DMHelper. When you're ready for more:

- **The User's Guide** (**User Guide** on the **DMHelper** tab) covers everything else: world maps and travel,
  layers and effects, spells, sound and music, calendars, random tables, shops and lots more.
- **The sample campaign** (**Open the Sample Campaign** on the welcome page) is a ready-made, longer version of
  this adventure: a bigger party, lights and mist for the Player's Window, and a second battle against the necromancer
  himself. Use **Save As** if you want to keep changes to it.
- **The bestiary** (<kbd>Ctrl</kbd>+<kbd>M</kbd>) has every monster in your rule set, and you can add your own.
- **Import characters** from D&D Beyond with **Import PC** on the **Campaign** tab.

**Get help and say hello**

The quickest way to get help, share ideas or report a bug is the DMHelper **Discord**:
<https://discord.gg/Uzum3mCeDG>. News, downloads and the latest guides are on the website,
<https://www.dm-helper.com/>.

You can also find us here:

- Community forums: <https://forum.dm-helper.com/>
- Download page: <https://dm-helper.itch.io/dm-helper>
- Twitter: [\@TheRealDMHelper](https://twitter.com/TheRealDMHelper)
- Email: <info@dm-helper.com>

DMHelper is free. If you'd like to support its development, you can pay what you want on itch.io or join our Patreon:
<https://www.patreon.com/dmhelper>.

# Credits and licences {#gs-legal}

<!--
D8: keep art credits for reused assets; SRD 5.1 CC-BY-4.0 attribution; 2024 and Daggerheart notices as applicable;
link to licences instead of embedding the OGL text. Wording approved by the user on 2026-12-05.
The User's Guide front matter reuses this text; keep the two in step.
-->

**Artwork in this guide.** The character pictures were donated by Rixt Heerschop (<https://rixtheerschop.com/>).
The Lair of the Necromancer map was donated by the DMHelper community.

**Icons.** DMHelper's menu icons are derived from tokens by Ross of 2-Minute Tabletop (<https://2minutetabletop.com/>),
used under the Creative Commons BY-NC 4.0 licence (<https://creativecommons.org/licenses/by-nc/4.0/>). The dragon
logo was provided by Mike Rickard of *I Cast Pod!*. The full list of acknowledgements is under **About** on the
**DMHelper** tab.

**Rules content.**

- *D&D 5e (2014).* This work includes material taken from the System Reference Document 5.1 ("SRD 5.1") by Wizards
  of the Coast LLC and available at <https://dnd.wizards.com/resources/systems-reference-document>. The SRD 5.1 is
  licensed under the Creative Commons Attribution 4.0 International License available at
  <https://creativecommons.org/licenses/by/4.0/legalcode>.
- *D&D 5e (2024).* This work includes material from the System Reference Document 5.2 ("SRD 5.2") by Wizards of the
  Coast LLC, available at <https://www.dndbeyond.com/srd>. The SRD 5.2 is licensed under the Creative Commons
  Attribution 4.0 International License, available at <https://creativecommons.org/licenses/by/4.0/legalcode>.
- *D&D 3.5e.* Material from the System Reference Document 3.5 is used under the Open Game License version 1.0a. The
  licence text is included under **About** on the **DMHelper** tab.
- *Daggerheart.* This product includes materials from the Daggerheart System Reference Document 1.0, © Critical
  Role, LLC, under the terms of the Darrington Press Community Gaming (DPCGL) License. More information can be found
  at <https://www.daggerheart.com>. There are no previous modifications by others.
- *Shadowdark.* DMHelper is an independent product published under the Shadowdark RPG Third-Party License and is not
  affiliated with The Arcane Library, LLC.
- *Shadowdark and Deathbringer bestiaries.* The monsters are converted from the System Reference Document 5.1 and are
  used under the Open Game License version 1.0a. The licence text is included under **About** on the **DMHelper**
  tab. DMHelper supports Deathbringer RPG and is not affiliated with its publishers.

DMHelper is unofficial Fan Content permitted under the Fan Content Policy. Not approved/endorsed by Wizards. Portions
of the materials used are property of Wizards of the Coast. ©Wizards of the Coast LLC.
