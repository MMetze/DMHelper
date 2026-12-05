# DMHelper v3.11 Release Notes

<!--
DRAFT (Claude, WP6, 2026-12-05). Built from data/whatsnew.txt, docs-project/PLAN.md (WP-F1, WP-F2, data-file rules,
docs) and dev/architecture/data-files.md. Git history was not inspected (agent rule), so other 3.11 changes may be
missing: add them before posting. The "Your data files" wording comes from data-files.md (User-facing summary).
Check the download package names and the compare link before publishing.
-->

---

## Reddit Post (r/dmhelper, r/VTT, r/DnD etc.)

---

**DMHelper v3.11 is out, with brand-new guides, sturdier combat and a properly working D&D 3.5e ruleset.**

---

Hey everyone! 🎲

**DMHelper v3.11** is a polish release. The headline is something you've asked for for a long time:

### 📖 All-new guides

The *Getting Started* guide, the *User's Guide* and the *Ruleset & Templates* guide have been rewritten from scratch
for the current version. Getting Started walks you through a first adventure in about 25 minutes; the User's Guide
covers every tool, with a task finder ("I want to...") at the back. Open them from the **DMHelper** tab or the
welcome page.

Combat got a round of fixes too:

- battle statistics are now saved with the battle and no longer lost when you switch battles
- 2e initiative goes lowest first, as it should
- the active initiative event is restored when you reopen a battle
- limited-use monster abilities can be used straight away

And D&D 3.5e campaigns now load their character sheets and the full 3.5e bestiary (681 monsters).

---

### ✨ New Features

- **New Getting Started, User's Guide and Ruleset & Templates guides**, in HTML and PDF
- **Resize combatants in a battle**, for when they grow or shrink mid-fight (right-click › **Size**)

### 🔧 Fixes & Improvements

- Fixed a crash when opening a combat with the grid lock on
- Battle statistics are saved with the battle, and damage is counted consistently
- 2e initiative order is lowest first
- The active initiative event (e.g. Lair Actions) is restored when a battle is reopened
- Limited-use monster abilities start full and can be used immediately
- Show Living / Dead / Effects / Movement no longer leak between battles
- D&D 3.5e: the character sheet loads, and the bestiary has been converted (681 monsters, with full AC and hit dice
  text kept); Fine, Diminutive and Colossal+ creatures get the right token sizes
- Rule files are updated automatically on a new version (see below)
- **Update All** on the party page now refreshes every D&D Beyond character in the party, one after the other
- **Reset File Locations** keeps a backup of every file you had changed (in the `backup` folder) instead of
  overwriting it
- Removed the party page's challenge thresholds, which always showed 0
- Custom rulesets: `combatantDone` in a ruleset file now works

### 📁 Your data files

DMHelper keeps a copy of its data files in your user data folder. From this version it treats them in two ways:

- **Files that make DMHelper work:** rulesets, character and monster sheet layouts, conditions and the spell sheet
  layout. These are updated automatically the first time you start a new version. If you had changed one of them,
  your version is saved in the `backup` folder first, so nothing is lost. To customise these safely, set up your own
  ruleset file in **Options** instead of editing the originals.
- **Your content:** bestiaries, the spellbook, quick reference, calendar, equipment, shops, random tables and
  images. DMHelper never overwrites these during an update. New versions may ship updated copies, but you keep yours.

---

**Download:** [dm-helper.itch.io](https://dm-helper.itch.io/dm-helper) | [dm-helper.com](https://www.dm-helper.com/)
**Community:** [Discord](https://discord.gg/Uzum3mCeDG) | [Patreon](https://www.patreon.com/DMHelper)

Happy adventuring! 🧙‍♂️

---
---

## Discord Announcement

---

**@everyone**

# 🎉 DMHelper v3.11: new guides, sturdier combat, 3.5e fixed

📖 **All-new guides**: Getting Started, User's Guide and Ruleset & Templates, rewritten for the current version
📏 **Resize combatants** mid-battle
📊 **Battle statistics** are saved with the battle
🐉 **D&D 3.5e** works: character sheets and the full 3.5e bestiary
🔁 **Rule files update themselves** on a new version, with a backup of anything you changed. Your bestiaries,
spellbook and tables are never touched.

**🔧 Fixes:** grid-lock crash when opening a combat; 2e initiative order; initiative events restored on reopen;
limited-use abilities usable straight away; combat view toggles no longer leak between battles.

**📥 Download:** https://dm-helper.itch.io/dm-helper
**🌐 Website:** https://www.dm-helper.com/

---
---

## GitHub Release — v3.11.1

**Tag:** `v3.11.1`
**Title:** DMHelper v3.11 — New Guides, Combat Fixes & D&D 3.5e Ruleset

### Overview

v3.11 replaces the 2020-era guides with new ones built from Markdown sources (`doc-src/`), fixes a set of combat
persistence and ordering bugs, repairs the D&D 3.5e ruleset data, and introduces explicit rules for which shipped
data files are refreshed on update (`dev/architecture/data-files.md`).

### Documentation

| Guide | Source | Output |
|---|---|---|
| Getting Started | `doc-src/getting-started/` | `doc/DM Helper Getting Started.html` / `.pdf` |
| User's Guide | `doc-src/users-guide/` | `doc/DM Helper Users Guide.html` / `.pdf` |
| Ruleset & Templates | `doc-src/ruleset/` | `doc/DM Helper Ruleset and Templates.html` / `.pdf` |

Built with `python doc-src/build_docs.py --publish` (pandoc 3.11 + headless Chrome); checked with
`python docs-project/tools/check_docs.py`.

### Bug Fixes

- Grid lock: crash when opening a combat
- Combat statistics: logger owned by the battle model and saved; one damage-logging producer with a signed convention (K1, K4)
- 2e initiative sort delegates to the ruleset comparator (K3)
- Fresh limited-use resources default to their maximum (K5)
- Active initiative event restored on load (K6)
- Battle-view filter connections disconnected on battle change (K17)
- 3.5e: character template trimmed; bestiary converted to format 2.3; size mapping for Fine/Diminutive/Colossal+ (K11)
- Party **Update All** implemented (sequential D&D Beyond updates); importer fixes for multi-character updates and
  cancellation; challenge thresholds removed (K21)
- **Reset File Locations** backs up changed user files (tag `reset`) and the confirmation is accurate (K22)
- `ruleset.xml` `combatantDone` is read (was looked up as `combatantdone`) (K23)

### Data files

App-owned files (`ruleset.xml`, `monster*.xml`, `character*.xml`, `conditions*.xml`, `spell5e.xml`, shipped `ui/*`)
are refreshed when the app version changes, with a backup of any differing user copy. User data (bestiaries,
`spellbook.xml`, quick reference, calendar, equipment, shops, `tables/`, `Images/`) is copy-if-missing only.

### Tests

CTest `health-resources`: 56 checks, including ruleset data, data-file install rules, dice, calendar and the new
smoke fixture pack (`testdata/smoke/`).

### Downloads

| Platform | Package |
|---|---|
| Windows | `DMHelper-v3.11.1-windows-x64-installer.exe` |
| macOS (Apple Silicon) | `DMHelper-v3.11.1-macos-arm64.dmg` |
| macOS (Intel) | `DMHelper-v3.11.1-macos-x86_64.dmg` |

**Full Changelog:** [v3.10.0...v3.11.1](https://github.com/dmhelper/dmhelper/compare/v3.10.0...v3.11.1)
