# Undo and redo

Status: decided and implemented 2026-12-31 for text entries (user: "build out the text first undo functionality...
we will add the general version immediately afterwards"). The general version extends this design; it doesn't
replace it.

## Decision

- **One Undo/Redo for the whole window, acting on the pane the DM works in.** `ControlHub` owns a `QUndoGroup`. Its
  active stack is the active frame's undo history (`CampaignObjectFrame::getUndoStack`): the same frame the editor
  controls are bound to (`ControlHub::setActiveFrame`). A frame announces a new history with
  `CampaignObjectFrame::undoStackChanged` (via the protected `setUndoStack`), for example when it opens another entry,
  and nullptr when it has none.
- **The controls.** `MainWindow::setupUndoRedo` wires the `btnUndo`/`btnRedo` buttons under the campaign tree (shown
  while a campaign is open, sized like Back/Forward) and window shortcuts for `QKeySequence::Undo`/`Redo` to the
  group. The tooltips name the next step (`QUndoCommand` text).
- **One history per entry, per editor.** Each editor frame keeps the histories of the entries it shows. The two panes
  (central and staging) have separate editors (`FrameHost`), so separate histories. Histories are not saved and end
  with the campaign (the frame drops an entry's history when the entry object is destroyed).
- **Text entries.** `EncounterTextEdit` gives each recently shown entry its own `QTextDocument` (swapped into the one
  `TextBrowserMargins`), so the document's own undo history survives switching entries. `UndoTextDocument::track` adds
  one `UndoTextDocument` command to the entry's `QUndoStack` for every undo step the document adds
  (`QTextDocument::undoCommandAdded`); the commands only step the document's history. So that the two histories never
  drift apart, everything that undoes goes through the stack: `TextBrowserMargins` routes the undo/redo keys and the
  context menu's Undo/Redo to it.
  - A document is shown again on return only if all its edits were stored and the entry's text is unchanged;
    otherwise it is loaded again. Loading (`setHtml`: entry switch with a stale document, external change of a linked
    file, Translate, Code) starts a new history; the `[[link]]` formatting done while loading is not an undo step.
  - The 20 most recently shown entries keep their documents (`ENTRY_DOCUMENT_LIMIT`).
  - The Player's Window gets a clone of the document (`createPublishDocument`), so laying it out never adds undo steps.
- **Not covered yet:** fog and drawing (`LayerFow`/`LayerDraw` keep `QUndoStack`s used only for replay on load), battle
  actions, markers, layers, and tree operations (remove, move). For these, the next step: frames provide a stack via
  `setUndoStack` (e.g. the battle frame per battle), with commands for each action; tree operations need a campaign
  level stack that is active when the tree has focus, or merged into the frames' stacks.

## User-facing summary

Undo and Redo (the arrows under the campaign tree, Ctrl+Z and Ctrl+Y) act on the entry in the pane you're working in.
In this version they undo changes to text entries: each entry keeps its own history while DMHelper runs, so you can
switch entries and come back to undo. Fog, drawings, layers, markers and removed entries can't be undone yet.

## Code

`controlhub.cpp` (`setActiveFrame`, `setActiveUndoStack`), `campaignobjectframe.cpp` (`getUndoStack`, `setUndoStack`),
`mainwindow.cpp` (`setupUndoRedo`, `updateUndoRedoToolTips`, `enableCampaignMenu`), `undotextdocument.cpp`,
`textbrowsermargins.cpp` (`keyPressEvent`, `contextMenuEvent`), `encountertextedit.cpp` (`showEntryDocument`,
`rememberEntryDocument`, `removeEntryDocument`, `setHtml`, `updateAnchors`, `storeEncounter`).
User guide: `doc-src/users-guide/04-text.md` (Undo and redo), `01a-workspace.md` (Undo and redo).
