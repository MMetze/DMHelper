# DMHelper — Prep / Play Layout Redesign (Spec for Claude Code)

> Status: implemented (Prep/Play plan Phases 1–11, 2026-12). This is the original request; where the built behaviour
> differs (staging defaults to the left, no 10% peek after Publish, publish controls hidden in PREP, monsters publish
> with a swap), the decision record [../architecture/workspace-modes.md](../architecture/workspace-modes.md) is
> authoritative.

## Purpose

DMHelper has grown a large feature set (campaign management, bestiary, spellbooks, tables, calendars, sound, character and monster sheets, combat, maps, initiative and more). Long-time users manage, but new users find a single all-in-one surface overwhelming. This change reorganises the main window around **what the DM is doing right now** (preparing vs. running the game) without splitting the app into separate tools.

Background: this came out of community feedback that proposed separate "prep" and "live" tools. The decision taken here is simpler. **Prep and Play share one structure. Play mode hides prep-only detail and adds play-only elements.**

---

## Guiding principle

- One workspace layout, two modes: **PREP** and **PLAY**.
- Play is a filtered view of the same workspace, not a different application. It hides details relevant only to preparation and shows things relevant only at the table.
- The same entries, tree and navigation work in both modes. Only the meaning of the central pane changes, and the staging tab exists only in Play.

---

## Layout overview

From left to right:

```
┌───────────────────────────────────────────────────────────────────────┐
│ Menu bar                                                              │
│ Main toolbar (contents depend on mode)                                │
├──────────┬───────────────────────────────────────────────┬────────────┤
│ Campaign │                          ┌────────────────────┤  Toolbox   │
│ tree     │       Central pane       │                    │  (new,     │
│          │                          │                    │   empty)   │
│          │                          │     Staging tab    │            │
│          │                          │     (Play only)    │            │
│ Back/Fwd │                          └────────────────────┤            │
├──────────┴───────────────────────────────────────────────┴────────────┤
│ Status bar                                     PREP [slider] PLAY     │
└───────────────────────────────────────────────────────────────────────┘
```

---

## Requirement 1 — Campaign tree (left): three display states

The campaign tree on the left must support three states, switchable with controls on the panel itself (the wireframe puts three small buttons in the tree header: collapse, overlay, pin).

| State | Behaviour |
|---|---|
| **Collapsed** | The tree is hidden except for a small tab on the window edge. Clicking the tab brings the tree back. |
| **Overlay** | The tree is drawn **on top of** the central pane, without taking layout space away from it. |
| **Pinned** | The tree owns its own column next to the central pane (as today). |

- The existing **Back / Forward** buttons under the tree stay (see Requirement 5 for their mode-dependent behaviour).
- The selected state should persist across sessions (assumption, confirm).

## Requirement 2 — Toolbox (right): new panel

- Add a new **toolbox** panel on the right-hand side of the window.
- It is **empty for now** (reserved for future controls).
- It supports **the same three states as the campaign tree**: collapsed (edge tab), overlay, pinned, with the same controls.
- The toolbox is present in both Prep and Play mode.

## Requirement 3 — Prep / Play mode slider

- Add a **slider/toggle in the bottom-right corner** of the application window (status-bar area) to switch between **PREP** and **PLAY**.
- The current mode must be clearly visible on the slider.
- The main toolbar may show a different set of controls per mode (e.g. formatting/editing tools in Prep; combat, initiative, bestiary, spellbook, sound in Play). The wireframe toolbar contents are placeholders. The exact sets are TBD.

## Requirement 4 — Central pane and staging tab

### 4a. PREP mode

- **No publishing** in Prep mode.
- **No staging tab** in Prep mode.
- An entry selected in the campaign tree opens **for editing in the central pane**.

### 4b. PLAY mode — central pane

- The central pane **always shows the currently published entry**.
- If publishing is turned off, it shows **the most recently published entry**.
- **Empty state:** if nothing has been published yet, the central pane is **blank**, filled with the **same background colour currently configured for the players' window background**.

### 4c. PLAY mode — staging tab

- Any entry opened in Play mode (a campaign tree entry, the bestiary, the spellbook, etc.) opens in the **staging tab**, not the central pane.
- The staging tab is an **overlay panel that extends out from the toolbox** (from the right edge, over the central pane), similar in behaviour to the tree/toolbox overlays.
- Opening another entry makes that entry the **active** one in the staging tab. **Previous entries are not discarded.** They still exist in the model and are simply not the active/shown one (see Back/Forward below).
- The staging tab has a **Publish** button.

### 4d. Staging tab sizing

- The staging tab is **easily resizable** (drag handle on its left edge), from **almost covering the central pane** down to **disappearing entirely**.
- **The contents must not be scaled down arbitrarily.** The minimum content width is **about 30% of the central pane width**.
- If the tab is made narrower than that, the content **keeps its 30% width and slides off the edge of the window**: the tab clips the content rather than squeezing it. At very small sizes the user sees just the left-hand portion of the content as a strip.

### 4e. Publish action (from the staging tab)

When Publish is clicked in the staging tab:

1. The entry in the staging tab is **published** and moves to the **central pane** as the currently published entry.
2. The **previously published** entry (the old central pane content) moves **into the staging tab**.
3. The staging tab then **reduces to a minimal size of about 10% of the central pane width**. Per 4d, its content stays at ~30% width and is clipped, so it shows as a ~10% peek strip.

### 4f. Edge case — selecting the already-published entry

- If, in Play mode, the user selects in the campaign tree the entry that is **currently published**, the staging tab is simply **minimised**, because that entry is already shown in the central pane.

## Requirement 5 — Back / Forward behaviour by mode

The existing back/forward buttons under the campaign tree cycle between entries:

| Mode | What back/forward cycles |
|---|---|
| **PREP** | What is visible in the **central pane** |
| **PLAY** | What is visible in the **staging tab** |

---

## Acceptance criteria (checklist)

- [ ] Campaign tree can be switched between collapsed (edge tab only), overlay (drawn over central pane) and pinned (own column).
- [ ] Clicking the collapsed tree's edge tab restores the tree.
- [ ] A right-hand toolbox exists, is empty, and supports the same three states as the tree.
- [ ] A Prep/Play slider sits in the bottom-right corner and switches modes.
- [ ] Prep: selecting a tree entry opens it for editing in the central pane. No publish controls and no staging tab are available.
- [ ] Play: the central pane always shows the published entry, or the last published entry if publishing is off.
- [ ] Play, nothing published yet: the central pane is blank in the configured player-window background colour.
- [ ] Play: opening any entry (tree, bestiary, spellbook, …) shows it in the staging tab, which slides out from the toolbox over the central pane.
- [ ] Opening a new entry in staging does not destroy the previous one. Back/forward can return to it.
- [ ] The staging tab resizes from near-full cover to fully hidden. Below ~30% of the central pane width the content is clipped and slides off rather than shrinking.
- [ ] Publish in staging: staged entry → central pane; previous published entry → staging; staging shrinks to ~10% width.
- [ ] Play: selecting the currently published entry in the tree minimises the staging tab.
- [ ] Back/forward cycles the central pane in Prep and the staging tab in Play.

---

## Out of scope for this change

These came up in the same discussion but are **not** part of this work:

- A dedicated "player view" module that acts as a drag-and-drop target for any campaign entry, with camera/pointer controls moved onto that module.
- Read-only document popups and rendered combat previews for cross-referencing between modes.
- The community-driven documentation pipeline (simplified docs framework, PDF generation rebuilt on each PR, shipping the latest PDF with the app).

---

## Open points / assumptions to confirm

- **Panel state persistence:** should tree/toolbox/staging states and sizes persist per campaign, per user, or reset each launch? (Assumed: persist.)
- **Toolbar contents per mode:** the exact control sets for the Prep and Play main toolbars still need defining.
- **Animation:** slide-in/out for overlays and the staging tab. Duration and easing are TBD; they should be quick enough not to slow the DM down at the table.
- **Staging history scope:** confirm that back/forward in Play cycles only entries opened in staging, as opposed to all tree navigation.
- **Mode switch with staged content:** what happens to the staging tab's active entry when switching Play → Prep → Play (assumed: it is restored).
- **Implementation approach:** this is a Qt/C++ codebase. Investigate how the current main window, campaign tree and publish/player-window logic are structured before proposing the widget architecture. For example, check whether to use overlay child widgets with animations or extend existing dock widgets. Propose a plan before making large changes.
