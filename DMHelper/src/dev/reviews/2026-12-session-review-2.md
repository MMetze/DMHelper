# Session review 2: undo wiring, workspace frame, shutdown order

Scope: `MainWindow` undo/redo wiring and `ControlHub`'s undo group, `WorkspaceFrame` with the staging panel and
`PlayModeController`, and shutdown/destruction order (`ControlGroupManager`, `ControlHub`, `RibbonMain`, `FrameHost`,
`PlayModeController`, staging, `MainWindow`). It does not repeat the findings of `2026-12-session-review.md`.

Other agents were editing files while this review ran, so line numbers are approximate.

**Status, 2027-01-01:** all five findings and the latent shutdown hazard were checked against the code, confirmed,
and fixed. After the fixes the debug build is clean, ctest passes (139 checks) and the docs check reports 0 errors.
- Findings 1 and 2: the Undo/Redo shortcuts do nothing while a mouse button is held (`MainWindow::setupUndoRedo`). The
  second line of defence (clearing `_mouseDownItem`) was not added.
- Finding 3: `UndoSupport::setPushObserver` and `ControlHub::handleStepPushed`. The history that got the last step
  becomes the active one.
- Finding 4: `WorkspaceFrame::updateCornerButtons` restacks staging, the overlay panels and the edge tabs above the
  corner buttons.
- Finding 5: `MainWindow::eventFilter`. A field with nothing of its own to undo or redo leaves the keys to the window's
  shortcut.
- Latent hazard: `~MainWindow` removes the event filter and disconnects `focusChanged` and the undo group first.

---

## 1. Ctrl+Z during a mouse gesture can delete the token under the mouse, and the scene then uses freed memory

- **Severity:** crash
- **Confidence:** confirmed (traced end to end)
- **Where:**
  - `mainwindow.cpp` `MainWindow::setupUndoRedo` (~1777: the `QShortcut`s go straight to `QUndoGroup::undo`/`redo`)
  - `battledialoggraphicsscene.cpp`:
    - `handleMousePressEvent` (~466 and ~501) stores the raw `_mouseDownItem`;
    - `handleMouseMoveEvent` (~345-430) uses it;
    - `handleMouseReleaseEvent` (~1087) uses it too
  - `layertokens.cpp`:
    - `removeCombatant` (~879-887) runs `delete combatantIcon`;
    - `removeEffect` (~974-982) runs `delete effectIcon`

**Defect.** The window's Undo and Redo shortcuts fire while a mouse button is held on the map.
- `QGraphicsView` passes `ShortcutOverride` to the scene. The scene has no focus item, so it does not accept the
  override.
- The `QShortcut` therefore runs `QUndoGroup::undo()` in the middle of the gesture.

If the step being undone or redone removes the token or effect under the mouse, then:
- `UndoBattleObjects` detaches the object with `LayerTokens::removeCombatant` or `removeEffect`;
- that function deletes the object's `QGraphicsItem`;
- `BattleDialogGraphicsScene::_mouseDownItem` still points at the deleted item. It is cleared only in `deleteItem`
  (~1366) and at release.

The triggering steps are:
- undo of an Add (monsters, NPCs, objects, effects, a duplicate);
- redo of a Remove;
- undo of the Add Layer that holds the token.

**Failure scenario:**
1. Add a monster from the ribbon, then press on its token. The view takes the focus, so the battle's history is
   active.
2. While still holding the button, press Ctrl+Z. "Add Monster" is undone and its pixmap item is deleted.
3. On the next mouse move, `handleMouseMoveEvent` calls `getEffectIdFromItem(_mouseDownItem)`, which runs
   `item->data()` on freed memory. If the mouse doesn't move, the release runs
   `dynamic_cast<QGraphicsPixmapItem*>(_mouseDownItem)` on freed memory instead.

The `itemMoved` and `itemMouseUp` signals also pass the dangling pointer to `BattleFrame`. Before this session,
nothing could remove a token while the mouse button was down, so the undo work made this reachable.

**Fix direction.**
- Ignore Undo and Redo (shortcuts and buttons) while `QGuiApplication::mouseButtons() != Qt::NoButton`, or while a
  frame reports an active gesture. One wrapper slot in `MainWindow` is enough.
- As a second line of defence, clear `_mouseDownItem` when its object leaves the layer.

---

## 2. Ctrl+Z during a fog brush stroke silently destroys the battle's fog undo history

- **Severity:** wrong behaviour (undo history lost; the fog itself is intact)
- **Confidence:** confirmed (traced)
- **Where:**
  - `battleframemapdrawer.cpp`:
    - the stroke's `UndoFowPath` goes on the layer's stack when the mouse is pressed;
    - `endPath` (~255-264) emits `fowActionAdded` only when the stroke ends
  - `undobattle.cpp` `UndoBattleFow::undo` (~989-1002)
  - the same shortcut path as finding 1

**Defect.** While the brush is down:
- the layer stack's last action is the stroke in progress;
- that stroke has no proxy step on the battle stack yet.

A Ctrl+Z at that moment reaches the top `UndoBattleFow`, the previous stroke. Its check
`fowActionSerial(stack, index-1) != _actionSerial` fails, so it calls `setObsolete(true)`, and `QUndoStack::undo()`
then deletes the step.

After the release, the new stroke's proxy is pushed on top:
- the first Ctrl+Z undoes it normally;
- the next fog proxy down expects its own action to be the layer's last, but the layer's last is now the stroke whose
  proxy was deleted, so it goes obsolete;
- the same happens to every older fog step, one per key press.

**Failure scenario:**
1. Paint three fog strokes.
2. During the fourth, press Ctrl+Z (for example, a reflex while the pen is still down).
3. Release, then press Ctrl+Z repeatedly. Stroke 4 is undone. Each later press removes a fog step from the history
   and changes nothing visible, so strokes 1-3 can never be undone.

Token drags have a milder version of the same problem:
- undoing the previous move of the dragged token is overwritten by the drag;
- the release pushes a new move that discards the redo;
- so the original position can no longer be reached.

**Fix direction.** The same guard as in finding 1: no undo or redo while a mouse button is down. Alternatively, push
the stroke's proxy when the stroke starts, not when it ends.

---

## 3. After the campaign tree had the focus, Undo acts on the tree even while the DM edits the entry

- **Severity:** wrong behaviour, with a data-loss risk
- **Confidence:** confirmed (traced)
- **Where:**
  - `mainwindow.cpp`:
    - `MainWindow::handleFocusChanged` (~1786-1808);
    - `showTreeChange` (~1242: tree focus plus `setCampaignUndoActive(true)`)
  - `controlhub.cpp` `setCampaignUndoActive` / `updateActiveUndoStack` (~359-372)
  - `undocampaignobject.cpp` `UndoTreeAttach::attach` (~206)

**Defect.** The campaign history becomes active when the tree gets the focus. It stays active until the focus enters
a `CampaignObjectFrame`. Many entry edits never move the focus into the frame:
- every ribbon and toolbox control: grid, display filters, Show Party, Add Monsters/NPC/Object, the Track tab's
  Repeat/Mute/Volume;
- modal dialogs opened from them (focus returns to the tree when they close);
- clicks on areas that take no focus, such as the party picture.

Those edits are pushed on the entry's stack. Ctrl+Z and the Undo button still act on the campaign stack, and the
button is even greyed out when the tree history is empty. Nothing switches to the frame's history when one of its
stacks receives a push.

**Failure scenario:**
1. Create a battle (New Entry). `UndoTreeAttach` Mode_Add runs `showTreeChange`, which focuses the tree and makes
   the campaign history active.
2. Add three monsters with the ribbon's Add group. The steps go on the battle's stack.
3. Press Ctrl+Z to remove the last monster. Instead, "Add Battle" is undone: the new battle leaves the tree and its
   pane closes.
4. If the DM now does anything that pushes a tree step (adds or renames another entry), the redo branch is dropped.
   `~UndoTreeAttach` deletes the detached battle and its monsters for good.

A milder variant: rename an entry in the tree, change the grid from the toolbox, press Ctrl+Z. The rename is undone,
not the grid change.

The same happens when the overlay tree panel collapses while it has the focus: the campaign history stays active
with the tree hidden.

**Fix direction.** Let the most recent push decide. When a stack other than the campaign stack receives a step and
it is the active frame's stack, call `setCampaignUndoActive(false)`, for example from `UndoSupport::push` or from the
group's stacks' `indexChanged` while `UndoSupport::isPushing()`. Tree steps already switch back through
`showTreeChange`.

---

## 4. The corner buttons are drawn over an unpinned toolbox, and over a wide left-side staging panel

- **Severity:** minor (wrong behaviour)
- **Confidence:** confirmed by the geometry code; the visual overlap is plausible (not run)
- **Where:**
  - `workspaceframe.cpp` `updateCornerButtons` (~72-98), which runs `raise()` on every call
  - `updateLayout` (~408-446)
  - `updateStacking` (~448-473)

**Defect.** An open overlay (unpinned) right panel doesn't take a column:
- `takesColumn` is false, so `_centralRect` extends under the panel;
- `updateCornerButtons` places Publish, Layers and Show Initiative at that rect's top-right, which is inside the
  panel's area;
- it then raises them above everything, including the overlay panel that `updateStacking` raised;
- it runs on every `updateLayout` (every slide frame, every resize), so the buttons always end up on top.

Only a staging panel on the right is allowed for (`right = min(right, staging.left)`). With staging on the left at up
to 95% width, the buttons sit on top of the staging content.

**Failure scenario:**
1. In PREP, open a battle, so the Layers corner button is available.
2. Open the toolbox unpinned. The Layers button (and in PLAY the Publish button) covers the top-right of the toolbox,
   including the right end of the first group.
3. A click there opens the central pane's layer menu. Because the click counts as outside the panel, the application
   filter also collapses the toolbox.

**Fix direction.**
- In `updateCornerButtons`, also limit `right` by the left edge of a visible overlay right panel, or stack the
  overlay panels above the corner buttons.
- Limit the buttons against a left-side staging panel too: hide them when there is no room.

---

## 5. Ctrl+Z inside character-sheet, tracker and toolbox fields uses the widget's own undo, not the entry's history

- **Severity:** minor (wrong behaviour)
- **Confidence:** plausible (relies on the standard behaviour of Qt's line and text controls)
- **Where:**
  - `templatefactory.cpp` (~579 `editingFinished` → `handleEditBoxChange`; ~825 `QTextEdit::textChanged`)
  - `mainwindow.cpp` `setupUndoRedo`

**Defect.** An editable `QLineEdit`, `QAbstractSpinBox` or `QTextEdit` accepts `ShortcutOverride` for Undo and Redo,
so the window shortcut never fires while one has the focus. Only `TextBrowserMargins` passes the keys on to the
history. Character-sheet fields record their step on `editingFinished`. So:
- after typing in field A and tabbing to field B, Ctrl+Z in B runs B's empty local undo, and nothing happens;
- in a sheet `QTextEdit` panel, Ctrl+Z steps the widget's own document history; `textChanged` then records that as a
  new (merged) `UndoTemplateValue`, so the two histories drift apart;
- the same applies to tracker spin boxes and the toolbox number fields.

The Undo button works because clicking it takes the focus.

**Fix direction.** Route Undo/Redo from template-created editors (and `CombatantWidget` fields) to the entry stack, as
`TextBrowserMargins` does. An event filter installed by `TemplateFactory` that handles `ShortcutOverride` and
`KeyPress` for the undo keys would do it. Otherwise, document that Ctrl+Z in a field is local.

---

## Checked and found sound

- **Undo group lifetime:**
  - stacks leave the `QUndoGroup` when they are destroyed, and `_frameUndoStack` is a `QPointer`;
  - the active stack is never destroyed while active:
    - `EncounterTextEdit` calls `showBlankDocument()` → `setUndoStack(nullptr)` before `delete entry.undoStack`, both
      in `removeEntryDocument` and in its destructor;
    - entry-owned stacks (battle, character, party, track) die only with entries that were closed first:
      `releaseTreeObject` before a detach, `closeAll` (from `campaignLoaded(nullptr)`) before `delete oldCampaign`.
- **`ControlHub` children:** the group is created, and so deleted, before `_campaignUndoStack`, so `~QUndoGroup` only
  clears the stacks' group pointers and emits nothing.
- **`setActiveFrame`:**
  - it runs before `activateObject`;
  - the frame's `undoStackChanged` is reconnected, so the new entry's stack arrives in the same activation;
  - the old connection is dropped on every switch.
- **PREP/PLAY switches, publish swap, `closeAll`, `setActiveHost`:** the active stack ends on the pane that holds the
  controls. On a mouse press, the focus change runs before `PlayModeController`'s application event filter, so the
  wrong stack is active only for a moment.
- **Double undo:**
  - an editable `TextBrowserMargins` accepts the override, so only its own stack undo runs;
  - a read-only browser falls through to a single group undo;
  - no other Undo/Redo `QShortcut` or `QAction` exists in the window, so there is no ambiguity.
- **Modal dialogs and popups:** the `Qt::WindowShortcut` shortcuts on `MainWindow` do not fire while a dialog, a
  window-modal `open()` dialog or a popup is active.
- **App shutdown:**
  - `closeEvent` → `closeCampaign` → `deleteCampaign` → `closeAll` (swap undone) → Welcome page active, so the
    group's active stack is null or the empty campaign stack;
  - `setWorkspaceMode(Prep)` removes `PlayModeController`'s application filter.
- **`~MainWindow`:**
  - the widgets are deleted before `ControlHub`, `FrameHost`, `PlayModeController` and `NetworkShareController`,
    because they were created first;
  - the frame destructors emit no publish, layer or undo signals;
  - a `QStackedWidget` deletes its layout before its pages, so no `currentChanged` reaches `updateInitiativeButtons`;
  - `NetworkShareController`'s second `shutdown()` emits nothing, because the state is already Off.
- **`ControlGroupManager`:**
  - each reparented control has exactly one parent (reparenting removes it from the old layout through
    `ChildRemoved`), so nothing is deleted twice;
  - the `RibbonTab*` destructors only `delete ui`;
  - the toolbox frames belong to the toolbox contents;
  - `place()` cannot run after the widgets are gone.
- **`WorkspaceFrame` / staging:**
  - no layout recursion: a staging Move or Resize leads only to `updateCornerButtons`;
  - the lambdas capture `&side` with `this` as context;
  - the application filter is removed in the destructor;
  - Qt holds event filters weakly, so a filter object deleted first is safe;
  - `replaceStack` and `swapHosts` move the stacks without orphaning them.
- **Latent hazard, not a bug today:**
  - `handleFocusChanged` and `updateUndoRedoToolTips` dereference `ui`, and `~MainWindow` runs `delete ui` before
    the child widgets are destroyed;
  - this is safe today only because teardown causes no change of the active stack and only focus changes to
    nullptr;
  - disconnecting `qApp::focusChanged` and the group's signals at the top of `~MainWindow` would make it robust.
- **Also noticed (predates this session):** `_pubWindow` has no parent and is never deleted. It outlives everything,
  so it leaves no dangling pointers.

## Not reached

- `sidepanelframe.cpp` internals, `PublishSwapOverlay` lifetime, `FlowLayout::takeAt`, `LayerMenuButton`.
- Whether `BattleFrame`'s `itemMouseDown` and `itemMoved` handlers keep the item pointer (more possible dangling uses
  behind finding 1).
- The keyboard focus chain (Tab) moving the focus between the PLAY panes without a click. `handleFocusChanged` doesn't
  check which frame got the focus.
- macOS, where buttons don't take the focus on click. This changes which widget keeps the focus in finding 3, not the
  result.
