# Installation, first launch and orientation {#ch-install}

<!--
Writer brief (WP3, order 13, written last). Written 2026-12-05 from A01-A05, A15-A20 and code/packaging:
installer/config/config_win{64,arm64}.xml (TargetDir), welcomeframe.cpp (sample campaign opened in place),
mainwindow.cpp showEvent (first start: "Welcome to DMHelper!" then "License and Data Usage"; What's New on a new
version; MRU auto-open only with exactly one entry), dmhelperribbon.cpp (tab names).
Don't advertise Linux or internet/remote play (original plan: experimental / disabled). Local-network viewing (Share
on network, chapter ch-share) is available on Windows and macOS since 2026-12-05; ch-share also lists Linux, since
the Linux CI build with MediaMTX succeeded (2026-12-05). This chapter still doesn't cover installing on Linux.
Markers: VERIFY = read from code, not yet seen in the app.
-->

DMHelper is a "DM's helping hand": a desktop app that keeps your campaign organised and shows your players exactly
what you want them to see, on a second screen, a TV or a projector. This chapter covers installing DMHelper, what
happens the first time you start it, and a tour of the main window.

If you're new to DMHelper, the *Getting Started* guide walks you through a first adventure in about 25 minutes. This
guide is the full reference.

## Install DMHelper {#install}

DMHelper is free. Download it from <https://www.dm-helper.com/> or <https://dm-helper.itch.io/dm-helper>.

| System | Download | Notes |
|---|---|---|
| Windows 10 and 11, 64-bit (Intel/AMD) | Installer | Installs to `C:\Program Files\DMHelper` by default, and adds DMHelper to the Start menu. |
| Windows on ARM | Installer | As above. |
| macOS, Apple Silicon and Intel | App | Drag DMHelper into your **Applications** folder. |

<!-- VERIFY (WP6): the current download packages and minimum OS versions on the download pages; the ARM64 Windows
     installer is published; macOS install steps (dmg?). -->

To update, download and install the new version over the old one. Your campaigns, settings and data files are kept
(see [Your data folder and updates](#data-folder)). To uninstall on Windows, use **Uninstall DMHelper** in the Start
menu, or Windows' **Installed apps** settings. Uninstalling doesn't delete your campaigns or your data folder.

## The first start {#install-first-start}

The first time you start DMHelper:

1. **Welcome to DMHelper!** introduces the essentials, with links to this guide, the *Getting Started* guide and the
   community. Close it when you're ready.
2. **License and Data Usage** shows the licence and asks two questions: whether DMHelper may check for updates now and
   then, and whether it may gather basic usage data anonymously. Choose whatever you're comfortable with and click
   **OK**. You can change your mind later in **Options** (see [Updates and privacy](#prefs-updates)).

DMHelper also sets up its data folder, with the shipped bestiaries, spellbook, rule sets and tables (see [Your data
folder and updates](#data-folder)).

After you install a new version, the first start shows **What's New** instead.

## The welcome page {#install-welcome}

Whenever no campaign is open, DMHelper shows its welcome page:

- **Quick Links**: **What's New**, the **User's Guide**, the **Getting Started Guide**, and **Open the Sample
  Campaign**.
- **Recent Campaigns:** the campaigns you opened last. Click one to open it.
- **Contact us:** the DMHelper Discord.

If your recent list holds exactly one campaign, DMHelper opens it automatically when it starts.

### The sample campaign {#install-sample}

**Open the Sample Campaign** opens *DMHelper Realm*, the adventure from the *Getting Started* guide, with the party,
the Lair of the Necromancer map and a battle ready to explore.

::: warning
The sample campaign opens from DMHelper's installation folder. If you want to keep changes to it, use **Save As** to
save your own copy in your own folder first; DMHelper may not be allowed to save into the installation folder, and
the next update replaces it anyway.
:::
<!-- VERIFY: what happens on Save to C:\Program Files\DMHelper\doc (likely a silent failure: doSaveCampaign returns
     false when the file can't be opened for writing, with only a log message). -->

## The main window {#install-tour}

<!-- SCREENSHOT: main window with a campaign open and a map selected, numbered call-outs for the five parts below.
     Save as doc-src/users-guide/images/main-window.png; Claude adds the image reference. -->


The main window has these parts:

1. **The ribbon** along the top, with tabs of buttons.
2. **The campaign tree** on the left: everything in your campaign (see [The campaign tree](#campaign-tree)).
3. **The back and forward arrows** with the tree, to step through the entries you've visited
   (<kbd>Alt</kbd>+<kbd>Left</kbd> / <kbd>Alt</kbd>+<kbd>Right</kbd>).
4. **The main area** in the middle. In **PREP** mode it shows whatever is selected in the tree; in **PLAY** mode it
   shows what's published.
5. **The toolbox** on the right, listing the campaign's overlays and the sounds that are playing.
6. **The PREP / PLAY switch** in the bottom-right corner, while a campaign is open.
7. In **PLAY** mode only: **the publish strip** at the right-hand end of the ribbon (**Publish**, the **Player's
   Window** button, rotation and background colour, see [Player screen and privacy](#ch-player-screen)), and **the
   staging panel** beside the main area. Each pane has its own **Layers** button (see [The layer stack](#layers-stack)).

The tree and the toolbox can be pinned, laid over the main area or collapsed to a tab on the window edge. [The
workspace: PREP and PLAY](#ch-workspace) explains the two modes, the side panels and the staging panel.

### The ribbon tabs {#install-ribbon}

Four tabs are always there (**Legacy** is always the last tab):

| Tab | What's on it |
|---|---|
| **DMHelper** | **New**, **Open**, **Save**, **Save As** and **Close** for campaigns; **User Guide** and **Get Started**; **Options**; **Updates**; **Help**; **About**. |
| **Campaign** | Add entries (**Entry**, **Linked**, **Media**, **Party**, **Character**, **Map**, **Combat**), sounds (**Add Sound**, **Syrinscape**, **Syrin Online**), **Remove**, **Notes**, **Overlays**, **Transitions**, then the import and export group: **Import PC**, **Export** and **Import** for campaign items, and bestiary **Import** and **Export**. |
| **Tools** | The bestiary and spellbook, the soundboard, the DM screen, tables, quick reference, search, the Maps manager and the grid locks (see [Reference and preparation tools](#ch-reference)). |
| **Legacy** | Older or less used tools: **Statistics** (for the selected battle), **YouTube** sounds, **Roll Dice**, **Market Gen**, **Calendar** and **Countdown**. |

More tabs appear depending on what's selected:

| Selected | Extra tabs |
|---|---|
| A map or a battle | **View** (zoom, camera, measuring, pointer), **Map** (grid and fog), **Combat** (combatants, effects, turn tools), **World Map** (party token, markers) |
| A text entry | **Entry** (formatting, links, animation, translation) |
| A sound | **Track** (play, pause, stop, repeat, volume) |

::: tip
The ribbon buttons show only a picture. Hover over a button to see its name and what it does: the tooltip starts with the name this guide uses.
:::

## The two windows {#install-windows}

DMHelper works with two windows:

- **Your window**, the main window, shows everything: your notes, the see-through fog, hidden monsters, the bestiary.
- **The Player's Window** shows only what you *publish*: a map with its fog, a battle with the monsters the players
  know about, a handout, a scrolling text.

Switch to **PLAY** mode, click **Player's Window** in the publish strip to open it, drag it onto the screen your players can see, and press
<kbd>F</kbd> inside it to go full screen. [Player screen and privacy](#ch-player-screen) explains everything you can
control there.

## Getting help {#install-help}

- **Help** on the **DMHelper** tab links to the Discord, this guide, the *Getting Started* guide, and the log and
  backup folders (see [Help, logs and support](#prefs-help)).
- **About** shows the version you're running, and the credits and licences.
- The community is on Discord (<https://discord.gg/Uzum3mCeDG>) and the website (<https://www.dm-helper.com/>).
