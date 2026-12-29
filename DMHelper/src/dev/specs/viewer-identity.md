# Spec: Viewer identity (players join as their PC)

**Plan:** [dev/plans/viewer-identity.md](../plans/viewer-identity.md)
**Stage 2 of:** [viewer-interaction.md](viewer-interaction.md) (stage 1, pings: built and tested on iPhone 2026-12-23).
**Architecture decision:** [dev/architecture/network-share.md](../architecture/network-share.md)
**Created:** 2026-12-23. **Revised** the same day with the user's answers (below). **Status:** implemented
2026-12-24 (plan approved by the user 2026-12-24; all 10 chunks built, smoke checks passing). Waiting for the user's
device test (see Testing, "Manual").

## Goal

A viewer of Share on network can **join as a player**: they enter their name and pick their PC from a list of all the
campaign's PCs. Nobody has to accept them. From then on DMHelper knows who each viewer is:

- the share panel lists players as "Name (PC)", not by network address
- each PC has one player at a time
- the PC remembers its player (the character's `player` field), so next time the list suggests that PC
- a player's pings carry their name, on the DM view and the player window
- each player's colour follows their PC, so it stays the same from session to session

Stage 4 (moving your own tokens) builds on the viewer → PC link made here. Stage 3 (drawing) uses the name and colour.

**Definition of done (stage 2):**
- A viewer taps **Join**, enters a name, picks one of the campaign's PCs (from every party, no NPCs) and is a player at
  once.
- The PC list suggests the PC this device played last, or else the PC whose stored player has the name entered.
- A PC played by a connected player can't be picked by anyone else.
- The accepted viewer's page shows their name and PC; their pings show their name; the share panel lists them as
  "Name (PC)".
- After closing the page, or after DMHelper restarts, the same device rejoins as the same player by itself (if that
  PC is free).
- The DM can remove a viewer (they can come back) or forget a player (the PC's player is cleared and the device
  stops rejoining by itself).
- Viewers who don't join can still watch, and ping as today.
- Works over plain `http://` on iPhone Safari, Android Chrome and a desktop browser.

## Decisions

### Fixed by stage 1 and the user (2026-12-23)

| # | Decision |
|---|---|
| D1 | **Watching needs nothing.** Opening the address still plays the video at once. Joining is optional. |
| D2 | **Trust on the local network** (user, 2026-12-23). It's a LAN over plain HTTP, so DMHelper trusts what viewers say. There's no acceptance step, no password and no device token. A player is whoever says they are; the DM can remove or forget them. |
| D3 | **The player is stored with the character** (user). The character's `player` value holds the player's name. It is a template attribute, already in the 2e, 3.5e, 5e and 5e-2024 character templates; this stage adds it to `character-daggerheart.xml`, so every shipped ruleset has it. No C++ serialisation change. |
| D4 | **Players pick from all PCs** (user). The list holds every `Characterv2` inside any party (`isInParty()`), across all parties, with the party name. NPCs (characters outside parties) are never listed. |
| D5 | **Default from the previous mapping** (user). The list suggests: the PC this device played last (kept in the browser's `localStorage`), else the PC whose stored player matches the name typed (ignoring case), else nothing. |
| D6 | **One player per PC** (user). A PC played by a connected viewer is shown as taken and can't be picked. If a PC's stored player is someone else who isn't connected, it can be picked, and the stored player becomes the new name. |
| D7 | **DMHelper decides** (stage 1 V4). The page asks; DMHelper checks the PC exists, is a PC and is free, then answers. |
| D8 | **Protocol stays version 1.** New messages and fields are additions; older pages and DMHelpers ignore what they don't know. |
| D9 | **Share panel `.ui`:** Claude edits `networkshareframe.ui` (user, 2026-12-23). |

## What people see

### Players (viewer page)

- The status label gets a **Join** button (only while a campaign is open in DMHelper). It opens a small form:
  - **Name** (1–32 characters), filled in with the name used last on this device
  - **PC**: every PC, grouped by party. Taken PCs are greyed out with "(Name is playing)". The suggestion from D5 is
    pre-selected.
  - **Join** / **Cancel**
- Joined: the status label shows their colour, "Name (PC)", and a **Change** button (the same form, to switch PC or
  name) and **Leave** (back to just watching).
- If the PC was taken in the meantime, the form says so and stays open.
- Next visit: the page joins by itself with the name and PC it used last, if that PC is free. Otherwise it stays
  anonymous and the Join form shows the suggestion.
- When the DM forgets them, the page says "The DM removed you as Name (PC)" and stops joining by itself.

### DM (DMHelper)

- **Share panel:** players are listed as "Name (PC)" with their colour; anonymous viewers as today. **Remove**
  disconnects a viewer (a player's page can rejoin). A new **Forget** button (players only) clears that PC's `player`
  value and makes the viewer anonymous; their page stops rejoining by itself.
- **Character sheet:** the `player` field shows the player's name wherever the sheet layout has that field (3.5e
  today). Editing it there changes which name the list matches in D5.
- **Pings:** a player's ping shows their name in small text above the rings, on the DM view and the player window.
  Anonymous pings look as in stage 1.

## Architecture

```
viewer.js ── join{name, pcId} / leave / hello ──► TableServer ──► TablePlayerList (PC list, who plays what, checks)
          ◄─ pcs / identity ─────────────────────    │                    ▲
                                                     │                    │  PCs of all parties, player names
                                     TableCampaignLink (open campaign ↔ table server; writes `player` on join/forget)
                                                     │
                                     NetworkShareFrame (players listed, Forget)
pingRequested(viewerId, point, colour, name) ──► RemoteInputRouter ──► BattleFrame ──► PingGraphicsItem + renderer label
```

### Components

| Class / file | Job | New / changed |
|---|---|---|
| `TableProtocol` | parse/build `join`, `leave`, `pcs`, `identity`; `welcome.joinable`; name and id validation | changed |
| `character-daggerheart.xml` | gains `<dmh:attribute type="dmh:string" name="player"/>` | changed (app-owned data file) |
| `TablePlayerList` (`tableplayerlist.h/.cpp`) | network-free: the PC entries (id, name, party, stored player), who plays which PC now, `canJoin`, the D5 suggestion, colour by PC order | new |
| `TableServer` | join/leave handling with `TablePlayerList`; `identity` and `pcs` messages; forget; `TableViewerInfo` gains name and PC; player colour from the PC; `pingRequested` carries the name | changed |
| `TableCampaignLink` (`tablecampaignlink.h/.cpp`) | gives the server the open campaign's PCs (all parties), re-sends when they change, writes the PC's `player` value on join and clears it on forget | new |
| Viewer page | Join form, auto-rejoin, Change, Leave, name/PC in `localStorage` | changed |
| `NetworkShareFrame` (+ `.ui`) | players listed as "Name (PC)", Forget | changed |
| Ping labels | name on `PingGraphicsItem` and a name texture in `PublishGLBattleRenderer` | changed (trigger 1) |

### Protocol additions (version 1)

| Direction | Type | Fields |
|---|---|---|
| DMH → page | `welcome` | + `joinable` (bool: a campaign is open) |
| DMH → page | `pcs` | `list`: `[{id, name, party, player, playedBy}]`, `joinable` (bool, as in `welcome`). `player` is the stored player name (may be empty); `playedBy` is the name of the connected viewer playing it now, or empty. Sent after `welcome` and whenever it changes. `joinable` was added during implementation: without it a page couldn't learn that a campaign was opened or closed after `welcome`. |
| page → DMH | `join` | `name` (1–32 characters after trimming, no control characters), `pcId` (UUID of a listed PC) |
| page → DMH | `leave` | — |
| DMH → page | `identity` | `state` (`none` or `joined`), `name`, `pcId`, `pcName`, `colour`, `reason` (`taken`, `unknownPc`, `forgotten`, `noCampaign`, `left`, or empty) |

This replaces the placeholder `join` / `identity` rows of the stage 1 protocol table.

### Rules

- **Join:** DMHelper trims the name and checks the PC is in the list and not played by another connected viewer. On
  success the viewer is that player (`identity joined`), the PC's `player` value is set to the name if it differs
  (that marks the campaign dirty, as any character edit does), and `pcs` is re-sent to everyone. A viewer that joins
  again (Change) gives up its previous PC first.
- **Refused join:** `identity none` with `reason` `taken` or `unknownPc`; the page keeps the form open.
- **Leave / disconnect:** the viewer becomes anonymous and the PC is free again; the stored `player` stays (it's the
  suggestion for next time).
- **Forget (DM):** clears the PC's `player` value, makes the viewer anonymous with `reason forgotten`. The page drops
  its saved name/PC so it doesn't rejoin by itself.
- **Colour:** a player's colour is the palette colour at their PC's position in the PC list, so it stays the same
  between sessions (and two PCs share one only past the 8th PC). Anonymous viewers keep the stage 1 colours.
- **PC list changes** (a character added, renamed, deleted, moved in or out of a party): `pcs` is re-sent. A player
  whose PC is no longer a PC becomes anonymous (`reason unknownPc`).
- **Campaign closed or switched:** everyone becomes anonymous (`reason noCampaign`), `joinable false`, empty `pcs`.
  Pages keep their saved choice and rejoin when a campaign with that PC opens.
- **Template without `player`** (a user's own ruleset): joining still works for the session, but the name can't be
  stored with the character; DMHelper logs that once per campaign.
- **Limits:** one `join` per viewer per 2 s; the PC list is capped at 64 entries.

### Named constants (starting values)

| Constant | Value |
|---|---|
| Player name length | 1–32 characters |
| Join requests | 1 per viewer per 2 s |
| PC list | at most 64 entries |
| Ping name label | 12 px text on a dark outline, above the rings |

## Security and limits

- LAN and plain HTTP, trusted (D2). Anyone who can open the page can join as any free PC; the DM can remove or forget
  them. The guide says so.
- Names and PC names from the network are only ever shown as plain text (the page sets `textContent`; Qt shows them
  in plain-text widgets and with `QPainter::drawText`), never as HTML.
- Request handling stays non-blocking on the GUI thread.

## Testing

**Smoke checks** (CTest `health-resources`):

| Check | Covers |
|---|---|
| `table_protocol_identity` | parse/build of the new messages; bad names (empty, too long, control characters), bad UUIDs, oversized lists |
| `ruleset_character_player_field` | every shipped character template declares a `player` string attribute |
| `table_player_list_*` | PC entries, taken PCs, `canJoin`, the D5 suggestion (device choice, then name, case-insensitive), colour by order |
| `table_server_join_*` | join, taken PC refused, unknown PC refused, change PC, leave, forget, disconnect frees the PC, join rate limit, campaign closed |
| `table_campaign_link` | a campaign with two parties and an NPC: only the party PCs are listed, with party names; join writes `player`; forget clears it; renaming a PC re-sends the list |
| `ping_item_label` | a ping with a name draws a label; without a name it looks as before |

**Page:** `node --check` plus the scratch Node simulation extended to the join flow.

**Manual (user):** join from a phone; a second phone can't take the same PC; close and reopen the page (rejoins);
restart DMHelper and reopen (rejoins, PC suggested); Forget; Leave; pings with names on the TV and the DM view.

## Out of scope

- Passwords, accounts, device tokens, HTTPS, the internet relay (D2).
- Showing the `player` field on character sheet layouts that don't have it yet (the sheet `.ui` files in
  `resources/ui/`; a Qt Designer change if wanted).
- Drawing (stage 3) and token moves (stage 4).
- Limiting pings to joined players (possible later setting).
