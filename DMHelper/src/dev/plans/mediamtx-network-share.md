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
status: draft
---

# Summary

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

# Architecture Review

# Escalations
