---
feature_slug: viewer-interaction
spec_path: DMHelper/src/dev/specs/viewer-interaction.md
created: 2026-12-23
designer_model: opus
arch_review_required: true
arch_review_model: opus
arch_review_reason: New top-level subsystem (a LAN HTTP/WebSocket table server with a WHEP proxy), new GL drawing in PublishGLBattleRenderer::paintGL, and a change that touches both BattleFrame and the UI shell.
pre_impl_arch_review_requested: true
supersedes: null
status: in-progress   # approved by the user 2026-12-23 (C1–C3 as recommended; Claude may edit networkshareframe.ui for chunk 9); all 10 chunks done 2026-12-23, waiting for the user's device test
---

# Summary

Viewers who watch Share on network in a browser can tap the picture. Stage 1 shows a ping at that map position on
the player window (so in the stream and on the TV) and on the DM's battle view.

MediaMTX keeps delivering video. DMHelper adds a **table server** on the existing share port. It serves its own
viewer page, carries one WebSocket per viewer and forwards WHEP set-up requests to MediaMTX, which now listens on
localhost for HTTP. Viewer taps arrive as 0–1 frame coordinates. They are mapped back through the stream letterbox
into the player window's existing touch-table coordinates, and from there to scene coordinates with
`BattleFrame::convertPublishToScene`. The design and the staged protocol (identity, drawing, token moves) are in the
spec. **Only stage 1 is planned as chunks here.** Later stages get their own plan when started.

**Subsystems touched:**
- streaming / Share on network: `NetworkShareController`, `MediaMtxConfig`, `PlayerWindowFrameSource`
- a new table-server subsystem: protocol, server, WHEP proxy, viewer page, input router
- the player window: `PublishGLFrame`, `PublishWindow`, `PublishGLRenderer`, `PublishGLBattleRenderer`
- battle: `BattleFrame`, `FrameHost` wiring, a new ping graphics item
- the UI shell: `NetworkShareFrame`, `OptionsContainer`
- `SmokeTestRunner`, CMake, the three CI workflows, the user guide

**Before chunk 1 starts:**
- The user confirms C1–C3 in the spec (recommended: Qt WebSockets, pings on by default, assets in qrc).
- If C1 = Qt WebSockets, the user installs the Qt WebSockets module for the local Qt kit (Qt Maintenance Tool).

Per CLAUDE.md, agents perform no Git actions. The `branch` fields follow the schema, and the human creates and
switches branches.

# Architectural Risk Assessment

- Trigger 1: **Hit** — new GL drawing (ping ring textures, RGBA shader with `alpha`) inside
  `PublishGLBattleRenderer::paintGL`. No new threads: the server runs on the GUI event loop, and the libvlc path is
  unchanged.
- Trigger 2: Not hit — no `Layer` subclass is added or changed. Pings are renderer state, not layers.
- Trigger 3: Not hit — no XML serialisation changes in stage 1. The new setting goes in `QSettings` through
  `OptionsContainer`. (Stage 2 may hit it; decided then.)
- Trigger 4: **Hit** — touches battle (`BattleFrame`, ping item) and the UI shell (share panel, options).
- Trigger 5: **Hit** — new top-level table-server subsystem. No new `dmconstants.h` feature flag.

`arch_review_required = true`, `arch_review_model = opus`, `pre_impl_arch_review_requested = true`.

# Chunks

## Chunk 1: Qt WebSockets dependency

- **id**: qt-websockets-dependency
- **summary**: Add the Qt WebSockets module to the build and to every CI Qt install, so later chunks can use `QWebSocketServer` and the packages deploy it.
- **dependencies**: []
- **branch**: agent/work/qt-websockets-dependency
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt — add `WebSockets` to `find_package(Qt6 REQUIRED COMPONENTS ...)` and `Qt6::WebSockets` to `target_link_libraries`.
  - .github/workflows/dmh-build-windows.yml — add `qtwebsockets` to `modules:` in both Qt install steps.
  - .github/workflows/dmh-build-mac.yml — add `qtwebsockets` to `modules:`.
  - .github/workflows/dmh-build-linux.yml — add `qtwebsockets` to `modules:`.
- **files_to_create**: []
- **integration_tasks**:
  - **Precondition (human):** spec decision C1 = Qt WebSockets, and the module installed for the local Qt kit. If C1 is the hand-written server instead, this chunk is dropped and `table-server` gets a `websocketframing.h/.cpp` pair.
- **acceptance_criteria**:
  - `cmake --build --preset windows-debug` succeeds with `Qt6::WebSockets` linked.
  - The build output contains `Qt6WebSocketsd.dll` (Debug) next to `DMHelper.exe` after deployment, or the existing windeployqt step reports it.
  - The only change in each workflow file is the added module name. `dmh-build-windows-x64.yml`, `dmh-build-windows-arm64.yml` and `populate-vlc-macos.yml` are not changed.
- **constraints_in_scope**:
  - Never change preset definitions or build options to make a build pass.
- **out_of_scope**:
  - Any use of the module (later chunks).

## Chunk 2: Table protocol

- **id**: table-protocol
- **summary**: Add the transport-free protocol class that parses, validates and builds version-1 messages, plus the per-viewer rate limiter and colour palette.
- **dependencies**: []
- **branch**: agent/work/table-protocol
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt — register the new files.
  - DMHelper/src/smoketestrunner.h — declare `checkTableProtocol`.
  - DMHelper/src/smoketestrunnerstream.cpp — `checkTableProtocol` with `table_protocol_*` and `table_rate_limit` results; call it from the stream checks.
- **files_to_create**:
  - DMHelper/src/tableprotocol.h / DMHelper/src/tableprotocol.cpp — enum `TableMessageType_Hello/_Welcome/_Capabilities/_Ping/_ReconnectVideo/_Removed/_Unknown`; structs for each stage-1 message; `parse(const QByteArray&) → TableMessage` with validation (object, `v == 1`, finite 0–1 coordinates, size cap); `build*()` functions returning compact JSON; `TableRateLimiter` (token bucket); `TableViewerPalette` (8 named `QColor` constants). Uses only QtCore (`QJsonDocument`).
- **integration_tasks**: []
- **acceptance_criteria**:
  - No Qt Network or Qt WebSockets include in these files.
  - Checks cover: valid hello and ping; ping with x = 1.5, NaN (sent as a string), a missing field, the wrong `v`, an unknown type (→ `_Unknown`, not an error), a non-object root, over 4 KiB; the rate limiter allows 2/s, refuses the 3rd within a second and refills.
  - Enum values follow `TypeName_ValueName`. Every limit is a named constant at the top of the `.cpp` (values from the spec's constants table).
  - Build succeeds; CTest `health-resources` passes.
- **constraints_in_scope**:
  - No magic numbers.
- **out_of_scope**:
  - Stage 2–4 message types (only reserved in comments).

## Chunk 3: Table server (HTTP + WebSocket)

- **id**: table-server
- **summary**: Serve the viewer page from qrc and accept viewer WebSockets on one port, with a viewer registry, hello timeout, viewer cap, capabilities broadcast and Remove.
- **dependencies**: [qt-websockets-dependency, table-protocol]
- **branch**: agent/work/table-server
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt — register the new files and `tableviewer.qrc`.
  - DMHelper/src/smoketestrunner.h — declare `checkTableServer`.
  - DMHelper/src/smoketestrunnerstream.cpp — `table_server_http` and `table_server_ws` on `127.0.0.1` with a free port and a router stub.
- **files_to_create**:
  - DMHelper/src/tableserver.h / DMHelper/src/tableserver.cpp — `TableServer` (`QTcpServer`): read one HTTP request head (size-capped). Routes: `GET /table` and `/table/` → `index.html`; `GET /table/viewer.js` and `/table/viewer.css`; `/table/ws` upgrade → `QWebSocketServer::handleConnection`; `/table/whep*` → an `ITableWhepHandler` interface (filled by chunk 4; 503 until set); everything else 404. `TableViewerRegistry` (id, colour, address, connect time, WHEP session URL, rate limiter). Signals `viewersChanged()` and `pingRequested(viewerId, QPointF, QColor)`. Slots `setCapabilities`, `removeViewer(id)`, `broadcastReconnectVideo()`. `listen(address, port)` and `close()`.
  - DMHelper/src/tableviewer/index.html — a placeholder page (completed in chunk 5) so the HTTP check has real bytes.
  - DMHelper/src/tableviewer.qrc — prefix `/tableviewer`, listing `tableviewer/index.html` (chunk 5 adds `viewer.js` and `viewer.css`).
- **integration_tasks**:
  - State to the human before creating the files (CLAUDE.md "New files"): the `.h/.cpp` pair, the new qrc and the page folder.
- **acceptance_criteria**:
  - `table_server_http`: `/table` returns 200 with the qrc bytes and `Content-Type: text/html; charset=utf-8`; `/nothing` returns 404; a request head over the cap is closed.
  - `table_server_ws`: hello → welcome with a palette colour; a valid ping emits `pingRequested` once; a 3rd ping within a second is dropped; no hello within the timeout → closed; viewer 17 is refused; `removeViewer` sends `removed` and closes.
  - No `waitFor*` calls outside the smoke check code.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - New files must be added to CMakeLists.txt in the same change.
  - No magic numbers.
- **out_of_scope**:
  - WHEP forwarding (chunk 4). The real viewer page (chunk 5). Starting the server from sharing (chunk 6).

## Chunk 4: WHEP proxy and localhost MediaMTX

- **id**: whep-proxy
- **summary**: Move MediaMTX's WebRTC HTTP listener to a free localhost port and forward the table server's `/table/whep*` requests to it, linking each WHEP session to its viewer.
- **dependencies**: [table-server]
- **branch**: agent/work/whep-proxy
- **files_to_modify**:
  - DMHelper/src/mediamtxconfig.h / DMHelper/src/mediamtxconfig.cpp — `MediaMtxConfigSettings::webrtcHttpAddress` (`127.0.0.1:<port>`), written as `webrtcAddress`. `httpPort` now means the table server's port and is no longer written to the YAML. Update the `stream_config_*` expectations.
  - DMHelper/src/smoketestrunnerstream.cpp — `stream_whep_proxy`; adjust `stream_config_keys` and `stream_sidecar_real` for the localhost WebRTC address.
  - DMHelper/src/smoketestrunner.h — declare the new check.
  - DMHelper/src/CMakeLists.txt — register the new files.
- **files_to_create**:
  - DMHelper/src/whepproxy.h / DMHelper/src/whepproxy.cpp — implements `ITableWhepHandler`. Forwards POST, PATCH, DELETE and OPTIONS to `http://127.0.0.1:<port>/table/whep[/<session>]` with `QNetworkAccessManager` (timeout constant, body cap). Passes back status, body, `Content-Type`, `ETag`, `Link`, `Accept-Patch`, and `Location` (rewritten to the table server's path). Records `X-DMH-Viewer` → session URL in the registry. `endSession(viewerId)` sends DELETE.
- **integration_tasks**:
  - Verify against MediaMTX v1.22.1 and record the results in the spec's "WHEP forwarding" section: the `Location` form, that DELETE ends the reader session (session list before and after), and any Origin/CORS behaviour on forwarded requests.
- **acceptance_criteria**:
  - Generated YAML has `webrtcAddress: 127.0.0.1:<port>`, and the share HTTP port appears nowhere in it.
  - `stream_whep_proxy` (real MediaMTX on localhost): a malformed offer gets MediaMTX's own 4xx status and body through the proxy; with a stub upstream, `Location: /table/whep/abc` comes back unchanged and an absolute upstream URL is rewritten to the path; a request for a path outside `/table/whep` is never forwarded; nothing listens on `<LAN IP>:<mtx webrtc port>`.
  - The proxy builds the upstream URL only from its configured port and the fixed path, never from request data other than the session segment, which must match `[A-Za-z0-9-]+`.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - GUI thread never blocks on the network.
  - No magic numbers.
- **out_of_scope**:
  - Browser playback (chunk 5, user check).

## Chunk 5: Viewer page

- **id**: viewer-page
- **summary**: Write the viewer page: WHEP playback with retry, pointer input mapped to 0–1 frame coordinates, the WebSocket client, and status states.
- **dependencies**: [whep-proxy]
- **branch**: agent/work/viewer-page
- **files_to_modify**:
  - DMHelper/src/tableviewer/index.html — the real page: full-window `<video muted playsinline autoplay>`, status chip, no external resources.
  - DMHelper/src/tableviewer.qrc — add `viewer.js` and `viewer.css` (an add only; existing paths unchanged).
- **files_to_create**:
  - DMHelper/src/tableviewer/viewer.js — WHEP client (`RTCPeerConnection`, recv-only video transceiver, offer → `POST whep` with `X-DMH-Viewer`, wait for ICE gathering up to a named limit, answer; `DELETE` on close; retry after 2000 ms on failure or `failed`/`disconnected` state). WebSocket to `/table/ws` with `hello`; handles `welcome`, `capabilities`, `reconnectVideo`, `removed` (stop all retries; show "Removed by the DM"). Pointer Events on the video box: rendered-picture rectangle from `videoWidth`/`videoHeight` with `object-fit: contain`, ignore taps in the bars, send `ping`, draw a local ripple. WebSocket reconnect with back-off.
  - DMHelper/src/tableviewer/viewer.css — black full-window layout, `touch-action: none` on the video area, chip styles, ripple animation.
- **integration_tasks**:
  - State the new files to the human before creating them.
- **acceptance_criteria**:
  - The page loads nothing from outside the table server (no CDN, no fonts).
  - JavaScript constants (retry, ICE wait, ripple length) are named at the top of `viewer.js`.
  - User check: Windows Edge/Chrome, iPhone Safari and Android Chrome play the stream from `http://<LAN IP>:8889/table` and show the ripple on tap; closing the tab removes the viewer from the registry within the WebSocket timeout.
- **constraints_in_scope**:
  - `.qrc` edited only by adding entries; never restructure paths.
- **out_of_scope**:
  - Stage 2–4 UI (name entry, drawing, token ghosts).

## Chunk 6: Share controller integration

- **id**: share-controller-table-server
- **summary**: Run the table server and WHEP proxy as part of sharing, take the viewer list and Remove from the registry, and replace the viewer kick on restart with `reconnectVideo`.
- **dependencies**: [viewer-page]
- **branch**: agent/work/share-controller-table-server
- **files_to_modify**:
  - DMHelper/src/networksharecontroller.h / DMHelper/src/networksharecontroller.cpp — own `TableServer` and `WhepProxy`. Start order: MediaMTX (localhost WebRTC port) → encoder → path ready → table server `listen` on `shareHttpPort` → Live. Stop in reverse. A port-in-use failure names the port and "Options › Network sharing". `restartStream` → `broadcastReconnectVideo()`, keeping the MediaMTX kick for sessions without a viewer. `tableServer()` accessor.
  - DMHelper/src/networkshareframe.h / DMHelper/src/networkshareframe.cpp — viewer list from `TableViewerRegistry` (`viewersChanged`, no 2 s API poll); Remove → `removeViewer` + `endSession`.
  - DMHelper/src/smoketestrunnerstream.cpp — update `stream_pipeline_*` expectations for the new start order.
- **files_to_create**: []
- **integration_tasks**:
  - Keep `MediaMtxApiClient` for readiness and path polling. Remove its use for the viewer list only.
- **acceptance_criteria**:
  - With sharing Live, `http://<LAN IP>:<shareHttpPort>/table` is served by DMHelper and the video plays (user check). The viewer URL shown in the panel and QR code is unchanged in form.
  - Stopping sharing closes the table server port (a check connects and fails) and leaves no `mediamtx` process.
  - A player-window resize that restarts the encoder recovers viewers through `reconnectVideo` within 3 s (user check).
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - Never override `.ui` properties from code; only runtime state (list contents, visibility).
- **out_of_scope**:
  - Pings (chunks 7–8).

## Chunk 7: Remote input mapping

- **id**: remote-input-mapping
- **summary**: Map a viewer's 0–1 frame point to a player-window publish position (inverse stream letterbox, DPR, renderer scissor) and deliver it to the battle frame as a ping request.
- **dependencies**: [share-controller-table-server]
- **branch**: agent/work/remote-input-mapping
- **files_to_modify**:
  - DMHelper/src/playerwindowframesource.h / DMHelper/src/playerwindowframesource.cpp — `streamToWindow(QPointF normalized, QPointF& logicalPos)` using the same fit rectangle as the capture blit, and the DPR.
  - DMHelper/src/publishglframe.h / DMHelper/src/publishglframe.cpp — factor `convertWindowPosition(QPointF, QRect scissor, QPointF&)` out of `convertMousePosition` (behaviour unchanged). Add `publishPing(QPointF, QColor)` signal emission through a `requestPing(QPointF logicalPos, QColor)` slot.
  - DMHelper/src/publishwindow.h / DMHelper/src/publishwindow.cpp — forward `publishPing`, the same way `publishMouseDown` is forwarded.
  - DMHelper/src/framehost.cpp — connect `publishPing` to `BattleFrame::publishWindowPing` next to the existing mouse connections.
  - DMHelper/src/CMakeLists.txt — register the new files.
  - DMHelper/src/smoketestrunnerstream.cpp / DMHelper/src/smoketestrunner.h — `remote_input_mapping_*`.
- **files_to_create**:
  - DMHelper/src/remoteinputrouter.h / DMHelper/src/remoteinputrouter.cpp — connects `TableServer::pingRequested` to the frame source mapping and `PublishGLFrame::requestPing`. Holds the `pingsAllowed` and `pingCapable` flags and pushes capabilities to the table server when they change. `pingCapable` = the player window's active renderer is a `PublishGLBattleRenderer`, re-evaluated when the renderer changes.
- **integration_tasks**:
  - `MainWindow` (or the controller, whichever already holds the `PublishWindow` and the frame source) creates the router while sharing. List the file in this chunk if `mainwindow.cpp` must change, and keep that change to wiring only.
  - `BattleFrame::publishWindowPing` is declared here as an empty slot, so the connection compiles. Chunk 8 fills it.
- **acceptance_criteria**:
  - `remote_input_mapping_*`: pillarbox and letterbox stream fits, DPR 1.0 / 1.5 / 2.0, a point in the bars is rejected, the centre maps to the centre, and the corners map to the corners of the scissor rect.
  - The existing touch-table path behaves the same (`convertMousePosition` results unchanged; covered by a mapping check on a synthetic scissor rect).
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - No GL calls (mapping only).
  - No magic numbers.
- **out_of_scope**:
  - Drawing the ping (chunk 8).

## Chunk 8: Ping drawing

- **id**: ping-drawing
- **summary**: Show a ping as a fading ring in the viewer's colour on the DM's battle view and on the player window, anchored in scene coordinates.
- **dependencies**: [remote-input-mapping]
- **branch**: agent/work/ping-drawing
- **files_to_modify**:
  - DMHelper/src/battleframe.h / DMHelper/src/battleframe.cpp — `publishWindowPing(QPointF, QColor)`: when publishing, `convertPublishToScene`, add a `PingGraphicsItem` to `_scene`, call `_renderer->addPing(scenePos, colour)`. Remove live ping items when the battle changes or closes.
  - DMHelper/src/publishglrenderer.h / DMHelper/src/publishglrenderer.cpp — `addPing(QPointF scenePos, QColor)` (stores data and starts a repaint timer that emits `updateWidget` while pings are alive), the ping list, and `paintPingsGL(...)`, a protected helper modelled on `paintPointer`.
  - DMHelper/src/publishglbattlerenderer.cpp — call `paintPingsGL` after the pointer in `paintGL`, with the RGBA shader and its `alpha` uniform. Create ring `PublishGLImage`s lazily in GL functions; release them in `cleanupGL`.
  - DMHelper/src/CMakeLists.txt — register the new files.
- **files_to_create**:
  - DMHelper/src/pinggraphicsitem.h / DMHelper/src/pinggraphicsitem.cpp — `QGraphicsObject`: an expanding ring with fading opacity over the ping lifetime (`QVariantAnimation`). Not selectable, not movable, ignores mouse input. Deletes itself when done. Not part of any layer, never serialised.
- **integration_tasks**:
  - State the new file pair to the human before creating it.
- **acceptance_criteria**:
  - No GL call outside functions with "GL" in their name. The ring textures are created only in `paintGL`/`paintPingsGL` and released in `cleanupGL`.
  - No `dirty()` emission from any ping code (pings are visual only).
  - The repaint timer stops when the last ping expires (no idle repaints; checked by reading the code and by a timer-active check in a smoke check on the renderer's ping list).
  - User check: a phone tap shows a ring on the TV, in another viewer's stream and on the DM view, at the same map spot; it follows a pan and zoom, and is correct at 0/90/180/270 rotation.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - GL context rules (CLAUDE.md). Shader lazy-init guard pattern stays.
  - Dirty vs changed: never emit `dirty()` for pings.
- **out_of_scope**:
  - Pings on non-battle entries (image, text): the capability is off and the page shows "Pings aren't available for this picture".

## Chunk 9: Ping settings and share panel controls

- **id**: ping-settings-ui
- **summary**: Store "Allow viewer pings", bind it to the share panel, and update the firewall note.
- **dependencies**: [ping-drawing]
- **branch**: agent/work/ping-settings-ui
- **files_to_modify**:
  - DMHelper/src/optionscontainer.h / DMHelper/src/optionscontainer.cpp — `shareAllowViewerPings` (default from C2): read, write, copy, signal.
  - DMHelper/src/networkshareframe.h / DMHelper/src/networkshareframe.cpp — bind `chkAllowViewerPings` to the option and the router.
- **files_to_create**: []
- **integration_tasks**:
  - **Human (Qt Designer):** in `networkshareframe.ui`, add the checkbox `chkAllowViewerPings` ("Allow viewer pings") near the viewer list, and change the firewall note text to: "The first time you share, your computer asks whether DMHelper and MediaMTX (DMHelper's streaming server) may use the network. Allow both on private networks. Players need port 8889 (TCP) for DMHelper and 8189 (UDP and TCP) for MediaMTX."
- **acceptance_criteria**:
  - The setting persists across restarts. Turning it off while Live makes the page show "pings off" within one second, and further pings are ignored.
  - No `.ui` file is edited by the agent.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - Never edit `.ui` files; never override `.ui` properties from code.
- **out_of_scope**: []

## Chunk 10: Docs, decisions and notices

- **id**: viewer-interaction-docs
- **summary**: Update the user guide, the Share on network spec, the architecture decision and the notices for stage 1.
- **dependencies**: [ping-settings-ui]
- **branch**: agent/work/viewer-interaction-docs
- **files_to_modify**:
  - DMHelper/src/doc-src/users-guide/09a-share-on-network.md — viewer pings: how players ping, the DM's switch, Remove, the new firewall wording (DMHelper + MediaMTX), troubleshooting (no ping on image entries).
  - DMHelper/src/dev/specs/mediamtx-network-share.md — mark the config's `webrtcAddress`, the viewer list and the restart kick as changed by this feature.
  - DMHelper/src/dev/architecture/network-share.md — set status to "implemented (stage 1)" and list the code.
  - DMHelper/src/THIRD-PARTY-NOTICES.txt — name Qt WebSockets under the Qt entry.
- **files_to_create**: []
- **integration_tasks**:
  - Build the guides with `python doc-src/build_docs.py` and check with `python docs-project/tools/check_docs.py`. Never edit `doc/` by hand.
- **acceptance_criteria**:
  - `check_docs.py` passes.
  - No file under `doc/` is hand-edited.
- **constraints_in_scope**:
  - User guides are generated from `doc-src/`.
- **out_of_scope**:
  - Stage 2–4 documentation.

**→ Stage 1 done. Stop for the user's device test (spec "Manual") before planning stage 2.**

# Cycle Log

Run directly by Claude in one session (2026-12-23), not through the agent pipeline, so there are no commit ranges (Git
is the human's). Each cycle is built with `windows-debug` (ARM64) and CTest `health-resources`. Review verdicts are
self-checks against the acceptance criteria, not an independent review. The pre-implementation architecture review was
not held: no reviewer agent was dispatched (the same as the Share on network plan). It stays open for the user.

## qt-websockets-dependency

### Cycle 1 — 2026-12-23
- **executor_build_status**: success
- **executor_handoff_summary**: `WebSockets` in `find_package`, `Qt6::WebSockets` linked; `qtwebsockets` added to the
  `modules:` of both Windows Qt installs, macOS and Linux (Linux CI still installs Qt 6.6.0, which has the module).
  `Qt6WebSocketsd.dll` is not deployed yet: MSVC drops the import while no code uses the module, so `windeployqt` does
  not see it. Checked again after `table-server`.
- **review_verdict**: Pass (deployment check moved to `table-server`)
- **next_action**: merge

## table-protocol

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 87/87
- **executor_handoff_summary**: `TableProtocol` (parse/validate/build; unknown types are valid `_Unknown`),
  `TableRateLimiter` (token bucket), `TableViewerPalette` (8 colours). Checks `table_protocol_hello`, `_ping`,
  `_build`, `_rejects` (11 bad inputs), `_unknown_type`, `table_rate_limit`, `table_palette`. Deviation: the new checks
  live in a new `smoketestrunnertable.cpp` (members of `SmokeTestRunner`), not in `smoketestrunnerstream.cpp`.
- **review_verdict**: Pass
- **next_action**: merge

## table-server

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 95/95
- **executor_handoff_summary**: `TableServer` (`QTcpServer` + `QWebSocketServer` on one port). The HTTP reader only
  *peeks* at the request head; a `/table/ws` upgrade is handed to `QWebSocketServer::handleConnection` unread (checked
  in the Qt 6.10.3 source: it re-emits `readyRead` for buffered bytes). Routes: `/` → 302 `/table`; `/table`,
  `/table/`, `/table/index.html`, `/table/viewer.js`, `/table/viewer.css` from qrc; `/table/whep*` → `ITableWhepHandler`
  (503 until set); else 404. One request per connection (`Connection: close`), head cap 8 KiB (431), body cap 64 KiB
  (413), 10 s request timeout. WebSocket: Origin must match Host when present; viewer cap; hello timeout; message cap
  through `setMaxAllowedIncomingMessageSize`; ping rate limit per viewer; capabilities broadcast; Remove (`removed`
  message, close, `viewerRemoved`). Addition to the plan: a viewer whose WebSocket drops can resume its id, colour and
  video link within 60 s by sending its old id as `viewerToken` in `hello` (stable colours across Wi-Fi blips).
  `tableviewer.qrc` uses aliases so the page is at `:/tableviewer/index.html`. Checks `table_server_http`,
  `_http_head_limit`, `_ws`, `_hello_timeout`, `_origin`, `_viewer_cap`, `_resume`, `_remove`. `Qt6WebSocketsd.dll` is
  now deployed next to `DMHelper.exe` (chunk 1's postponed check).
- **review_verdict**: Pass
- **next_action**: merge

## whep-proxy

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 99/99 (first run 98/99: the stub check wrongly expected the
  internal `X-DMH-Viewer` header to reach MediaMTX; the proxy correctly keeps it, the expectation was fixed)
- **executor_handoff_summary**: `WhepProxy` (`ITableWhepHandler`): POST on `/table/whep`, PATCH/DELETE on
  `/table/whep/<[A-Za-z0-9-]+>`, OPTIONS on both, everything else 404/405 without contacting MediaMTX. Upstream URL from
  the fixed host, configured port and validated path only. Passes back status, body, `Content-Type`, `ETag`, `Link`,
  `Accept-Patch`, and `Location` reduced to a validated path (anything pointing elsewhere is dropped). 201 links the
  session to the viewer, DELETE unlinks, `viewerRemoved` → DELETE upstream. 502/504 when MediaMTX doesn't answer.
  Deviation from the plan's design: `MediaMtxConfigSettings::httpPort` keeps meaning MediaMTX's own WHEP port, with a
  new `httpLocalOnly` (default true) and a default port of 0 (picked free at start, different from the API port);
  the share port is the table server's (`NetworkShareSettings::httpPort`). This keeps `MediaMtxProcess` and the test
  helpers unchanged apart from skipping the port check for a picked port. `stream_sidecar_port_in_use` now uses the
  ICE port. New checks: `stream_config_http_local`, `stream_whep_proxy` (stub upstream), `stream_whep_proxy_error`
  and `stream_whep_proxy_real` (inside the pipeline check, real MediaMTX; results recorded in the spec). Until
  `share-controller-table-server`, the controller still passes the share port to MediaMTX (now on localhost), so
  Share on network is not usable from a phone between these two chunks.
- **review_verdict**: Pass
- **next_action**: merge

## viewer-page

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 100/100; `node --check viewer.js` passes
- **executor_handoff_summary**: `index.html` (full-window `<video muted playsinline autoplay>`, status chip, message
  overlay, links only `/table/viewer.css` and `/table/viewer.js`), `viewer.css` (`touch-action: none`, ripple
  animation), `viewer.js`: WebSocket first (`hello` with the viewer id kept in `sessionStorage`, so a reload within
  60 s keeps the colour); video starts on `welcome` (or after 3 s regardless) with a recv-only WHEP offer sent after ICE
  gathering (max 1.5 s), `X-DMH-Viewer` header, retry after 2 s on failure, `failed`/`disconnected`/`closed`; DELETE on
  `reconnectVideo`, `removed` and `pagehide`. Taps: rendered picture rectangle from `videoWidth`/`videoHeight`
  (`object-fit: contain`), bars ignored, 500 ms client-side spacing, local ripple in the viewer's colour; "Pinging is
  not available right now" when the capability is off. New check `table_server_assets` (script and stylesheet served
  byte-identical with the right types; the page links nothing outside the server).
- **review_verdict**: Pass (automated parts); browser playback is a user check
- **next_action**: merge

## share-controller-table-server

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 100/100
- **executor_handoff_summary**: `NetworkShareController` owns `TableServer` + `WhepProxy`. Deviation from the plan's
  order: the table server listens on `shareHttpPort` (all addresses) at the **start** of sharing, before MediaMTX, so
  a port conflict fails at once ("Port 8889 (HTTP, TCP) is already in use ... Options › Network sharing") and the page
  is reachable while the stream starts (WHEP answers 503 until MediaMTX is ready, and the page retries). MediaMTX gets
  `defaultSettings()` (WHEP on a free localhost port); its port goes to the proxy when ready. The viewer URL uses the
  table server's port. `restartStream` → `reconnectViewers()` = `broadcastReconnectVideo()`, then after 4 s kicks
  reader sessions created before the restart (pages that did not reconnect). `teardown` closes the table server
  first. `NetworkShareFrame`: the viewer list comes from `TableViewerInfo` on `viewersChanged` (no 2 s API poll), with a
  colour dot per viewer and "(video connecting)" until a WHEP session is linked; Remove → `TableServer::removeViewer`
  (the proxy ends the video session). Viewer addresses are shown as plain IPv4 (dual-stack `::ffff:` removed).
  `smoketestrunnerstream.cpp` needed no change: no check drives the controller (a real start listens on the LAN and
  would raise a firewall prompt during CTest).
- **review_verdict**: Pass (automated parts); the in-app flow is a user check
- **next_action**: merge

## remote-input-mapping

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 105/105
- **executor_handoff_summary**: `PlayerWindowFrameSource::streamToWindow` + static `mapStreamToWindow` (the inverse of
  the `StreamCaptureGL` fit, same integer maths, bars rejected, device → logical pixels). `PublishGLFrame`:
  `convertWindowPosition` factored out of `convertMousePosition` (now takes `QPointF`), slot `requestPing`, signals
  `publishPing(QPointF, QColor)` and `rendererChanged` (from `setRenderer`/`clearRenderer`). `PublishWindow` forwards
  `publishPing`; `FrameHost` connects it to `BattleFrame::publishWindowPing` (empty until ping-drawing). New
  `RemoteInputRouter` (created in `MainWindow` next to the frame source; pings allowed until ping-settings-ui binds the
  option): drops pings when not allowed, not capable (the active renderer is not a `PublishGLBattleRenderer`) or in the
  bars; pushes `ping = allowed && capable` to the table server on every renderer change. Checks
  `remote_input_mapping_{pillarbox,letterbox,dpr,empty,publish_position}`.
- **review_verdict**: Pass
- **next_action**: merge

## ping-drawing

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 106/106
- **executor_handoff_summary**: New `PingGraphicsItem` (`UserType + 2`): three rings growing 16 → 96 screen pixels and
  fading, around a dot that fades over the last fifth of the 3 s life; dark outline for contrast; ignores view
  transformations, not selectable, accepts no mouse buttons, removes and deletes itself. Its static helpers
  (`ringAt`, `dotOpacityAt`, `ringImage`, `dotImage`, `*Extent`) are the single definition of the look, used by both
  sides. `PublishGLRenderer::addPing` keeps the ping list (max 3 per colour, oldest dropped) and a 33 ms repaint
  timer that stops after the last ping. `PublishGLBattleRenderer::paintPingsGL` draws inside the scissor, under the
  DM pointer, with the RGBA shader's `alpha` uniform; ring and dot textures (256 px, one per colour) are made lazily
  there and freed when the last ping ends and in `cleanupGL`. `BattleFrame::publishWindowPing` (publishing only):
  `convertPublishToScene`, the same per-colour cap on the DM map, then the item plus `_renderer->addPing`. No `dirty()`.
  Check `ping_item` (look, texture, flags, removal). The GL drawing has no automated check.
- **review_verdict**: Pass (automated parts); drawing on the player window and the stream is a user check
- **next_action**: merge

## ping-settings-ui

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `health-resources` 106/106
- **executor_handoff_summary**: `OptionsContainer::shareAllowViewerPings` (default true; read, write, copy, setter emits
  `shareSettingsChanged`). `networkshareframe.ui` (edited by Claude, approved): `chkAllowViewerPings` "Allow viewer
  pings" (checked, tooltip) at the left of the Remove row; `label_5` firewall text now names DMHelper and MediaMTX with
  their ports. `NetworkShareFrame` binds the checkbox to the option both ways (signal blocker on the way back);
  `MainWindow`'s `applyShareSettings` passes the option to `RemoteInputRouter::setPingsAllowed`, which pushes the
  capability to viewers at once.
- **review_verdict**: Pass; the layout in the panel is a user check (open the .ui in Qt Designer if it needs tidying).
  The acceptance line "No `.ui` file is edited by the agent" is superseded by the user's approval of 2026-12-23.
- **next_action**: merge

## ping-drawing (follow-up)

### Cycle 2 — 2026-12-23
- **executor_build_status**: success; `health-resources` 107/107
- **executor_handoff_summary**: Two plan items missed in cycle 1: `BattleFrame::clearBattleFrame` now finishes live
  ping items when the battle changes or closes; new check `ping_renderer_list` (a GL-free `PublishGLRenderer`
  subclass: max 3 per colour, timer idle before, running while pings show, stopped with the list empty after the
  lifetime).
- **review_verdict**: Pass
- **next_action**: merge

## viewer-interaction-docs

### Cycle 1 — 2026-12-23
- **executor_build_status**: success; `build_docs.py` built all guides; `check_docs.py` 0 errors, 0 warnings
- **executor_handoff_summary**: `09a-share-on-network.md`: viewers can ping (new section "Pinging a spot"
  {#share-ping}), the viewer list's colours and "(video connecting)", Remove tells the page, the two-program firewall
  question and port table, privacy wording, two new troubleshooting rows (page opens but no picture: MediaMTX not
  allowed; taps don't ping). VERIFY markers for the device test. `mediamtx-network-share.md`: an "Implemented
  2026-12-23" note covering the config, viewer list and restart kick. `network-share.md`: status "stage 1
  implemented, awaiting the device test" with the code list. `THIRD-PARTY-NOTICES.txt`: Qt WebSockets named under
  Qt. No file under `doc/` edited.
- **review_verdict**: Pass
- **next_action**: stop for the user's device test (stage 1)

## Device test fixes

### Cycle 1 — 2026-12-23
- **user_report**: first iPhone test: pings arrive (log shows `RemoteInputRouter` mapping two pings), but a pinch is
  taken as a tap and the picture can't be zoomed. (Also reported: the Campaign tab and the corner Publish button were
  dead. The cause was `enabled=false` on the root of `ribbontabcampaign.ui`, which the user fixed in Designer; not
  related to this feature.)
- **executor_build_status**: success; `health-resources` 107/107 (`table_server_assets` passes with the new page);
  `node --check` passes; a Node simulation of the gestures with a stub DOM (scratchpad, not in the repo) passed 8/8:
  tap, pinch ×3, tap while zoomed maps to the same point, drag pans without a ping, pan clamped, pinch in snaps
  back, cancel/long press don't ping, wheel zoom. One build needed a full relink: an incremental link produced an exe
  with no DLL imports and `windeployqt` refused it; deleting the generated `DMHelper.exe`/`.ilk` fixed it.
- **executor_handoff_summary**: `viewer.js`: local zoom and pan (see spec "What viewers see"); pings now sent on lift.
  `viewer.css`: `transform-origin` on the video, `overflow: hidden` on the stage. Guide: pinch/drag/wheel under
  "Watching" and the tap rules under "Pinging a spot".
- **review_verdict**: Pass. User re-test on iPhone 2026-12-23: "Pinch, zoom and touch works fine". Android not
  tested (no device to hand); left as a VERIFY marker in the guide.
- **next_action**: remaining device checks (see the guide's VERIFY markers), then plan stage 2

# Architecture Review

# Escalations
