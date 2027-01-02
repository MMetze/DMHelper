# DM Screen: one data file per ruleset

**Status:** decided 2026-12-23 (user). Implemented in [dmscreentabwidget.cpp](../../dmscreentabwidget.cpp) (renderer),
[ruleset.cpp](../../ruleset.cpp) / [rulefactory.cpp](../../rulefactory.cpp) (the `dmscreen` attribute) and
`MainWindow::handleOpenDMScreen` / `MainWindow::updateDMScreen`. Covered by the CTest `ruleset_data_*` checks in
[smoketestrunner.cpp](../../smoketestrunner.cpp).

## Decision

- The DM Screen (**Tools › DM Screen**) shows the tables of the **open campaign's ruleset**, like the quick reference.
  A ruleset names its screen with the `dmscreen` attribute in `ruleset.xml`. A campaign can point at its own file
  (saved on the campaign's ruleset element only when it differs from the template).
- The tables are **data**, not a hand-built `.ui`. `dmscreentabwidget.ui` is an empty tab widget; every tab, table
  and note is generated from the data file at open time. This is the "truly dynamic content" exception to the
  prefer-`.ui` rule: the content depends on the ruleset.
- A ruleset without a `dmscreen` attribute has no DM Screen: the button is hidden (also when no campaign is open).
  A file that can't be read shows a warning instead of an empty dialog.
- The screen no longer reads `equipment.xml`. That file (Options › Equipment file) now only feeds the Market
  generator.
- `dmscreen*.xml` files are **app-owned** (see [data-files.md](data-files.md)): refreshed on a new version, with a
  backup of a changed copy. To customise a screen, copy it and point a user ruleset (or the campaign) at the copy.

### Shipped screens

| Ruleset | File | Source |
|---|---|---|
| DnD 5e 2014 | `dmscreen5e.xml` | The former `.ui` screen and `equipment.xml`; SRD 5.1 (CC-BY-4.0) |
| DnD 5e 2024 | `dmscreen5e-2024.xml` | SRD 5.2.1 (CC-BY-4.0) |
| Daggerheart | `dmscreen-daggerheart.xml` | Daggerheart SRD 1.0 (Darrington Press Community Gaming License) |
| DnD 3.5e, DnD 2e | none yet | Waiting for source tables (3.5e SRD / *For Gold & Glory*) |

The Daggerheart SRD 1.0 text has no Tier 3 magic weapon table; the screen says so in a note.

## File format

Root `<dmscreen name="…">`. Children, in order of appearance:

| Element | Parent | Meaning |
|---|---|---|
| `<attribution>` | `dmscreen` | Licence/credit text, shown in italics at the bottom of every tab. Links open in the browser. |
| `<tab title="…">` | `dmscreen` | One tab. Use `&&` for a literal `&` in the title (Qt mnemonic). |
| `<row>` | `tab` | Sections laid out side by side, top-aligned. |
| `<section title="…" split="N">` | `tab` or `row` | A titled table and/or notes. A section directly in a tab gets a row of its own. `split` (default 1) divides a long table into N blocks side by side, each with its own headers. |
| `<column key="…" title="…" align="…" wrap="1" width="…"/>` | `section` | A table column. `align` is `left`, `center` or `right`; by default the first column and wrapped columns are left-aligned and the rest centred. `wrap="1"` word-wraps the column at `width` pixels (default 360). |
| `<group title="…">` | `section` | A bold italic row spanning all columns, followed by its items. |
| `<item key="value" …/>` | `section` or `group` | A table row; each attribute named after a column `key` fills that cell. |
| `<subitem …/>` | `item` | An indented row under its item (the item's name is then shown in italics). |
| `<note>` | `section` | A word-wrapped paragraph under the table. A section with no columns shows only its notes. |

The smoke check requires the file to parse, to have the root `dmscreen` and at least one `<tab>`.

## User-facing summary

*For the user guide (Reference chapter) and the release notes.*

The DM Screen shows the equipment and reference tables of your campaign's ruleset: D&D 5e (2014 or 2024) or
Daggerheart. It is available once a campaign is open; rulesets without a DM Screen (currently D&D 3.5e and 2e) hide
the button.

## Decision log

| Date | Decision |
|---|---|
| 2026-12-23 | DM Screen moves from a hand-built `.ui` to one data file per ruleset (`dmscreen` attribute); the `.ui` becomes an empty shell. |
| 2026-12-23 | 5e 2024 gets its own screen from SRD 5.2.1 rather than sharing the 2014 one. |
| 2026-12-23 | 2e is to use *For Gold & Glory* (OGL) tables; 3.5e the d20 SRD. Neither source was reachable, so both ship without a screen until the tables are supplied. |
| 2026-12-23 | The DM Screen stops reading `equipment.xml`; Market Gen still does. |
