# Text, notes, handouts and linked content {#ch-text}

<!--
Writer brief (WP3, order 8). Written 2026-12-05 from C09-C13 and code: encountertextedit.cpp ([[Name]] links,
hyperlink dialog, translate, publish), mainwindow.cpp (linkActivated, previewCurrentTextEntry), newentrydialog.cpp
(linked file picker). Labels from ui-labels.md (Entry tab, text formatter, translate dialog).
Text entry layer undo since 2026-12-31 (global undo phase 6; the Layers dialog gets the entry's text history).
Markers: VERIFY = read from code, not yet seen in the app.
-->

Text entries hold the words of your campaign: session notes, read-aloud descriptions, NPC dialogue, rumours,
handouts and the opening crawl of your adventure. This chapter covers writing and formatting text, linking entries
together, keeping text in outside files, and showing text to your players.

## Text entries {#text-entries}

Click **Entry** on the **Campaign** tab (or press <kbd>Ctrl</kbd>+<kbd>N</kbd>), type a **Name**, and click **Create
Entry**. The new entry goes under the entry selected in the tree and opens in the editor on the right. Just start
typing.

In the **New Entry** dialog you can also paste or type the first text into **Text Entry:**.

Text is saved with the campaign. While you type, DMHelper keeps your changes in the entry and saves them with the
campaign; select another entry or save before you rely on the file on disk.

### Format text {#text-format}

When a text entry is selected, the formatting tools are in the toolbox, in PREP and in PLAY:

| Group | Control | What it does |
|---|---|---|
| **Font** | Font, size, colour | The font, size and colour of the selected text. |
| **Style** | Bold, italic, underline (<kbd>Ctrl</kbd>+<kbd>B</kbd>, <kbd>Ctrl</kbd>+<kbd>I</kbd>, <kbd>Ctrl</kbd>+<kbd>U</kbd>) | The usual. |
| **Style** | Left, centre, right | Paragraph alignment. |
| **Text Width** | Slider | How wide the text is on the Player's Window (see [Show text to your players](#text-publish)). |
| **Edit** | **Paste Rich** | When on, pasted text keeps its formatting (fonts, colours, tables). When off, it's pasted as plain text. |
| **Edit** | **Hyperlink** | Adds a web link to the selected text, or edits or removes one. |
| **Edit** | **Checkbox** | Adds a tick box at the start of the paragraph, or removes it. Handy for to-do lists and loot lists. |
| **Tools** | **Translate** | Makes a scrambled "foreign language" version of the text (see [Translate text](#text-translate)). |
| **Tools** | **Code** | Linked Markdown and HTML entries only, in place of **Translate**: shows the source, for fine-tuning. |

The **Entry** tab of the ribbon keeps only the animation controls (see [Show text to your players](#text-publish)).

### Undo and redo {#text-undo}

Made a mistake? Press <kbd>Ctrl</kbd>+<kbd>Z</kbd> to undo it and <kbd>Ctrl</kbd>+<kbd>Y</kbd> to redo it, or click
the **Undo** and **Redo** arrows under the campaign tree. Undo takes back typing, deleting, pasting and formatting,
one step at a time, for your last 50 steps. The arrows' tooltips name the next step. Click into the text first: while
the campaign tree has the focus, Undo acts on the tree instead (see [Undo and redo](#workspace-undo)).

Each text entry keeps its own undo history while DMHelper is running, so you can switch to another entry and come
back to undo your last changes. DMHelper keeps the history of the 20 entries you used most recently, and of each
editor pane separately (the main area and the staging panel). Your text edits can no longer be undone when:

- the entry is changed from outside, like a linked file changed in another editor;
- you turn **Translate** or **Code** on or off;
- you close the campaign or DMHelper.

Changes in the Layers dialog of a text entry's animation are steps in the same history, between your text edits (see
[Undoing layer changes](#layers-undo)). They stay when the text is reloaded, so a layer you removed can still be
brought back; Undo then skips the old text edits. Closing the campaign or DMHelper ends them too.

::: note
Inside other entries, undo works for tokens, effects, markers, fog, drawings, layers, grids and combat changes on
battles and maps, on character sheets, for the party picture and for sound tracks' settings (see [Undo and
redo](#workspace-undo)).
:::

### Link entries together {#text-links}

Type an entry's name between double square brackets, like `[[Lair of the Necromancer]]`, and it becomes a link to that
entry (shown in italics). Click the link to jump straight to that entry: from the read-aloud text of a room to its
battle, from an NPC's name to their notes. If there's no entry with that name, the text stays as it is.

Links are refreshed when you type a square bracket, so add or rename the target entry first. Use
<kbd>Alt</kbd>+<kbd>Left</kbd> to jump back afterwards.

Web links added with **Hyperlink** open in your web browser.
<!-- VERIFY (user): [[Name]] links (encountertextedit.cpp:588) jump on click in the editor; link targets are found anywhere in
     the tree, by exact name. -->

### Keep a second entry open {#text-preview}

Right-click a text entry in the campaign tree and choose **Preview Item...** to open it in a separate window. Keep
your session notes or a monster's tactics open there while you run a map or a battle in the main window.

## Linked entries: text in your own files {#text-linked}

A *linked* entry shows a file from your computer instead of keeping the text inside the campaign. Use it if you write
your adventures in a Markdown editor (Obsidian, Typora, VS Code...) and want DMHelper to show the same files.

1. Click **Linked** on the **Campaign** tab (or right-click and choose **New Linked Entry**).
2. Type a **Name**, then click **Browse...** next to **Linked File:** and pick a Markdown (`.md`), HTML (`.htm`,
   `.html`) or text (`.txt`) file. You can also drag the file onto the campaign tree.
3. Click **Create Entry**.

How linked entries behave:

- **Changes made elsewhere show up in DMHelper.** While the entry is selected, DMHelper watches the file and reloads
  it when you save it in your other editor.
- **Changes made in DMHelper are written back to the file.**
- For Markdown and HTML files, **Code** switches between the formatted view and the source.
- Markdown front matter (the block between `---` lines at the top) is kept but not shown.

The campaign only stores where the file is. If you move or rename the file, the entry comes up empty until you point
it at the file again. Exports don't include linked files (see [What an export includes](#campaign-export-contents)).
<!-- VERIFY (user): linked entry auto-reload and write-back (encountertextlinked.cpp:92-263), and the Code toggle for HTML/MD. -->

## Translate text: languages the players don't speak {#text-translate}

**Translate**, in the toolbox's **Tools** group, makes a version of the text that looks like a foreign script or a half-understood
language, for runes on a door or a letter in Elvish:

1. Select the text entry and click **Translate**. The **DMHelper - Text Translator** opens, with the **Original Text**
   and the **Translation** side by side.
2. Set the **Target DC** and a **Die Roll** (or click **Roll d20**). The better the roll against the DC, the more
   words stay readable; the rest are scrambled.
3. Under **Original Text Font** and **Translated Text Font**, choose how each kind of word looks (colour, font, size,
   bold, italics and underline): for example, keep readable words in the normal font and show scrambled words in a
   runic font, in another colour.
4. Click **Translate** to make the translation, as often as you like, then click **OK** to keep it (**Cancel** keeps
   the entry as it was).

While **Translate** is on, the entry shows (and publishes) the translation; turn it off to go back to the original.
Both versions are saved with the entry.

## Show text to your players {#text-publish}

Select the text entry and click **Publish**. The Player's Window shows the text, using the entry's font and colours.
The text is laid out for the Player's Window itself, at its full resolution and turned with it, so it stays sharp on
any screen. The crawl moves once per screen refresh.

The presentation controls:

- **Text Width**, in the toolbox, sets how wide the text is compared with the window (or its background picture).
- The **Entry** tab of the ribbon has the animation. **Animation** turns the text into a scrolling crawl, like the
  opening of a space opera. **Speed** sets how fast it scrolls, **Play** starts and pauses it, and **Rewind** goes back
  to the start. If the entry isn't on the Player's Window yet, **Play** publishes it and starts the crawl, in PLAY
  (from the staging panel too, with the usual swap).
- The background colour button in the toolbox's **Player's Window** group sets the colour behind the text.

A text entry can have layers behind the text, like a map: add a picture or a video in the Layers dialog (see [The
layer stack](#layers-stack)) to scroll your crawl over a starfield, or show a letter on a parchment background.

::: tip
For a handout, put the handout's picture in a **Media** entry instead, and publish that. Use text entries for words
you want the players to read.
:::

<!-- VERIFY (user): publishing text, Text Width and the crawl controls on the Player's Window; Layers on a text entry. -->

## Private notes {#text-private}

Nothing in a text entry is shown to players unless you publish it. Keep your secret notes in separate entries from
anything you plan to publish, so you don't publish a secret by accident. For quick one-liners during a session, use
**Notes** (<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd>; see [Campaign notes](#campaign-notes)).

## What's saved {#text-persistence}

| With the campaign | In the linked file | In DMHelper's settings |
|---|---|---|
| Text and formatting of ordinary entries; translations; animation, speed, width and background settings; layers | The text of linked entries | **Paste Rich** |

## Related {#text-related}

- [Campaign lifecycle and organisation](#ch-campaigns)
- [Player screen and privacy](#ch-player-screen)
