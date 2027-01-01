# Reference and preparation tools {#ch-reference}

<!--
Writer brief (WP3, order 10). Written 2026-12-05 from A18, R48-R66, R85-R120 and code: bestiary.cpp (import
conflicts), mainwindow.cpp (import/export bestiary), randommarketdialog.cpp, ribbontabtools.ui, bestiary dialogs.
Constraints: K10 - no spellbook import/export. K12 - Roll Dice drops negative modifiers; only show positive ones.
K13 - global search double-click also opens the bestiary. K14 - no in-app editor for condition definitions.
Markers: VERIFY = read from code, not yet seen in the app.
-->

The **DMHelper** tab collects everything you look things up in or roll on: the bestiary, the spellbook, the
soundboard, the DM screen, random tables, the quick reference and the Maps manager. **Search** and bestiary import and
export are on the **Campaign** tab. Dice and the calendar have no button, only a keyboard shortcut. Most tools have a
shortcut, so you can open them in the middle of a session without leaving the map.

| Tool | Shortcut | Covered in |
|---|---|---|
| **Bestiary** | <kbd>Ctrl</kbd>+<kbd>M</kbd> | [The bestiary](#ref-bestiary) |
| **Spellbook** | <kbd>Ctrl</kbd>+<kbd>H</kbd> | [The spellbook](#effects-spellbook) |
| **Soundboard** | <kbd>Ctrl</kbd>+<kbd>G</kbd> | [The soundboard](#audio-soundboard) |
| **DM Screen** | <kbd>Ctrl</kbd>+<kbd>E</kbd> | [The DM screen](#ref-dm-screen) |
| **Tables** | <kbd>Ctrl</kbd>+<kbd>T</kbd> | [Random tables](#ref-tables) |
| **Reference** | <kbd>Ctrl</kbd>+<kbd>R</kbd> | [Quick reference](#ref-quickref) |
| **Search** (**Campaign** tab) | <kbd>Ctrl</kbd>+<kbd>F</kbd> | [Search](#ref-search) |
| **Maps** | | [The Maps manager](#maps-manager) |
| Dice (no button) | <kbd>Ctrl</kbd>+<kbd>D</kbd> | [Dice](#ref-dice) |
| Calendar (no button) | <kbd>Ctrl</kbd>+<kbd>K</kbd> | [Time, counters and overlays](#ch-time) |
| **Lock Ratio**, **Lock Grid**, **Configure** (**Table Display** group, with a map or battle) | | [Real-size grids for table screens](#player-grid-lock) |

The market generator and the countdown timer aren't on the ribbon in this version.

## The bestiary {#ref-bestiary}

The bestiary holds every monster your campaign's rule set knows about. Open it with **Bestiary** on the **DMHelper** tab
or <kbd>Ctrl</kbd>+<kbd>M</kbd>. A campaign must be open, because the bestiary belongs to the campaign's rule set.

### Find a monster {#ref-bestiary-find}

Type a name in the box at the top to jump to it, or use the arrow buttons (or <kbd>Left</kbd> and <kbd>Right</kbd>) to
step through the monsters in alphabetical order. The monster's sheet shows everything the rule set's template has:
for D&D 5e, its size and type, armour class, hit points and hit dice, speeds, abilities, skills, senses, challenge
rating, traits, actions and legendary actions.

### Add, change and remove monsters {#ref-bestiary-edit}

- **New Monster** asks for a name. You can base it on an existing monster: DMHelper copies that monster's statistics
  for you to change. A *Goblin Boss* that's a goblin with a few more hit points takes seconds.
- Edit any field on the sheet. Changing the name renames the monster.
- **Delete Monster** removes the current monster, after you confirm.
- Actions and traits are lists: right-click to add or remove one, and double-click one to edit its name, **Attack
  Bonus:**, **Damage:** dice and **Description:**.

<!-- VERIFY (user): how actions are edited on the current monster templates (MonsterActionEditDialog vs list widgets in the
     template; R22). -->

Changes are saved to the bestiary file when you close the bestiary window, close the campaign or quit DMHelper. The
bestiary is shared by every campaign that uses the same bestiary file.

### Monster pictures and tokens {#ref-bestiary-tokens}

A monster can have several pictures. The buttons by the picture work like a character's (see [Pictures and
tokens](#characters-tokens)): **Previous Token**, **Next Token**, **Add Token**, **Edit the current token...**,
**Reload Tokens** and **Delete Token**. In battles, new monsters use the first picture, or a random one if you tick
**Use Random Tokens** when adding them.

Two buttons help you find pictures:

- **Search for online tokens** searches the web for pictures of the monster, and turns the one you pick into a token,
  with the background, mask and frame you choose.
- **Populate Missing Tokens...** does the same for every monster that doesn't have a picture yet.

The default search words, frame and mask are in **Options**, on the **Campaign** tab, under **Bestiary Token Search**.
<!-- VERIFY (user): online token search flow and its dependence on a web search service (BestiaryFindTokenDialog). -->

To show a monster's picture to your players, press <kbd>Ctrl</kbd>+<kbd>P</kbd> while the bestiary is open.

### Share monsters {#ref-bestiary-share}

The bestiary's **Import** and **Export** are the last two buttons of the import and export group on the **Campaign**
tab, after the campaign item's **Export** and **Import**. Their tooltips mention the Bestiary.

- **Export** (bestiary) opens **Bestiary Export**. Tick the monsters to include (or use **Select All** / **Select
  None**), click **Export...** and choose a file name.
- **Import** (bestiary) reads monsters from an exported file into your bestiary. If a monster with the same name
  already exists, DMHelper asks whether to overwrite it, with **Yes to All** and **No to All** for big imports.

The export file contains the monster data only. Pictures aren't included; copy them separately.
<!-- VERIFY (user): exported bestiary file includes token paths but not images. -->

::: tip
The DMHelper community shares a large free fan-made bestiary on the forums (see **Help** on the **DMHelper** tab).
Import it to add hundreds of monsters.
:::

## The DM screen {#ref-dm-screen}

**DM Screen** on the **DMHelper** tab (<kbd>Ctrl</kbd>+<kbd>E</kbd>) shows equipment tables to answer "how much does that
cost?" or "what does that weapon do?" mid-session. Like the reference cards, the tables belong to the campaign's rule
set, and DMHelper loads them when you open the campaign or change its rule set:

| Rule set | Tabs |
|---|---|
| D&D 5e 2014 | **Weapons**, **Armor**, **Adventuring Gear**, **Containers, Tools & Trade Goods**, **Travel, Lodging & Services**, **Magic Items** |
| D&D 5e 2024 | **Weapons** (with weapon mastery), **Armor**, **Adventuring Gear**, **Tools & Coins**, **Travel, Lodging & Services**, **Magic Items** |
| Daggerheart | **Primary Weapons**, **Secondary Weapons & Wheelchairs**, **Armor**, **Loot**, **Consumables & Gold** |

For a rule set without a DM screen (currently D&D 3.5e, 2e, Shadowdark and Deathbringer), or when no campaign is open, **DM Screen** isn't
shown. It's a reference only: it doesn't track what anyone owns.

## Random tables {#ref-tables}

**Tables** on the **DMHelper** tab (<kbd>Ctrl</kbd>+<kbd>T</kbd>) rolls on random tables: names, weather, rumours, loot,
encounters. Pick a table from the list and DMHelper rolls on it straight away. Click the round-arrow button next to the
result to roll again.

Results aren't saved anywhere; note down the ones you use. The tables are XML files in the **Tables Directory** set in
**Options**. To make your own, copy one of the shipped tables and change it (the *Ruleset & Templates* guide describes
the format). DMHelper never overwrites your tables when it updates.

## Quick reference {#ref-quickref}

**Reference** on the **DMHelper** tab (<kbd>Ctrl</kbd>+<kbd>R</kbd>) is a set of rules reference cards: actions in
combat, conditions, cover, travel and so on. Choose a section at the top, and click a card to read it in full. The
cards belong to the campaign's rule set: the D&D 5e rule sets (2014 and 2024) come with them, and DMHelper loads them
when you open the campaign or change its rule set. For a rule set without reference cards, **Reference** isn't shown.

## Search {#ref-search}

**Search** on the **Campaign** tab (<kbd>Ctrl</kbd>+<kbd>F</kbd>) looks through your campaign, the bestiary and the
spellbook at once. Click a result to see more of it, and double-click it to open it.

<!-- VERIFY (K13): double-clicking a campaign result also opens the bestiary on a monster of the same name, if there
     is one. Describe what the user sees once checked. -->

## Dice {#ref-dice}

Press <kbd>Ctrl</kbd>+<kbd>D</kbd> to open the **Dice Rolling** dialog:

1. Set the number and type of dice (for example `1` d `20`) and the bonus to add.
2. Set a **Target:** if you want each roll marked as a success or failure against a DC.
3. Set **# of rolls:** to roll several times at once, for example for a group of goblins.
4. Click **Roll**.

Results are added to the list, newest at the bottom, until you click **Clear History**.

You can also type a dice expression such as `2d6+3` or `1d8+1d6+2` in the long box under the dice boxes. While that
box has anything in it, **Roll** uses it and ignores the separate boxes.

::: note
The dice roller can't take away a modifier: `1d20-2` rolls as `1d20`, and the bonus box doesn't accept negative
numbers. Subtract penalties yourself for now. (K12)
:::

## Random markets {#ref-market}

::: note
The market generator isn't on the ribbon in this version. This section describes it for when it returns.
:::

**Create Random Market** shows what's for sale in this town today.

1. Choose the **Location:** (**Village**, **City** or **Metropolis** in the shipped file) and the **Shop:**
   (**General Store**, **Smith**, **Magical Items** or **Transportation**; a village has no magic shop).
2. Click **Randomize**. DMHelper picks a random selection of goods for that shop, with the bigger places and the
   specialist shops more likely to stock rare and magic items.

Click **Randomize** again for a fresh stock. The locations, shops and odds come from the shops file set in
**Options**, and the goods from the equipment file.
<!-- VERIFY (user): how results are shown (the market dialog can't be opened in this version; location and shop names
     checked against the shipped shops.xml). -->

## Conditions {#ref-conditions}

The conditions you apply to characters and combatants (blinded, prone, frightened...) are defined by the campaign's
rule set. There's no screen in DMHelper for changing the list itself: to add your own conditions or change their
icons, see the *Ruleset & Templates* guide. (K14)

## What's saved where {#ref-persistence}

| File | Holds | Set in **Options** |
|---|---|---|
| The campaign's bestiary file | Monsters and their picture locations | **Campaign** tab: **Bestiary File:**; **File Locations**: **Default Bestiary File** |
| Spellbook file | Spells | **File Locations**: **Spellbook File** |
| Equipment file | The goods for markets | **File Locations**: **Equipment File** |
| DM screen file | The DM screen's tables | Set by the campaign's rule set (see the *Ruleset & Templates* guide) |
| Shops file | Market locations and shops | **File Locations**: **Shops File** |
| Tables directory | Random tables | **File Locations**: **Tables Directory** |
| Quick reference file | Reference cards | Set by the campaign's rule set (see the *Ruleset & Templates* guide) |

See [Your data folder and updates](#data-folder) for where these files live and how updates treat them.
