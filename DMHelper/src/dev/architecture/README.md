# Architecture decisions

The central place for decisions that shape how DMHelper behaves and that both the source code and the user
documentation must follow. Each file states its status and decision date, the code that implements it, and a
user-facing summary that the user guide and release notes take their wording from.

`dev/` is not shipped with the app (unlike `doc/`, which is copied into every install).

| Topic | File |
|---|---|
| Data files: which shipped files are app-owned or user data, and when an update may replace them | [data-files.md](data-files.md) |
| Campaign file version: refusing newer files, and why v3.1 renamed the campaign element | [campaign-file-version.md](campaign-file-version.md) |
| Maps are battles: one entry type for maps and battles, layer-owned pictures, distance scale, party icon, conversion | [maps-are-battles.md](maps-are-battles.md) |
| Workspace modes: PREP and PLAY, side panels, staging, the publish swap, monsters in staging, shared history | [workspace-modes.md](workspace-modes.md) |
| Undo and redo: one Undo/Redo for the active pane, a history per entry, text entries first | [undo.md](undo.md) |
| Text entries on the Player's Window: layout at the shown width, strips, scrolling, edits prepared off the GUI thread | [player-window-text.md](player-window-text.md) |
| DM Screen: one data file per ruleset, the file format, which rulesets ship one | [dm-screen.md](dm-screen.md) |
| Share on network: video through MediaMTX, viewer page and input through DMHelper's table server | [network-share.md](network-share.md) |

Related: feature specs in [../specs/](../specs/), implementation plans in [../plans/](../plans/). The user-docs
rebuild is tracked in [../../docs-project/](../../docs-project/README.md).
