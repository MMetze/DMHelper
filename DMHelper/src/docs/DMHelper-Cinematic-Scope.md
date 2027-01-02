# DMHelper Cinematic Direction — Scope

## Vision and positioning

DMHelper becomes the cinematic VTT: the DM directs a show, and the player screen is the stage. It competes on how the table looks and sounds, not on notes, rules automation or feature count.

Three principles decide every feature in this scope:

1. **The player screen always looks finished.** No raw UI, no half-edited state, no hard cut unless the DM chooses one.
2. **Spontaneous first, prepared second.** Any change at the table is one click or one key with sensible defaults. Prepared flows are an optional layer on top, never a prerequisite.
3. **The DM always knows what is live.** What players see and what the DM is editing are never confused.

| In scope | Out of scope |
| --- | --- |
| Scenes that unify maps and combats | Notes and wiki parity with Obsidian or Atlas |
| Transitions, cues and prepared flows | Broad rules automation |
| Audio mixing, fades and ducking | Player-controlled tokens and online character sheets |
| Preview/Program publishing with clear live indicators | Mobile builds (Android, iOS) |
| One-way sharing of the player screen, local network first | YouTube playback |

## Core data model: the Scene

A Scene replaces both Map and Combat as the single unit the DM prepares, previews and publishes. Combat becomes a mode of a scene, so starting a fight never changes what players see unless the DM wants it to.

| Object | What it holds | Replaces |
| --- | --- | --- |
| Scene | Layers, tokens, fog, audio bed, shots, optional encounter, default transition | Map and Combat entries |
| Layer | Image, video, overlay, effect or tint, with opacity and visibility | Current map layers |
| Shot | A named camera framing (position, zoom, rotation) plus layer visibility | New |
| Encounter | Combatants, initiative, HP; attached to one scene, toggled on and off | Combat's battle data |
| Audio bed | Music and ambience tracks with levels for this scene | Soundboard per map |
| Cue | Timed actions plus a transition (see the next section) | New |
| Flow | An ordered list of cues for a session or scene | New |

```mermaid
flowchart RL
    subgraph Flow["Flow (optional)"]
        C1["Cue: go to scene or shot"]
        C2["Cue: fade the music"]
        C3["Cue: reveal fog region"]
    end
    subgraph Scene["Scene (replaces Map and Combat)"]
        L["Layers: image, video, overlay, tint"]
        T["Tokens and fog: positions and reveals"]
        S["Shots: named camera framings"]
        A["Audio bed: music and ambience levels"]
        E["Encounter: combat mode, toggled on/off"]
        D["Default transition: used by Take"]
    end
    Flow -- uses --> Scene
```

Deleting a flow never changes a scene, so a DM who never prepares cues loses nothing.

Migration rules:

- Each existing map becomes a Scene with one default Shot.
- Each existing combat becomes an Encounter on the Scene of its map; a combat without a map gets an empty Scene.
- The campaign file format gets a new major version. Older files migrate on open, and the original is kept as a backup.
- The AI DM app's DMHelper export targets the Scene schema directly, so that exporter is written once.

## Transitions and cues

Transitions work in two tiers: one-key spontaneous takes that need zero setup, and prepared flows that are built by recording what the DM already does. Anything done spontaneously can be saved as a cue; no cue is ever required.

**Release test:** a first-time user crossfades from one map to another, with its music, within 60 seconds of opening the app and without opening a settings dialog.

### Tier 1: spontaneous at the table

- **Take.** Select any scene, shot or image in the tree and it loads into Preview. Press Take (Space or the big button) and it transitions to the players.
- **Default transition.** Crossfade, 1 second, set globally and overridable per scene.
- **Transition strip.** Four buttons always visible: Cut, Crossfade, Fade through black, Slow fade. One duration slider. A held number key picks a transition for the next Take only.
- **Audio follows video.** On by default: the scene's audio bed crossfades over the same duration as the picture.
- **Always-on actions.** Blackout (fade to black and fade audio), Back to live, Duck music while held.
- **Fog with style.** Fog reveals fade in over a short, configurable time instead of popping.
- **Stretch: manual T-bar.** A slider the DM drags to perform a transition by hand, like a vision mixer.

### Tier 2: prepared flows

- **Cue.** A list of actions, each with a start offset and a duration. Actions: go to scene or shot, transition, play, stop, fade or set audio level, duck, reveal a named fog region, show or hide a layer, show a handout, title card, start or end an encounter.
- **Flow.** An ordered list of cues. Go fires the next cue. A cue can auto-continue after the previous one finishes or after a set delay.
- **Record, don't fill in forms.** "Capture as cue" saves the current Preview, audio levels and transition as a cue. Editing a cue opens the same controls the DM uses live.
- **Camera moves.** A transition between two shots of the same scene animates the camera: pan, zoom and rotate with easing.

### Timing engine rules

- One clock drives every animated property: layer opacity, camera, fog alpha and audio gain.
- Transitions render on the player window's vsync, with eased curves and equal-power curves for audio.
- Firing a new take mid-transition retargets from the current state; nothing snaps.
- The next scene pre-rolls in Preview, so video maps are already decoding when the take starts.

## Publish awareness: Preview and Program

The DM view adopts the broadcast model: Program is what players see now, Preview is what the DM is looking at or editing. A tally colour on the DM view's border and the tree always shows which one the DM is in.

| State | When | DM view signal | Tree signal |
| --- | --- | --- | --- |
| Live | DM view shows the Program scene; edits go straight to players | Red border and a LIVE badge | Red dot on the scene |
| Preview | DM view shows a scene that is not published | Green border and a PREVIEW badge | Green outline on the scene |
| Blind edit | DM edits the live scene while players see a frozen frame | Amber border and a BLIND badge | Red dot with a pause mark |
| Transitioning | A take is in progress | Red border with a progress bar | Both scenes marked |
| Blackout | Players see black | Black badge on the Program monitor | None |

Controls, always visible in one strip:

- **Program monitor.** A live thumbnail of the real player output, including transitions in progress and the remote viewer count.
- **Take.** Transitions Preview to Program with the selected transition (Space).
- **Cut.** Same, instantly.
- **Back to live.** Jumps the DM view to the published scene and shot, with no change for players.
- **Blind edit.** Freezes the player frame so the DM can rearrange the live scene, then Take commits the changes with a transition.
- **Blackout.** Fades the stage and audio to black; pressing it again restores Program.

The DM view itself is never encoded or sent anywhere, so the wrong window cannot be shared by accident.

## Audio

Audio moves to a small mixer with three buses (Music, Ambience, Effects) feeding a master. That makes smooth fades, ducking and one clean mixed output for online sharing possible.

- **Buses.** One fader, mute and solo per bus in the DM view, plus a master fader.
- **Scene audio beds.** Each scene carries music and ambience tracks with levels. Playlists loop gaplessly or shuffle.
- **Crossfades.** Equal-power curves, driven by the same clock as the picture.
- **Ducking.** Effects and stingers lower music by a set amount while they play. A held key ducks music while the DM speaks.
- **Stingers.** One-shot sounds on soundboard buttons or in cues, with optional ducking.
- **Mixed output.** The master mix is available as one stream for the online encoder.

Engineering note: libvlc stays the video decoder. Music and ambience mixing should move to a dedicated mixer such as miniaudio or Qt Multimedia, because stepping libvlc player volumes on a timer makes smooth fades and a single mix for streaming hard. This is an open question until a spike confirms it.

## Online sharing: one-way Program stream

DMHelper streams its finished Program output (picture and audio mix) as WebRTC video to players' browsers. Players open a link, with no account, no install and no Discord. Every cinematic feature then works remotely on the day it ships, because players see exactly what the TV shows.

The first release keeps it simple: the DM's PC hosts the stream, and anyone on the same network opens a local address. Internet access through a self-hosted relay comes next.

**Decision: the stream duplicates the published player window exactly.** Whatever the player window shows, including the initiative order when it is displayed, appears in the stream. Nothing is added to or removed from the stream.

| Option | How it works | For | Against |
| --- | --- | --- | --- |
| **A. Stream the Program output (recommended)** | Encode the player window and audio mix, publish over WebRTC, players watch in a browser | Pixel-identical to the table; video maps and transitions free; trivial browser client; one-way by nature | Needs an encoder and a relay; resolution fixed by the stream |
| B. Sync scene state | Send scene data and assets; a browser client re-renders | Low bandwidth after assets load; sharp at any size | Rebuilds the renderer in WebGL, so the moat is built twice and drifts |
| C. Hybrid | A + a data channel for extras such as full-resolution handouts | Best of both later | More moving parts; only worth it after A works |

### How option A works

- **Watch with WHEP.** WHEP is the standard one-HTTP-request way to play a WebRTC stream, and WHIP is the same for publishing (an option for the later relay). A browser plays WHEP with built-in WebRTC and no plugins. ([RFC 9725](https://datatracker.ietf.org/doc/html/rfc9725), [WHEP example](https://dev.to/masonwritescode/ship-a-go-live-button-browser-whip-publishing-with-mediamtx-no-sdks-4kfp))
- **Encoder in DMHelper: libvlc only.** DMHelper already ships libvlc, so a separate libvlc instance takes the player window frames as raw input, encodes H.264 without B-frames, and sends them on. No new media library is added. Acceptance checks: under 1 second of delay, no visible frame-rate drop on the player window, reliable start and stop, all needed modules in the shipped build, and no licence conflict.
- **Local publishing path.** When MediaMTX runs on the DM's PC, libvlc sends MPEG-TS over UDP on localhost and MediaMTX reads it as the stream's source, converting it to WebRTC for viewers. The publish transport sits behind one interface, so SRT or WHIP can be used for the self-hosted relay later.
- **Relay.** One upload from the DM, fanned out by a relay, so upload does not grow with player count. The relay is configuration, not code: the same publisher works with the relays below.

```mermaid
flowchart LR
    subgraph PC["DM's PC: DMHelper"]
        DMV["DM view<br/>(never encoded or sent)"]
        COMP["Program compositor<br/>scene + transitions"]
        TV["Player window (TV)<br/>in the room"]
        MIX["Master audio mix<br/>music, ambience, FX"]
        ENC["Encoder (libvlc)<br/>H.264, MPEG-TS"]
        COMP --> TV
        COMP --> ENC
        MIX --> ENC
    end
    ENC --> RELAY["Relay<br/>MPEG-TS in, WebRTC (WHEP) out<br/>MediaMTX: DM's PC now, VPS or Pi next"]
    RELAY --> P1["Remote player 1 (browser)"]
    RELAY --> P2["Remote player 2 (browser)"]
    RELAY --> P3["Tablet at table (browser)"]
```

The TV and the stream share one compositor, so remote players see the same frames as the table; the DM view has no path out.

| Relay | Where it runs | Cost | Fits |
| --- | --- | --- | --- |
| MediaMTX on the DM's PC | Bundled single executable on Windows, macOS or Linux | Free | First release: anyone on the same network (phones, tablets, PCs) |
| MediaMTX on a VPS or Raspberry Pi | DM's own server with ports open | Hosting only | Decided next step: internet play for DMs who self-host |
| Cloudflare Realtime or Stream | Managed | Realtime: 1,000 GB a month free, then $0.05 per GB | Not planned; reconsider only if self-hosting proves too hard for most DMs |

Sources: [MediaMTX](https://github.com/aler9/mediamtx), [Cloudflare Realtime pricing](https://developers.cloudflare.com/realtime/sfu/platform/pricing/), [Cloudflare Stream WebRTC](https://developers.cloudflare.com/stream/webrtc/).

Rough scale, assuming about 3 Mbps per viewer: a 4-hour session with 5 remote players is about 27 GB of egress.

### First release: hosted on the DM's PC

The DM's PC runs the stream server itself, so the first release needs no internet and no outside service. Players outside the network cannot connect until the self-hosted relay step ships.

1. The DM presses Share on network. DMHelper starts the bundled server and shows one address, for example `http://192.168.1.20:8889/table`.
2. A Copy button puts the address on the clipboard to paste into the group chat. A QR code on the Program monitor does the same for phones at the table.
3. Anyone on the same network opens the address in a browser on a phone, tablet or PC, and taps once to start audio.
4. The DM sees each viewer in a list and can remove one. Viewers can only watch.

Requirements:

- **Right address.** Use the PC's real LAN adapter and skip VPN, WSL and other virtual adapters. If several remain, the DM picks one from a menu.
- **Stable address.** Same port and path every session, so a saved link keeps working while the PC's IP stays the same. The port is configurable.
- **Firewall.** First use explains the Windows or macOS firewall prompt, and a Test button checks the port is reachable.
- **Plain HTTP on the LAN.** Watching needs no camera or microphone, so no certificate should be needed. Confirm on iOS Safari in the first spike.
- **Optional room PIN.** Off by default; on for shared networks such as a game store or club.
- **Server choice.** Bundle MediaMTX as a sidecar process first. Embedding a WHEP server in DMHelper with libdatachannel is the fallback if bundling causes trouble.

Latency target: under 1 second, so the stream stays in step with the TV and the DM's voice.

## Removals and cuts

YouTube playback is removed; the other cuts are proposed to free time for the cinematic work.

| Item | Status | Why | Handling |
| --- | --- | --- | --- |
| YouTube video and audio playback | Decided: remove | Broken, and depends on a service DMHelper does not control | Scenes that reference a YouTube URL open with a placeholder asking for a local file |
| Android and iOS build pipelines | Proposed: freeze | Cinematic play needs a desktop driving a TV; mobile viewers are covered by the browser stream | Keep Windows, macOS and Linux pipelines; all three are officially supported |
| Full UI framework rewrite (QML or Dear ImGui) | Proposed: drop | Too large; most value is in the DM control strip | Restyle only the surfaces this scope touches |
| New rulesets and rules automation | Proposed: maintain only | Not where DMHelper wins | Keep existing rulesets, including Daggerheart |
| Notes and wiki features | Proposed: maintain only | Obsidian and Atlas own this | Consider a Markdown import later |

## Phased roadmap

Five phases ship in order, and each closes only when its gate passes at a real table. Spontaneous takes land in phase 2.

| Phase | Scope | Gate |
| --- | --- | --- |
| 1. Scene model and clean-up | Remove YouTube, freeze mobile pipelines, unify maps and combats into Scenes. Migrate v3 campaign files on open with a backup; the AI DM export targets Scenes. | Every community test campaign opens and plays as it did in v3.9 |
| 2. Preview, Program and takes | Tally states, Program monitor, Take, Cut, Back to live, Blind edit, Blackout. Transition strip with a default crossfade; audio follows video; fog reveals fade. | The 60-second test passes, and a full Modraness session runs on it |
| 3. Audio mixer | Music, Ambience and Effects buses with a master; equal-power crossfades. Ducking, a hold-to-duck key, stingers, and one master mix for the encoder. | Fades have no audible steps, and ducking works live at the table |
| 4. Sharing on the local network | libvlc encoder for the player window; the DM's PC hosts the stream. Copyable LAN address and QR code; internet through a self-hosted relay comes next. | Four phones, tablets or PCs on the network follow under 1 s delay |
| 5. Cues and flows | Capture as cue, flows with Go and auto-continue, shots and camera moves. Title cards, timed fog reveals and handouts inside cues. | A prepared session opening runs on a single Go press |

Online sharing comes before prepared flows because it needs the Program output and master mix from phases 2 and 3. Spontaneous takes already deliver most of the cinematic value, so flows can wait.

## Risks and open questions

The biggest risk is the Scene migration, because every later phase depends on it and it touches existing campaigns. The biggest scope risk is the cue system growing into a timeline editor.

| Risk | Impact | Mitigation |
| --- | --- | --- |
| Scene migration breaks existing campaigns | Users lose trust; Discord support load | Collect real campaign files from the community as a migration test suite; keep backups on open |
| Cue system grows into a timeline editor | Simplicity lost; the 60-second test fails | Keep the release test as a gate; cues are recorded, not authored on a timeline |
| Two video maps crossfading at 4K | Dropped frames during the very moment meant to impress | Pre-roll in Preview; measure on mid-range GPUs; fall back to fade through black |
| Encoding while rendering on the DM's PC | Stutter on the TV and the stream | Separate libvlc instance off the render thread; hardware encoder module where the libvlc build has one; cap the stream at 1080p30, with a 720p preset |
| Self-hosting is too hard for many DMs | Internet play stays a niche feature | Ship a ready MediaMTX config and a step-by-step guide for a VPS and a Raspberry Pi |
| Music licensing when streaming | DMs streaming tracks they cannot share | Note in the docs; ship CC-licensed starter audio |

Decisions:

- [x] The internet relay after the local-network release is self-hosted MediaMTX (VPS or Raspberry Pi). No managed relay is planned.
- [x] The stream duplicates the published player window exactly. If the initiative order is shown there, it appears in the stream; nothing is stream-only or hidden from the stream.
- [x] Linux is officially supported, alongside Windows and macOS.

Open questions (left open for now):

- [ ] Does a spike confirm moving music and ambience mixing off libvlc?
- [ ] Does the new file format keep a reader for v3 files indefinitely, or for one major version?