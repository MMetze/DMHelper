# Share on network {#ch-share}

<!--
Writer brief (2026-12-05). Source: dev/specs/mediamtx-network-share.md and plan Cycle Log (device tests by the user:
PC browser and iPhone work, 0.5-1 s delay, 3 viewers, 1080p60 looks good). Code: networksharecontroller.cpp,
mediamtxprocess.cpp, mediamtxconfig.cpp, streamnetworkaddress.cpp, optionscontainer.cpp (share* settings),
mainwindow.cpp (temporary Ctrl+Shift+F9 trigger and message boxes).
Interim state: the Share button, share panel, QR code and Options page wait for Qt Designer work (todos). Until then
the chapter documents the shortcut and the stored settings; update the VERIFY markers when the UI lands.
Linux: K24 fixed and the Linux CI build (AppImage with MediaMTX) succeeded 2026-12-05, so the chapter lists Linux.
Not yet run on a Linux or Mac machine (todos: "Share on network - manual validation"); VERIFY markers below.
-->

**Share on network** lets everyone at the table watch the Player's Window on their own phone, tablet or laptop. You
start sharing in DMHelper, and players open one address in their web browser. There's nothing for them to install
and no account to create.

- Players see **exactly what the Player's Window shows**: maps, video maps, fog, tokens, effects, the initiative order
  and overlays. Your DM view is never shared.
- It's **one-way**. Viewers can only watch; they can't change anything or send anything back.
- The picture arrives about **half a second to a second** after the TV shows it.
- It works on the **same network** as your computer (your Wi-Fi or wired network). Players elsewhere on the internet
  can't connect yet; for online play, see [Online play](#share-online).
- Available on **Windows**, **macOS** and **Linux**.

## Start and stop sharing {#share-start}

1. Open the Player's Window and publish something, as usual (see [Player screen and privacy](#ch-player-screen)).
2. In DMHelper's main window, press <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>F9</kbd>.
3. After a few seconds a **Share on network** message shows the address, for example
   `http://192.168.1.20:8889/table`. Give that address to your players.

Press <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>F9</kbd> again to stop sharing. Sharing also stops when you close
DMHelper. Nothing is shared, and nothing listens on the network, until you start it.

<!-- VERIFY (user): replace the shortcut with the Share button on the publish strip, its state (Off, Starting, Live,
     Error), Copy and QR code once the share UI exists (todos: "Share on network - Qt Designer work"). -->

The address stays the same from session to session, as long as your computer keeps the same address on your network,
so players can save it as a bookmark.

### The first time: allow the firewall {#share-firewall}

The first time you share, your computer asks whether to allow network connections. The question is about
**MediaMTX**, the small streaming server that ships with DMHelper, not about DMHelper itself.

- **Windows:** Windows Defender Firewall asks about `mediamtx.exe`. Allow it on **private networks** (home networks).
- **macOS:** macOS asks whether `mediamtx` may accept incoming network connections. Click **Allow**.
- **Linux:** there's usually no question. If your computer has a firewall turned on (for example `ufw` on Ubuntu),
  allow the ports below.

If you clicked the wrong answer, allow these ports in your firewall settings:

| Port | Protocol | Used for |
|---|---|---|
| 8889 | TCP | The web page and the start of each connection |
| 8189 | UDP and TCP | The video itself |

<!-- VERIFY (user): exact wording of the Windows and macOS prompts; that Linux (Ubuntu with ufw on/off) needs no
     more than the ports. -->

## Watching: what players do {#share-watch}

1. Join the **same Wi-Fi or network** as your computer.
2. Open the address in a web browser. Safari on iPhone and iPad, Chrome on Android, and Edge, Chrome, Firefox or
   Safari on a computer all work.
3. The picture starts on its own. If a browser shows a play button, tap it.

Turning a phone sideways makes the picture bigger. Any number of players can watch at once; see
[Network and quality](#share-quality) for what that asks of your Wi-Fi.

<!-- VERIFY (user): whether any browser needs a tap to start (video only, so muted autoplay should be allowed). -->

### What viewers see when you change things {#share-behaviour}

- **Publishing something else**: viewers see it straight away, just like the TV.
- **Unpublishing**: the Player's Window keeps a still picture (see [Stop publishing](#publish-stop)), and so do viewers.
- **Hiding or minimising the Player's Window**: viewers keep the last picture until it's shown again.
- **Resizing the Player's Window**: if its shape changes, viewers' pictures pause for two or three seconds and then
  reconnect by themselves at the new shape. Nobody needs to reload the page.

## Network and quality {#share-quality}

DMHelper sends one copy of the picture to each viewer. At the standard quality that's about **10 Mbit/s per viewer**,
so eight players need about 80 Mbit/s from your network. That's comfortable for a modern router, with two things to
check:

- **Use 5 GHz Wi-Fi** for the players' devices. Many routers use one network name for both bands, and a device on the
  slower 2.4 GHz band can make everyone's picture stutter.
- **Connect your computer with a network cable** if you can. It halves the Wi-Fi traffic.

The standard quality is 1080p at 60 frames per second. If the picture stutters on a busy network or a slower
computer, use a lower setting:

| Setting | Standard | Lower options | Effect |
|---|---|---|---|
| Quality | 1080p | 720p | 720p uses about 40 % less network and roughly half the encoding work; the picture is a little softer. |
| Frame rate | 60 | 30 | 30 halves the encoding work; fast movement looks less smooth. |
| Bitrate | Automatic (10 Mbit/s at 1080p, 6 Mbit/s at 720p) | Any value in kbit/s | Lower saves network; too low makes moving pictures blocky. |
| Web port | 8889 | Any free port | Change it if another program already uses 8889. |
| Video port | 8189 | Any free port | Change it if another program already uses 8189. |

The **Options** window doesn't have these settings yet. If you need to change one, close DMHelper first, then edit
its stored settings:

- **Windows:** in the Registry Editor, under `HKEY_CURRENT_USER\Software\Glacial Software\DMHelper`, set
  `shareQualityPreset` (`0` = 720p, `1` = 1080p), `shareFramesPerSecond` (`30` or `60`), `shareBitrateKbps` (`0` =
  automatic), `shareHttpPort` or `shareIcePort`.
- **macOS:** the same names in DMHelper's preferences file.
- **Linux:** the same names in `~/.config/Glacial Software/DMHelper.conf`, a text file you can edit.

<!-- VERIFY (user): replace this with Options > Network sharing once it exists; confirm the macOS preferences file
     (expected ~/Library/Preferences/com.glacial-software.DMHelper.plist) and the Linux file (Qt QSettings default
     for organisation "Glacial Software", application "DMHelper"). -->

## Privacy {#share-privacy}

- Anyone on the same network who knows the address can watch while you share. On a shared network, such as a game
  store or club, keep that in mind and stop sharing when you don't need it.
- Viewers only ever see the Player's Window. Your DM view, notes and hidden content are never sent.
- Viewers can't send anything back to DMHelper.

## Online play {#share-online}

Players outside your network can't connect to the shared address. For online sessions, keep sharing the Player's
Window in your video call or streaming software, as described in [Put the window on the right screen](#player-window-screen).

## Troubleshooting {#share-troubleshooting}

| What you see | What to do |
|---|---|
| "Port 8889 (HTTP, TCP) is already in use by another program" (or another port) | Another program uses that port. Close it, or change the port (see [Network and quality](#share-quality)). |
| "No network connection was found" | Connect your computer to the network the players use, then start sharing again. |
| Players' browsers can't open the address | Check that they're on the same network (not a guest network, which often blocks devices from seeing each other), that the firewall allows MediaMTX ([The first time](#share-firewall)), and that a VPN on your computer isn't active. |
| The address uses an unexpected network (for example a VPN or virtual adapter) | DMHelper picks your real Wi-Fi or wired connection first. Disconnect the VPN and start sharing again. |
| "Sharing needs OpenGL 3.2 or later" or "...software rendering" | Your graphics driver doesn't support sharing. Update the graphics driver. |
| "MediaMTX stopped unexpectedly" | Start sharing again. If it keeps happening, send your log to the Discord (see [Log files](#prefs-logs)). |
| The picture freezes for everyone | Ask players to reload the page. If DMHelper was closed or crashed, start sharing again. |
| The picture stutters | See [Network and quality](#share-quality): 5 GHz Wi-Fi, a cable for your computer, or a lower setting. |
