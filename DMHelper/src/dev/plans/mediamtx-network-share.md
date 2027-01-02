---
feature_slug: mediamtx-network-share
spec_path: DMHelper/src/dev/specs/mediamtx-network-share.md
created: 2026-12-05
designer_model: opus
arch_review_required: true
arch_review_model: opus
arch_review_reason: New streaming subsystem that adds GL readback inside PublishGLFrame::paintGL, a second libvlc instance with callbacks on VLC threads, a worker thread, and a sidecar process.
pre_impl_arch_review_requested: true
supersedes: null
status: in-progress   # ~90 % done 2026-12-05; open items in the Summary table
---

# Summary

**Status (2026-12-05): about 90 % done.** The streaming pipeline works end to end on Windows (device-tested by the
user: PC browser and iPhone, 0.5–1 s delay, 3 viewers, smooth player window). Milestone 1 closed with a **go** for
libvlc (see Cycle Log). Defaults: 1080p, 60 fps, 10 Mbps, x264 `faster`. Remaining:

| Open item | Waiting on |
|---|---|
| Share UI: ~~ribbon toggle, share panel, QR dialog, viewer list, adapter picker, Options page, spike trigger removed, guide updated~~ **built 2026-12-08** (see Cycle Log `share-ui`). Open: user test in the app; small Designer fixes (`todos`: "Share on network - Qt Designer follow-ups") | User test |
| macOS: build, `Contents/Helpers/mediamtx`, ad-hoc signing, firewall prompt, streaming and smoke checks | A Mac run (CI + manual; `todos`: "Share on network - manual validation") |
| Linux: ~~CI build~~ **done 2026-12-05** (AppImage with the matching VLC snap and MediaMTX). Still open: `--health-resource-test` and a real sharing session on a Linux machine (the Linux workflow has no smoke step) | Manual Linux test (`todos`: "Share on network - manual validation") |
| Windows x64 and Release builds | CI + a Release test (all tests so far: Windows ARM64 Debug) |
| User re-tests: real 1080p60, resize reconnect in browsers, K25 battle zoom fix | User |
| Deferred performance work: GPU colour conversion, per-frame timestamps, hardware encoders | Only if measurements call for them |
| Architecture review (required by this plan) | Not yet held |
| Later milestones (not this plan): internet relay (self-hosted MediaMTX), audio, optional room PIN, port test button | Roadmap |

Share on network streams the published player window to browsers on the local network. A bundled MediaMTX sidecar
(v1.22.1) serves WebRTC. A separate libvlc instance encodes H.264 from captured player window frames and sends MPEG-TS
over UDP on localhost to MediaMTX. The full design, the Step 0 investigation and the user's review decisions
(2026-12-05) are in the spec. **Subsystems touched:** the player window's GL frame (`PublishGLFrame`), a new streaming
subsystem (capture, pacer, encoder, publisher, sidecar, API client), the publish ribbon and options (UI shell),
`MainWindow` wiring and shutdown, `SmokeTestRunner`, CMake, and the Windows and macOS build and packaging scripts.

**Already done during review (2026-12-05, user-approved B1):** the four stream output plugins (`stream_out_transcode`,
`stream_out_udp`, `stream_out_rtp`, `mux_ts`) from the exact matching VLC nightlies were added to `bin-win64`,
`bin-winarm64`, `bin-macos64` and `bin-macosarm`, and both Windows `plugins.dat` caches were regenerated. Their runtime
loading is still unverified and is checked first in `stream-encoder-vlc`. **Linux is out of scope** until K24
(`docs-project/KNOWN-ISSUES.md`) is fixed. The C++ must still build on Linux, but no Linux VLC files or Linux packaging
are changed.

**Milestone gate (user requirement):** chunks 1–8 are milestone 1 (spike). After chunk 8, the Coordinator must **stop**
and the user must receive the go / no-go report for libvlc (delay, player window frame rate, CPU, start/stop
reliability, modules, licences) before any milestone 2 chunk starts. If any libvlc acceptance check fails, stop and
report; do not add another media library. Per CLAUDE.md, agents perform no Git actions. The `branch` fields follow
the schema, and the human creates and switches branches.

# Architectural Risk Assessment

- Trigger 1: **Hit** — VLC media callbacks on VLC's input thread, a new stream worker `QThread`, and GL readback (FBO
  blit, PBOs, fences) inside `PublishGLFrame::paintGL`.
- Trigger 2: Not hit — no `Layer` subclass is added or changed; capture hooks the frame, not layers.
- Trigger 3: Not hit — no XML serialisation changes; settings go in `QSettings` via `OptionsContainer`.
- Trigger 4: Not hit — of battle, audio, campaign and UI shell, only the UI shell is touched (the audio pipeline is
  explicitly untouched).
- Trigger 5: **Hit** — new top-level streaming subsystem. No new `dmconstants.h` feature flag.

`arch_review_required = true`, `arch_review_model = opus`, `pre_impl_arch_review_requested = true`.

# Chunks

## Chunk 1: MediaMTX binary fetch in CMake

- **id**: mediamtx-fetch
- **summary**: Download the pinned MediaMTX v1.22.1 archive at configure time with SHA-256 verification and copy the binary and licence next to the executable on Windows and macOS.
- **dependencies**: []
- **branch**: agent/work/mediamtx-fetch
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- `include(cmake/MediaMTX.cmake)` and a POST_BUILD step that copies the extracted binary and `LICENSE` to `$<TARGET_FILE_DIR:DMHelper>/mediamtx/` (Windows) or `DMHelper.app/Contents/Helpers/` (macOS).
- **files_to_create**:
  - DMHelper/src/cmake/MediaMTX.cmake -- pinned version, per-asset SHA-256 (from `checksums.sha256`, attestation-checked), `file(DOWNLOAD ... EXPECTED_HASH SHA256=...)` into the build tree, extraction, `DMH_MEDIAMTX_ARCHIVE` override for offline builds, `DMH_MEDIAMTX_BINARY` result variable. Windows x64 and ARM64 both use `windows_amd64` (B2). Not enabled on Linux (K24).
- **integration_tasks**:
  - Record the four SHA-256 values in the module with a comment naming the release URL and the date they were taken.
- **acceptance_criteria**:
  - `cmake --preset windows-debug` downloads and verifies the archive once; a second configure does not re-download.
  - A wrong hash makes configure fail with a message naming the asset.
  - After `cmake --build --preset windows-debug`, `mediamtx/mediamtx.exe` and `mediamtx/LICENSE` exist next to `DMHelper.exe`.
  - No binary is added to the repository; no preset definition changes.
  - The Linux configure path is unchanged (the module returns early on Linux).
- **constraints_in_scope**:
  - Never change preset definitions or build options to make a build pass.
- **out_of_scope**:
  - Deploy scripts and CI workflows (chunk `packaging-win-mac`).
  - Linux.

## Chunk 2: Config generation and LAN address

- **id**: stream-config-network
- **summary**: Pure, testable classes that generate the MediaMTX YAML and pick the LAN IPv4 and viewer URL.
- **dependencies**: []
- **branch**: agent/work/stream-config-network
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- register the four new files.
  - DMHelper/src/smoketestrunner.cpp -- add `checkStreamConfig` with `stream_config_*`, `stream_interface_rank_*` and `stream_url_*` results.
  - DMHelper/src/smoketestrunner.h -- declare `checkStreamConfig`.
- **files_to_create**:
  - DMHelper/src/mediamtxconfig.h / DMHelper/src/mediamtxconfig.cpp -- `MediaMtxConfigSettings` (ports, LAN IP, UDP source port, API port, path name) → YAML text exactly as in the spec; named constants for defaults (8889, 8189, `table`).
  - DMHelper/src/streamnetworkaddress.h / DMHelper/src/streamnetworkaddress.cpp -- a plain candidate struct (name, human-readable name, type, flags, IPv4 list) so ranking is testable without real adapters; `rankCandidates`, `fromSystem()` using `QNetworkInterface`, `buildViewerUrl(ip, port, path)`.
- **integration_tasks**: []
- **acceptance_criteria**:
  - Generated YAML contains `rtsp: false`, `rtmp: false`, `hls: false`, `srt: false`, `moq: false`, `api: true`, `apiAddress: 127.0.0.1:<port>`, the two `authInternalUsers` entries of the spec (and no `publish` action), and `source: udp+mpegts://127.0.0.1:<port>`.
  - Ranking: private IPv4 before public; vEthernet, WSL, docker, tun/tap/utun, tailscale, VMware and VirtualBox names after real adapters; loopback and down interfaces excluded; a remembered interface name wins when present.
  - `buildViewerUrl("192.168.1.20", 8889, "table")` returns `http://192.168.1.20:8889/table`.
  - CTest `health-resources` passes, including the new checks.
- **constraints_in_scope**:
  - No magic numbers: defaults are named constants at the top of the `.cpp`.
- **out_of_scope**:
  - The adapter picker UI (chunk `share-ui-adapter-errors`).

## Chunk 3: MediaMTX sidecar process and API client

- **id**: mediamtx-sidecar
- **summary**: Start, monitor and stop MediaMTX with a PID file, readiness polling, log forwarding, port checks and a state machine, behind a process-runner seam for tests.
- **dependencies**: [mediamtx-fetch, stream-config-network]
- **branch**: agent/work/mediamtx-sidecar
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- register the new files.
  - DMHelper/src/smoketestrunner.cpp / DMHelper/src/smoketestrunner.h -- `checkStreamSidecar` with `stream_sidecar_*` results using the fake runner.
- **files_to_create**:
  - DMHelper/src/mediamtxprocess.h / DMHelper/src/mediamtxprocess.cpp -- `IMediaMtxProcessRunner` (a real `QProcess` runner and a fake), binary lookup per platform, config write to `AppDataLocation/mediamtx/`, PID file and stale cleanup (kill only when the PID's executable path is our binary), HTTP/ICE port bind check, stdout/stderr forwarding as `[MediaMTX]`, states `MediaMtxState_Stopped/_Starting/_Ready/_Error`, terminate → 2 s → kill.
  - DMHelper/src/mediamtxapiclient.h / DMHelper/src/mediamtxapiclient.cpp -- async `QNetworkAccessManager` client: `GET /v3/info` (readiness, 200 ms poll, 10 s timeout), `GET /v3/paths/get/{name}`, `GET /v3/webrtc/sessions/list`, `POST /v3/webrtc/sessions/kick/{id}`.
- **integration_tasks**: []
- **acceptance_criteria**:
  - Fake-runner checks pass for: ready within the timeout; readiness timeout → Error; port in use → Error with a message that names the port and "Options › Network sharing"; unexpected exit → Error; stale PID with a different executable is not killed.
  - No blocking waits on the GUI thread (no `waitForStarted`/`waitForFinished` outside the shutdown path's bounded wait).
  - Build succeeds; CTest `health-resources` passes.
- **constraints_in_scope**:
  - No magic numbers (timeouts and intervals are named constants).
- **out_of_scope**:
  - The viewer list UI.

## Chunk 4: Streaming interfaces and local publisher

- **id**: stream-interfaces
- **summary**: Add the libvlc-free interfaces for frame source, frame sink, encoder and publisher, and the local MediaMTX publisher.
- **dependencies**: [stream-config-network]
- **branch**: agent/work/stream-interfaces
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- register the new files.
- **files_to_create**:
  - DMHelper/src/istreamframesource.h -- `StreamFrame` (pooled buffer, size, stride, `StreamPixelFormat_RGBA8` / `StreamPixelFormat_I420`, capture time), `IStreamFrameSink`, `IStreamFrameSource`.
  - DMHelper/src/istreamencoder.h -- `IStreamEncoder`, `StreamEncoderSettings` (`StreamQualityPreset_720p` / `_1080p`, bitrate, fps, `StreamAudioCodec_None`).
  - DMHelper/src/istreampublisher.h -- `StreamTransport_UdpMpegTs` / `_UdpRtp`, `StreamPublishTarget`, `IStreamPublisher`.
  - DMHelper/src/localmediamtxpublisher.h / DMHelper/src/localmediamtxpublisher.cpp -- target `udp+mpegts` on `127.0.0.1:<port>`; viewer URL from `streamnetworkaddress`.
- **integration_tasks**: []
- **acceptance_criteria**:
  - No header in this chunk includes a `vlc/` header.
  - Enum values follow `TypeName_ValueName`.
  - Build succeeds on windows-debug.
- **constraints_in_scope**: []
- **out_of_scope**:
  - SRT or WHIP publishers.

## Chunk 5: libvlc encoder

- **id**: stream-encoder-vlc
- **summary**: Encode Y4M frames from a callbacks media with a separate libvlc instance and send MPEG-TS over UDP, with an asynchronous, bounded stop.
- **dependencies**: [stream-interfaces]
- **branch**: agent/work/stream-encoder-vlc
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- register the new files.
  - DMHelper/src/smoketestrunner.cpp / DMHelper/src/smoketestrunner.h -- `stream_vlc_modules`: create a libvlc instance with the deployed plugins and confirm that `transcode`, `udp`, `ts` and `x264` load (for example by running a 1 s encode of a generated frame to a local UDP socket and checking for TS sync bytes).
- **files_to_create**:
  - DMHelper/src/streamencodervlc.h / DMHelper/src/streamencodervlc.cpp -- `IStreamEncoder` implementation: own `libvlc_instance_t` (`--no-reset-plugins-cache --plugins-cache`), `libvlc_media_new_callbacks` with a Y4M header and a 2-slot frame queue, `read` waits ≤ 100 ms and returns 0 on stop, chain `#transcode{...}:udp{dst=127.0.0.1:<port>}` built from settings (x264 baseline, zerolatency, keyint 60, bframes 0, CBR), lowest caching options, `libvlc_media_player_stop_async` with a ≤ 2 s wait on the worker, log of module and options used, libvlc log forwarded with prefix `[StreamEncoderVlc]`, a marked audio hook (no code).
- **integration_tasks**:
  - Keep a compile-time switch (named constant) for input method B (legacy `imem`) so it can be measured in the spike.
- **acceptance_criteria**:
  - `stream_vlc_modules` passes on windows-debug (ARM64). If it fails, stop and escalate: the added plugins are the cause, not the code.
  - No libvlc callback touches a Qt GUI object; results reach the GUI only by queued signals.
  - `DMH_VLC` is not used or changed.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - Threading rule: never touch Qt GUI objects from libvlc callbacks (CLAUDE.md).
  - No new media library.
- **out_of_scope**:
  - Hardware encoder probing (chunk `stream-encoder-hw`).

## Chunk 6: Pacer, test pattern and spike controller

- **id**: stream-pacer-controller
- **summary**: Add a 30 fps worker-thread pacer that can produce a test pattern, and a minimal controller that starts the sidecar and encoder and logs the viewer URL.
- **dependencies**: [mediamtx-sidecar, stream-encoder-vlc]
- **branch**: agent/work/stream-pacer-controller
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt -- register the new files.
  - DMHelper/src/mainwindow.h / DMHelper/src/mainwindow.cpp -- own the controller; a temporary spike trigger (a `QAction` with shortcut `Ctrl+Shift+F9`, no visual change) that toggles sharing and logs or shows the URL; stop sharing in the shutdown path before `DMH_VLC::Shutdown()`.
- **files_to_create**:
  - DMHelper/src/streamframepacer.h / DMHelper/src/streamframepacer.cpp -- worker `QThread`, steady-clock 30 fps ticks with drift correction, latest-frame slot, repeat last frame, RGBA→I420 on the CPU, drop counter logged once a second, test-pattern mode (moving bar + ms clock).
  - DMHelper/src/networksharecontroller.h / DMHelper/src/networksharecontroller.cpp -- states `NetworkShareState_Off/_Starting/_Live/_Error`; start order sidecar → encoder → path ready → Live; stop order and bounded shutdown per the spec.
- **integration_tasks**:
  - The spike trigger is removed in chunk `share-ui-ribbon-panel`.
- **acceptance_criteria**:
  - With the test pattern, `GET /v3/paths/get/table` reports the path ready, and the built-in page at `http://<LAN IP>:8889/table` plays it (user check).
  - Quitting while sharing leaves no `mediamtx` process and the PID file is removed.
  - 50 consecutive start/stop toggles complete without a hang (logged count).
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - GUI thread never waits on VLC or the network except the bounded shutdown wait.
- **out_of_scope**:
  - Real player window frames (chunk `player-window-capture`).

## Chunk 7: Player window capture

- **id**: player-window-capture
- **summary**: Capture finished player window frames at the end of `paintGL` with a GPU blit and double-PBO readback, and feed them to the pacer.
- **dependencies**: [stream-pacer-controller]
- **branch**: agent/work/player-window-capture
- **files_to_modify**:
  - DMHelper/src/publishglframe.h / DMHelper/src/publishglframe.cpp -- optional capture hook: `captureGL()` at the end of `paintGL` after overlays; forward `resizeGL`; call `cleanupGL` from `cleanup()`. Does nothing when no capture is set.
  - DMHelper/src/networksharecontroller.cpp -- use `PlayerWindowFrameSource` instead of the test pattern (the test pattern stays as a debug option).
  - DMHelper/src/CMakeLists.txt -- register the new files.
- **files_to_create**:
  - DMHelper/src/streamcapturegl.h / DMHelper/src/streamcapturegl.cpp -- `initializeGL` (GL ≥ 3.2 check), `captureGL` (rate limit, flip-blit to the capture FBO, `glReadPixels` into PBO, fence, non-blocking collect of the other PBO), `resizeGL`, `cleanupGL`. GL calls only in these functions.
  - DMHelper/src/playerwindowframesource.h / DMHelper/src/playerwindowframesource.cpp -- `IStreamFrameSource` for `PublishGLFrame`; stream size from the preset box and the window aspect (even dimensions).
- **integration_tasks**:
  - Connect `PublishWindow::windowVisible` to the source so the controller can report "player window hidden".
- **acceptance_criteria**:
  - No GL call outside functions with "GL" in their name.
  - `captureGL` contains no blocking GL wait (`glClientWaitSync` timeout is 0; no `glFinish`).
  - With sharing off, `paintGL` behaves exactly as before (no GL objects created).
  - A browser shows the live player window, including a video map (user check).
- **constraints_in_scope**:
  - GL context rules (CLAUDE.md).
- **out_of_scope**:
  - I420 shader, resize debounce and encoder restart (milestone 2).

## Chunk 8: Debug millisecond clock

- **id**: stream-debug-clock
- **summary**: Draw an optional millisecond clock on the player window so the TV and a phone can be photographed together to measure delay.
- **dependencies**: [player-window-capture]
- **branch**: agent/work/stream-debug-clock
- **files_to_modify**:
  - DMHelper/src/networksharecontroller.cpp -- toggle the clock from a debug setting.
  - DMHelper/src/CMakeLists.txt -- register the new files.
- **files_to_create**:
  - DMHelper/src/overlaydebugclock.h / DMHelper/src/overlaydebugclock.cpp -- an overlay modelled on the existing overlays (`overlaytimer`), rendered in the player window so the TV and the stream match; repaint at 30 fps only while enabled.
- **integration_tasks**:
  - The Designer checkbox `chkShareDebugClock` comes in chunk `share-settings`; until then the setting is read from `QSettings` key `shareDebugClock`.
- **acceptance_criteria**:
  - The clock is drawn in the player window (not added to the stream separately).
  - Off by default.
- **constraints_in_scope**:
  - GL context rules for overlay drawing.
- **out_of_scope**: []

**→ Milestone 1 gate: stop here. Deliver the go / no-go report to the user (measurements on Windows x64, Windows ARM64
and macOS; Linux waits for K24).**

## Chunk 9: Asynchronous fences and GPU I420

- **id**: capture-gpu-i420
- **summary**: Convert RGBA to I420 on the GPU during capture and pass I420 frames through, removing CPU conversion.
- **dependencies**: [stream-debug-clock]
- **branch**: agent/work/capture-gpu-i420
- **files_to_modify**:
  - DMHelper/src/streamcapturegl.h / DMHelper/src/streamcapturegl.cpp -- Y, U and V render passes with a small shader created in `initializeGL` (lazy guard in `captureGL`), three PBOs per slot.
  - DMHelper/src/streamframepacer.cpp -- pass I420 frames through unchanged; keep RGBA conversion as a fallback.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Per-capture GUI-thread time is logged; I420 output matches the CPU conversion within ±2 per channel on a test frame (debug check).
- **constraints_in_scope**:
  - Shader lazy-loading guard pattern (CLAUDE.md).
- **out_of_scope**: []

## Chunk 10: Hardware encoders with fallback

- **id**: stream-encoder-hw
- **summary**: Try the shipped hardware H.264 encoders before x264 and log which one was used.
- **dependencies**: [stream-debug-clock]
- **branch**: agent/work/stream-encoder-hw
- **files_to_modify**:
  - DMHelper/src/streamencodervlc.h / DMHelper/src/streamencodervlc.cpp -- per-platform order (Windows x64: `qsv`, `mft`; ARM64: `mft`; macOS: `videotoolbox`; then `x264`); detect failure to open and fall back; log the module and options.
  - DMHelper/src/istreamencoder.h -- `StreamEncoderSettings::allowHardware`.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - A forced hardware failure falls back to x264 without stopping sharing.
- **constraints_in_scope**: []
- **out_of_scope**: []

## Chunk 11: Resize, monitor change and visibility

- **id**: capture-resize-visibility
- **summary**: Handle resize (letterbox, then debounced encoder restart on aspect change), DPR and monitor changes, context rebuilds, and the hidden window state.
- **dependencies**: [capture-gpu-i420]
- **branch**: agent/work/capture-resize-visibility
- **files_to_modify**:
  - DMHelper/src/playerwindowframesource.h / DMHelper/src/playerwindowframesource.cpp -- 1 s debounce, 2 % aspect threshold, restart request.
  - DMHelper/src/networksharecontroller.h / DMHelper/src/networksharecontroller.cpp -- encoder restart without stopping MediaMTX; hidden-window status.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Resizing, moving between monitors, minimising and closing the player window never stop sharing; viewers recover within 2 s after an aspect change (user check).
- **constraints_in_scope**:
  - GL context rules.
- **out_of_scope**: []

## Chunk 12: Sharing settings

- **id**: share-settings
- **summary**: Store and edit the HTTP port, ICE port, adapter, quality preset, bitrate and debug clock.
- **dependencies**: [capture-resize-visibility, stream-encoder-hw]
- **branch**: agent/work/share-settings
- **files_to_modify**:
  - DMHelper/src/optionscontainer.h / DMHelper/src/optionscontainer.cpp -- `shareHttpPort` (8889), `shareIcePort` (8189), `shareInterfaceName`, `shareQualityPreset`, `shareBitrateKbps`, `shareFirstUseShown`, `shareDebugClock`.
  - DMHelper/src/optionsdialog.h / DMHelper/src/optionsdialog.cpp -- bind the new widgets.
- **files_to_create**: []
- **integration_tasks**:
  - **Human (Qt Designer):** add the "Network sharing" group to `optionsdialog.ui` with `spinShareHttpPort`, `spinShareIcePort`, `cmbShareAdapter`, `cmbShareQuality`, `spinShareBitrate`, `chkShareDebugClock`.
- **acceptance_criteria**:
  - Settings persist across restarts; changing a port while live applies on the next start.
- **constraints_in_scope**:
  - Never edit `.ui` files; never override `.ui` properties from code.
- **out_of_scope**: []

## Chunk 13: Share toggle and panel

- **id**: share-ui-ribbon-panel
- **summary**: Add the Share toggle with state on the publish ribbon and the share panel with address and Copy.
- **dependencies**: [share-settings]
- **branch**: agent/work/share-ui-ribbon-panel
- **files_to_modify**:
  - DMHelper/src/publishbuttonribbon.h / DMHelper/src/publishbuttonribbon.cpp -- `shareNetworkClicked(bool)` signal, `setShareState`.
  - DMHelper/src/mainwindow.cpp -- connect the ribbon and panel to the controller; remove the spike shortcut.
  - DMHelper/src/CMakeLists.txt -- register the new files and `networkshareframe.ui`.
- **files_to_create**:
  - DMHelper/src/networkshareframe.h / DMHelper/src/networkshareframe.cpp -- states, address, Copy, Restart, first-use firewall note, "player window hidden".
- **integration_tasks**:
  - **Human (Qt Designer):** add `btnShareNetwork` and `lblShareState` to `publishbuttonribbon.ui`; create `networkshareframe.ui` with the widgets named in the spec.
- **acceptance_criteria**:
  - All four states are shown; Copy puts the URL on the clipboard.
- **constraints_in_scope**:
  - Never edit `.ui` files.
- **out_of_scope**: []

## Chunk 14: Viewer list and QR code

- **id**: share-ui-viewers-qr
- **summary**: Show viewers every 2 s with Remove, and a large QR code of the address.
- **dependencies**: [share-ui-ribbon-panel]
- **branch**: agent/work/share-ui-viewers-qr
- **files_to_modify**:
  - DMHelper/src/networkshareframe.cpp -- viewer polling (`state == read`, `path == table`) and Remove (kick).
  - DMHelper/src/CMakeLists.txt -- register the new files, `shareqrdialog.ui`, and qrcodegen.
- **files_to_create**:
  - DMHelper/src/thirdparty/qrcodegen/qrcodegen.hpp / DMHelper/src/thirdparty/qrcodegen/qrcodegen.cpp / DMHelper/src/thirdparty/qrcodegen/LICENSE -- Nayuki QR Code generator (C++, MIT), unmodified, version recorded in a comment.
  - DMHelper/src/shareqrdialog.h / DMHelper/src/shareqrdialog.cpp -- renders the QR code into `lblQrCode`.
- **integration_tasks**:
  - **Human (Qt Designer):** create `shareqrdialog.ui` (`lblQrCode`, `lblAddress`, button box).
- **acceptance_criteria**:
  - A phone camera opens the URL from the QR code (user check); Remove disconnects a viewer.
- **constraints_in_scope**:
  - Never edit `.ui` files.
- **out_of_scope**: []

## Chunk 15: Adapter picker and error handling

- **id**: share-ui-adapter-errors
- **summary**: Let the DM pick between several real adapters and present port-in-use, GL-unsupported and sidecar-crash errors with clear actions.
- **dependencies**: [share-ui-viewers-qr]
- **branch**: agent/work/share-ui-adapter-errors
- **files_to_modify**:
  - DMHelper/src/networkshareframe.h / DMHelper/src/networkshareframe.cpp -- adapter choice when several remain; error text and Restart.
  - DMHelper/src/networksharecontroller.cpp -- remember the chosen interface by name.
  - DMHelper/src/optionsdialog.cpp -- fill `cmbShareAdapter` from `streamnetworkaddress`.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Killing `mediamtx` from outside shows Error with Restart, and Restart recovers.
- **constraints_in_scope**: []
- **out_of_scope**: []

## Chunk 16: Windows and macOS packaging

- **id**: packaging-win-mac
- **summary**: Package MediaMTX in the Windows installer and zip and in the macOS app bundle, with CI smoke checks.
- **dependencies**: [mediamtx-fetch, stream-encoder-vlc]
- **branch**: agent/work/packaging-win-mac
- **files_to_modify**:
  - DMHelper/buildanddeploy_msvc64_cmake.ps1 -- copy `mediamtx/` into `packages/com.dmhelper.app/data/`.
  - DMHelper/buildanddeploy_msvcarm64_cmake.ps1 -- the same (x64 MediaMTX binary, B2).
  - DMHelper/buildanddeploy_macos64_cmake.sh -- copy to `Contents/Helpers/mediamtx`, `chmod +x`.
  - DMHelper/buildanddeploy_macosarm_cmake.sh -- the same.
  - .github/workflows/dmh-build-windows.yml -- smoke step: packaged `mediamtx` exists and runs.
  - .github/workflows/dmh-build-mac.yml -- the same; the existing ad-hoc `codesign --deep` signs the helper (B3).
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Both Windows matrix legs and both macOS legs produce packages containing `mediamtx` and its `LICENSE`; `codesign --verify --deep --strict` still passes.
  - `dmh-build-windows-x64.yml`, `dmh-build-windows-arm64.yml`, `populate-vlc-macos.yml` and `dmh-build-linux.yml` are not changed.
- **constraints_in_scope**:
  - Never change preset definitions or build options.
- **out_of_scope**:
  - Developer ID signing and notarization (postponed, B3); Linux (K24).

## Chunk 17: Licences, data-file rules and user guide

- **id**: share-docs-licences
- **summary**: Add the third-party notices, classify the runtime files, and write the Share on network user guide page.
- **dependencies**: [packaging-win-mac, share-ui-adapter-errors]
- **branch**: agent/work/share-docs-licences
- **files_to_modify**:
  - DMHelper/src/dev/architecture/data-files.md -- classify `mediamtx/mediamtx.yml` (generated each start, not shipped) and `mediamtx/mediamtx.pid`.
  - DMHelper/src/doc-src (the relevant chapter Markdown and its index) -- Share on network: steps, firewall ports, browser notes, troubleshooting.
  - DMHelper/buildanddeploy_msvc64_cmake.ps1, DMHelper/buildanddeploy_msvcarm64_cmake.ps1, DMHelper/buildanddeploy_macos64_cmake.sh, DMHelper/buildanddeploy_macosarm_cmake.sh -- ship `THIRD-PARTY-NOTICES.txt`.
- **files_to_create**:
  - DMHelper/src/THIRD-PARTY-NOTICES.txt -- VLC/libvlc (LGPL), x264 (GPLv2+), MediaMTX (MIT), qrcodegen (MIT).
- **integration_tasks**:
  - Build the guides with `python doc-src/build_docs.py` and check with `python docs-project/tools/check_docs.py`; never edit `doc/` by hand.
- **acceptance_criteria**:
  - `check_docs.py` passes; the notices file is in both platforms' packages.
- **constraints_in_scope**:
  - User guides are generated from `doc-src/`.
- **out_of_scope**: []

## Chunk 18: Linux enablement (blocked on K24)

- **id**: linux-share-enable
- **summary**: After K24 is fixed, add the matching Linux stream output plugins, enable the MediaMTX fetch on Linux, and package it in the AppImage.
- **dependencies**: [packaging-win-mac]
- **branch**: agent/work/linux-share-enable
- **files_to_modify**:
  - DMHelper/src/cmake/MediaMTX.cmake -- enable `linux_amd64`.
  - DMHelper/build-linux.sh -- copy `mediamtx` to `usr/bin` after linuxdeploy.
  - .github/workflows/dmh-build-linux.yml -- the same, plus the smoke step.
- **files_to_create**: []
- **integration_tasks**:
  - **Precondition (human):** K24 fixed, with the Linux plugin set from the same build as the core, including `stream_out_transcode`, `stream_out_udp`, `stream_out_rtp` and `mux_ts`.
- **acceptance_criteria**:
  - `stream_vlc_modules` passes on Linux CI; the AppImage contains `mediamtx`.
- **constraints_in_scope**: []
- **out_of_scope**: []

# Cycle Log

Run directly by Claude in one session (2026-12-05), not through the agent pipeline, so there are no commit ranges
(Git is the human's). Every cycle was built with `windows-debug` (ARM64) and CTest `health-resources`; the final run
passes 79/79 checks, 23 of them `stream_*`. Review verdicts are self-checks against the acceptance criteria, not an
independent review; the pre-implementation architecture review was not held.

## mediamtx-fetch

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `cmake/MediaMTX.cmake` pins v1.22.1 with the four SHA-256 values from the release's `checksums.sha256` (its own hash matched the release page; `gh attestation verify` not run: `gh` not installed). Configure downloads, verifies and extracts once (`cmake -E tar`, as the project minimum is CMake 3.16); POST_BUILD copies `mediamtx/mediamtx.exe` + `LICENSE` (Windows) or `Contents/Helpers/mediamtx` + `mediamtx-LICENSE` (macOS). Returns early on Linux. Adds `DMH_MEDIAMTX_VERSION_STRING`.
- **review_verdict**: Pass (the wrong-hash failure path was read, not executed)
- **next_action**: merge

## stream-config-network

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `MediaMtxConfig` (adds an optional `bindAddress`, used by tests to stay on 127.0.0.1) and `StreamNetworkAddress`. Checks `stream_config_*`, `stream_interface_rank_*`, `stream_url`. Deviation: stream checks live in a new `smoketestrunnerstream.cpp` (members of `SmokeTestRunner`) instead of `smoketestrunner.cpp`.
- **review_verdict**: Pass
- **next_action**: merge

## mediamtx-sidecar

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `MediaMtxProcess` + `IMediaMtxProcessRunner` + `MediaMtxApiClient`. Fake-runner checks (start/stop, readiness timeout, port in use, crash + restart, quick off/on, stale PID). `stream_sidecar_real` starts the bundled v1.22.1 with the generated config on localhost: the config is accepted, the `table` path exists with `mpegtsSource`, the stop is clean. Found and fixed: `fail()` reported a second "unexpected exit" when its own kill finished synchronously; a start during Stopping was rejected silently (now finishes the stop first).
- **review_verdict**: Pass
- **next_action**: merge

## stream-interfaces

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: As planned. `IStreamEncoder` is a QObject (for its signals) and has `stopBlocking()`; `IStreamFrameSource` gained `lastError()`.
- **review_verdict**: Pass
- **next_action**: merge

## stream-encoder-vlc

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `StreamEncoderVlc`: `libvlc_media_new_callbacks` + Y4M + `:demux=rawvid` (rawvid options as fallback), chain `#transcode{vcodec=h264,venc=x264{profile=baseline,preset=veryfast,tune=zerolatency,keyint=60,min-keyint=60,bframes=0,vbv-maxrate,vbv-bufsize},…}:udp{dst=127.0.0.1:port}` (VLC 4 has no `access_output_udp`; `#udp` muxes TS itself). Measured on Windows ARM64: x264 reports "Constrained Baseline"; MPEG-TS with SPS and IDR arrives; MediaMTX reports the path ready with H264 about 210 ms after the first frame; stop takes 4–54 ms; 5 × 50 start/stop cycles with no hang or crash. Found and fixed: (1) libvlc may open the callbacks media more than once, so each `open` resets the reader; (2) releasing a per-session libvlc instance unloaded plugins while the `prefetch` stream-filter thread was finishing (access violation in an unloaded `libprefetch_plugin.dll`, 2 crash dumps), so one streaming instance now lives for the process and is released once at exit (`StreamEncoderVlc::releaseSharedInstance`).
- **review_verdict**: Pass
- **next_action**: merge

## stream-pacer-controller

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `StreamFramePacer` (worker thread, drift-corrected 30 fps, repeat last frame, BT.601 RGBA→I420, black frames until the first capture, test pattern) and `NetworkShareController`. `MainWindow`: spike shortcut Ctrl+Shift+F9, a Live/Error message box, settings from `OptionsContainer`, `shutdown()` first in the destructor. Checks `stream_pacer_*`. The in-app shortcut flow was not run (needs the GUI and the network): user check.
- **review_verdict**: Pass (automated parts)
- **next_action**: merge

## player-window-capture

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `StreamCaptureGL` (GL ≥ 3.2 and no software renderer; flip-blit with letterbox; double PBO + fences; `glClientWaitSync(…, 0)` only; saves and restores scissor, clear colour, framebuffer bindings and pack state) and `PlayerWindowFrameSource` (a collect timer, because paints are on demand; one deferred repaint after a rate-limited paint). `PublishGLFrame` hook, `PublishWindow::getPublishFrame()`. `stream_capture_gl` verifies orientation, colour and downscale on an offscreen context. Not yet seen with a real player window and video map: user check.
- **review_verdict**: Pass (automated parts)
- **next_action**: merge

## stream-debug-clock

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: Deviation: drawn with `QPainter` at the end of `PublishGLFrame::paintGL` (`setDebugClockVisible`), not as an `Overlay` subclass, because overlays are serialised campaign objects (trigger 3). Shown while sharing when `shareDebugClock` is set (Options UI pending; set it in the registry or settings file for now).
- **review_verdict**: Pass
- **next_action**: merge

## Fix: lossy picture (user report, 2026-12-05)

### Cycle 1 — 2026-12-05
- **trigger**: user device test: browser playback on PC and iPhone works; delay 0.5–1 s; player window frame rate fine with 3 viewers; but heavy artifacts on token movement that last minutes, and animated maps unusable.
- **diagnosis** (optional check `stream_diag_*`, run with `DMH_STREAM_DIAG=1`; 1080p, 4 Mbps, moving detailed picture, 10 s): x264 sends a keyframe every 2 s as configured (5 in 10 s). MediaMTX received only 3.2–3.6 MB of about 4.98 MB sent: 27–35 % of the stream was lost on localhost, because the UDP source used the OS default receive buffer (64 KB on Windows) and keyframe bursts overflowed it. Damaged keyframes explain the long-lasting artifacts.
- **fix**: the generated config sets `udpReadBufferSize: 4194304` (`MediaMtxConfig::DEFAULT_UDP_READ_BUFFER_BYTES`); MediaMTX then receives everything (4.88 MB, same as with 8 MB). 4 MB keeps under macOS's default `kern.ipc.maxsockbuf` (8 MB). Checked in `stream_config_keys`.
- **next_action**: user re-test on devices; then tune bitrate or keyframe interval only if the picture is still too soft.

### Cycle 2 — 2026-12-05
- **trigger**: user: "distinctly better, but still blocky"; asked to raise the bitrate as far as feasible.
- **change**: defaults raised to 10 Mbps at 1080p and 6 Mbps at 720p (`StreamEncoderSettings`); the user setting `shareBitrateKbps` overrides them (Options UI pending). At 10 Mbps x264 averaged about 8.4 Mbit/s on moving content with no dropped frames, and MediaMTX received it all through the 4 MB buffer (the OS default would now lose more than half).
- **change**: x264 speed preset is now a setting (`StreamEncoderSettings::speedPreset`), default `faster` instead of `veryfast`. `stream_diag_preset_*` (1080p, 10 Mbps, synthetic moving content): ultrafast 39.1 dB PSNR (26 % of a core), superfast 40.6 dB (23 %), veryfast 51.1 dB (30 %), faster 54.0 dB (56 %), fast 54.5 dB (66 %), medium 54.6 dB (68 %). The synthetic content is easier than real maps, so absolute values overstate quality; the step from veryfast to faster is the cheap gain.
- **network guidance** (user discussion): 7–8 viewers × 10 Mbps ≈ 80 Mbit/s; fine on 5 GHz Wi-Fi 5/6, better with the DM's PC on Ethernet; 720p at 6 Mbps as the fallback. A relay box (MediaMTX on a Pi or mini PC) stays with the internet-relay milestone.
- **next_action**: user re-test on devices at 1080p / 10 Mbps / faster.

### Cycle 3 — 2026-12-05
- **trigger**: user: blockiness gone, but playback sticks every few frames, even in a browser on the same PC; resizing the player window freezes the stream until the page is refreshed.
- **diagnosis (stutter)**: the RGBA→I420 conversion in `StreamFramePacer` took 65.5 ms per 1080p frame in the Debug build (`stream_diag_convert_1080p`), against a 33 ms budget. With a video map the player window changes every frame, so the pacer delivered only 15 frames/s with gaps up to 98 ms (`stream_diag_pacer_1080p`). x264 was not the bottleneck: on `mountainruinsgridless.m4v` (the user's test campaign) it kept up in real time at 0.4 cores (veryfast) and 1.0 core (faster).
- **fix (stutter)**: the encoder takes raw RGBA input (`StreamEncoderSettings::inputFormat`, default RGBA; `rawvid` with chroma, size and rate options), and libvlc's swscale converts it inside the transcode chain. The pacer passes matching frames through untouched (`StreamFramePacer::prepare`). Result: 30 frames/s out, 29 distinct/s (`stream_diag_pacer_1080p`); pacer → encoder at 1080p RGBA sent 301 frames in 10 s with 0 dropped at 0.5 cores (`stream_diag_rgba_1080p`). The I420/Y4M path stays for tests and the planned GPU conversion. New check `stream_vlc_rgba_input`.
- **diagnosis (resize)**: a restarted encoder starts its timestamps from zero; MediaMTX accepts it (`stream_pipeline_restart`), but a browser that keeps playing freezes.
- **fix (resize)**: after a restart reaches Live, `NetworkShareController::reconnectViewers()` disconnects the `read` sessions on the path (`POST /v3/webrtc/sessions/kick/{id}`). The built-in MediaMTX player (v1.22.1) handles a closed peer connection by reconnecting after 2 s (`#RETRY_PAUSE = 2000`, `#onConnectionState` → `#handleError` → `#restart`), so viewers get a 2–3 s blip instead of a frozen picture. Not yet verified with a real browser.
- **next_action**: user re-test: smoothness with the video map, and a player window resize while viewers watch.

### Cycle 4 — 2026-12-05
- **trigger**: user: video "much better" after the RGBA fix but felt slightly lower than full frame rate.
- **analysis**: the pacer samples the player window on its own 30 fps clock, which drifts against the window's frame clock, so a frame is occasionally repeated and the next skipped. A higher output rate halves the effect.
- **change**: frame rate is a setting (`shareFramesPerSecond`, 30 or 60) through capture, pacer and encoder, with the keyframe interval kept at 2 s. **User decision: default 1080p at 60 fps**; 720p and 30 fps stay as settings for weaker PCs or busy Wi-Fi. `stream_vlc_rgba_input` now runs at 60 fps.
- **bug found and fixed**: `shareFramesPerSecond` had a setter but no read, write or copy in `OptionsContainer`, so the user's registry value (60) was ignored and their "1080p60" test actually ran at 1080p30. Debug builds keep settings under `HKCU\Software\Glacial Software\DMHelper\DEBUG`.
- **not pursued for now** (user agreed): per-frame timestamps (would remove the remaining judder; needs a different libvlc input with known stop-hang risk) and GPU colour conversion (CPU/GUI-thread saving; only if a weaker PC struggles at 1080p60).
- **next_action**: user re-test at real 1080p60.

## Milestone 1 gate

**Closed 2026-12-05: GO for libvlc** (user decision). Measured against the brief's stop conditions on Windows ARM64:
- Delay: 0.5–1 s on a PC browser and an iPhone (target under 1 s): pass.
- Player window frame rate: no visible drop with sharing on, including the video map: pass.
- Start/stop: 5 × 50 automated cycles without hang, crash or leftover process (after the shared-instance fix): pass.
- Modules: all needed plugins added from the matching VLC builds on every platform: pass.
- Licences: no conflict (DMHelper GPLv3+, x264 GPLv2+, MediaMTX and qrcodegen MIT): pass.
- iOS Safari plays over plain `http://`: pass.
macOS and Linux measurements are still to be done (see the Summary table); they confirm the go on those platforms
rather than reopen the decision.

## capture-gpu-i420

- Deferred: performance work; the user asked to measure first.

## stream-encoder-hw

- Deferred: performance work, and hardware encoders need a browser check for B-frames and baseline before they can be
  the default. Note for the measurements: in the 3 s test pattern, x264 emitted 26 I-frames in 95 frames (scene cuts
  on the moving bar), so check the keyframe rate with real content; `scenecut=0` is an option.

## capture-resize-visibility

### Cycle 1 — 2026-12-05
- **executor_build_status**: success
- **executor_handoff_summary**: `PlayerWindowFrameSource` debounces resizes (1 s) and requests a restart when the aspect ratio changes by more than 2 %; `NetworkShareController::restartStream()` restarts capture, pacer and encoder, keeping MediaMTX and the address. `stream_pipeline_restart` confirms MediaMTX keeps the path ready and receives the new stream. Hidden window: logged; the panel message waits for the UI.
- **review_verdict**: Pass (automated parts)
- **next_action**: merge

## share-settings

### Cycle 1 — 2026-12-05 (partial)
- **executor_build_status**: success
- **executor_handoff_summary**: `OptionsContainer` has `shareHttpPort`, `shareIcePort`, `shareInterfaceName`, `shareQualityPreset`, `shareBitrateKbps`, `shareFirstUseShown`, `shareDebugClock` (read, write, copy, one `shareSettingsChanged()` signal). `OptionsDialog` binding waits for the Designer step.
- **next_action**: escalate-to-human (Designer)

## share-ui-ribbon-panel, share-ui-adapter-errors

- Blocked on the Designer steps (`publishbuttonribbon.ui`, `networkshareframe.ui`) until 2026-12-08.

## share-ui (chunks 12–15 together)

### Cycle 1 — 2026-12-08
- **executor_build_status**: success (Windows ARM64 Debug; `health-resources` passes)
- **executor_handoff_summary**: Designer files by the user (`publishbuttonribbon.ui`, `networkshareframe.ui` with
  `edtAddress` instead of the spec's `editAddress`, `shareqrdialog.ui` with an extra `btnCopy`). `optionsdialog.ui`
  "Network Sharing" tab added by Claude (user-approved): `cmbShareQuality`, `cmbShareFrameRate`, `spinShareBitrate`
  (0 = "Automatic"), `cmbShareAdapter`, `spinShareHttpPort`, `spinShareIcePort`, `chkShareDebugClock`; bound in
  `OptionsDialog` (adapters from `StreamNetworkAddress::rank`, a remembered but absent one kept as "(not connected)";
  tab removal now by `indexOf`). `PublishButtonRibbon`: `btnShareNetwork` click → `shareNetworkClicked(checked,
  anchor)`; right-click or a click on `lblShareState` → `shareNetworkPanelRequested`; `setShareState` sets checked
  (blocked signals), icon (`icon_die_connected` only when Live) and label Share / Starting / Live / Error; forwarded
  through `PublishButtonProxy` to every ribbon tab. New `NetworkShareFrame` (popup; status, address, Copy, QR code,
  viewers polled every 2 s while shown and Live, Remove = kick, Restart in Error, firewall note until OK =
  `shareFirstUseShown`, hidden-player-window note) and `ShareQrDialog` (whole-pixel modules sized to `lblQrCode`,
  Copy). `MainWindow::handleShareNetworkClicked`: asks for the network with `QInputDialog` when
  `needsUserChoice`, then starts and shows the panel; an Error opens the panel at the last Share button. Ctrl+Shift+F9
  and both message boxes removed. Guide chapter updated (VERIFY markers for the UI removed; viewer list / QR VERIFY
  added). Note: `PublishButtonProxy::sharePublishEnabled` disables the whole publish ribbon (Share included) when the
  current entry cannot publish — existing behaviour, left as is.
- **next_action**: user test

## share-ui-viewers-qr

### Cycle 1 — 2026-12-05 (partial)
- **executor_build_status**: success
- **executor_handoff_summary**: qrcodegen v1.8.0 vendored unmodified in `thirdparty/qrcodegen/` (+ `LICENSE`, `README.md`); `ShareQrCode::render()` with a 4-module quiet zone; check `stream_qr_code`. `MediaMtxApiClient` already lists and kicks sessions. Dialog and viewer list wait for the Designer steps.
- **next_action**: escalate-to-human (Designer)

## packaging-win-mac

### Cycle 1 — 2026-12-05
- **executor_build_status**: success (local Windows ARM64 build only; the deploy scripts and workflows were not run)
- **executor_handoff_summary**: Windows deploy scripts copy `mediamtx/` and `THIRD-PARTY-NOTICES.txt` into the package; the macOS scripts check and `chmod` `Contents/Helpers/mediamtx` and copy the notices. `dmh-build-windows.yml` and `dmh-build-mac.yml` get a "packaged MediaMTX" step; their existing smoke test now also runs MediaMTX and the encoder on localhost. VLC stream checks skip on Linux (K24).
- **review_verdict**: Pass (pending a CI run)
- **next_action**: merge

## share-docs-licences

### Cycle 1 — 2026-12-05 (partial)
- **executor_handoff_summary**: `THIRD-PARTY-NOTICES.txt` (VLC/x264, MediaMTX, qrcodegen, Qt), shipped by the deploy scripts. `data-files.md` classifies `mediamtx/mediamtx.yml` and `mediamtx.pid` as runtime-generated. The user guide page waits for the UI.
- **next_action**: merge (guide later)

## linux-share-enable

### Cycle 1 — 2026-12-05
- **executor_build_status**: success on Windows (Linux not compiled locally: no Linux toolchain on this ARM64 PC; the
  Linux CI run is the check)
- **executor_handoff_summary**: K24 fixed by pinning the VLC snap of the same build as `vlclinux/`
  (`nightly-snap/20260820-0422/vlc_4.0.0-dev-38629-gb5757a20da_amd64.snap`, SHA-256 checked in CI and in
  `build-linux.sh`; its `libvlc`/`libvlccore` are byte-identical to the committed ones and it contains the streaming
  plugins). `build-linux.sh` caches the snap per VLC build. `cmake/MediaMTX.cmake` enables `linux_amd64` and
  `linux_arm64`; the binary goes to `<app>/mediamtx/mediamtx` (same layout as Windows; AppImage `usr/bin/mediamtx/`),
  copied after linuxdeploy with `THIRD-PARTY-NOTICES.txt`. The Linux skips in the VLC stream smoke checks are
  removed. Line endings: the shell scripts keep the working copy's existing CRLF convention, which git normalises
  on commit like the scripts that already run on macOS CI.
- **next_action**: Linux CI run, then a manual Linux test (smoke test with `--health-resource-test`, then sharing).

### Cycle 2 — 2026-12-05
- **executor_build_status**: success — the user reports the `dmh-build-linux.yml` CI build passed (first Linux compile
  of the streaming code, snap download and SHA-256 check, MediaMTX fetch and AppImage packaging).
- **executor_handoff_summary**: User guide chapter "Share on network" now lists Linux (firewall note for `ufw`,
  settings file `~/.config/Glacial Software/DMHelper.conf`, both marked VERIFY). Manual Linux and Mac validation steps
  added to `todos`. The Linux workflow has no smoke-test step, so the stream checks have not run on Linux yet.
- **review_verdict**: Pass (build); runtime pending
- **next_action**: manual Linux test per `todos` ("Share on network - manual validation").

# Architecture Review

# Escalations
