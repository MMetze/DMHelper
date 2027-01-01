# Parties and characters {#ch-characters}

<!--
Writer brief (WP3, order 7). Written 2026-12-05 from C14/C15, R01-R12, R27-R47 and code: newentrydialog.cpp
(createCharacterEntry: Blank / Monster-based / DnD Beyond), partyframe.cpp (Update All, K21 fixed),
charactertemplateframe.ui.
Constraints: 3.5e ships without conditions or a spellbook, like 2e. K18 - some 2e and Daggerheart bestiary numbers load
as 0. K21 fixed 2026-12-05: challenge thresholds removed, Update All updates each D&D Beyond character in turn.
Party picture undo since 2026-12-31 (global undo phase 6).
Markers: VERIFY = read from code, not yet seen in the app.
-->

Characters are the player characters (PCs) and the non-player characters (NPCs) of your game. This chapter covers
parties, creating and importing characters, character sheets and their tokens, and how rule sets shape the sheets.

## Rule sets and character sheets {#characters-rulesets}

Every campaign uses one **rule set**, chosen when you create it (see [Create a campaign](#campaign-new)). The rule
set decides what a character sheet and a monster sheet look like, which bestiary and spellbook the campaign uses,
which conditions exist and how initiative works.

| Rule set | Character sheet | Bestiary | Spellbook | Conditions |
|---|---|---|---|---|
| **DnD 5e 2014** | D&D 5th edition | Yes | Yes | Yes |
| **DnD 5e 2024** | D&D 5th edition (2024), with species | Yes | Yes | Yes |
| **DnD 3.5e** | D&D 3.5 | Yes | No | No |
| **DnD 2e** | AD&D 2nd edition | Yes | No | No |
| **Daggerheart** | Daggerheart | Yes (adversaries) | No | Yes |
| **Shadowdark** | Shadowdark RPG | Yes (converted from D&D 5e) | No | No |
| **Deathbringer** | Deathbringer RPG, with times downed and Prestige Talents | Yes (converted from D&D 5e, with skull ratings) | No | No |

Sheets are built from templates, so the same character can't simply be moved from one rule set to another. You can
change a campaign's templates later in **Options** (on the **Campaign** tab of that dialog), but fields that the new
template doesn't have are lost; DMHelper warns you first. Making your own templates is covered in the *Ruleset &
Templates* guide.

::: note
Some monsters in the 2e bestiary describe several variants in one entry (for example a worker ant and a warrior ant).
Their armour class, THAC0 or hit dice don't fit in a single number, so they show up as 0. Type the right numbers in
when you use them. A few Daggerheart attack values have the same problem. (K18)
:::

The Shadowdark and Deathbringer bestiaries contain the monsters of the D&D 5e System Reference Document, converted
to the Shadowdark stat line (level, AC, HP, attacks, movement, ability modifiers, alignment) by a fixed set of rules,
not by hand. Treat the numbers as a starting point, and adjust a monster before you use it if it feels too strong or
too weak. Each monster's **Description** says which 5e monster it came from. In a Deathbringer battle, initiative is
by side: type a higher number for the side that starts the fight.
<!-- VERIFY (user): a Shadowdark player checks a few converted monsters for balance. -->

Both rule sets use the D&D-style battle row (initiative, HP, AC). A Shadowdark monster has fixed HP, so **Use Average
HP** in **Add Monsters** gives 0; leave it unticked.

## Parties {#characters-parties}

A party is a group of player characters. Every new campaign has one called **Party**; add more for a second group,
or for the villain's crew.

- **Add a party:** click **Party** on the **Campaign** tab (or right-click in the tree and choose **New Party**), type a
  **Name**, optionally choose a picture, and click **Create Entry**.
- **Add a character to a party:** select the party, then click **Character** (see below). A character that sits
  inside a party is a *player character*; anywhere else, it's an NPC.
- **Move a character between parties**, or out of one: drag it in the campaign tree.

### Active and inactive members {#characters-active}

Each character in a party has a tick box in the campaign tree. Ticked means *active*:

- active characters are added automatically to every new battle;
- inactive ones aren't, but stay in the party.

Untick a character whose player is away, an animal companion you add by hand when needed, or a hireling who stays at
camp.

### The party page {#characters-party-page}

Select a party to see its page: the party's picture and a card for each character with their name, race and class,
hit points, armour class, initiative, speed, passive Perception and ability scores. Double-click a card to open that
character's sheet. Click the party picture to change it; **Undo** takes the change back (see [Undo and
redo](#workspace-undo)).
<!-- VERIFY (user): party picture undo read from code (PartyFrame::mouseReleaseEvent → UndoObjectValue on the party's own
     history); not yet tried in the app. -->

Publish the party (select it and click **Publish**) to show the party picture on the Player's Window.

**Update All** refreshes every character in the party that was imported from D&D Beyond, one after the other, the
same way as **D&D Beyond Sync** on a single sheet (see [Import from D&D Beyond](#characters-ddb)). It's only available
when at least one party member came from D&D Beyond. For each character with a portrait on D&D Beyond, DMHelper asks
whether to update the picture. Click **Cancel** in the progress message to skip the character being updated; selecting
another entry stops the rest of the update.
<!-- VERIFY (user): Update All with two D&D Beyond characters (needs public characters; smoke S25). Cancel skips only the
     current character (the queue continues), selecting another entry stops the queue (PartyFrame::partyChanged ->
     CharacterImporter::cancelUpdate). -->

## Create a character {#characters-new}

1. Select where the character goes: a party for a PC, anywhere else for an NPC.
2. Click **Character** on the **Campaign** tab. The **New Entry** dialog opens on the character page.
3. Type a **Name**.
4. Choose how to start:
   - **Blank Character**: an empty sheet.
   - **Monster-based**: copies a monster's statistics from the bestiary; pick the monster from the list. Great for
     NPCs: a *Bandit Captain* who becomes the party's rival, or a *Guard* with a name.
   - **DnD Beyond**: imports a character from D&D Beyond; paste the character's shared link (see below).
5. Click the picture to choose a portrait from a file. (The other buttons edit the picture in the token editor, or
   load it from Hero Forge.)
6. Click **Create Entry**.

The character's sheet opens on the right.

## Character sheets {#characters-sheet}

The sheet shows every field of the rule set's template: for D&D 5e, the name, race (or species), class and level,
armour class, hit points, abilities, saving throws and skills, spell slots, spells, proficiencies, equipment and notes.
Click a field to edit it. Changes are saved with the campaign.

A few helpers work on most sheets:

- In number fields, <kbd>+</kbd> and <kbd>-</kbd> (or the arrow keys) nudge the value up and down.
- Text fields accept formatting with <kbd>Ctrl</kbd>+<kbd>B</kbd>, <kbd>Ctrl</kbd>+<kbd>I</kbd> and
  <kbd>Ctrl</kbd>+<kbd>U</kbd>.
- Tick boxes in a row (spell slots, Daggerheart's hope and stress) are counters: click them to mark uses.
  Right-click a row of tick boxes to change how many there are.
- Lists (spell slot levels, experiences, features) have a right-click menu to add or remove entries.

<!-- VERIFY (user): +/- and Up/Down nudge (intfieldkeyhandler.cpp:46), resource track right-click Edit (R24), list Add/Remove
     menus (R22), on a 5e and a Daggerheart sheet. -->

Text panels such as spells or equipment are free text: DMHelper doesn't track prepared spells or carried weight for
you.

### Undoing character changes {#character-undo}

Typed the wrong number? Click **Undo** (or press <kbd>Ctrl</kbd>+<kbd>Z</kbd> after clicking the sheet outside a
text field) to take back your last change on the sheet: a field you edited, or a list entry you added or removed.
Typing in one field in quick succession is one step. Each character keeps its own history while the campaign is
open (see [Undo and redo](#workspace-undo)).

Undo doesn't cover the tick-box counters, the conditions, the pictures or a D&D Beyond sync. Inside a text field,
<kbd>Ctrl</kbd>+<kbd>Z</kbd> undoes the field's own typing first.

<!-- VERIFY (user): Speed field edit undo/redo checked 2026-12-31. List add/remove undo and the Ctrl+Z in a text field read
     from code (TemplateFrame, TemplateResourceLayout writes counters directly). -->

### Conditions {#characters-conditions}

The **Conditions:** area at the top of the sheet shows the character's current conditions. Click the condition
button to choose conditions, or the clear button to remove them all. In battles, conditions can also be set from the
initiative tracker (see [Conditions](#battle-conditions)).

### Pictures and tokens {#characters-tokens}

A character can have several pictures, for example a portrait and a token for each form a druid takes. The controls
by the picture on the sheet are:

| Button (tooltip) | What it does |
|---|---|
| **Previous Token** / **Next Token** | Steps through the character's pictures. |
| **Add Token** | Adds another picture from a file. |
| **Edit the character icon...** | Opens the **Token Editor** (below). |
| **Reload Tokens** | Reloads the pictures from their files, after you've edited them in another program. |
| **Delete Token** | Removes the current picture from the character, after you confirm. The file isn't deleted. |

Click the picture itself to replace it with a different file. In a battle, you can pick which picture a character
uses with **Select Token...** on its right-click menu.

To show the character's picture to your players, select the character and click **Publish**.

### The token editor {#characters-token-editor}

The **Token Editor** turns any picture into a round (or framed) token:

1. Move and zoom the picture inside the token area until the face sits right. Drag to move, and use the mouse wheel
   or the zoom buttons to zoom.
2. Tick **Fill Background** to put a colour behind see-through parts.
3. Tick **Transparent Color** to make one colour see-through (for example a white background), and set how close
   other colours must be to it.
4. Tick **Apply Mask** to cut the picture to a shape, and **Apply Frame** to add a border. The **...** buttons choose
   your own mask and frame pictures.
5. Click **OK** and choose where to save the token. It's saved as a new PNG file and added to the character.

The editor remembers your choices for next time. Default frame and mask pictures can be set in **Options** (on the
**Campaign** tab, under **Bestiary Token Search**).
<!-- VERIFY (user): the Token Editor's zoom controls and OK flow (tokeneditdialog.cpp; R59-R61). -->

## Import from D&D Beyond {#characters-ddb}

If your players keep their characters on D&D Beyond, you can import them:

1. Ask the player to share the character, and make sure its privacy setting on D&D Beyond is **Public**.
2. Select the party, then click **Import PC** on the **Campaign** tab. (Or choose **DnD Beyond** in the **New Entry**
   dialog.)
3. Paste the character's link into **Enter the shared URL of the character from D&D Beyond here:** and click **OK**.

DMHelper downloads the character and fills in the sheet: abilities, saves and skills, class and level, hit points,
spells, equipment and notes. It can also download the character's portrait.

Afterwards, **D&D Beyond Sync** on the character's sheet updates it from D&D Beyond again, for example after a level
up. Anything you changed by hand in DMHelper may be overwritten.

::: warning
Importing needs an internet connection and depends on D&D Beyond, which can change without notice. Not every detail
comes across, and it works for D&D 5e characters only. Check the sheet after importing.
:::
<!-- VERIFY (user): D&D Beyond import still works against the live service (Conditional; smoke S25), and the exact dialog
     buttons. -->

## Hero Forge pictures {#characters-heroforge}

If you design miniatures on Hero Forge, DMHelper can use their pictures as character portraits and tokens:

1. Click **Load Hero Forge icon** on the character sheet (or in the **New Entry** dialog).
2. The first time, DMHelper asks for your **Hero Forge Access Key**. You can let it remember the key; it's then
   stored, unencrypted, in DMHelper's settings. You can change it in **Options**.
3. Pick one of your Hero Forge characters and the view you want: **Thumbnail**, **Perspective**, **Front** or **Top**.
4. Choose where to save the picture. It's added to the character.

<!-- VERIFY (user): Hero Forge flow and labels (characterimportheroforgedialog.cpp:118) - needs a Hero Forge account. -->

## What's saved {#characters-persistence}

Characters, parties, their pictures' locations and the active tick boxes are saved with the campaign. The pictures
themselves stay where they are on your computer; tokens you make in the token editor are saved where you choose. The
Hero Forge access key, if you let DMHelper remember it, is stored in DMHelper's settings.

## Related {#characters-related}

- [Building and running encounters](#ch-encounters): characters in battles.
- [Reference and preparation tools](#ch-reference): the bestiary and monster sheets.
- [Share content between campaigns](#campaign-export): exporting characters.
