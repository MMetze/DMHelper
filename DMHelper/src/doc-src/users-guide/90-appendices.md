# Appendices {#appendices .unnumbered}

<!--
Appendix headings are unnumbered; keep the anchors below stable, because feature-coverage.csv and other guides link to
them. Written 2026-12-05.
- Shortcuts: only the verified table in docs-project/ui-labels.md.
- File formats: versions from dmversion.h (3.11.1: campaign 3.0, bestiary 2.4, spellbook 2.0, quick reference 1.0).
- Support matrix: user-level summary of feature-coverage.csv availability + KNOWN-ISSUES; not a row dump.
- Feature index: a hand-made task finder pointing at section anchors. feature-coverage.csv holds the per-ID crosswalk.
-->

## Terminology {#app-terminology .unnumbered}

| Term | Meaning |
|---|---|
| **Active (character)** | A party member who joins new battles automatically. Set with the tick box in the campaign tree. |
| **Battle** | A campaign entry with a map, tokens and an initiative tracker. Made with **Combat**. |
| **Bestiary** | The library of monsters for a rule set. Shared by every campaign that uses it. |
| **Camera (player camera)** | The rectangle that sets which part of a map or battle is published. |
| **Campaign** | One file holding everything for one game. |
| **Campaign tree** | The list of entries on the left of the main window. |
| **Combatant** | Anything that takes part in a battle's initiative: a character, a monster or an event. |
| **Effect** | A shape, animation, picture or video placed on a battle map. |
| **Entry** | Anything in the campaign tree. Also short for a *text entry*. |
| **Event** | A reminder row in the initiative tracker, such as lair actions. |
| **Fog of war (FoW)** | A layer that hides unexplored parts of a map from players. |
| **Known** | Whether the players know a combatant is there. Unknown combatants are hidden and skip their turns. |
| **Layer** | One sheet in a map's stack: a picture, a grid, fog, tokens, weather, drawings. |
| **Linked entry** | A text entry that shows a file from your computer. |
| **Media entry** | A picture or video to show players, without fog. |
| **Overlay** | A counter, timer or Fear display shown on top of the Player's Window. |
| **Player's Window** | The window your players see. |
| **Publish** | Show the selected entry on the Player's Window. |
| **Rule set (ruleset)** | The game system a campaign uses: its sheets, bestiary, spellbook, conditions and initiative. |
| **Template** | The definition of a character, monster or spell sheet. Part of a rule set. |
| **Token** | A combatant's picture on a battle map. |
| **Visible** | Whether players can see a combatant or effect on the Player's Window. |
| **Your window** | DMHelper's main window, which only you see. |

## File formats and version compatibility {#app-file-formats .unnumbered}

All of DMHelper's files are XML text files.

| File | Typical name | Format version (DMHelper 3.11.1) | Where |
|---|---|---|---|
| Campaign | `My Campaign.xml` | 3.0 | Wherever you save it |
| Bestiary | `DMHelperBestiary.xml` and one per rule set | 2.4 | Data folder |
| Spellbook | `spellbook.xml` | 2.0 | Data folder |
| Quick reference | `quickref_data.xml` | 1.0 | Data folder |
| Calendar, equipment, shops | `calendar.xml`, `equipment.xml`, `shops.xml` | | Data folder |
| Random tables | one file per table | | `tables` in the data folder |
| Rule sets and templates | `ruleset.xml`, `character*.xml`, `monster*.xml`, `conditions*.xml`, `spell5e.xml`, `dmscreen*.xml`, `ui/*.ui` | | Data folder |
| Export | your **Export Name** `.xml` | Same as a campaign | Wherever you export it |

**Compatibility.**

- DMHelper opens campaigns from older versions. Campaigns from before version 3 are converted when you save them, and
  a copy of the original is kept in the backup folder (see [Campaigns from older versions](#campaign-versions)).
- A newer DMHelper's files may not open in an older one. When you share a campaign or bestiary, check that you're both
  on the same version.
- Bestiaries and spellbooks in older formats are read and converted when they're saved. A backup is kept.

What's in the data folder, and which files updates may replace, is explained in [Your data folder and
updates](#data-folder). The formats of the rule set, bestiary, table, calendar and shop files are described in the
*Ruleset & Templates* guide.

## Keyboard shortcuts {#app-shortcuts .unnumbered}

**Anywhere in the main window**

| Keys | Does |
|---|---|
| <kbd>Ctrl</kbd>+<kbd>O</kbd> | Open a campaign |
| <kbd>Ctrl</kbd>+<kbd>S</kbd> | Save the campaign |
| <kbd>Ctrl</kbd>+<kbd>Q</kbd> | Quit |
| <kbd>Ctrl</kbd>+<kbd>N</kbd> | New text entry |
| <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>N</kbd> | Add a quick campaign note |
| <kbd>Ctrl</kbd>+<kbd>P</kbd> | Publish (also in the bestiary) |
| <kbd>Ctrl</kbd>+<kbd>M</kbd> | Bestiary |
| <kbd>Ctrl</kbd>+<kbd>H</kbd> | Spellbook |
| <kbd>Ctrl</kbd>+<kbd>G</kbd> | Soundboard |
| <kbd>Ctrl</kbd>+<kbd>E</kbd> | DM screen |
| <kbd>Ctrl</kbd>+<kbd>T</kbd> | Random tables |
| <kbd>Ctrl</kbd>+<kbd>R</kbd> | Quick reference |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> | Search |
| <kbd>Ctrl</kbd>+<kbd>D</kbd> | Roll dice |
| <kbd>Ctrl</kbd>+<kbd>K</kbd> | Calendar |
| <kbd>Alt</kbd>+<kbd>Left</kbd> / <kbd>Alt</kbd>+<kbd>Right</kbd> | Back / forward through visited entries |
| <kbd>Esc</kbd> | Cancel the current tool |

**Campaign tree**

| Keys | Does |
|---|---|
| <kbd>F2</kbd> | Rename the selected entry |

**Maps and battles**

| Keys | Does |
|---|---|
| <kbd>Ctrl</kbd> + mouse wheel | Zoom |
| Hold <kbd>Space</kbd> (or <kbd>Ctrl</kbd> on maps) and drag | Move the map |
| <kbd>A</kbd> | Pointer on or off |
| <kbd>Esc</kbd> | Cancel the current tool or shape |
| <kbd>Enter</kbd> | Finish a fog polygon (battles) |
| <kbd>Delete</kbd> / <kbd>Backspace</kbd> | Delete the selected effects (battles) or drawings (drawing layer) |
| <kbd>Ctrl</kbd>+<kbd>C</kbd> / <kbd>Ctrl</kbd>+<kbd>V</kbd> | Copy / paste the selected monsters (battles) |

**Text entries and sheets**

| Keys | Does |
|---|---|
| <kbd>Ctrl</kbd>+<kbd>B</kbd> / <kbd>Ctrl</kbd>+<kbd>I</kbd> / <kbd>Ctrl</kbd>+<kbd>U</kbd> | Bold / italic / underline |
| <kbd>[</kbd> or <kbd>]</kbd> | Refresh `[[entry name]]` links |
| <kbd>+</kbd> / <kbd>-</kbd> | Raise / lower the number in a sheet's number field |

**Bestiary and spellbook**

| Keys | Does |
|---|---|
| <kbd>Left</kbd> / <kbd>Right</kbd> | Previous / next monster or spell |

**Player's Window**

| Keys | Does |
|---|---|
| <kbd>F</kbd> | Full screen on or off |
| <kbd>Esc</kbd> | Leave full screen |

There's no shortcut for **Next** in battles.

## Audio adapter limitations {#app-audio-adapters .unnumbered}

| | Sound file | YouTube | Syrinscape | Syrinscape Online |
|---|---|---|---|---|
| Play / Stop | Yes | Yes | Starts the sound in the Syrinscape app | Yes |
| Pause | Yes | No | No | No |
| Repeat | Yes | Yes | No | No |
| Volume, Mute | Yes | Yes | No | No |
| Progress | Yes | Yes | No | No |
| Needs internet | No | Yes | No | Yes |
| Platforms | Windows, macOS | Windows, macOS | Windows only | Windows, macOS |
| Copied by Export | Yes | Link only | Link only | Link only |

More in [Audio and soundboard](#ch-audio).

## Supported, conditional and disabled features {#app-support-matrix .unnumbered}

**Needs something outside DMHelper**

| Feature | Needs |
|---|---|
| Video maps, video layers and objects | The video components that ship with DMHelper (VLC), and a video format they can play |
| YouTube sound | An internet connection and YouTube's cooperation (see [YouTube](#audio-youtube)) |
| Syrinscape | The Syrinscape desktop app, on Windows |
| Syrinscape Online | A Syrinscape online subscription and an internet connection |
| D&D Beyond import and sync | An internet connection; the character must be public; D&D 5e only |
| Hero Forge pictures | A Hero Forge account and access key |
| Online token search for the bestiary | An internet connection |
| Update check | An internet connection, and your consent |
| **Auto-Fit** for the grid lock | A screen that reports its physical size |
| Share on network | Players on the same network as your computer, a firewall that allows MediaMTX, Windows or macOS (see [Share on network](#ch-share)) |

**Not available**

| Feature | Notes |
|---|---|
| Undo for the soundboard, the calendar and the campaign's rule set | Undo works in text entries, the campaign tree, on character sheets, for tokens, effects, markers, fog, drawings, layers, grids and the party token on battles and maps, for combat changes such as turns, damage and conditions, and for the party picture and sound tracks' settings (see [Undo and redo](#workspace-undo)). There's no undo for the soundboard, the calendar and countdown, changing the campaign's rule set, or anything outside the campaign (bestiary, spellbook, options). |
| Death saving throws, automatic recharge | Track them yourself. Ability counters have a reset button. |
| Spellbook import and export as a whole | Use a campaign export or copy the file. |
| Saving a picture of the Player's Window | Use your computer's screenshot tool. |
| Choosing the Player's Window's screen from DMHelper | Move the window yourself, then press <kbd>F</kbd>. |
| Drawing on ordinary maps | Drawing works on battles. |
| Watching over the internet | [Share on network](#ch-share) works on your own network only. For online play, use your video call's screen sharing to share the Player's Window. |
| Editing the list of conditions in DMHelper | See the *Ruleset & Templates* guide. |

**Known limitations**

| Limitation | See |
|---|---|
| Exports don't include linked text files or extra map layers | [What an export includes](#campaign-export-contents) |
| The Combat page's **Grid Size** is ignored for battles on an existing map | [Line up the grid](#battle-grid) |
| Some 2e and Daggerheart bestiary numbers load as 0 | [Rule sets and character sheets](#characters-rulesets) |
| The dice roller ignores negative modifiers | [Dice](#ref-dice) |

## Feature index {#app-feature-index .unnumbered}

*I want to...*

| ...do this | See |
|---|---|
| start a new campaign | [Create a campaign](#campaign-new) |
| save, open or close a campaign | [Save, open and close](#campaign-save) |
| get back an older copy of a campaign | [Backups](#campaign-backups) |
| organise the campaign tree | [Rename, move and reorder](#campaign-organise) |
| jot down a quick note mid-session | [Campaign notes](#campaign-notes) |
| copy an adventure to another campaign | [Share content between campaigns](#campaign-export) |
| move a campaign to another computer | [Where campaign files keep their pictures and sounds](#campaign-paths) |
| add a player character | [Create a character](#characters-new) |
| leave a character out of battles | [Active and inactive members](#characters-active) |
| import a character from D&D Beyond | [Import from D&D Beyond](#characters-ddb) |
| make a round token from a picture | [The token editor](#characters-token-editor) |
| write read-aloud text | [Text entries](#text-entries) |
| link one entry to another | [Link entries together](#text-links) |
| keep my notes in Markdown files | [Linked entries](#text-linked) |
| show a letter in a foreign script | [Translate text](#text-translate) |
| show an opening crawl | [Show text to your players](#text-publish) |
| add a map | [Add a map](#maps-add) |
| show a picture or video to the players | [Media entries](#maps-media) |
| find a map in my library | [The Maps manager](#maps-manager) |
| measure a distance | [Measure distances](#maps-measure) |
| show where the party is on the world map | [Show the party](#maps-party) |
| mark a place on the map | [Markers](#maps-markers) |
| hide unexplored areas | [Fog of war](#fog) |
| reveal a room | [Reveal and hide](#fog-tools) |
| cover an area again | [Reveal and hide](#fog-tools) |
| add rain, snow or mist | [Kinds of layer](#layers-types) |
| hide part of a map from the players only | [The Layers dialog](#layers-dialog) |
| draw on a battle map | [Drawing](#layers-draw) |
| make a map look like night | [Colourise a map](#layers-colorize) |
| set up a battle | [Set up a battle](#battle-new) |
| line the grid up with the map | [Line up the grid](#battle-grid) |
| add monsters | [Add monsters](#battle-monsters) |
| roll initiative | [Roll initiative](#battle-roll) |
| move to the next turn | [Take turns](#battle-turns) |
| hide a monster until it's spotted | [Hidden and unknown combatants](#battle-hidden) |
| deal damage or heal | [Damage and healing](#battle-damage) |
| set a condition | [Conditions](#battle-conditions) |
| add lair actions | [Events and lair actions](#battle-events) |
| group monsters | [Groups](#battle-groups) |
| place a fireball | [Add an effect](#effects-add) |
| roll everyone's saving throw | [Resolve an area effect](#effects-apply) |
| cast a spell on the map | [Cast a spell](#effects-cast) |
| show something to the players | [Publish](#publish) |
| go full screen on the TV | [Put the window on the right screen](#player-window-screen) |
| show only part of the map | [The player camera](#player-camera) |
| point at something on the players' screen | [The pointer](#player-pointer) |
| make grid squares match my miniatures | [Real-size grids for table screens](#player-grid-lock) |
| show health bars | [Health bars](#battle-health-bars) |
| play music | [Play a track](#audio-play) |
| set up sound effects for a scene | [The soundboard](#audio-soundboard) |
| look up a monster | [The bestiary](#ref-bestiary) |
| make my own monster | [Add, change and remove monsters](#ref-bestiary-edit) |
| check the price of a longsword | [The DM screen](#ref-dm-screen) |
| roll on a random table | [Random tables](#ref-tables) |
| roll dice | [Dice](#ref-dice) |
| stock a shop | [Random markets](#ref-market) |
| track the date | [The calendar and clock](#time-calendar) |
| show a countdown | [The countdown](#time-countdown) |
| show a counter or timer to the players | [Overlays](#time-overlays) |
| change DMHelper's settings | [Options](#prefs-options) |
| find my data files | [Your data folder and updates](#data-folder) |
| report a problem | [Help, logs and support](#prefs-help) |
| fix missing pictures | [Troubleshooting](#prefs-troubleshooting) |
