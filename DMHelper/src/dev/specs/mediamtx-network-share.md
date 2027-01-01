# Spec: Share on network (MediaMTX sidecar + libvlc encoder)

**Plan:** [dev/plans/mediamtx-network-share.md](../plans/mediamtx-network-share.md)
**Scope source:** [docs/DMHelper-Cinematic-Scope.md](../../docs/DMHelper-Cinematic-Scope.md), "Online sharing: one-way
Program stream" and "First release: hosted on the DM's PC".
**Created:** 2026-12-05 (Step 0 investigation). **Reviewed by the user:** 2026-12-05 (decisions below).

## Goal

A DM clicks **Share on network**. DMHelper starts a bundled MediaMTX server on the DM's PC, streams the published
player window into it, and shows one address such as `http://192.168.1.20:8889/table`. Anyone on the same network
opens that address in a plain browser and watches the player window live, with less than 1 second of delay.

**Definition of done:** four phones, tablets or PCs on the same network watch the player window in a normal browser
with under 1 s delay, with the DM's PC on Windows, macOS or Linux. Sharing does not visibly lower the player window's
frame rate, starts and stops cleanly, and leaves no stray MediaMTX process.

## Fixed decisions (do not reopen)

> **Reopened 2026-12-23 by the user** for [viewer-interaction.md](viewer-interaction.md): viewers may send input
> (pings first, later drawing and token moves), and DMHelper serves its own viewer page. MediaMTX stays as the video
> server. Decision record: [network-share.md](../architecture/network-share.md). The two struck items below are
> replaced; the rest stand.
>
> **Implemented 2026-12-23 (viewer-interaction chunks 4–6); what changed in this feature's code:**
> - *MediaMTX config:* `webrtcAddress` is `127.0.0.1:<free port>`, picked at start (`httpLocalOnly`, `httpPort` 0 in
>   `MediaMtxConfigSettings::defaultSettings()`). The share HTTP port (`shareHttpPort`, default 8889) belongs to
>   DMHelper's `TableServer`, which listens on all addresses at the start of sharing and forwards `/table/whep` to
>   MediaMTX (`WhepProxy`). The ICE port is unchanged. MediaMTX's own page is no longer reachable from the LAN.
> - *Viewer list:* the share panel lists the table server's viewers (one WebSocket each, a colour, "video connecting"
>   until a WHEP session is linked), updated on `viewersChanged`. The 2 s MediaMTX API poll is gone. Remove closes the
>   viewer's WebSocket and DELETEs their WHEP session.
> - *Restart (resize):* `reconnectViewers()` tells each page to reconnect its video (`reconnectVideo`). After 4 s,
>   reader sessions created before the restart are kicked through the API, for pages that didn't reconnect.

- ~~One-way only: viewers watch; they never send anything back.~~ Viewers can send requests over a DMHelper WebSocket;
  DMHelper validates and applies them (viewer-interaction V4).
- The stream duplicates the published player window exactly. Nothing is added, hidden or overlaid for the stream.
  (Still true: viewer pings are drawn on the player window itself, so the TV and the stream match.)
- The DM's PC hosts the stream with MediaMTX as a bundled sidecar. No internet or outside service.
- libvlc is the only encoder. No FFmpeg or other media library. If libvlc fails an acceptance check, stop and report.
- The internet relay (self-hosted MediaMTX over SRT or WHIP) comes later; the publisher interface must allow it.
- Out of scope: audio (leave an Opus hook only), the relay, the Scene model and Preview/Program, ~~a custom viewer page
  (use MediaMTX's built-in page)~~ (now planned in viewer-interaction: DMHelper serves the page on the same address and
  forwards WHEP to MediaMTX, which then listens on localhost for HTTP), unrelated refactoring.

## Decisions from the Step 0 review (2026-12-05)

| # | Topic | Decision |
|---|---|---|
| B1 | Stream output plugins missing from the shipped libvlc | **Done 2026-12-05.** See [libvlc modules](#libvlc-modules-added-2026-12-05). |
| B2 | MediaMTX has no Windows ARM64 binary | Ship the `windows_amd64` binary on ARM64 and let Windows 11 run it under x64 emulation. Revisit later. |
| B3 | macOS signing | Ad-hoc signing, the same as the app today. Developer ID signing and notarization are postponed. |
| B4 | Linux VLC plugins don't match the Linux core | Logged as **K24**. Later the same day the user asked for it to be fixed here: the Linux scripts now use the snap of the same VLC build as `vlclinux/`, and MediaMTX is enabled on Linux. Linux CI and runtime tests are pending. |
| B5 | Brief vs MediaMTX v1.22.1 naming | Use the verified names: `udp+mpegts://`, `/v3/webrtc/sessions/list`, `POST /v3/webrtc/sessions/kick/{id}`; turn off `rtsp`, `rtmp`, `hls`, `srt`, `moq`; replace the default users. |
| — | Design choices | Approved. Performance is measured and tuned once it works. |
| — | Workflows | Only `.github/workflows/dmh-build-windows.yml` (x64 + ARM64 matrix), `dmh-build-mac.yml` and `dmh-build-linux.yml` are used. `dmh-build-windows-x64.yml`, `dmh-build-windows-arm64.yml` and `populate-vlc-macos.yml` are not in use and are not changed. |
| — | Plan location | `dev/plans/` and `dev/specs/`, per `dev/PLAN_SCHEMA.md`. |

## libvlc modules (added 2026-12-05)

### Shipped build

Every platform ships libvlc **4.0.0-dev-38629-gb5757a20da** (VideoLAN nightlies of 2026-08-20). The downloaded cores were
compared byte for byte with the shipped ones:

| Shipped folder | Matching nightly (SHA-512 checked against VideoLAN's `SHA512SUM`) | Shipped core identical |
|---|---|---|
| `bin-win64` | `nightly-win64-llvm/20260820-0505/vlc-4.0.0-dev-win64-b5757a20.zip` | yes (`libvlccore.dll`, `libvlc.dll`, `x264`, `qsv`, `rawvid` plugins) |
| `bin-winarm64` | `nightly-win64-arm-llvm/20260820-0431/vlc-4.0.0-dev-winarm64-b5757a20.zip` | yes |
| `bin-macosarm` | `nightly-macos-arm64/20260820-0413/vlc-macos-sdk-4.0.0-dev-arm64-b5757a20.tar.gz` | yes (also `videotoolbox_enc`) |
| `bin-macos64` | `nightly-macos-x86_64/20260820-0416/vlc-macos-sdk-4.0.0-dev-intel64-b5757a20.tar.gz` | yes |
| Linux | core in `vlclinux/` is the same build; plugins come from snap 36688 (K24) | not changed |

The gcc-built `nightly-win64` build of the same commit is **not** identical; the shipped x64 build is the clang
(`-llvm`) one.

### Plugins added

Added to each of the four folders above (`plugins/` on Windows, `vlc/plugins/` on macOS), only these files:

- `stream_out/libstream_out_transcode_plugin` — `#transcode`
- `stream_out/libstream_out_udp_plugin` — `#udp{dst=...}`: MPEG-TS over UDP. **In VLC 4 this replaces
  `#standard{access=udp,mux=ts}`**, which the plugin reports as deprecated. There is no `access_output_udp` in VLC 4.
- `mux/libmux_ts_plugin` — the TS muxer that `#udp` uses
- `stream_out/libstream_out_rtp_plugin` — the RTP fallback

The Windows `plugins/plugins.dat` caches (x64 and ARM64) were regenerated with each build's own `vlc-cache-gen.exe`.
Both list the new modules and contain no absolute paths. macOS uses no cache. The previous `plugins.dat` files are kept
in the session scratchpad only, so the source control history is the real backup.

**Verified 2026-12-05 on Windows ARM64** (smoke checks `stream_vlc_modules`, `stream_pipeline_real`): the shipped
folder loads the chain, x264 produces Constrained Baseline H.264, MPEG-TS arrives over UDP, and MediaMTX v1.22.1 serves
it as an H264 path. Windows x64 and macOS are covered by the same checks in CI. A manual check for any platform:

```
set VLC_PLUGIN_PATH=<DMHelper>\plugins
vlc.exe -I dummy --no-audio --image-duration=5 some.png
  --sout "#transcode{vcodec=h264,venc=x264{profile=baseline,tune=zerolatency,keyint=60,bframes=0},vb=2000,fps=30,acodec=none}:udp{dst=127.0.0.1:5004}"
vlc.exe udp://@127.0.0.1:5004      (in a second window: should show the image)
```

### Modules present in the shipped build

| Need | Module | Win x64 | Win ARM64 | macOS ×2 |
|---|---|---|---|---|
| Raw input via callbacks | `imem` (imem-access, `libimem_plugin`) | yes | yes | yes |
| Raw input via options (legacy) | `libaccess_imem_plugin` (`imem-get`, `imem-release`, …) | yes | yes | yes |
| Raw/Y4M demuxer | `rawvid` (`rawvid-fps/width/height/chroma`, YUV4MPEG2) | yes | yes | yes |
| Chroma conversion | `swscale`, `chain`, `yuvp` | yes | yes | yes |
| H.264 packetizer | `packetizer_h264` | yes | yes | yes |
| Transcode, UDP/TS, RTP | `stream_out_transcode`, `stream_out_udp`, `mux_ts`, `stream_out_rtp` | added | added | added |
| H.264 software encoder | `x264` (GPLv2+, `sout-x264-profile`, `sout-x264-tune` incl. `zerolatency`) | yes | yes | yes |
| Hardware H.264 | `qsv` (Intel QuickSync) | yes | — | — |
| Hardware H.264 | `mft` (Media Foundation; `OpenMFTVideoEncoder`: NVIDIA/AMD/Intel/Qualcomm MFTs) | yes | yes | — |
| Hardware H.264 | `videotoolbox_enc` | — | — | yes |

Encoder preference: a hardware module if it opens and produces baseline H.264 without B-frames; otherwise `x264`
(`preset=veryfast`, `ultrafast` if CPU-bound). The module and options actually used are always logged.

## Frame source

### How the player window renders

- `MainWindow` creates one persistent `PublishWindow` (`mainwindow.cpp:402`). Its central widget is `PublishGLFrame`, a
  `QOpenGLWidget`. Closing the window hides it (`windowVisible(false)`).
- `PublishGLFrame::paintGL()` runs on the **GUI thread**. It draws the active `PublishGLRenderer` and then the
  `OverlayRenderer`. Everything the TV shows is in this one `paintGL`.
- Painting is **on demand** (`updateWidget()` → `update()`); a static map may not repaint for minutes.
- Video maps: `VideoPlayerGLVideo` renders on VLC's thread into its own context with a five-FBO ring, and the player-side
  renderer samples the newest FBO inside `paintGL`. Each new video frame triggers `update()`. Capturing the finished
  frame includes video maps at no extra cost.
- GL: macOS 4.1 Core; Windows and Linux use Qt's default context (and `opengl32sw` as a Windows fallback). No
  multisampling. `AA_DontCheckOpenGLContextThreadAffinity` stays.
- `QOpenGLWidget` draws into `defaultFramebufferObject()` in device pixels; when `paintGL` returns it holds the finished
  frame.

### Capture

A hook at the **end of `PublishGLFrame::paintGL()`**, after the overlays, only while sharing:
`StreamCaptureGL::captureGL()`.

1. Rate limit: capture only if at least 1/30 s has passed.
2. `glBlitFramebuffer` from `defaultFramebufferObject()` into a capture FBO at the stream size, with `GL_LINEAR`, and the
   Y coordinates swapped to flip the image. If samples > 0, resolve at the same size first.
3. `glReadPixels` into one of two PBOs, then `glFenceSync`.
4. Check the other PBO's fence with `glClientWaitSync(..., 0)`. If signalled: map, `memcpy` into a pooled frame, unmap,
   hand off. If not: skip. **Never wait on the GPU.**
5. Rebind `defaultFramebufferObject()`.

Milestone 2 adds an RGBA→I420 shader in the blit (3 MB per 1080p frame instead of 8 MB, and no CPU conversion). A
worker thread with a shared GL context doing the map is a fallback, used only if measurements require it. Below GL 3.2,
or on `opengl32sw`, sharing goes to Error with "Sharing needs OpenGL 3.2".

### Static picture, resize, monitors, minimise, close

- **Static picture:** a worker-thread pacer sends 30 fps and repeats the last frame.
- **Resize:** the stream size is fixed while the encoder runs; the blit fits the window inside it, with black bars.
  After resizing stops (1 s debounce), an aspect change over 2 % restarts the encoder at the new size.
- **Monitor change:** a DPR change arrives as `resizeGL`. If Qt rebuilds the context, `PublishGLFrame::cleanup()` (on
  `aboutToBeDestroyed`) calls `StreamCaptureGL::cleanupGL()`, and the next `initializeGL` rebuilds its objects.
- **Minimised or hidden:** no paints. The stream holds the last frame, and the share panel says "Player window hidden:
  viewers see the last picture". Sharing continues.

### Interfaces

```cpp
struct StreamFrame { QSize size; int stride; StreamPixelFormat format; qint64 captureTimeUs; /* pooled buffer */ };
// StreamPixelFormat_RGBA8 now; StreamPixelFormat_I420 after M2

class IStreamFrameSink { public: virtual ~IStreamFrameSink() = default;
    virtual void pushFrame(std::shared_ptr<const StreamFrame> frame) = 0; };      // thread-safe, never blocks

class IStreamFrameSource { public: virtual ~IStreamFrameSource() = default;
    virtual bool startCapture(const QSize& maxStreamSize) = 0;   // GUI thread
    virtual void stopCapture() = 0;
    virtual QSize streamSize() const = 0;
    virtual void setFrameSink(IStreamFrameSink* sink) = 0; };
```

`PlayerWindowFrameSource` is the first implementation; the future Program compositor replaces it with no encoder change.

## Encoder

### Input: `libvlc_media_new_callbacks` + Y4M + `rawvid` (chosen); legacy `imem` as fallback

- DMHelper writes a `YUV4MPEG2 W.. H.. F30:1 Ip A1:1 C420jpeg` header, then `FRAME\n` + I420 planes per frame.
- The media's `read` callback blocks on a condition variable until the pacer has a frame, wakes every ~100 ms to check
  the stop flag, and returns 0 (end of stream) on stop. `rawvid` stamps frames from the frame count, so the pacer must
  send exactly 30 fps.
- Legacy `imem` (`imem-get` and the other callbacks passed as pointer strings) is the fallback only if A adds measurable
  delay through read-ahead. It has known hang reports on stop.
- Variant A2 for milestone 1 if useful: raw RGBA without a header (`rawvid-chroma=RV32` plus size and fps options), with
  `swscale` converting inside `transcode`.
- Each method gets 50 start and stop cycles with a thread and handle count check.

### Chain (VLC 4 syntax)

```
#transcode{vcodec=h264,venc=<x264|qsv|mft|videotoolbox>{...},vb=<kbps>,fps=30,width=W,height=H,acodec=none}
  :udp{dst=127.0.0.1:<port>}
```

- x264: `profile=baseline`, `preset=veryfast`, `tune=zerolatency`, `keyint=60`, `min-keyint=60`, `bframes=0`, CBR via
  `vbv-maxrate`/`vbv-bufsize`, plus `nal-hrd=cbr` if offered. Option names are read from the plugin and logged.
- Latency: lowest `sout-mux-caching`, smallest input caching, `--no-sout-audio`. Each setting is measured.
- Presets: 720p (1280×720 box, 2.5 Mbps) and 1080p (1920×1080 box, 4 Mbps). The size fits the window's aspect, with even
  numbers. Bitrate is adjustable.
- Fallback transport: `#rtp{dst=127.0.0.1,port=<port>,mux=ts}` → MediaMTX `udp+rtp://` (needs `rtpSDP`, so it is only
  used if TS over UDP proves unreliable).
- **Separate instance:** the encoder has its own `libvlc_instance_t` and media player, not `DMH_VLC`'s. It uses
  `--no-reset-plugins-cache --plugins-cache`, the same as `DMH_VLC`.
- **Audio hook:** `StreamEncoderSettings::audioCodec` with only `StreamAudioCodec_None`; one marked place in the chain
  builder for `acodec=opus` later. No audio code.

### Interfaces

```cpp
struct StreamPublishTarget { StreamTransport transport;   // StreamTransport_UdpMpegTs, StreamTransport_UdpRtp; later _Srt, _Whip
                             QString host; quint16 port; QString streamId; QString passphrase; };
class IStreamPublisher { public: virtual ~IStreamPublisher() = default;
    virtual StreamPublishTarget target() const = 0; virtual QString viewerUrl() const = 0; };
class IStreamEncoder  { public: virtual ~IStreamEncoder() = default;   // no libvlc types in the header
    virtual bool start(const StreamEncoderSettings&, const StreamPublishTarget&) = 0;
    virtual void stop() = 0;                     // asynchronous; never blocks the caller
    virtual IStreamFrameSink* frameSink() = 0; };
// The QObject implementation emits started(QString encoderDescription), failed(QString), stopped().
```

`LocalMediaMtxPublisher` gives `udp+mpegts` on `127.0.0.1:<port>` and the LAN URL. A later `RemoteMediaMtxPublisher`
gives SRT or WHIP.

## Threading

| Thread | Work | Must never |
|---|---|---|
| GUI (also runs `paintGL`) | `captureGL` (blit, PBO read, non-blocking fence check, one `memcpy`, one-slot latest-frame swap); UI; `QProcess` signals; async API polling | Wait on a fence, a VLC lock, the encoder or the network |
| Stream worker (`QThread`) | 30 fps pacer (steady clock, drift-corrected); repeat last frame; RGBA→I420 until M2; 2-slot queue to VLC; encoder start and stop | Touch Qt GUI objects |
| VLC input thread | `read` callback: wait ≤ ~100 ms, check the stop flag, return 0 on stop | Touch Qt objects (queued signals only) |
| VLC encoder, mux and output | `transcode`, encoder, `mux_ts`, `udp` | — |

- Backpressure: the queue holds 2; the pacer replaces the oldest; drops are counted and logged once a second when non-zero.
- Stop order: source stops capturing → worker sets the stop flag, `libvlc_media_player_stop_async`, waits ≤ 2 s for
  stopped, releases the player and instance → MediaMTX stops. At app exit the GUI waits at most `QThread::wait(3000)`,
  then logs and exits anyway. This happens before `DMH_VLC::Shutdown()`.
- Worker results reach the encoder as queued messages and can arrive after a restart. They carry the session's unique
  id, never its address: a new session can reuse the freed one's address, and the old "stopped" message would then make
  DMHelper free a session that libvlc is still reading (crash 0xC0000005 / signal 11, smoke check `stream_encoder_cycles`).
- Each session holds its own reference to the shared libvlc instance. When a stop at app exit is abandoned after 3 s (for
  example while libvlc is still loading its plugins), the worker can outlive `releaseSharedInstance()`.

## MediaMTX

### Pin

**v1.22.1** (2026-12-03). Assets: `mediamtx_v1.22.1_windows_amd64.zip` (also used on Windows ARM64, B2),
`..._darwin_amd64.tar.gz`, `..._darwin_arm64.tar.gz`, `..._linux_amd64.tar.gz` (Linux deferred, K24). Each archive's
SHA-256 is pinned in `cmake/MediaMTX.cmake`, taken from the release's `checksums.sha256` and checked with
`gh attestation verify --repo bluenviron/mediamtx`. MIT licence (© 2019 aler9).

### Generated config (verified key names at v1.22.1)

Written by `MediaMtxConfig` to `AppDataLocation/mediamtx/mediamtx.yml` on every start; never edited by users.

```yaml
logLevel: info
logDestinations: [stdout]
api: true
apiAddress: 127.0.0.1:<free localhost port>
metrics: false
pprof: false
playback: false
rtsp: false
rtmp: false
hls: false
srt: false
moq: false
webrtc: true
webrtcAddress: :<HTTP port, default 8889>
webrtcEncryption: false
webrtcLocalUDPAddress: :<ICE port, default 8189>
webrtcLocalTCPAddress: :<ICE port, default 8189>
webrtcIPsFromInterfaces: false
webrtcAdditionalHosts: [<chosen LAN IP>]
webrtcICEServers2: []
authMethod: internal
authInternalUsers:
  - user: any
    pass:
    ips: ['127.0.0.1', '::1']
    permissions:
      - action: api
  - user: any
    pass:
    ips: []
    permissions:
      - action: read
        path: table
paths:
  table:
    source: udp+mpegts://127.0.0.1:<free local UDP port>
```

To confirm in the spike: `udp+mpegts` bound to `127.0.0.1`; H.264 from a UDP TS source reaches WebRTC readers; no
`publish` permission is needed for a pulled source; the reader page is at `http://<ip>:<port>/table` and autoplays
(video only); the config path is passed as the only argument (`mediamtx <path>`). If ICE fails with
`webrtcIPsFromInterfaces: false`, use `true` with `webrtcIPsFromInterfacesList: [<chosen interface>]`.

### Sidecar lifecycle

- **Start** (only when sharing starts): stale PID cleanup (kill only if the PID's executable is our bundled `mediamtx`);
  port check on HTTP and ICE ports ("Port 8889 is already in use. Change it in Options › Network sharing."); write the
  config; `QProcess` start; PID file `AppDataLocation/mediamtx/mediamtx.pid`; stdout and stderr to the log line by line
  as `[MediaMTX]`.
- **Ready:** `GET /v3/info` every 200 ms, 10 s timeout → start the encoder → poll `GET /v3/paths/get/table` until the
  path is ready → **Live**.
- **Stop:** encoder first, then `terminate()`, 2 s, `kill()`; remove the PID file. The same on app exit. If the
  process is still running 2 s after the kill, the state is Error ("did not stop when told to"), not Stopped, and the
  PID file stays so the next start tries to end it. Seen on Windows on ARM (2026-12-31): the emulated x64 MediaMTX
  ignored the kill with one thread stuck in the system, kept its ports, and only a restart ended it.
  - The asynchronous stop never waits on the GUI thread: a timer kills after the grace time and reports after a second
    one; the process's `finished` signal stops it.
  - Once reported stuck, the exit stop (`stopBlocking`) only kills again, without waiting. The runner's destructor
    waits the grace time once, then leaves a still-running `QProcess` to the system (its own destructor would wait
    again).
- **Handles (Windows):** `QProcess` starts the child with handle inheritance on, so DMHelper's own standard handles are
  made non-inheritable for the duration of each start (`StandardHandleInheritanceBlock` around `QProcess::start`, which
  creates the process) and set back afterwards. Otherwise a MediaMTX that outlives DMHelper keeps the parent's pipes
  open (under ctest, ctest waits for them until its timeout).
- **Crash while live:** Error, "MediaMTX stopped unexpectedly", **Restart**.
- Binary location: Windows `<app>/mediamtx/mediamtx.exe`; macOS `DMHelper.app/Contents/Helpers/mediamtx`; Linux
  AppImage `usr/bin/mediamtx` (deferred).

### Network address

Rank `QNetworkInterface::allInterfaces()`: up, running, not loopback, with IPv4. Private ranges first. Virtual adapters
last, by type and by name or `humanReadableName` (vEthernet, Hyper-V, WSL, VirtualBox, VMware, docker, br-, veth, tun,
tap, utun, wg, tailscale, ZeroTier, NordLynx, OpenVPN, Cisco, GlobalProtect). If several real candidates remain, the DM
picks one, and the choice is stored by interface name. URL: `http://<ip>:<HTTP port>/table`.

## UI (milestone 3)

`.ui` files are created and changed by the user in Qt Designer, with these names:

- `publishbuttonribbon.ui`: a checkable tool button `btnShareNetwork` next to "Player's Window", and a label
  `lblShareState`.
- `networkshareframe.ui` (new, a popup panel): `lblStatus`, `editAddress` (read-only), `btnCopy`, `btnQrCode`,
  `lblViewerCount`, `listViewers`, `btnRemoveViewer`, `btnRestart`, `frameFirewallNote` with `btnFirewallNoteOk`.
- `shareqrdialog.ui` (new): `lblQrCode` (large), `lblAddress`, button box.
- `optionsdialog.ui`: a group "Network sharing" with `spinShareHttpPort`, `spinShareIcePort`, `cmbShareAdapter`,
  `cmbShareQuality`, `cmbShareFrameRate` (30/60, added 2026-12-05), `spinShareBitrate`, `chkShareDebugClock`.
  Defaults (user decision 2026-12-05): 1080p, 60 fps, 10 Mbps. The full checklist is in `todos`.

States: Off, Starting, Live, Error. Viewers: `GET /v3/webrtc/sessions/list` every 2 s, filtered to `state == read` and
`path == table`; Remove → `POST /v3/webrtc/sessions/kick/{id}`. A closed tab can stay listed for about 20 s, which is
expected. The first-use note explains the firewall prompt that appears for **MediaMTX** and lists 8889 TCP and 8189
UDP and TCP (private networks).

## Packaging and CI

- `cmake/MediaMTX.cmake`: pinned version and SHA-256s; `file(DOWNLOAD ... EXPECTED_HASH SHA256=...)` at configure time;
  POST_BUILD copies the binary and `LICENSE` next to the executable (Windows `mediamtx/`). On macOS the binary goes to
  `Contents/Helpers/` and is ad-hoc signed there, and the licence goes to `Contents/Resources/mediamtx-LICENSE`: Xcode's
  signing step rejects anything in `Helpers` that isn't signed code.
  `-DDMH_MEDIAMTX_ARCHIVE=<path>` allows offline builds. Enabled on Windows and macOS; Linux stays off until K24.
- Windows (`dmh-build-windows.yml`, both matrix legs; `buildanddeploy_msvc64_cmake.ps1`,
  `buildanddeploy_msvcarm64_cmake.ps1`): copy `mediamtx/` into `packages/com.dmhelper.app/data/`; a smoke step runs
  `mediamtx --help` or checks the version.
- macOS (`dmh-build-mac.yml`, `buildanddeploy_macos*_cmake.sh`): copy to `Contents/Helpers/mediamtx`, `chmod +x`. The
  existing ad-hoc `codesign --force --deep --sign -` covers it.
- Linux: no changes until K24 is fixed.

## Licensing

| Component | Licence | Action |
|---|---|---|
| DMHelper | GPLv3 or later | — |
| libvlc and most plugins (incl. the added `stream_out_*` and `mux_ts`) | LGPLv2.1+ | — |
| `x264` plugin (libx264 linked in) | GPLv2 or later | Compatible with GPLv3+. No conflict. |
| MediaMTX | MIT | Ship `LICENSE` next to the binary; add to notices |
| Nayuki qrcodegen (C++) | MIT | Keep its header; add to notices |

No third-party notices file exists yet. Add `THIRD-PARTY-NOTICES.txt` (shipped with the app) covering VLC, x264,
MediaMTX and qrcodegen. H.264 is patent-encumbered; this is the same position VLC takes and is not a licence conflict.

## Risks and how milestone 1 retires them

| Risk | Milestone 1 action | Stop condition |
|---|---|---|
| Added plugins fail to load the chain | Smoke check `stream_vlc_modules` and the manual VLC check above | Yes, if they cannot be made to work |
| Delay ≥ 1 s | Debug ms clock on the player window; photograph the TV and a phone together; tune caching one setting at a time. Estimate ≈ 0.3–0.4 s | Yes |
| Visible player window frame drop | Frame-time logging (`DMH_DEBUG_OPENGL_FRAME_START`) off and on, with and without a video map; CPU and GPU | Yes |
| `stop` hangs or leaked threads (libvlc 4 dev) | 50 cycles per input method, thread and handle counts | Yes |
| VLC read-ahead delay | Measure A and B | Leads to B |
| Hardware encoders ignore baseline/no-B-frames or add delay | Try each; check in the browser's `webrtc-internals` | No (x264 fallback) |
| iOS Safari over plain `http://` | iPhone test | Yes, report before any HTTPS work |
| ICE with `webrtcIPsFromInterfaces: false` | Wi-Fi to wired; PC with VPN or WSL adapters | No (interface list fallback) |
| Windows ARM64 MediaMTX under emulation | Measure CPU on the ARM64 dev machine | No |
| Linux (K24) | Not measured until K24 is fixed | Linux only |

## Testing

- **Smoke checks** in `SmokeTestRunner` (CTest `health-resources`, like `data_install_*`): `stream_config_*`,
  `stream_interface_rank_*`, `stream_url_*`, `stream_sidecar_*` (fake process runner: ready, timeout, port in use, crash
  and restart, stale PID with another executable not killed), `stream_vlc_modules`.
- **Manual (user, with devices):** browser matrix over plain HTTP (iPhone Safari, iPad Safari, Android Chrome, Windows
  Edge/Chrome, macOS Safari, Linux Firefox); delay with the debug clock; four viewers; video map playing; repeated start
  and stop; quit while sharing; MediaMTX killed externally; Wi-Fi reconnect; window resized, moved, minimised.
