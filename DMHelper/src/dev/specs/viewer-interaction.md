# Spec: Viewer interaction (table server, viewer page, pings)

**Plan:** [dev/plans/viewer-interaction.md](../plans/viewer-interaction.md)
**Architecture decision:** [dev/architecture/network-share.md](../architecture/network-share.md)
**Builds on:** [mediamtx-network-share.md](mediamtx-network-share.md) (Share on network, in use since 2026-12-08).
**Created:** 2026-12-23. **Direction agreed by the user:** 2026-12-23 (keep MediaMTX for video; add a DMHelper-hosted
control channel; pings first, then drawing, identity and token moves).

## Goal

Viewers who watch the shared player window in a browser can tap or click on the picture. The first version shows a
short **ping** at that spot, and everyone sees it: the player window (and so the stream and the TV) and the DM's view.

Later stages use the same channel so that players can draw temporary marks, sign in as their character and move their
own tokens. This spec covers all stages at the architecture level but fully specifies only stage 1 (pings).

**Definition of done (stage 1):**
- A viewer opens the share address, taps the map, and within half a second a ping appears at that map position on the
  player window, in every viewer's stream and on the DM's battle view.
- This works on iPhone Safari, Android Chrome and a desktop browser over plain `http://`.
- Pings follow the map when the DM pans, zooms or rotates the player view.
- The DM can turn viewer pings off and remove a viewer.
- Video quality and delay are unchanged from Share on network.

## Decisions

### Fixed (agreed 2026-12-23)

| # | Decision |
|---|---|
| V1 | **MediaMTX stays** and keeps delivering video over WebRTC. The capture, libvlc encoder and MediaMTX path are not changed, except that MediaMTX's HTTP listener moves to localhost (V3). |
| V2 | **DMHelper hosts a "table server"**: one HTTP port on the LAN that serves the viewer page, carries one WebSocket per viewer and forwards WHEP (the WebRTC set-up requests) to MediaMTX. |
| V3 | **One address for viewers.** The table server takes over the existing share HTTP port (setting `shareHttpPort`, default 8889) and the path `/table`, so the address and QR codes stay as they are. MediaMTX's WebRTC HTTP listener binds to `127.0.0.1:<free port>`. Its ICE port (`shareIcePort`, default 8189) still listens on the LAN, because the video itself flows there. |
| V4 | **DMHelper decides everything.** Viewers send requests (ping here, move this token). DMHelper validates, applies or rejects them. The page never changes the real map. |
| V5 | **The picture stays the player window.** Viewer input is drawn on the player window itself, so the TV, the stream and the DM all see the same thing. Nothing is drawn only into the stream. |
| V6 | **Viewer coordinates are 0–1 over the video frame** (the stream picture, letterbox bars included). DMHelper maps them back through the stream letterbox to player-window coordinates. From there it uses the existing touch-table path: `PublishGLFrame` scissor rect → `BattleFrame::convertPublishToScene` (handles rotation). |
| V7 | **The protocol doesn't depend on the transport.** Messages are versioned JSON. Parsing and validation live in a class with no network code, so a later internet relay can carry the same messages (as `IStreamPublisher` allows for video). |
| V8 | **No new media library.** The browser plays WebRTC natively. The page uses a small WHEP client written for DMHelper (no external JavaScript library). |

### Confirmed at plan approval (2026-12-23)

The user chose the recommended option (in bold) for C1–C3. Qt WebSockets is installed locally for Qt 6.10.3.

| # | Question | Options |
|---|---|---|
| C1 | WebSocket implementation | **Qt WebSockets module** (`find_package(Qt6 ... WebSockets)`): well tested, and `QWebSocketServer::handleConnection(QTcpSocket*)` lets HTTP and WebSocket share one port. It costs adding `qtwebsockets` to the three CI workflows and installing it locally with the Qt Maintenance Tool. The alternative is a minimal RFC 6455 server on `QTcpServer` (about 250 lines, no new module, all the risk ours). |
| C2 | Viewer pings on or off by default | **On** (pings are harmless and rate-limited; the DM can turn them off in the share panel) / Off |
| C3 | Viewer page assets | **Compiled in through a new `tableviewer.qrc`** (no data-file classification, can't drift from the app version) / shipped files on disk |

## Architecture

```
Viewer browser                                    DMHelper (DM's PC)
  page  ◄── GET /table, /table/viewer.js ──────── TableServer (shareHttpPort on the LAN)
  WS    ◄══ /table/ws (JSON messages) ═══════════►   ├─ TableViewerRegistry (viewers, colours, rate limits)
  WHEP  ─── POST/PATCH/DELETE /table/whep ───────►   ├─ WhepProxy ──► MediaMTX 127.0.0.1:<port>/table/whep
  video ◄── WebRTC media (ICE, shareIcePort) ──────── MediaMTX (unchanged pipeline, libvlc → UDP TS → WebRTC)
                                                     └─ RemoteInputRouter ──► PublishWindow::publishPing
                                                                               └─► BattleFrame (DM ping + renderer ping)
```

### Components (stage 1)

| Class / file | Job | Thread |
|---|---|---|
| `TableProtocol` (`tableprotocol.h/.cpp`) | Message structs; parse and validate incoming JSON; build outgoing JSON; protocol version. No Qt Network types. | any (pure) |
| `TableViewerRegistry` (in `tableserver.*`) | Viewer id, colour from a fixed palette, remote address, connect time, linked WHEP session, ping rate limiter | GUI |
| `TableServer` (`tableserver.h/.cpp`) | `QTcpServer` on the share port: minimal HTTP routing (page assets from qrc, `/table/whep*` to `WhepProxy`, `/table/ws` upgrade handed to `QWebSocketServer::handleConnection`); WebSocket session per viewer; broadcasts capabilities; Remove | GUI (Qt event loop, no blocking calls) |
| `WhepProxy` (`whepproxy.h/.cpp`) | Forwards WHEP POST/PATCH/DELETE to MediaMTX with `QNetworkAccessManager`; rewrites `Location`; records the viewer ↔ WHEP session link; can end a session (DELETE) | GUI (async) |
| Viewer page (`tableviewer/index.html`, `viewer.js`, `viewer.css`, `tableviewer.qrc`) | WHEP playback with retry; pointer input → 0–1 frame coordinates; WebSocket client; local tap ripple; "removed" and "pings off" states | browser |
| `RemoteInputRouter` (`remoteinputrouter.h/.cpp`) | Stream 0–1 → player-window position → scissor 0–1 (publish position); checks "pings allowed" and the capability; emits `publishPing(position, colour)` | GUI |
| Ping drawing | `BattleFrame::publishWindowPing` → scene position → (a) DM view: `PingGraphicsItem` (`pinggraphicsitem.h/.cpp`, a short animated `QGraphicsObject`, not selectable, never saved); (b) player window: `PublishGLRenderer::addPing(scenePos, colour)`, drawn by `PublishGLBattleRenderer::paintGL` with the existing RGBA shader and `alpha` uniform | GUI; GL only in `*GL` functions |

### Request flow: a ping

1. The viewer taps. `viewer.js` takes the `pointerdown` position relative to the video's content box. The video uses
   `object-fit: contain`, so the rendered picture rectangle is worked out from `videoWidth`/`videoHeight`. The page
   sends `{"v":1,"type":"ping","x":0.42,"y":0.61}` and draws a local ripple straight away.
2. `TableServer` parses with `TableProtocol` and drops invalid messages (unknown type, out of 0–1, NaN) with a
   rate-limited log line. It checks the viewer's rate limit (see the constants below) and passes the request to
   `RemoteInputRouter`.
3. `RemoteInputRouter` refuses if pings are off or the published entry is not a map/battle. Otherwise it maps the
   point:
   - stream 0–1 → device pixels in the player window, using the letterbox rectangle that `StreamCaptureGL` used (new
     `PlayerWindowFrameSource::streamToWindow`)
   - → logical pixels (÷ device pixel ratio)
   - → publish position 0–1 inside the renderer's scissor rect (`PublishGLFrame::convertWindowPosition`, factored out
     of `convertMousePosition`)

   Points in the letterbox bars are dropped.
4. `PublishWindow::publishPing(position, colour)` → (connected in `FrameHost` like `publishMouseDown`) →
   `BattleFrame::publishWindowPing`. That converts to scene coordinates with `convertPublishToScene` (rotation
   included), adds a `PingGraphicsItem` to the DM scene and calls `PublishGLRenderer::addPing` on the active renderer.
5. The renderer keeps the ping (scene position, colour, start time). While any ping is alive it emits `updateWidget`
   at a steady interval, so the player window repaints, the stream picks the ping up and it fades out.

### Protocol (version 1)

All messages are JSON text frames with `"v":1` and `"type"`. Unknown fields are ignored. An unknown `type` is ignored
with a log line, so newer pages can talk to older DMHelpers.

| Direction | Type | Fields | Stage |
|---|---|---|---|
| page → DMH | `hello` | `client` (page version), `viewerToken` (optional, stage 2) | 1 |
| DMH → page | `welcome` | `viewerId`, `colour` (`#rrggbb`), `capabilities` | 1 |
| DMH → page | `capabilities` | `ping` (bool), later `draw`, `moveTokens` | 1 |
| page → DMH | `ping` | `x`, `y` (0–1 frame coordinates) | 1 |
| DMH → page | `reconnectVideo` | — (stream restarted, for example after a resize: redo WHEP) | 1 |
| DMH → page | `removed` | `reason` | 1 |
| page → DMH | `join` | `name`, later login | 2 |
| DMH → page | `identity` | `name`, `characterId`, `approved` | 2 |
| page → DMH | `stroke` | `phase` (start/move/end), `points` | 3 |
| DMH → page | `scene` | `version`, `tokens: [{id, bounds (0–1 frame), owned}]` | 4 |
| page → DMH | `moveToken` | `tokenId`, `x`, `y`, `sceneVersion` | 4 |
| DMH → page | `moveResult` | `tokenId`, `accepted`, `reason` | 4 |

The WebSocket path is `/table/ws`. The page sends `hello` first. The server closes a socket that sends no `hello`
within the hello timeout.

### Named constants (stage 1, starting values; tune by testing)

| Constant | Value |
|---|---|
| Ping lifetime | 3000 ms |
| Ping repaint interval while alive | 33 ms |
| Pings per viewer | at most 2 per second (token bucket), at most 3 alive at once (oldest dropped) |
| Hello timeout | 5000 ms |
| Max WebSocket message size | 4 KiB (larger frames close the socket) |
| Max viewers | 16 (more are refused with an HTTP 503 page) |
| Viewer palette | 8 distinct colours, given out in order, reused after the 8th |
| WHEP forward timeout | 5000 ms |
| Page video retry | 2000 ms (the same pause as MediaMTX's own page) |

### WHEP forwarding

- `POST /table/whep` (SDP offer) → `POST http://127.0.0.1:<mtx port>/table/whep`. Status, body, `Content-Type`,
  `ETag` and `Link` (ICE servers) are returned unchanged. The `Location` header is rewritten so it points at the table
  server (same path, DMHelper's origin).
- `PATCH` and `DELETE` on `/table/whep/<session>` are forwarded the same way (trickle ICE, end session). `If-Match` is
  passed through.
- The page sends its viewer id in an `X-DMH-Viewer` request header. The proxy links that viewer to the session URL. Remove
  sends `removed` over the WebSocket, closes it and `DELETE`s the linked session at MediaMTX.
- Methods and paths are passed through as listed above; anything else gets 404/405. Request bodies are capped (64 KiB).
- **Verified 2026-12-23** against MediaMTX v1.22.1 (`stream_whep_proxy_real`, with a live path and a hand-written
  recv-only H.264 offer):
  - `POST` answers 201 with `Location: /table/whep/<uuid>` (a path, same form through the proxy).
  - The reader session appears in `/v3/webrtc/sessions/list` at once; `DELETE` on the session path answers 200 and
    removes it (0 → 1 → 0).
  - A malformed offer gets MediaMTX's own 400 JSON error, unchanged through the proxy.
  - The forwarded requests carry no `Origin`, and MediaMTX needs none.
  - The internal `X-DMH-Viewer` header is not forwarded.

### Stream restarts

Today `NetworkShareController::reconnectViewers()` kicks MediaMTX reader sessions after an encoder restart, so the
built-in page reconnects. With the table server, the controller instead sends `reconnectVideo` to every viewer. The
page closes its peer connection, `DELETE`s its session and runs WHEP again. The kick stays as a fallback for sessions
that have no WebSocket.

### What the DM sees

- **Share panel (`networkshareframe.ui`, Designer):** the viewer list now comes from `TableViewerRegistry`. Each line
  shows a colour swatch, the address, "video" or "connecting" and the time since joining. Remove takes away both the
  video and the control connection. A new checkbox **Allow viewer pings** (`chkAllowViewerPings`) stores
  `shareAllowViewerPings` (C2).
- **Firewall note:** the text changes. DMHelper now asks for network access for port 8889 (TCP) and MediaMTX for 8189
  (UDP and TCP). The text is in `networkshareframe.ui` (`frameFirewallNote`), so this is a Designer step.
- **Battle view:** pings appear as an expanding, fading ring in the viewer's colour.

### What viewers see

- Same address as today. The page has a full-window video and a small status chip (connecting / live / pings off /
  removed). After the first tap, the chip shows their colour.
- Taps outside the picture (bars) do nothing. `touch-action: none` on the video area, so the browser doesn't scroll or
  zoom the page.
- *Added 2026-12-23 after the user's first iPhone test (a pinch was taken as a tap):* the page zooms the picture
  itself. Pinch zooms (1–6×) around the fingers, one finger drags while zoomed, pinching back near 1× snaps to the
  whole picture; mouse wheel and drag on a computer. The zoom is a CSS transform on the video, local to that device;
  the status chip stays unzoomed. A tap is a single pointer that lifts within 600 ms and moves under 10 px; the ping
  is sent on lift, so a touch that becomes a pinch, drag or long press never pings. iOS `gesture*` events are
  prevented because Safari ignores `user-scalable=no`. `framePoint` reads the video's transformed on-screen box, so
  coordinates sent to DMHelper are unchanged.
- iOS: the video is `muted playsinline autoplay` (as MediaMTX's own page does).

## Later stages (architecture only; each gets its own detailed chunks when started)

**Stage 2: identity.** *Now specified in [viewer-identity.md](viewer-identity.md) (draft, 2026-12-23); the notes
below are the original outline.*
- `join {name}` puts the viewer in a "waiting" list in the share panel. The DM approves and optionally assigns a
  `Characterv2`.
- A random viewer token stored in the browser's `localStorage` lets the same device rejoin without approval for the
  rest of the session. Keeping it across sessions needs the token ↔ character link stored with the campaign, which
  changes serialisation (trigger 3) and is decided then.
- Plain HTTP on a LAN can't protect passwords. Real accounts wait for HTTPS, which comes naturally with the internet
  relay.

**Stage 3: drawing.**
- `stroke` messages (points in 0–1 frame coordinates, thinned on the page, capped per stroke) are drawn on the player
  window as fading lines in scene coordinates. They use the same router and renderer path as pings.

**Stage 4: token moves.**
- DMHelper sends `scene` with outlines (0–1 frame coordinates) of the tokens a viewer owns. The page hit-tests them
  and drags a local ghost, so the move feels instant despite the video delay. It sends `moveToken` with the
  `sceneVersion` it saw.
- DMHelper rejects moves based on an out-of-date scene. Accepted moves use the existing touch-table path
  (`BattleFrame::publishWindowMouseDown/Move/Release`, `startMovement`/`updateMovement`/`endMovement`), with an
  ownership check added. Movement range and initiative rules apply as they do for the DM.

**Internet relay (separate roadmap item).**
- Video goes through a remote MediaMTX. The control channel needs a relay too. DMHelper would connect *out* to it
  over a WebSocket, carrying the same protocol (V7).

## Threading and GL

- Table server, WHEP proxy, registry and router all run on the GUI thread through Qt's event loop. They never block:
  no `waitFor*`, and no synchronous network calls.
- No libvlc thread is involved. The video pipeline is unchanged.
- Ping GL resources (a ring texture per palette colour as `PublishGLImage`) are created lazily inside
  `PublishGLBattleRenderer::paintGL` and released in `cleanupGL`. `addPing` only stores data and calls
  `emit updateWidget()`.
- `PingGraphicsItem` animates with a `QVariantAnimation` on the GUI thread. It is removed when the animation ends and
  when the battle is closed or switched.

## Security and limits

- LAN only, plain HTTP, as today. Anyone who can watch can ping. The controls are the DM's switch, Remove, rate limits
  and the viewer cap.
- The table server serves only the listed paths. No directory listing, no file system access. Assets come from qrc.
- Message validation: JSON object, `v == 1`, known `type`, finite numbers within 0–1, size cap. Anything else is dropped
  and counted.
- The WHEP proxy forwards only to `127.0.0.1:<mtx port>/table/whep...`. It never forwards to a host or path taken from
  the request.

## Packaging

- Qt WebSockets (C1):
  - add `WebSockets` to `find_package` and `Qt6::WebSockets` to the link list
  - add `qtwebsockets` to the `modules:` of `dmh-build-windows.yml` (both legs), `dmh-build-mac.yml` and
    `dmh-build-linux.yml`

  `windeployqt`, `macdeployqt` and linuxdeploy's Qt plugin then deploy the library. Check the packages for
  `Qt6WebSockets`.
- No new shipped data files (C3: assets in qrc). `data-files.md` needs no change.
- `THIRD-PARTY-NOTICES.txt`: Qt WebSockets is covered by the existing Qt (LGPLv3) entry. Mention the module name.

## Testing

**Smoke checks** (`smoketestrunnerstream.cpp`, CTest `health-resources`):

| Check | What it covers |
|---|---|
| `table_protocol_*` | parse/validate/build, including bad input, NaN, out-of-range values, unknown types and the size cap |
| `table_rate_limit` | the per-viewer token bucket |
| `table_server_http` | a localhost GET of `/table` and `/table/viewer.js` returns the qrc bytes; unknown paths return 404 |
| `table_server_ws` | a `QWebSocket` client: hello → welcome with a colour; a valid ping reaches the router stub; an invalid ping is dropped; the hello timeout closes the socket; the viewer cap |
| `stream_whep_proxy` | real MediaMTX on localhost: the proxy forwards a malformed offer and returns MediaMTX's error status unchanged; `Location` rewriting is checked with a stub upstream; MediaMTX's WebRTC port is not bound on the LAN address |
| `remote_input_mapping_*` | stream → window → publish mapping with letterbox on both axes, DPR 1.0/1.5/2.0 and points in the bars |

**Manual (user, with devices):**
- iPhone Safari, Android Chrome and a desktop browser: video plays, taps ping in the right place, at all four player
  view rotations, after pan/zoom and after a player-window resize (`reconnectVideo`).
- Pings off.
- Remove viewer.
- Eight viewers at once.
- Delay with the debug clock is unchanged.
