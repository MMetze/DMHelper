---
feature_slug: viewer-identity
spec_path: DMHelper/src/dev/specs/viewer-identity.md
created: 2026-12-23
designer_model: opus
arch_review_required: true
arch_review_model: opus
arch_review_reason: New GL drawing (ping name labels) in PublishGLBattleRenderer, and changes across battle, campaign (character player values) and the UI shell.
pre_impl_arch_review_requested: false
supersedes: null
status: implemented   # all chunks done 2026-12-24, awaiting the user's device test; approved by the user 2026-12-24; revised 2026-12-23 with the user's answers (trust on the LAN, player stored in the character's `player` field, all PCs from all parties, one player per PC, Claude edits networkshareframe.ui)
---

# Summary

Stage 2 of viewer interaction ([stage 1 plan](viewer-interaction.md)). Viewers of Share on network can **join as a
player**: they enter a name and pick one of the campaign's PCs (every party, no NPCs). There is no acceptance step: the
LAN is trusted (user, 2026-12-23). Each PC has one player at a time. The player's name is stored in the character's
existing `player` template value, which suggests the PC next time. The share panel lists players as "Name (PC)", the
DM can remove or forget them, colours follow the PC, and pings show the player's name. Watching and anonymous pings
are unchanged. Stage 4 (moving your own tokens) builds on the viewer → PC link.

The design is in the [spec](../specs/viewer-identity.md) (decisions D1–D9, all settled).

**Subsystems touched:**
- the table server (protocol, server, a new PC list helper, a new campaign link) and the viewer page
- campaign data: the shipped Daggerheart character template gains `player`; characters' `player` values are written
  on join/forget (no C++ serialisation change)
- the UI shell: `NetworkShareFrame` (+ `.ui`, Claude edits it), `MainWindow` wiring
- battle and the player window: `PingGraphicsItem`, `PublishGLRenderer`/`PublishGLBattleRenderer`, `BattleFrame`,
  `RemoteInputRouter`, `PublishGLFrame`, `PublishWindow`
- `SmokeTestRunner`, CMake, the user guide

Per CLAUDE.md, agents perform no Git actions. The `branch` fields follow the schema; the human handles branches.

# Architectural Risk Assessment

- Trigger 1: **Hit** — ping name labels add a text texture drawn in `PublishGLBattleRenderer::paintPingsGL`. No new
  threads.
- Trigger 2: Not hit — no `Layer` subclass is added or changed.
- Trigger 3: Not hit — no `createOutputXML`/`internalOutputXML`/`inputXML`/`postProcessXML` code changes. The player
  name is an existing template value; the Daggerheart template gains the same attribute the other templates have.
  (An older build reading a Daggerheart character with `player` ignores the attribute it doesn't know.)
- Trigger 4: **Hit** — battle (ping labels), campaign (character values written from the network) and the UI shell
  (share panel).
- Trigger 5: Not hit — extends stage 1's table-server subsystem; no new subsystem or feature flag.

`arch_review_required = true`, `arch_review_model = opus`, `pre_impl_arch_review_requested = false` (the approach
follows stage 1's patterns; tokens and campaign-format changes were dropped with the user's answers).

# Chunks

## Chunk 1: Identity messages in the protocol

- **id**: protocol-identity
- **summary**: Add `join`, `leave`, `pcs`, `identity` and `welcome.joinable` to `TableProtocol`, with validation.
- **dependencies**: []
- **branch**: agent/work/protocol-identity
- **files_to_modify**:
  - DMHelper/src/tableprotocol.h / DMHelper/src/tableprotocol.cpp — enum values `TableMessageType_Join`, `TableMessageType_Leave`; `TableMessage` gains `name` and `pcId`; `TableIdentityState_None`/`_Joined`; `TablePcEntry {id, name, party, player, playedBy}`; `buildPcs`, `buildIdentity(state, name, pcId, pcName, colour, reason)`, `buildWelcome(..., joinable)`; name rule (trim, 1–32, no control characters); `pcId` must be a UUID.
  - DMHelper/src/smoketestrunnertable.cpp / DMHelper/src/smoketestrunner.h — `table_protocol_identity`.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - `table_protocol_identity` passes: a valid join parses; empty, 33-character and control-character names are rejected; a non-UUID `pcId` is rejected; `identity` and `pcs` build with the field names in the spec table; a PC list over 64 entries is cut to 64.
  - All stage 1 `table_protocol_*` checks still pass.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - No magic numbers: limits as named constants at the top of `tableprotocol.cpp`.
  - `TableProtocol` stays free of Qt Network types.
- **out_of_scope**:
  - Server behaviour (chunk 4).

## Chunk 2: `player` in every shipped character template

- **id**: character-player-field
- **summary**: Add the `player` string attribute to `character-daggerheart.xml` and check that every shipped character template declares it.
- **dependencies**: []
- **branch**: agent/work/character-player-field
- **files_to_modify**:
  - DMHelper/src/resources/character-daggerheart.xml — add `<dmh:attribute type="dmh:string" name="player"/>` beside the other string attributes, as in `character5e.xml`.
  - DMHelper/src/smoketestrunner.cpp / DMHelper/src/smoketestrunner.h — `ruleset_character_player_field`: every `character*.xml` in the build's resources declares `player` as `dmh:string`.
- **files_to_create**: []
- **integration_tasks**:
  - Confirm `character*.xml` is already covered as app-owned in `dev/architecture/data-files.md` (it is: "`monster*.xml`, `character*.xml` (templates) | App"), so users get the updated template on their next start with a backup of any edited copy. No change to that file.
- **acceptance_criteria**:
  - The check passes for all five shipped templates (2e, 3.5e, 5e, 5e-2024, Daggerheart).
  - `character.xsd` already allows `player`; it is unchanged.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - Data-file rules (`data-files.md`).
- **out_of_scope**:
  - Sheet layouts in `resources/ui/` (showing the field there is a Designer change, not planned).

## Chunk 3: PC list helper

- **id**: table-player-list
- **summary**: A network-free `TablePlayerList` holding the PC entries and who plays which PC, with the join checks, the default suggestion and colour by PC order.
- **dependencies**: [protocol-identity]
- **branch**: agent/work/table-player-list
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt — register `tableplayerlist.cpp/.h`.
  - DMHelper/src/smoketestrunnertable.cpp / DMHelper/src/smoketestrunner.h — `table_player_list_*`.
- **files_to_create**:
  - DMHelper/src/tableplayerlist.h / DMHelper/src/tableplayerlist.cpp — `setPcs(QList<TablePcEntry>)` (id, name, party, stored player); `claim(viewerId, pcId, name)` / `release(viewerId)`; `playerOf(pcId)`, `pcOf(viewerId)`; `canJoin(viewerId, pcId)` → ok / taken / unknown; `suggest(lastPcId, name)` (D5: the last PC if it exists and is free, else the first free PC whose stored player matches the name ignoring case, else none); `colourIndex(pcId)` = position in the list; `entries()` with `playedBy` filled in; claims for PCs that disappear from a new list are released and reported.
- **integration_tasks**:
  - State the new file pair to the human before creating it.
- **acceptance_criteria**:
  - `table_player_list_join`: a free PC can be claimed; the same PC is `taken` for another viewer; an unknown id is `unknown`; a viewer that claims a second PC releases its first; release frees the PC.
  - `table_player_list_suggest`: the last PC wins when free; a taken last PC falls back to the name match; name matching ignores case; no match gives none.
  - `table_player_list_update`: a new PC list keeps claims for PCs still present and reports the released ones; colour indices follow list order.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - No network or campaign types in this class (pure logic, testable).
- **out_of_scope**:
  - Writing `player` values (chunk 5).

## Chunk 4: Joining in the table server

- **id**: table-server-join
- **summary**: The server handles `join`/`leave`, sends `identity` and `pcs`, frees PCs on disconnect, supports Forget and gives players their PC's colour.
- **dependencies**: [protocol-identity, table-player-list]
- **branch**: agent/work/table-server-join
- **files_to_modify**:
  - DMHelper/src/tableserver.h / DMHelper/src/tableserver.cpp — owns a `TablePlayerList`; `setPcs(QList<TablePcEntry>)` (empty + `setJoinable(false)` when no campaign); `welcome` carries `joinable`, followed by `pcs`; `join` → `canJoin` → claim, `identity joined`, re-broadcast `pcs`, emit `playerJoined(viewerId, pcId, name)`; refusals send `identity none` with the reason; `leave` and disconnect release; slot `forgetPlayer(viewerId)` → release, `identity none` reason `forgotten`, emit `playerForgotten(pcId)`; join limiter (1 per 2 s); `TableViewerInfo` gains `name`, `pcId`, `pcName`; a player's colour is `TableViewerPalette` at `colourIndex(pcId)`; `pingRequested` gains a trailing name argument (empty for anonymous). The existing `RemoteInputRouter` slot keeps working (Qt drops trailing signal arguments); chunk 8 uses the name.
  - DMHelper/src/smoketestrunnertable.cpp — `table_server_join_*` with the existing test viewer helper.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - `table_server_join_flow`: after `setPcs`, a test viewer's `welcome` has `joinable true` and is followed by `pcs`; join → `identity joined` with the PC's colour and `playerJoined`; a second viewer joining the same PC gets `identity none` reason `taken`; the second viewer sees `playedBy` filled in.
  - `table_server_join_other`: change PC releases the old one; leave and closing the socket free the PC (others get an updated `pcs`); `forgetPlayer` sends reason `forgotten` and emits `playerForgotten`; a second join within 2 s is ignored; `setPcs({})` with `setJoinable(false)` sends `identity none` reason `noCampaign` and `joinable false`.
  - Stage 1 `table_server_*` checks still pass.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - GUI thread only, no blocking calls (stage 1 rule).
  - Names from the network are handled as plain strings only.
- **out_of_scope**:
  - Campaign wiring (chunk 5), page (chunk 6), panel (chunk 7), drawing names (chunks 8–9).

## Chunk 5: Campaign link

- **id**: table-campaign-link
- **summary**: Connect the open campaign to the table server: the PCs of all parties, kept up to date, and the PC's `player` value written on join and cleared on forget.
- **dependencies**: [character-player-field, table-server-join]
- **branch**: agent/work/table-campaign-link
- **files_to_modify**:
  - DMHelper/src/CMakeLists.txt — register `tablecampaignlink.cpp/.h`.
  - DMHelper/src/mainwindow.cpp — create the link next to `RemoteInputRouter`; call `setCampaign` from `handleCampaignLoaded` (nullptr on close).
  - DMHelper/src/smoketestrunnertable.cpp — `table_campaign_link` with a campaign built in memory.
- **files_to_create**:
  - DMHelper/src/tablecampaignlink.h / DMHelper/src/tablecampaignlink.cpp — `setCampaign(Campaign*)`: walks every `CampaignType_Party` object and lists its `Characterv2` children (`isInParty()`), with the party name and `getStringValue("player")`; hands the list to the server (or an empty list and `joinable false`); re-sends when the campaign's tree or a character's name or `player` value changes; on `playerJoined` sets `player` to the name if it differs (normal character edit, so the campaign becomes dirty); on `playerForgotten` clears it; if the character's template has no `player` attribute, skips the write and logs once per campaign.
- **integration_tasks**:
  - State the new file pair to the human before creating it.
- **acceptance_criteria**:
  - `table_campaign_link`: a campaign with two parties (two PCs and one PC) and one NPC lists exactly the three PCs with their party names; join writes `player` on that character; forget clears it; renaming a PC re-sends the list; `setCampaign(nullptr)` sends `joinable false`.
  - Only `Characterv2` is used (no legacy `Character`).
  - Writing an unchanged `player` value does not mark the campaign dirty.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - v2 classes only; dirty vs changed rules (`player` is saved data, so a real change is `dirty()`).
- **out_of_scope**:
  - UI.

## Chunk 6: Join on the viewer page

- **id**: viewer-page-join
- **summary**: The page's Join form (name + all PCs grouped by party, taken ones greyed, suggestion pre-selected), auto-rejoin, Change and Leave.
- **dependencies**: [table-server-join]
- **branch**: agent/work/viewer-page-join
- **files_to_modify**:
  - DMHelper/src/tableviewer/index.html — Join / Change / Leave buttons in the status label; a hidden form (name input, PC select with `optgroup` per party, Join, Cancel, an error line).
  - DMHelper/src/tableviewer/viewer.css — form and button styles; touch-friendly sizes; the form sits above the picture.
  - DMHelper/src/tableviewer/viewer.js — handles `welcome.joinable`, `pcs`, `identity`; keeps the last name and PC id in `localStorage` and sends `join` with them after `welcome` (auto-rejoin) when that PC is listed and free; pre-selects the D5 suggestion (computed on the page from `pcs`: last PC, else the PC whose `player` matches the typed name); taken PCs disabled with "(Name is playing)"; on `identity none` with `forgotten`, clears the saved choice; all received text set with `textContent`; pointer events on the form don't reach the zoom/ping handlers.
- **files_to_create**: []
- **integration_tasks**:
  - Extend the scratch Node simulation (not in the repo) to the join flow.
- **acceptance_criteria**:
  - `node --check` passes; `table_server_assets` passes after a rebuild (assets compiled in).
  - The page never assigns received text through `innerHTML`.
  - Simulation: auto-rejoin sends one `join` after `welcome`; a taken saved PC doesn't auto-join; the suggestion picks the name match; taps on the form neither ping nor zoom.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - No outside resources or libraries (stage 1 V8).
- **out_of_scope**:
  - Avatars, passwords.

## Chunk 7: Players in the share panel

- **id**: share-panel-players
- **summary**: List players as "Name (PC)" with their colour, and add Forget.
- **dependencies**: [table-campaign-link]
- **branch**: agent/work/share-panel-players
- **files_to_modify**:
  - DMHelper/src/networkshareframe.ui — add `btnForget` ("Forget", tooltip "Clear this PC's player and stop this device joining by itself") next to `btnRemoveViewer`. Edited by Claude (user approval, 2026-12-23).
  - DMHelper/src/networkshareframe.h / DMHelper/src/networkshareframe.cpp — players shown as "Name (PC)" (anonymous viewers as before); `btnForget` enabled only for a selected player and calls `TableServer::forgetPlayer`.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Code only fills, shows/hides and enables widgets from the `.ui`; no layout or style is set in code.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - UI from `.ui` files; never override `.ui` properties from code.
- **out_of_scope**:
  - Assigning a PC from the DM's side (players choose; the DM can Forget).

## Chunk 8: Carry the player name with a ping

- **id**: ping-name-plumbing
- **summary**: Pass the player's name from the table server to the DM view's ping item and the renderer's ping list (stored, not yet drawn).
- **dependencies**: [table-server-join]
- **branch**: agent/work/ping-name-plumbing
- **files_to_modify**:
  - DMHelper/src/remoteinputrouter.h / DMHelper/src/remoteinputrouter.cpp — `handlePing` takes the name and passes it to `requestPing`.
  - DMHelper/src/publishglframe.h / DMHelper/src/publishglframe.cpp — `requestPing(logicalPos, colour, name)`, `publishPing(position, colour, name)`.
  - DMHelper/src/publishwindow.h / DMHelper/src/publishwindow.cpp — forward the wider `publishPing` (the `FrameHost` connection uses member-function pointers and needs no change).
  - DMHelper/src/battleframe.h / DMHelper/src/battleframe.cpp — `publishWindowPing(position, colour, name)` passes the name to `PingGraphicsItem` and `addPing`.
  - DMHelper/src/publishglrenderer.h / DMHelper/src/publishglrenderer.cpp — `addPing(scenePos, colour, name)`; `PingEntry` gains the name.
  - DMHelper/src/pinggraphicsitem.h / DMHelper/src/pinggraphicsitem.cpp — constructor takes an optional name and stores it (`name()`); no drawing change yet.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - Every signature in the chain carries the name; an anonymous ping passes an empty string.
  - `remote_input_mapping_*`, `ping_item` and `ping_renderer_list` still pass (the diff in each file is the extra argument and its storage).
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - No `dirty()` from ping code.
- **out_of_scope**:
  - Drawing the name (chunk 9).

## Chunk 9: Names drawn on pings

- **id**: ping-name-labels
- **summary**: A player's ping shows their name above the rings, on the DM view and on the player window.
- **dependencies**: [ping-name-plumbing]
- **branch**: agent/work/ping-name-labels
- **files_to_modify**:
  - DMHelper/src/pinggraphicsitem.h / DMHelper/src/pinggraphicsitem.cpp — draw the name (text with a dark outline above the rings, fading with the dot); static `labelImage(name)` for the player window, so both sides look the same; the bounding rect includes the label.
  - DMHelper/src/publishglbattlerenderer.h / DMHelper/src/publishglbattlerenderer.cpp — label textures per name, made lazily in `paintPingsGL`, freed with the ping textures and in `cleanupGL`; drawn at a fixed screen size like the rings.
  - DMHelper/src/smoketestrunnertable.cpp — extend `ping_item`.
- **files_to_create**: []
- **integration_tasks**: []
- **acceptance_criteria**:
  - No GL call outside functions with "GL" in their name; label textures are released in `cleanupGL` and when the last ping ends.
  - `ping_item` extended: an item with a name has a taller bounding rect than one without; `labelImage("Aria")` has opaque pixels; `ping_renderer_list` still passes.
  - Pings without a name look exactly as in stage 1.
  - Build succeeds; CTest passes.
- **constraints_in_scope**:
  - GL context rules; no `dirty()` from ping code.
- **out_of_scope**:
  - Drawing (stage 3).

## Chunk 10: Docs

- **id**: viewer-identity-docs
- **summary**: User guide, spec status, decision record for stage 2.
- **dependencies**: [share-panel-players, viewer-page-join, ping-name-labels]
- **branch**: agent/work/viewer-identity-docs
- **files_to_modify**:
  - DMHelper/src/doc-src/users-guide/09a-share-on-network.md — a "Players joining" section (Join, the PC list and its suggestion, one player per PC, rejoining, Change, Leave, Remove vs Forget, the character's `player` field), trust on the LAN in Privacy, troubleshooting rows (PC greyed out, Join missing without a campaign).
  - DMHelper/src/dev/specs/viewer-identity.md — status.
  - DMHelper/src/dev/architecture/network-share.md — stage 2 status, the trust decision (D2) and the code list.
- **files_to_create**: []
- **integration_tasks**:
  - Build the guides with `python doc-src/build_docs.py` and check with `python docs-project/tools/check_docs.py`.
- **acceptance_criteria**:
  - `check_docs.py` passes; no file under `doc/` edited by hand.
- **constraints_in_scope**:
  - User guides are generated from `doc-src/`.
- **out_of_scope**: []

# Cycle Log

- **2026-12-24 · protocol-identity · done.** `TableProtocol` handles `join`, `leave`, `pcs`, `identity` and `welcome.joinable`. `cleanPlayerName` trims the name and refuses empty, over-32 and control/format characters (also direction overrides and line/paragraph separators). Join needs a valid UUID `pcId`; an incoming `pcs` list is capped at 64, as is `buildPcs`. The `REASON_*` strings are public constants. A null `pcId` is sent as an empty string. `table_protocol_identity` added (also covers a 32-character name accepted, leave, joinable and the identity round trip). Build OK; CTest 108/108.
- **2026-12-24 · character-player-field · done.** `<dmh:attribute type="dmh:string" name="player"/>` added to `character-daggerheart.xml` after `subclass`. `ruleset_character_player_field` runs inside `checkRulesetData` on each ruleset's `characterdata` template (the file the app loads, through `TemplateFactory::getAbsoluteTemplateFile`) and needs a top-level `player` of type `dmh:string`. Result: all 5 templates pass. `data-files.md` already lists `character*.xml` as app-owned, so it's unchanged. Build OK; CTest 109/109.
- **2026-12-24 · table-player-list · done.** New `tableplayerlist.h/.cpp` (in CMake). `TableJoinResult_Ok/_Taken/_Unknown`. `setPcs` keeps at most 64 entries and returns the viewers whose PC disappeared. `claim` replaces the viewer's previous claim and changes nothing on refusal. A viewer's own PC counts as free for it (in both `canJoin` and `suggest`). The `suggest` name match trims and ignores case. `colourIndex` is the list position, or -1. The checks `table_player_list_join`, `table_player_list_suggest` and `table_player_list_update` pass. Build OK. CTest: 111/112. The one failure is `stream_pacer_repeat` (`distinct=2`), a race already in that test: the pacer thread can tick before the test's `pushFrame`, so it sends its black placeholder first (`streamframepacer.cpp`, `produceFrame`). Not in this plan's scope; reported to the user.
- **2026-12-24 · table-server-join · done.** `TableServer` owns a `TablePlayerList`.
  - **API:** `setPcs(pcs, joinable)` is one call: `joinable false` empties the list, sends `identity none` reason `noCampaign` to players, and broadcasts. Players whose PC disappears get `unknownPc`. Players still listed get a fresh `identity`, because the PC name or its colour position may have changed.
  - **Protocol addition:** `pcs` now carries `joinable` (D8 addition). Without it, the page can't learn that a campaign opened or closed after `welcome`. Recorded in the spec in chunk 10.
  - **Welcome:** sends `joinable` and is followed by `pcs`.
  - **Join:** a refused join leaves a player on its current PC and answers with its current state plus the reason. That means `identity joined` + `taken` when a change is refused, `identity none` + `taken` for an anonymous viewer.
  - **Rate limit:** one join per `JOIN_MIN_INTERVAL_MS` (2 s), checked by timestamp, because `TableRateLimiter` takes whole tokens per second. `setJoinIntervalMs` is a test hook.
  - **Colour:** `Viewer` keeps `anonymousColour` (also used on resume); `colour` is the PC's while joined.
  - **Freeing a PC:** leave, disconnect, Remove and `forgetPlayer` free the PC and re-broadcast `pcs`. `close()` releases all.
  - **Signals:** `playerJoined` and `playerForgotten`. `pingRequested` gains the name, and the 3-argument receivers still connect.
  - **Viewer list:** `TableViewerInfo` gains `name`, `pcId` and `pcName`.
  - **Checks:** `table_server_join_flow` (also covers `unknownPc` and ping names) and `table_server_join_other` pass. Build OK; CTest 114/114 (`stream_pacer_repeat` passed this run).
- **2026-12-24 · table-campaign-link · done.** New `tablecampaignlink.h/.cpp` (in CMake).
  - **Building the list:** `collectPcs` walks the campaign tree in child order and lists each `Characterv2` with `isInParty()`, with its nearest party's name and its stored `player`. Reading `player` is guarded when the character has no factory.
  - **Change detection:** instead of per-object hooks, the link watches the campaign's own `dirty()`/`changed()`, which every child add, remove, move, rename and template edit bubbles up to. It rebuilds at most every `REFRESH_DELAY_MS` (200 ms) and sends only when the list or `joinable` actually differs.
  - **Join:** `handlePlayerJoined` writes `player` only when it differs (no dirty for an unchanged name).
  - **Forget:** `handlePlayerForgotten` clears it only when set.
  - **Skipped PCs:** NPCs, and characters whose template lacks `player`, are skipped; the missing template is logged once per campaign.
  - **Wiring:** `mainwindow.h` gains the `_tableCampaignLink` member, needed so `handleCampaignLoaded` can reach the link. That's a small addition to the plan's file list. The link is created next to `RemoteInputRouter`, and `setCampaign(campaign)` runs in `handleCampaignLoaded`; close emits `campaignLoaded(nullptr)` before deleting the campaign.
  - **Check:** `table_campaign_link` uses a `MonsterFactory`-based test template with and without `player`. It covers two parties plus an NPC, join/write, no dirty on repeat, NPC and no-template skips, forget, rename re-sent, and close. Build OK; CTest 115/115.
- **2026-12-24 · viewer-page-join · done.**
  - **`index.html`:** the status label and the new Join, Change and Leave buttons sit in a `#bar`. The bar has `pointer-events: none` except on the buttons, so taps still reach the map. A hidden `#join-form` sits outside `#stage`, so its pointer events never reach the zoom/ping handlers.
  - **`viewer.css`:** form inputs use 16px (no iOS focus zoom) and `user-select: text` (the page-wide `none` blocks typing on iOS). The "quiet" dimming moved from the chip to the bar.
  - **Messages:** `viewer.js` handles `welcome.joinable`, `pcs` (with `joinable`) and `identity`.
  - **Storage:** `localStorage` holds the name, the PC and an auto-join flag, wrapped for private browsing.
  - **Auto-join:** tried once per `welcome`, or when a campaign opens (`joinable` false→true), and only if the saved PC is listed and free.
  - **Leave:** keeps the name and PC as the suggestion but turns auto-join off.
  - **Forgotten:** clears all three and shows "The DM removed you as Name (PC)".
  - **Refusals:** with the form open, a refusal shows the error and the form stays open. A PC lost from the campaign shows a notice.
  - **Pacing:** the page keeps 2 s between joins and shows an error if DMHelper doesn't answer in 4 s.
  - **Suggestion:** D5, and it follows the typed name until a PC is picked by hand.
  - **PC list:** PCs are grouped with `optgroup` per party; taken PCs are disabled with "(Name is playing)".
  - **Safety:** received text is set only through `textContent` and `label`; there's no `innerHTML`.
  - **Checks:** `node --check` OK. The scratch join simulation (`join-test.js`, 19 checks) passes: one auto-join after `welcome`, none for a taken PC, name suggestion, party groups, form taps, refusal, save, taken PC disabled, leave, forgotten, no campaign, campaign opened. The gesture simulation still passes 8/8. Build OK; `table_server_assets` passes; CTest 115/115.
- **2026-12-24 · share-panel-players · done.**
  - **`.ui`:** `networkshareframe.ui` gains `btnForget` ("Forget", with the tooltip from the plan), between the spacer and `btnRemoveViewer` in `horizontalLayout_4`.
  - **List:** players are listed as "Name (PC) - address (device), since hh:mm" with their PC colour swatch; anonymous viewers are listed as before. `QListWidgetItem` text is plain, never rich text.
  - **Forget:** `PLAYER_ROLE` (`Qt::UserRole + 1`) marks player items. Forget is enabled only when the panel is live and a player is selected, and it calls `TableServer::forgetPlayer` for each selected player.
  - **Code vs `.ui`:** code only fills the list and enables buttons; it sets no layout or style.
  - **Result:** Build OK; CTest 115/115.
- **2026-12-24 · ping-name-plumbing · done.**
  - **Chain:** the name now travels with each ping: `RemoteInputRouter::handlePing(…, name)` → `PublishGLFrame::requestPing(…, name)` → `publishPing(…, name)` → `PublishWindow::publishPing(…, name)` → `BattleFrame::publishWindowPing(…, name)` → `PingGraphicsItem(…, name)` and `PublishGLRenderer::addPing(…, name)`.
  - **Defaults:** `requestPing`, `addPing` and the item constructor default the name to empty, so stage 1 callers and tests are unchanged.
  - **Storage:** `PingGraphicsItem` stores it (`name()`) and `PingEntry` gains `name`; nothing draws it yet.
  - **`FrameHost`:** its member-function-pointer connection needed no change.
  - **Result:** `remote_input_mapping_*`, `ping_item` and `ping_renderer_list` pass. Build OK; CTest 115/115.
- **2026-12-24 · ping-name-labels · done.**
  - **Drawing:** `PingGraphicsItem` gains static `labelRect(name)`, `labelImage(name, scale)` and the private `paintLabel`. The label is bold 12 px white text drawn as a `QPainterPath` with a dark outline (3 px, alpha 200), centred 2 px above the largest ring.
  - **DM view:** the item paints the vector text, fading with the dot, and `boundingRect` includes the label. Anonymous items keep the stage 1 rect and look.
  - **Player window:** `PublishGLBattleRenderer::pingLabelGL(name)` makes one `PublishGLImage` per name from `labelImage(name, 2.0)` (`PING_LABEL_TEXTURE_SCALE`, for sharp text). It's created lazily in `paintPingsGL`, drawn at `_pointerScaleFactor / 2.0` above the ring centre (GL y flipped) at the dot's opacity, and freed in `cleanupPingsGL`, both from `cleanupGL` and when the last ping ends. No GL call outside "GL" functions.
  - **Check:** the plan said to extend `ping_item`; the new label checks are reported as their own result, `ping_item_label`. It checks that a named rect is taller and extends higher than the plain ring rect, that the label sits above the rings, that the image size matches the rect, that there are opaque light pixels, and that no name gives no label. `ping_item` and `ping_renderer_list` still pass.
  - **Result:** Build OK; CTest 116/116.
- **2026-12-24 · viewer-identity-docs · done.**
  - **User guide:** `09a-share-on-network.md` gains a writer-brief update, an intro bullet, and players in Viewers (with a Forget pointer). The new section is "Players joining" `{#share-join}`: Join, all PCs grouped by party, one player per PC, the suggestion, the label and name pings, Change/Leave, rejoining, the Player field, Forget vs Remove, and campaign closed. It ends with a VERIFY block for the device test. Privacy now covers trust on the LAN; three troubleshooting rows added.
  - **Spec:** status set to implemented; `pcs.joinable` recorded in the protocol table; the label check is renamed `ping_item_label`.
  - **`network-share.md`:** stage 2 status and code links, the identity trust decision (D2) as a Decision bullet, and the user-facing summary.
  - **Result:** `build_docs.py` OK; `check_docs.py` 0 errors, 0 warnings. Nothing in `doc/` was edited by hand.
- **2026-12-24 · stage 2 complete.** All 10 chunks are done; Build OK; CTest 116/116. Waiting for the user's device test: the manual list in the spec's Testing section and the VERIFY blocks in the guide.

# Architecture Review

# Escalations
