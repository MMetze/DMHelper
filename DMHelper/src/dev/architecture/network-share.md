# Share on network: video through MediaMTX, viewer interaction through DMHelper

**Status:** decided 2026-12-23 (user). Video path implemented (see
[mediamtx-network-share.md](../specs/mediamtx-network-share.md)). Viewer interaction stage 1 (pings) implemented
2026-12-23, awaiting the user's device test (see [viewer-interaction.md](../specs/viewer-interaction.md) and
[the plan](../plans/viewer-interaction.md)). Code: [tableserver.cpp](../../tableserver.cpp),
[tableprotocol.cpp](../../tableprotocol.cpp), [whepproxy.cpp](../../whepproxy.cpp), [tableviewer/](../../tableviewer/),
[remoteinputrouter.cpp](../../remoteinputrouter.cpp), [pinggraphicsitem.cpp](../../pinggraphicsitem.cpp),
[networksharecontroller.cpp](../../networksharecontroller.cpp). Stage 2 (players join as their PC) implemented
2026-12-24, awaiting the user's device test (see [viewer-identity.md](../specs/viewer-identity.md) and
[its plan](../plans/viewer-identity.md)). Code: [tableplayerlist.cpp](../../tableplayerlist.cpp),
[tablecampaignlink.cpp](../../tablecampaignlink.cpp), plus additions to the files above and
[networkshareframe.cpp](../../networkshareframe.cpp).

## Decision

- **Two channels, two owners.**
  - Video: the libvlc encoder sends to a bundled MediaMTX, which delivers WebRTC to browsers.
  - Everything else viewers see or send: DMHelper's own **table server**. That covers the viewer page, one WebSocket
    per viewer, and forwarding the WHEP set-up requests to MediaMTX.
- **Viewers use one address.** The table server owns the share HTTP port (default 8889) and `/table`. MediaMTX's HTTP
  listener is localhost-only. Its ICE port (default 8189) stays on the LAN for the media.
- **DMHelper is authoritative.** Viewers send requests (ping, later draw or move a token); DMHelper validates and applies
  them. The browser never holds or changes the real map.
- **The picture is the player window.** Anything a viewer causes is drawn on the player window, so the TV, the stream
  and the DM see the same thing. The browser does not render the map itself: that would need a second renderer for
  fog, video maps and effects.
- **Viewer input reuses the touch-table path.** A viewer's 0–1 frame point is mapped back through the stream
  letterbox into the player window's publish coordinates. From there it goes through
  `BattleFrame::convertPublishToScene` and, for token moves later, `publishWindowMouseDown/Move/Release`.
- **Transport-independent protocol.** Versioned JSON messages, parsed in a class with no network code. A future
  internet relay can carry them unchanged.
- **Trust on the LAN for identity** (stage 2, user, 2026-12-24). A viewer joins as a PC by giving a name. There's no
  acceptance step, password or device token, because the page is plain HTTP on the local network. The DM can remove
  or forget a player. The player's name is stored with the character, in its template `player` value (every shipped
  character template has it). Only PCs, meaning characters inside a party, can be joined, with one player per PC. A
  future internet relay would need real authentication on top of this.

## Rejected alternatives (2026-12-23)

| Option | Why not |
|---|---|
| Remove MediaMTX; H.264 over WebSocket played through Media Source Extensions | More delay than WebRTC; iPhone needs iOS 17.1+; DMHelper would have to write fragmented MP4 |
| Remove MediaMTX; WebCodecs | WebCodecs works only on HTTPS pages, and the share page is plain `http://` on the LAN |
| Remove MediaMTX; MJPEG | 5–10× the bandwidth; breaks the "libvlc is the only encoder" rule |
| In-process WebRTC (libdatachannel) with a data channel for input | A large new native dependency on five builds, for something a WebSocket does |
| MediaMTX's built-in page and its WebRTC data channel | MediaMTX doesn't pass application data on to the publishing app, and its page can't be extended |

## User-facing summary

Players open the same share address as before. They can watch, and tap the map to ping a spot that everyone (the DM
included) sees for a few seconds. They can join as their character, so the DM sees who's who and their pings carry
their name. The DM can turn pings off, remove a viewer or forget a player. The computer asks for network access
twice the first time: once for DMHelper (port 8889) and once for MediaMTX (port 8189).
