# Campaign lifecycle and organisation {#ch-campaigns}

<!--
Writer brief (WP3, order 1). Written 2026-12-05 from code (mainwindow.cpp, campaigntree.cpp, exportworker.cpp,
objectimportworker.cpp, optionscontainer.cpp). Labels from docs-project/ui-labels.md.
Inventory: C01-C08, C19, A03, A04, A11, A12, A14. Smoke: S02, S12, S13.
Constraints: K8 - export copies only some assets (listed exactly below). K20 - Undo/Redo covers text entries, the campaign tree (add, remove, move, rename, icon, publish transitions) and battle/map tokens, effects, markers, fog and drawings, combat state, character sheets, layers, grid and party settings, the party picture and sound track settings (all since 2026-12-31); not the ruleset, calendar or soundboard.
Markers: VERIFY = read from code, not yet seen in the app.
-->

A *campaign* is a single file that holds everything for one game: your notes, the party, maps, battles, sounds and
the campaign's rule set. This chapter covers creating, saving and opening campaigns, keeping the campaign tree
tidy, and moving content between campaigns.

## Create a campaign {#campaign-new}

1. On the **DMHelper** tab, click **New**.
2. Type a **Campaign Name**.
3. Pick a **Rule Template**: **DnD 5e 2014** (where the dialog always starts), **DnD 5e 2024**, **DnD 3.5e**,
   **DnD 2e**, **Daggerheart**, **Shadowdark** or **Deathbringer**.
4. Click **OK**.

Choosing a rule template fills in the rest of the dialog for you: the **Initiative** rule, the **Movement Style**, the
character and monster templates and the bestiary file. You can leave those alone; the [Preferences
chapter](#ch-preferences) explains how to change them later, and the *Ruleset & Templates* guide explains what they
are.

Two options at the bottom are worth a look:

- **Show a checkbox for whether a combatant has been active this round** adds a tick box to each combatant in
  battles, handy if your table doesn't act in strict initiative order.
- **Hit Points count downwards as damage is done** decides whether health bars and hit points count down (the usual
  way) or up as damage accumulates.

Every new campaign starts with four entries in the campaign tree: **Notes**, **Party**, **Adventures** and **World**.
They're ordinary entries, so rename, move or delete them as you like. A Daggerheart campaign also starts with a
**Fear** counter overlay (see [Time, counters and overlays](#ch-time)).

::: note
A new campaign isn't saved anywhere until you save it. Save it once straight away, so autosave has a file to write
to.
:::

## Save, open and close {#campaign-save}

All of these are on the **DMHelper** tab:

| Button | What it does |
|---|---|
| **New** | Creates a new campaign. If one is open with unsaved changes, you're asked about saving it first. |
| **Open** (<kbd>Ctrl</kbd>+<kbd>O</kbd>) | Opens a campaign file (`.xml`). The small arrow next to it lists recent campaigns. |
| **Save** (<kbd>Ctrl</kbd>+<kbd>S</kbd>) | Saves to the current file. The first time, it asks where. |
| **Save As** | Saves to a new file, and carries on working in the new one. If you cancel, nothing changes. |
| **Close** | Closes the campaign and goes back to the welcome page. |

<!-- VERIFY (user): Ctrl+S saves while the DMHelper tab is showing (btnPreferences also has Ctrl+S in ribbontabfile.ui). -->

When you close a campaign (or DMHelper itself, or open a different campaign) with unsaved changes, DMHelper asks
**Would you like to save the current campaign before proceeding?** Choose **Yes** to save, **No** to throw the
changes away, or **Cancel** to stay where you are.

DMHelper remembers which entry you had selected, so a campaign reopens where you left it.

### Recent campaigns {#campaign-recent}

The welcome page lists your **Recent Campaigns**; click one to open it. The same list is under the arrow next to
**Open**. You can set how many campaigns the list keeps in **Options**.

If your recent list holds exactly one campaign, DMHelper opens it automatically when it starts.
<!-- VERIFY (user): auto-open happens only when the MRU list has exactly one entry (mainwindow.cpp:1438). Intended? -->

### Autosave {#campaign-autosave}

Autosave is on by default. Once a minute, if anything has changed, DMHelper saves the campaign to its current file,
exactly as if you'd clicked **Save**. Turn it off in **Options** if you'd rather save by hand.

Autosave isn't a separate recovery copy: it overwrites your campaign file. If the campaign has never been saved,
autosave opens the **Save Campaign** dialog within a minute or two to ask you where to save it. If you cancel, it asks
again at the next autosave.

### Backups {#campaign-backups}

Each time you open a campaign, DMHelper copies the file into its **backup** folder first. To see the backups, click
**Help** on the **DMHelper** tab, then **Open Backup Directory...**.

The backup folder keeps one copy per campaign file name, and replaces it each time you open the campaign. It
keeps the older copy as well (with a date and time in its name) when the campaign has shrunk, or grown by more than
a fifth, since the last backup, because that might mean something went wrong. Treat the backup folder as a safety
net, not as your only copy: keep your own copies of campaigns you care about.

The same folder also holds backups of your bestiary and spellbook, and of rule files that DMHelper replaced during
an update (see [Your data folder and updates](#data-folder)).

### Campaigns from older versions {#campaign-versions}

You can open campaigns made with older versions of DMHelper. If the file is from before version 3, DMHelper warns
you that saving will convert it to the new format, which older versions can't open. The first time you save it,
DMHelper puts a copy of the original in the backup folder, with `pre-v3` in its name.

Campaigns from before version 3.1 are converted in the same way: every map becomes a battle with no combatants (see
[Maps from older versions](#maps-older)), and the backup has `pre-v3-1` in its name.

A campaign saved by a *newer* version of DMHelper than yours may not open; update DMHelper first.

## The campaign tree {#campaign-tree}

The campaign tree on the left shows everything in your campaign. Click an entry to open it: in the main area in
**PREP** mode, or in the staging panel in **PLAY** mode (see [The workspace: PREP and PLAY](#ch-workspace)). The ribbon
changes to match: a map or a battle brings up the **Map** tab (and its controls in the toolbox), a text entry the
**Entry** tab (and its formatting tools in the toolbox), and so on.

### Add entries {#campaign-add}

New entries are always added **under the entry that's selected**, so select the right parent first. You can add
entries from the **Campaign** tab, or by right-clicking an entry in the tree.

| Campaign tab button | Right-click menu | Adds | More in |
|---|---|---|---|
| **Entry** (<kbd>Ctrl</kbd>+<kbd>N</kbd>) | **New Entry** | A text entry: notes, read-aloud text, handouts | [Text and notes](#ch-text) |
| **Linked** | **New Linked Entry** | A text entry that shows an existing file (Markdown, HTML or text) | [Text and notes](#ch-text) |
| **Media** | **New Media** | An image or video to show your players | [Maps](#ch-maps) |
| **Party** | **New Party** | A party for player characters | [Parties and characters](#ch-characters) |
| **Character** | **New PC** / **New NPC** | A character | [Parties and characters](#ch-characters) |
| **Map** | **New Map** | A map, optionally with fog of war | [Maps](#ch-maps) |
| **Combat** | **New Combat** | A battle | [Encounters](#ch-encounters) |
| **Add Sound**, **Syrinscape**, **Syrin Online** | **New Sound**, **New Syrinscape Sound**, **New Youtube Sound** | A sound or music track | [Audio](#ch-audio) |

Most of these open the **New Entry** dialog, with the matching type already picked. Type a **Name**, fill in the
rest of the page, and click **Create Entry**. You can switch to a different type with the row of buttons along the
top of the dialog.

The right-click menu offers **New PC** when you click a party or something inside one, and **New NPC** everywhere
else. Both make the same kind of character; what makes a character a *player* character is being in a party.

### Drop files onto the tree {#campaign-drop}

You can drag a single file from your file manager onto an entry in the campaign tree:

- an **image or video** opens the **New Entry** dialog for a new map, with the file already filled in;
- a **Markdown** (`.md`) file does the same for a new linked text entry;
- any other **text** file does the same for a new text entry;
- a campaign **XML** file opens that campaign instead (it isn't added to the current one).

The new entry goes under the entry you dropped the file on.

### Rename, move and reorder {#campaign-organise}

- **Rename:** select an entry and press <kbd>F2</kbd>, or double-click its name, or right-click it and choose **Edit
  Item**.
- **Move or reorder:** drag an entry onto another entry to put it inside, or between two entries to change the order.
  Everything inside it moves too.
- **Expand and collapse** branches with the arrows. DMHelper remembers which branches were open.
- **Icons:** right-click an entry and choose **Set Icon...** to give it its own picture in the tree. **Clear Icon**
  goes back to the standard icon.
You can nest anything under anything: a battle under a map, a map under a text entry, a sound under a battle.
Arrange the tree however suits the way you prepare. One common layout:

- **Adventures** › one text entry per adventure › its maps, battles and handouts underneath;
- **World** › places, factions and the world map;
- **Party** › the player characters.

::: tip
The tick box next to each character in a party is the character's *active* switch. Only active characters join new
battles automatically, so untick anyone who's missing a session.
:::

### Remove entries {#campaign-remove}

Select the entry and click **Remove** on the **Campaign** tab (or right-click it and choose **Remove Item**).
**Everything inside the entry is removed with it**, so an entry with others inside it asks you to confirm first.

Removed something by mistake? Click **Undo** under the tree (or press <kbd>Ctrl</kbd>+<kbd>Z</kbd> while the tree has
the focus): the entry comes back where it was, with everything inside it. Undo also takes back adding, moving
(dragging), renaming and changing the icon of entries, for your last 50 steps in the tree, until you close the
campaign.

::: note
Undoing the removal of a character puts it back in the tree, but not back into the battles it was in: add it to
those again. Changes made inside an entry, like moving a battle's tokens, have their own undo (see
[Undo and redo](#workspace-undo)).
:::

### Go back and forward {#campaign-history}

The arrow buttons at the top left of the window, or <kbd>Alt</kbd>+<kbd>Left</kbd> and <kbd>Alt</kbd>+<kbd>Right</kbd>,
step back and forward through the entries you've looked at, like a web browser. In **PLAY** mode they step through
the staging panel instead of the main area (see [Back and forward](#workspace-history)). The history isn't saved with
the campaign.

## Campaign notes {#campaign-notes}

**Notes** on the **Campaign** tab holds quick jottings for the whole campaign, separate from the tree: names you
made up on the spot, loot you promised, rulings to remember.

- Press <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> anywhere to add a one-line note without leaving what you're
  doing. Type it and press <kbd>Enter</kbd>.
- Click **Notes** to read and edit all of them. **Clear Notes** empties the list.

Campaign notes are saved with the campaign. They're never shown to your players.

## Share content between campaigns {#campaign-export}

**Export** and **Import** on the **Campaign** tab let you copy entries (an adventure, a set of maps, an NPC) from
one campaign into another, or share them with another DM.

### Export {#campaign-export-steps}

1. Select the entry you want to export and click **Export** (or right-click it and choose **Export Item...**).
2. The **DMHelper - Export Data** dialog shows the whole campaign, with your entry and everything inside it ticked.
   Tick or untick entries as needed.
3. Type an **Export Name**. This becomes the file name.
4. Under **Export Content**, tick **Campaign File** and **Referenced Files**. Tick **Soundboard** to include your
   soundboard set-up.
5. To include monsters or spells from your bestiary and spellbook, tick **Monsters** or **Spells** and use **Add
   Monsters...** or **Add Spells...** to choose them.
6. Click **Export...** and pick a folder. Use an empty folder: the export writes several files.

::: note
**Referenced Files** only works together with **Campaign File**. Tick both to get a complete export.
<!-- VERIFY (user): with Campaign File unticked, nothing is exported (exportworker.cpp:80-84). The two tooltips still
     mention DMClient; see the review notes. -->
:::

### What an export includes {#campaign-export-contents}

An export copies these files into the export folder, next to the exported campaign file:

- each map's main image or video;
- character, monster and party pictures;
- pictures used in text entries;
- local sound files;
- pictures used by battle effects.

It does **not** copy:

- the files behind **linked** text entries;
- extra layers you've added to maps and battles (images, videos, tokens on other layers);
- battle maps that were set up as layers.

If you share an export, copy those files over by hand and tell the other DM where they belong. (This is a known
limitation, K8.)

### Import {#campaign-import}

1. Select where the imported entries should go, then click **Import** on the **Campaign** tab (or right-click and
   choose **Import Item...**).
2. In **DMHelper Import**, use the **...** button next to **Import Campaign File** to pick the exported `.xml` file.
3. Check the **Import Location** (where in your tree the entries go).
4. Choose an **Asset Directory**: the folder the pictures and sounds are copied into. It starts as your campaign's
   folder.
5. Tick **Overwrite Assets** if files with the same names in that folder should be replaced.
6. Click **Import**.

Imported entries become part of your campaign the next time you save.

If you import entries that are already in the campaign (for example, you exported an adventure, changed the export
in another campaign, and are bringing it back), the existing entries are **updated in place** rather than added a
second time. If DMHelper has to create duplicates to avoid losing anything, it tells you afterwards.
<!-- VERIFY (user): re-importing into the same campaign updates the existing entries (ObjectImportWorker::importObject merges
     by ID via copyValues). The 2020 guide said this failed and needed a _baseID edit; that's no longer the case in
     code. -->

## Where campaign files keep their pictures and sounds {#campaign-paths}

A campaign file doesn't contain your pictures, videos or sounds; it points to them. Most references are stored
*relative to the campaign file*, so you can move a campaign folder (or copy it to another computer) as long as the
media files move with it.

The simplest way to keep a campaign portable is to keep its media in the same folder as the campaign file, or in
sub-folders of it.

If a file can't be found when you open a campaign, DMHelper tells you which one and lets you pick a replacement. If
lots of files are missing, choose the option to stop asking; DMHelper then skips the rest, and the entries that
need them show up empty until you fix the paths.
<!-- VERIFY (user): the missing-file prompt's buttons and wording (DMHFileReader::queryMissingFile), and that a replacement
     is remembered on the next save. -->

## What's saved where {#campaign-persistence}

| Saved in the campaign file | Saved in DMHelper's settings (all campaigns) | Not saved |
|---|---|---|
| The tree, names, icons, order and open branches; all entries and their contents; campaign notes and overlays; the selected entry; the calendar date; the campaign's rule settings | Recent campaigns, autosave, fonts and other **Options**; data file locations | Back/forward history; what's on the Player's Window |

Bestiary and spellbook changes are saved to the bestiary and spellbook files (not the campaign) when you close the
campaign or DMHelper.
