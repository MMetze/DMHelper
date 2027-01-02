# Preferences and troubleshooting {#ch-preferences}

<!--
Writer brief (WP3, order 12). Written 2026-12-05 from A06-A17, A20-A21 and code: optionsdialog.cpp (tabs, campaign tab
only with a campaign open, network tab removed, restart notices, reset confirm), optionscontainer.cpp (backupFile,
resetFileSettings: backs up with tag "reset" since the K22 fix), dmhlogger.cpp (log folder, 25 files), main.cpp (-clear-settings), mainwindow.cpp (showEvent:
first start, What's New, update check, recovery guard).
"Your data folder and updates" takes its wording from dev/architecture/data-files.md (User-facing summary). Keep them
in step: change data-files.md first.
Markers: VERIFY = read from code, not yet seen in the app.
-->

This chapter covers DMHelper's settings, where your files live, how updates treat them, and what to do when something
goes wrong.

## Options {#prefs-options}

Click **Options** on the **DMHelper** tab to open **DMHelper Options**. It has four tabs:

- **General**, **File Locations** and **Network Sharing** are DMHelper's own settings. They apply to every campaign
  and are saved on your computer, not in a campaign. **Network Sharing** is described in
  [Network and quality](#share-quality).
- **Campaign** is shown only while a campaign is open. Its settings belong to that campaign and are saved in the
  campaign file.

Most changes take effect straight away. A few need a restart, and DMHelper tells you when: the font, and a new custom
ruleset file.

### General {#prefs-general}

| Setting | What it does |
|---|---|
| **Appearance:** | Light or dark colours. **Follow the desktop** (the default) switches along with your computer's light or dark setting; **Light** and **Dark** always use that one. Takes effect straight away. |
| **DMHelper Font:** | The font for DMHelper's own windows (restart needed). |
| **Autosave open campaign** | Saves the campaign every minute while it has unsaved changes (see [Autosave](#campaign-autosave)). |
| **Recent Save Files:** | How many campaigns the recent list keeps. |
| **Player's Window Presentation** | Initiative bar, tokens, countdown, pointer and icon pictures for the Player's Window (see [Battle display options](#player-battle-options)). |
| **Hero Forge Access Key** | Your Hero Forge key, if you use Hero Forge pictures (see [Hero Forge pictures](#characters-heroforge)). Stored without encryption. |
| **Automatic Updates / Data Collection** | Whether DMHelper checks for new versions now and then, and whether it may send anonymous usage statistics (see [Updates and privacy](#prefs-updates)). |

### File Locations {#prefs-files}

These are the data files DMHelper reads: the **Default Bestiary File**, **Spellbook File**, **Calendar File**,
**Equipment File**, **Shops File** and **Tables Directory**. Click **Browse...** to use a different file, for example
a bestiary you share with a friend, or a folder of your own tables. (The **Quick Reference File** setting is no longer
used: the reference cards now come with the campaign's rule set.)

**Custom Ruleset File** adds your own rule sets alongside the shipped ones (restart needed). This is how you make your
own character sheets, monster sheets or conditions without your changes being replaced by the next update; the *Ruleset
& Templates* guide explains how.

**Reset File Locations** sets every location back to the default and puts the shipped data files back (see the note
below).

### Campaign {#prefs-campaign}

| Setting | What it does |
|---|---|
| **Campaign Name** | The campaign's name. |
| **Initiative** | How initiative works (see [Initiative rules](#battle-initiative-rules)). |
| **Movement Style** | How movement is measured in battles. Set by the rule set; change it only if you know you need to. |
| **Character Data Template:**, **Character UI Template:**, **Monster Data Template:**, **Monster UI Template:** | The sheet templates. Changing a *data* template can lose fields the new template doesn't have; DMHelper warns you. |
| **Bestiary File:** | The bestiary this campaign uses. |
| **Conditions File:** | The conditions this campaign uses. |
| **Show a checkbox for whether a combatant has been active this round** | The **Done** tick box in battles. |
| **Hit Points count downwards as damage is done** | Whether hit points count down or up. |
| **Health Bars** | Health bars on battle tokens: **Off (default)**, **DM View only**, or **DM and Player Views**. |
| **Bestiary Token Search** | The search words, **Frame Image:** and **Mask Image:** used to find and make monster tokens, and **Populate Bestiary Tokens...** to fill in missing ones. |

<!-- VERIFY (user): which Campaign-tab settings apply immediately vs when the dialog closes (A08: applied in a batch). -->

## Your data folder and updates {#data-folder}

DMHelper keeps a copy of its data files in your user data folder:

| | Folder |
|---|---|
| Windows | `%APPDATA%\DMHelper`, usually `C:\Users\<you>\AppData\Roaming\DMHelper` |
| macOS | `~/Library/Application Support/DMHelper` |

<!-- VERIFY (WP6): the macOS folder on a real Mac (data-files.md marks it unverified). -->

To open it on Windows, type `%APPDATA%\DMHelper` into the File Explorer address bar.

DMHelper treats the files in two ways:

- **Files that make DMHelper work:** rulesets, character and monster sheet layouts, conditions and the spell sheet
  layout. These are updated automatically the first time you start a new version. If you had changed one of them,
  your version is saved in the `backup` folder first, so nothing is lost. To customise these safely, set up your own
  ruleset file in **Options** instead of editing the originals.
- **Your content:** bestiaries, the spellbook, quick reference, calendar, equipment, shops, random tables and
  images. DMHelper never overwrites these during an update. New versions may ship updated copies, but you keep yours.

Files you add to the folder yourself (your own templates, extra tables) are never touched.

::: note
**Reset File Locations** in **Options** puts *every* file back to the shipped version, including your bestiary,
spellbook and tables. Any file you had changed is moved to the `backup` folder first, with `reset` in its name, so
you can copy back anything you want to keep.
:::

### The backup folder {#prefs-backups}

The `backup` folder inside the data folder holds:

- a copy of each campaign, made when you open it (see [Backups](#campaign-backups));
- copies of your bestiary and spellbook;
- the rule files an update replaced, named with the old version number and the date;
- your own versions of files that **Reset File Locations** replaced, with `reset` and the date in the name;
- campaigns from an older file version, saved the first time you save them in the new format: `pre-v3` in the name
  for campaigns from before version 3, `pre-v3-1` for campaigns from before version 3.1 (when maps became battles).
  Older versions of DMHelper can't open a campaign once it has been saved in the new format.

Click **Help** on the **DMHelper** tab, then **Open Backup Directory...** to open it.

DMHelper doesn't delete old backups, so the folder slowly grows. It's safe to delete backups you don't need.

## Updates and privacy {#prefs-updates}

The first time you start DMHelper it asks two questions (in **License and Data Usage**):

- whether DMHelper may **check for updates** occasionally when it starts, and tell you about new versions;
- whether it may gather **basic usage data in an anonymous manner**.

You can change both in **Options**, under **Automatic Updates / Data Collection**. Click **Updates** on the
**DMHelper** tab to check for a new version yourself.

When a new version is available, DMHelper tells you and links to the download page. It doesn't install anything by
itself: download and install the new version as usual. An update check sends DMHelper's version number; if you've
agreed to usage statistics, it also sends an anonymous identifier.
<!-- VERIFY (user): update check frequency (A15: weekly for releases) and the wording of the "new version" dialog. -->

After an update, the first start shows **What's New**. You can open it again from the welcome page.

## Help, logs and support {#prefs-help}

**Help** on the **DMHelper** tab opens **DMHelper Help**, with:

- a link to the DMHelper **Discord**, the quickest place to get help;
- a link to the free fan-made bestiary on the community forums;
- **Getting Started...** and **User's Guide...**, which open these guides;
- **Open Logs Directory...** and **Open Backup Directory...**.

**About** shows the version number and the licences and credits.

### Log files {#prefs-logs}

DMHelper writes a log file each time it runs, into the `log` folder inside the data folder. It keeps the most recent
25. If you report a problem, the log from the session where it happened helps a lot: attach it to your message on
Discord. Logs can contain file names from your computer and the names of things in your campaign, so have a look
before you share one.

## Troubleshooting {#prefs-troubleshooting}

**A campaign opens with missing pictures or sounds.** The files have moved or been renamed. DMHelper asks for each
missing picture so you can point it at the new location; save the campaign afterwards. Keep media next to the
campaign file to avoid this (see [Where campaign files keep their pictures and sounds](#campaign-paths)).

**A campaign won't open.** DMHelper says what's wrong: the file couldn't be read, it isn't a DMHelper campaign, or it's
damaged. Open the latest copy from the backup folder instead (copy it somewhere else first, and open the copy). If
DMHelper warns that the campaign "has an invalid structure", you can open it anyway, but save it under a new name.

**Character or monster sheets look wrong after an update.** The sheet templates were updated. If you had changed
them yourself, your old version is in the `backup` folder; move your changes into a custom ruleset (see [File
Locations](#prefs-files)).

**My changes to the bestiary disappeared.** Did you use **Reset File Locations**? It replaces the bestiary with the
shipped one. Your version is in the backup folder, with `reset` in its name: close DMHelper, copy it back over
`DMHelperBestiary.xml` in the data folder (rename it to match), and start DMHelper again.

**A guide doesn't open from the Help or welcome page.** The guides are installed with DMHelper, in its `doc` folder
(inside the app on a Mac). Reinstall DMHelper if they're missing. You can also read them on the website.

**DMHelper crashed while starting.** The next time it starts, it skips its usual start-up extras (the welcome
messages, the update check and reopening your last campaign) to give it the best chance of starting cleanly. Open
your campaign by hand.
<!-- VERIFY (user): the startup recovery guard (A13: loading flag; _recoveryMode skips first-run/update/MRU). -->

**Video or YouTube doesn't play.** Video and YouTube playback use the VLC components that come with DMHelper. Try a
different video format (MP4 with H.264 is the safest). For YouTube, see [YouTube](#audio-youtube).

**Start completely fresh.** As a last resort, starting DMHelper with the `-clear-settings` option erases all its
settings (recent campaigns, options, file locations). Your campaigns and data files aren't deleted. Only do this if
support asks you to.
<!-- VERIFY (user): how to pass -clear-settings on Windows/macOS (shortcut target / Terminal), and that it shows first-start
     again. -->

## What's saved where {#prefs-persistence}

| Where | What |
|---|---|
| The campaign file | Everything in the campaign, and the **Campaign** tab of **Options** |
| DMHelper's settings (on Windows, in the registry) | The **General**, **File Locations** and **Network Sharing** tabs, recent campaigns, window and tool choices, grid lock |
| The data folder | Bestiaries, spellbook, rule files, tables, calendar, equipment, shops, quick reference, images, backups and logs |
