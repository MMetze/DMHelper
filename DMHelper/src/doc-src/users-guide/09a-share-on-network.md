# Share on network {#ch-share}

<!--
Writer brief (2026-12-05). Source: dev/specs/mediamtx-network-share.md and plan Cycle Log (device tests by the user:
PC browser and iPhone work, 0.5-1 s delay, 3 viewers, 1080p60 looks good). Code: networksharecontroller.cpp,
mediamtxprocess.cpp, mediamtxconfig.cpp, streamnetworkaddress.cpp, optionscontainer.cpp (share* settings),
publishbuttonribbon.cpp (Share button), networkshareframe.cpp (share panel), shareqrdialog.cpp, optionsdialog.cpp
(Network Sharing tab), mainwindow.cpp (handleShareNetworkClicked: network choice, start/stop).
Updated 2026-12-08 for the share UI (ribbon button, panel, QR code, Options tab); the temporary shortcut is gone.
Linux: K24 fixed and the Linux CI build (AppImage with MediaMTX) succeeded 2026-12-05, so the chapter lists Linux.
Not yet run on a Linux or Mac machine (todos: "Share on network - manual validation"); VERIFY markers below.
Updated 2026-12-23 for viewer pings (dev/specs/viewer-interaction.md): DMHelper now serves the page on the web port
(tableserver.cpp, whepproxy.cpp, tableviewer/), MediaMTX only on localhost plus the video port; remoteinputrouter.cpp,
pinggraphicsitem.cpp, publishglbattlerenderer.cpp (paintPingsGL); option shareAllowViewerPings ("Allow viewer pings"
in the share panel). Not yet tested on devices by the user: VERIFY markers below.
Updated 2026-12-24 for players joining as their PC (dev/specs/viewer-identity.md): tableplayerlist.cpp,
tableserver.cpp (join/leave/forget), tablecampaignlink.cpp (PCs of all parties, the character's "player" value),
tableviewer/ (Join form, auto-rejoin), networkshareframe.cpp (players listed, Forget), ping name labels
(pinggraphicsitem.cpp, publishglbattlerenderer.cpp). Not yet tested on devices by the user: VERIFY markers below.
-->

**Share on network** lets everyone at the table watch the Player's Window on their own phone, tablet or laptop. You
start sharing in DMHelper, and players open one address in their web browser. There's nothing for them to install
and no account to create.

- Players see **exactly what the Player's Window shows**: maps, video maps, fog, tokens, effects, the initiative order
  and overlays. Your DM view is never shared.
- Viewers watch, and on a map or battle they can **tap to point at a spot** that everyone sees, you included (see
  [Pinging a spot](#share-ping)). They can't change anything.
- A viewer can **join as their character**, so you see who's who and their pings show their name (see
  [Players joining](#share-join)).
- The picture arrives about **half a second to a second** after the TV shows it.
- It works on the **same network** as your computer (your Wi-Fi or wired network). Players elsewhere on the internet
  can't connect yet; for online play, see [Online play](#share-online).
- Available on **Windows**, **macOS** and **Linux**.

## Start and stop sharing {#share-start}

1. Open the Player's Window and publish something, as usual (see [Player screen and privacy](#ch-player-screen)).
2. Click **Share** on the publish buttons at the right of the ribbon, next to **Player's Window**. The share panel opens
   below the button. (The publish buttons are only shown in **PLAY** mode; sharing keeps running when you switch to
   **PREP**.)
3. After a few seconds the label under the button changes from **Starting** to **Live**, and the panel shows the
   address, for example `http://192.168.1.20:8889/table`. Give that address to your players: click **Copy** to paste
   it into a chat, or **QR Code...** to show a code players can scan with their phone camera.

The label under the button always shows where sharing is: **Share** (not sharing), **Starting**, **Live** or
**Error**, and the button's picture lights up while you're live.

Click **Share** again to stop sharing. Sharing also stops when you close DMHelper. Nothing is shared, and nothing
listens on the network, until you start it.

To see the share panel again while you're sharing, click the small arrow on the **Share** button and choose **Show
Share Panel...** (or click the label under the button). The panel closes when you click anywhere else. While you're
live, the same arrow menu also has **Copy Address** and **Show QR Code...**, so you don't need to open the panel.

If your computer is connected to more than one network (for example Wi-Fi and a network cable to a different
network), DMHelper asks which one the players use the first time you share, and remembers your choice. You can change
it later in **Options**, on the **Network Sharing** tab.

The address stays the same from session to session, as long as your computer keeps the same address on your network,
so players can save it as a bookmark.

### Viewers {#share-viewers}

While you're live, the share panel lists everyone watching, by their device's network address and the kind of device
(for example `192.168.1.30 (iPhone)`), with the time they started watching. Players who joined as their character are
listed by name and character first, for example `Sam (Aria) - 192.168.1.30 (iPhone)`. The coloured dot is the colour
of that viewer's pings. **(video connecting)** after a name means the page is open but the picture hasn't started yet.

To stop someone watching, select them and click **Remove**. Their page tells them the DM removed them. Anyone who still has
the address can open it again, so stop sharing if someone shouldn't watch. To undo a player's choice of character
instead, use **Forget** (see [Players joining](#share-join)).

A player who closes the page leaves the list within a few seconds. A player who reloads the page within a minute keeps
their colour.

<!-- VERIFY (user): the panel's viewer list, colours and Remove with two or more devices; the QR code opens the address
     on a phone camera (iPhone and Android). -->

### The first time: allow the firewall {#share-firewall}

The first time you share, your computer asks whether to allow network connections, for two programs: **DMHelper**,
which serves the page players open and receives their taps, and **MediaMTX**, the small streaming server that ships
with DMHelper and sends the video. The share panel shows a reminder about this until you click **OK** under it.

- **Windows:** Windows Defender Firewall asks about `DMHelper.exe` and about `mediamtx.exe`. Allow both on **private
  networks** (home networks).
- **macOS:** macOS asks whether `DMHelper` and `mediamtx` may accept incoming network connections. Click **Allow**
  both times.
- **Linux:** there's usually no question. If your computer has a firewall turned on (for example `ufw` on Ubuntu),
  allow the ports below.

If you clicked the wrong answer, allow these ports in your firewall settings:

| Port | Protocol | Program | Used for |
|---|---|---|---|
| 8889 | TCP | DMHelper | The web page, taps and the start of each video connection |
| 8189 | UDP and TCP | MediaMTX | The video itself |

<!-- VERIFY (user): exact wording of the Windows and macOS prompts (two prompts now: DMHelper and mediamtx); that
     Linux (Ubuntu with ufw on/off) needs no more than the ports. -->

## Watching: what players do {#share-watch}

1. Join the **same Wi-Fi or network** as your computer.
2. Open the address in a web browser. Safari on iPhone and iPad, Chrome on Android, and Edge, Chrome, Firefox or
   Safari on a computer all work.
3. The picture starts on its own. If a browser shows a play button, tap it.

Turning a phone sideways makes the picture bigger. To look closer, **pinch** to zoom in and drag with one finger to
move around; pinch back out to see the whole picture again. On a computer, use the mouse wheel and drag. Zooming only
changes that player's screen, not the TV or anyone else's. Any number of players can watch at once; see
[Network and quality](#share-quality) for what that asks of your Wi-Fi.

<!-- VERIFY (user): whether any browser needs a tap to start (video only, so muted autoplay should be allowed). -->

### Pinging a spot {#share-ping}

When a map or battle is on the Player's Window, a viewer can **tap the picture** (or click it on a computer) to point
at a spot: "the door on the left", "this goblin". Rings in that viewer's colour pulse there for about three seconds, on
every viewer's screen, on the TV and on your DM view, so the whole table sees where they mean. Each viewer gets their
own colour, shown as a dot in the status label at the top of their page and next to their name in the share panel.
While pinging is possible, that label says **Live: tap the map to ping**.

- Pings stay on the map spot, not on the screen: they're in the right place on your DM view however you've zoomed
  it, and on a rotated Player's Window.
- Pings are never saved, and they don't move or change anything.
- The ping is sent when the finger lifts. A touch that turns into a drag or a pinch (to zoom) doesn't ping, and
  neither does a long press. Pings work the same while zoomed in.
- Taps on the black bars around the picture are ignored. A viewer can ping about twice a second and has at most three
  pings showing; a new one replaces their oldest.
- Pinging only works for maps and battles. While something else is published (an image, text or a video), a tap
  shows **Pinging is not available right now** on the viewer's page.

To turn pings off, clear **Allow viewer pings** in the share panel, under the viewer list. Viewers' taps then show the
same message. DMHelper remembers the setting. Pings are on until you turn them off.

<!-- VERIFY (user): a ping from a phone shows at the right spot on the TV, the DM view and the other viewers' pages,
     with pillarboxed and letterboxed windows and a rotated Player's Window; Allow viewer pings off and on; pinch zoom,
     one-finger pan and a ping while zoomed on Android. Verified by the user 2026-12-23 on iPhone: pings arrive, pinch
     zoom, pan and taps work. -->

### Players joining {#share-join}

While a campaign is open, each viewer's page has a **Join** button at the top. A player taps it, types their name and
picks their character, and is in straight away: nobody has to accept them.

- The list holds **every PC in the campaign**, from all parties, grouped by party. NPCs (characters outside a party)
  aren't listed. See [Parties](#characters-parties).
- **One player per character.** A character someone is already playing is greyed out, with "(Name is playing)".
- The list **suggests a character**: the one this device played last, or else the one whose stored player has the
  name typed (capitals don't matter).
- Once joined, the label at the top of their page shows their name and character, for example **Sam (Aria): tap the
  map to ping**. Their pings show their name above the rings, on every screen, and their colour is their
  character's, so it stays the same from session to session.
- **Change** lets them switch name or character; **Leave** goes back to just watching.
- Next time, the page **joins by itself** with the same name and character, if nobody else is playing it. That also
  works after DMHelper restarts, or when you open the campaign after they opened the page. After **Leave**, the page
  waits for them to tap **Join** again.

DMHelper stores the player's name with the character, in the character's **Player** field (on character sheets that
show it). That's what the suggestion uses, and the campaign counts as changed, so save it as usual. Changing the field
on the sheet changes which name matches the character.

In the share panel, players are listed as "Name (Character)". Select one and:

- **Forget** clears that character's player and makes the viewer an ordinary watcher again. Their page says "The DM
  removed you as Sam (Aria)" and stops joining by itself; they can still tap **Join**.
- **Remove** disconnects the viewer, as for any viewer. Their page can open the address again and rejoin.

If you close the campaign, every player becomes an ordinary watcher and **Join** disappears until you open a
campaign again. Pages keep their choice and rejoin when that campaign is open again.

<!-- VERIFY (user): join from a phone; a second phone can't take the same character; close and reopen the page
     (rejoins); restart DMHelper and reopen (rejoins, character suggested); Forget; Leave; pings with names on the TV
     and the DM view; the Join form on iPhone (keyboard, picker) and Android. -->

### What viewers see when you change things {#share-behaviour}

- **Publishing something else**: viewers see it straight away, just like the TV.
- **Unpublishing**: the Player's Window keeps a still picture (see [Stop publishing](#publish-stop)), and so do viewers.
- **Hiding or minimising the Player's Window**: viewers keep the last picture until it's shown again. The share panel
  reminds you while the window is hidden.
- **Resizing the Player's Window**: if its shape changes, viewers' pictures pause for two or three seconds and then
  reconnect by themselves at the new shape. Nobody needs to reload the page. (A viewer whose page doesn't reconnect
  within a few seconds is dropped from the list and can reload the page.)

## Network and quality {#share-quality}

DMHelper sends one copy of the picture to each viewer. At the standard quality that's about **10 Mbit/s per viewer**,
so eight players need about 80 Mbit/s from your network. That's comfortable for a modern router, with two things to
check:

- **Use 5 GHz Wi-Fi** for the players' devices. Many routers use one network name for both bands, and a device on the
  slower 2.4 GHz band can make everyone's picture stutter.
- **Connect your computer with a network cable** if you can. It halves the Wi-Fi traffic.

The standard quality is 1080p at 60 frames per second. If the picture stutters on a busy network or a slower
computer, use a lower setting:

These settings are in **Options**, on the **Network Sharing** tab. Changes apply the next time you start sharing.

| Setting | Standard | Other options | Effect |
|---|---|---|---|
| **Quality** | 1080p | 720p | 720p uses about 40 % less network and roughly half the encoding work; the picture is a little softer. |
| **Frame rate** | 60 frames per second | 30 frames per second | 30 halves the encoding work; fast movement looks less smooth. |
| **Bitrate** | Automatic (10000 kbps at 1080p, 6000 kbps at 720p) | Any value in kbps | Lower saves network; too low makes moving pictures blocky. |
| **Network connection** | Automatic | Any connection of your computer | The network the players use. Automatic picks your Wi-Fi or wired connection before VPNs and virtual adapters. |
| **Web port (TCP)** | 8889 | Any free port | Change it if another program already uses 8889. |
| **Video port (UDP and TCP)** | 8189 | Any free port | Change it if another program already uses 8189. |

If you change a port, allow the new port in your firewall too (see [The first time](#share-firewall)).

The tab also has **Show a millisecond clock on the Player's Window while sharing**, which helps measure the delay
between the TV and the players' screens. Leave it off for games.

## Privacy {#share-privacy}

- Anyone on the same network who knows the address can watch while you share. On a shared network, such as a game
  store or club, keep that in mind and stop sharing when you don't need it.
- Viewers only ever see the Player's Window. Your DM view, notes and hidden content are never sent.
- The only things viewers can send back are pings (you can turn them off with **Allow viewer pings**) and their choice
  of name and character. They can't change anything else in DMHelper.
- Joining trusts the people on your network: there are no passwords, so anyone who opens the page can join as any
  character nobody is playing. If someone picks the wrong one, **Forget** or **Remove** them in the share panel.

## Online play {#share-online}

Players outside your network can't connect to the shared address. For online sessions, keep sharing the Player's
Window in your video call or streaming software, as described in [Put the window on the right screen](#player-window-screen).

## Troubleshooting {#share-troubleshooting}

When something goes wrong, the label under **Share** shows **Error** and the share panel opens with the reason.
Click **Restart** in the panel (or **Share** on the ribbon) to try again.

| What you see | What to do |
|---|---|
| "Port 8889 (HTTP, TCP) is already in use by another program" (or another port) | Another program uses that port. Close it, or change the port (see [Network and quality](#share-quality)). |
| "No network connection was found" | Connect your computer to the network the players use, then start sharing again. |
| Players' browsers can't open the address | Check that they're on the same network (not a guest network, which often blocks devices from seeing each other), that the firewall allows DMHelper and MediaMTX ([The first time](#share-firewall)), and that a VPN on your computer isn't active. |
| The page opens but the picture never starts | The firewall probably allows DMHelper but not MediaMTX: allow MediaMTX, or the video port ([The first time](#share-firewall)). |
| Taps don't show a ping | Publish a map or battle (pings only work there), and check **Allow viewer pings** in the share panel. |
| Viewers have no **Join** button | Open a campaign: joining needs one. |
| A character is greyed out in the Join list | Someone else is playing it. If that's a mistake, select them in the share panel and click **Forget**. |
| A character is missing from the Join list | Only characters in a party are listed. Move it into a party (see [Parties](#characters-parties)). |
| The address uses an unexpected network (for example a VPN or virtual adapter) | Choose the right one under **Network connection** in **Options**, on the **Network Sharing** tab, then start sharing again. |
| "...needs OpenGL 3.2 or later" or "...software rendering" | Your graphics driver doesn't support sharing. Update the graphics driver. |
| "MediaMTX stopped unexpectedly" | Click **Restart**. If it keeps happening, send your log to the Discord (see [Log files](#prefs-logs)). |
| The picture freezes for everyone | Ask players to reload the page. If DMHelper was closed or crashed, start sharing again. |
| The picture stutters | See [Network and quality](#share-quality): 5 GHz Wi-Fi, a cable for your computer, or a lower setting. |
