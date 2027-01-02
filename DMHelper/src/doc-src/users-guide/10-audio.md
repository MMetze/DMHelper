# Audio and soundboard {#ch-audio}

<!--
Writer brief (WP3, order 9). Written 2026-12-05 from C16/C17 and code: audiofactory.cpp (URL classification),
audiotrack{file,youtube,syrinscape,syrinscapeonline}.cpp (capabilities, K9), mainwindow.cpp (instructions dialogs),
popupspreviewframe.cpp, ribbontabaudio.ui, soundboard*.ui.
Constraints: K9 - per-adapter capability table (also summarised in the appendix app-audio-adapters). Track tab
Repeat/Mute/Volume undo since 2026-12-31 (global undo phase 6); not the soundboard.
Markers: VERIFY = read from code, not yet seen in the app.
-->

Music and sound effects set the mood. DMHelper keeps your sounds in the campaign, plays them on your computer, and
groups them on a soundboard for quick access during play. Sound plays on *your* computer's speakers; there's no
separate sound output for the Player's Window.

## Kinds of sound {#audio-types}

DMHelper can play four kinds of sound track:

| Kind | Add it with | What it is |
|---|---|---|
| **Sound file** | **Add Sound** on the **Campaign** tab | A music or sound file on your computer: MP3, WAV, OGG and the other usual formats. |
| **YouTube** | Not on the ribbon in this version (campaigns that have YouTube sounds still play them) | The sound from a YouTube video, streamed while you play. Needs an internet connection. |
| **Syrinscape** | **Syrinscape** on the **Campaign** tab | A link that starts a mood or one-shot in the Syrinscape desktop app. Windows only. |
| **Syrinscape Online** | **Syrin Online** on the **Campaign** tab | A remote-control link for the Syrinscape online player. Needs an internet connection. |

Each new track goes under the entry selected in the campaign tree, like any other entry. You can also add tracks
from the soundboard (see below).

### Sound files {#audio-file}

Click **Add Sound** and pick a file. The track is named after the file.

### YouTube {#audio-youtube}

The **YouTube** button isn't on the ribbon in this version, so you can't add new YouTube tracks. YouTube tracks
already in a campaign still play the video's sound.

::: warning
YouTube playback depends on YouTube and on DMHelper's link service, and YouTube changes often. If a track won't play,
download the music legally and add it as a sound file instead.
:::
<!-- VERIFY (user): YouTube playback currently works on Windows and macOS (audiotrackyoutube.cpp:335 notes a known issue). -->

### Syrinscape (desktop app) {#audio-syrinscape}

1. In the Syrinscape app, press <kbd>+</kbd> or turn on **3rd party app integration** in its settings. Small plus
   signs appear next to the moods and one-shots.
2. Click the plus next to the sound you want. Its link is copied.
3. In DMHelper, click **Syrinscape** and paste the link into **Enter Syrinscape Audio URI**.

Playing the track tells the Syrinscape app to start that sound. Syrinscape's own app does the playing, so stop it, and
set its volume, in Syrinscape. This only works on Windows.

### Syrinscape Online {#audio-syrinscape-online}

1. In the Syrinscape online player, open the sound in the master control.
2. Open the menu at the top right and choose **Show Remote Control Links**.
3. Click the play icon to copy the play link.
4. In DMHelper, click **Syrin Online** and paste the link into **Enter Syrinscape Online Audio URI**.

Play and stop are sent to Syrinscape over the internet; the sound comes out wherever the online player is running.

## Play a track {#audio-play}

Select a track in the campaign tree. The **Track** tab appears in the ribbon:

| Button | What it does |
|---|---|
| **Play**, **Pause**, **Stop** | The usual. |
| **Repeat** | Plays the track again from the start when it ends. |
| **Mute** | Silences the track without stopping it. |
| **Volume** | The track's volume. |

The track's page shows its name, how far it has played and how long it is. You can't jump to a point in the track.

**Undo** takes back **Repeat**, **Mute** and **Volume** changes made on the **Track** tab; one drag of the volume
slider is one step (see [Undo and redo](#workspace-undo)). Playing, pausing and stopping aren't undo steps, and neither
are changes made on the soundboard.

<!-- VERIFY (user): track Repeat/Mute/Volume undo read from code (AudioTrackEdit::pushTrackValue, UndoObjectValue merging);
     not yet tried in the app. -->

While tracks are playing, a small panel in the main window lists them, so you can stop the music without hunting for
the track in the tree.
<!-- VERIFY (user): the playing-tracks panel (PopupsPreviewFrame in mainwindow.ui) - where it appears and its controls. -->

### What each kind of track can do {#audio-capabilities}

| | Sound file | YouTube | Syrinscape | Syrinscape Online |
|---|---|---|---|---|
| Play / Stop | Yes | Yes | Play only (starts the sound in the Syrinscape app) | Yes |
| Pause | Yes | No | No | No |
| Repeat | Yes | Yes | No | No |
| Volume, Mute | Yes | Yes | No (use Syrinscape) | No (use Syrinscape) |
| Shows progress | Yes | Yes | No | No |
| Works offline | Yes | No | Yes (with the app) | No |
| Windows / macOS | Both | Both | Windows only | Both |
| Copied by Export | Yes | Link only | Link only | Link only |

<!-- VERIFY (user): YouTube pause (no AudioTrackYoutube::pause override found) and repeat (flag stored; replay on end?);
     YouTube progress display. -->

## The soundboard {#audio-soundboard}

The soundboard puts your sounds in groups on one screen: *Tavern*, *Combat*, *Weather*, *Dragon*. Open it with
**Soundboard** on the **DMHelper** tab, or <kbd>Ctrl</kbd>+<kbd>G</kbd>.

- **New Group** adds a group. Type its name in the group's header.
- **Sound File**, **Youtube** and **Syrinscape** add a new track to the campaign, ready to drag into a group.
- Drag tracks from the campaign tree into a group. A track can be in several groups.
- Each track in a group has its own play/stop, mute and volume, and shows how far it has played.
- Each group has a volume and a mute button for all its tracks, and can be collapsed to save space.
- Remove a group with its remove button. The tracks stay in your campaign.

<!-- VERIFY (user): soundboard group and track controls (soundboardgroupframe.cpp, soundboardtrackframe.cpp); whether group
     volume scales track volume. -->

The soundboard's layout is saved with the campaign. Include it in an export by ticking **Soundboard** (see
[Export](#campaign-export-steps)).

::: tip
Set up a soundboard group per scene before the session. During play, one click on the soundboard is far quicker than
finding a track in the campaign tree.
:::

## What's saved {#audio-persistence}

Tracks (their names, kinds, files or links, volume, repeat and mute) and the soundboard's groups are saved with the
campaign. Sound files themselves stay where they are on your computer; the campaign remembers where.

## Related {#audio-related}

- [Share content between campaigns](#campaign-export): exporting sound files.
- [Audio adapter limitations](#app-audio-adapters) in the appendices.
