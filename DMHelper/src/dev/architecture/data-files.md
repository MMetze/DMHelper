# Data files: ownership and updates

**Status:** decided 2026-12-01 (user). Implemented in `OptionsContainer`
([optionscontainer.cpp](../../optionscontainer.cpp)). Covered by CTest `data_install_*` and `ruleset_data_*`
checks in [smoketestrunner.cpp](../../smoketestrunner.cpp).

This is the single source of truth for which shipped data files DMHelper may overwrite in a user's data folder,
and when. The user guide (Preferences & troubleshooting chapter), the Ruleset & Templates guide and the release
notes take their wording from the [user-facing summary](#user-facing-summary) below. Change this file first if the
rules change.

## Two copies of every data file

DMHelper ships its data files in the application's `resources` folder (`Resources` inside the macOS bundle). On
startup it copies them into the user's data folder (`QStandardPaths::AppDataLocation`):

| OS | User data folder |
|---|---|
| Windows | `%APPDATA%\DMHelper` (e.g. `C:\Users\<you>\AppData\Roaming\DMHelper`) |
| macOS | `~/Library/Application Support/DMHelper` *(no organization name is set; verify on a Mac in WP6)* |

Release builds read rulesets, templates, conditions and UI files from the **user data folder**, because `ruleset.xml`
is loaded from there and every path in it is relative to it. Debug builds read `ruleset.xml` from the application
folder (`OptionsContainer::getDefaultRulesetFileName`), so the user-data copies matter only for release builds.

## Ownership

Every shipped data file is either **app-owned** or **user data**.

- **App-owned:** defines how DMHelper works. Users aren't expected to edit it in place; customisation goes through
  a user ruleset file (Preferences) that points at the user's own copies.
- **User data:** holds content the user creates or edits, often from inside the app.

| Shipped file(s) | Owner | Rule |
|---|---|---|
| `ruleset.xml` | App | Refresh on new version |
| `monster*.xml`, `character*.xml` (templates) | App | Refresh on new version |
| `conditions*.xml` | App | Refresh on new version |
| `spell5e.xml` (spell template) | App | Refresh on new version |
| `dmscreen*.xml` (DM Screen tables per ruleset, see [dm-screen.md](dm-screen.md)) | App | Refresh on new version |
| `ui/*` (`.ui`, `.xml`, `.png`, `.jpg` shipped in `ui/`) | App | Refresh on new version, shipped files only |
| `DMHelperBestiary*.xml` (all bestiaries) | User | Copy if missing |
| `spellbook.xml` | User | Copy if missing |
| `quickref_data.xml`, `calendar.xml`, `equipment.xml`, `shops.xml` | User | Copy if missing |
| `tables/*` | User | Copy if missing |
| `Images/*` (bestiary/spellbook artwork) | User | Copy if missing |
| `dmh_default_frame.png`, `dmh_default_mask.png` (token editor defaults) | User | Copy if missing (`getStandardFile` via `getSettingsFile`, only when the setting is empty). Classified in WP4 (2026-12-05); behaviour unchanged. |

Files the user adds to the data folder themselves (a homebrew template, an extra `.ui` file, extra tables) are never
touched. Only files that ship with the app are installed or refreshed.

### Generated at runtime (not shipped)

These files are written by DMHelper itself, not copied from the shipped `resources` folder, so the ownership rules
above don't apply. Users must not edit them.

| File | Written by | Rule |
|---|---|---|
| `mediamtx/mediamtx.yml` | `MediaMtxProcess` (Share on network) | Rewritten from settings every time sharing starts; any edit is lost. |
| `mediamtx/mediamtx.pid` | `MediaMtxProcess` | Exists only while sharing runs. On the next start, a leftover file (after a crash) is used to stop a stale MediaMTX, but only if that PID still belongs to DMHelper's own MediaMTX binary; the file is then deleted. |

The MediaMTX program itself ships with the application (next to `DMHelper.exe` on Windows, in
`DMHelper.app/Contents/Helpers` on macOS), not in the data folder.

## Rules

**Copy if missing.** If the user data folder has no copy, the shipped file is copied in. An existing copy is never
changed, whatever its age or content.

**Refresh on new version.** At startup, `readSettings` compares the version stored as `lastAppVersion` with the
running version (`OptionsContainer::getCurrentAppVersion`). If they differ, including on first run, each app-owned
file is installed by `OptionsContainer::installAppFile` with `replace = true`:
1. If the user copy is byte-identical to the shipped file, nothing happens.
2. Otherwise the user copy is **moved** to `backup/` (or `backup/ui/` for UI files) as
   `<name>_v<previous version>_<yyyyMMddhhmmss>.<ext>`, then the shipped file is copied in. The app can't tell an
   older shipped copy from a user edit, so every changed file gets a backup. `backup/` therefore grows by one copy
   of each changed app-owned file per update. This is accepted: shipped files change rarely, and files that didn't
   change are skipped by the comparison in step 1. *(Not yet decided: whether to prune old backups.)*
3. If the backup can't be made, the user copy is left in place and the refresh of that file is skipped. A user copy
   is never discarded.
4. The new copy is made writable (shipped files can be read-only, e.g. inside a macOS bundle).

If the version hasn't changed, app-owned files follow "copy if missing". `lastAppVersion` is written on normal exit
(`writeSettings`). After a crash, the next start refreshes again, which is harmless because identical files are
skipped.

**Unloadable legacy file (one-off).** Bestiaries are user data, but `DMHelperBestiary3-5e.xml` shipped in a format
no version could load (K11, fixed in v3.11.1). At startup, `retireUnloadableCoreData` reads the user copy the way the
loader does. Only if it fails to parse or has the wrong root is it moved to
`backup/<name>_unloadable_<timestamp>.xml` and replaced. A copy that loads is never touched.

**Explicit reset.** Options › **Reset File Locations** (`resetFileSettings`) replaces *all* shipped data files,
including user data (default bestiaries, spellbook, tables, images, ui), with the shipped versions. It goes through the
same `installAppFile` rule as the version refresh, with the tag `reset`: identical files are skipped, and a differing
user copy is moved to `backup/` (or `backup/<dir>/` for `tables`, `ui` and `Images`) as
`<name>_reset_<yyyyMMddhhmmss>.<ext>` before it is replaced. If it can't be backed up, it is left in place. Files the
user added are untouched. It is the only path that replaces user data. (K22, fixed 2026-12-05; CTest
`data_install_reset_backs_up_user_data`.)

## Rules for developers

- **Adding a new shipped data file:** decide its owner first.
  - App-owned and matching an existing pattern (e.g. a new `monster4e.xml`): nothing to do.
  - App-owned with a new name: add it to `APP_OWNED_CORE_DATA_PATTERNS` in `optionscontainer.cpp`.
  - User data: make sure it's copied only if missing (`getStandardFile`, `copyCoreData` without `overwrite`, or
    `getDataDirectory`). Anything that *replaces* an existing user file must go through
    `installAppFile`/`installAppFiles` (backup first); never delete user files directly.
  - Update the ownership table above.
- **A new spell template** (e.g. `spell2e.xml`) must be added to `APP_OWNED_CORE_DATA_PATTERNS` by name. A
  `spell*.xml` pattern would also match `spellbook.xml`, which is user data.
- **Changing an app-owned file's format:** no migration code is needed. Users get the new file on their first start
  of the new version, and their old copy is in `backup/`. Template changes must stay readable by older data (add
  fields; don't rename or retype existing ones), because bestiaries and campaigns aren't migrated.
- **Changing a user-data file's format:** the app must read the old format (as `Bestiary` does with its version
  attributes). Never fix user data by replacing the user's file.
- **Never** use file timestamps to decide whether to replace a file. Build and install timestamps aren't reliable.
  This replaced the previous timestamp rule for `ruleset.xml`, `ui/`, `tables/` and `Images/`.

## User-facing summary

*For the user guide (Preferences & troubleshooting) and release notes. Plain language, per D9.*

DMHelper keeps a copy of its data files in your user data folder. It treats them in two ways:

- **Files that make DMHelper work:** rulesets, character and monster sheet layouts, conditions, the spell sheet
  layout and the DM Screen tables. These are updated automatically the first time you start a new version. If you had changed one of them,
  your version is saved in the `backup` folder first, so nothing is lost. To customise these safely, set up your own
  ruleset file in **Options** instead of editing the originals.
- **Your content:** bestiaries, the spellbook, quick reference, calendar, equipment, shops, random tables and
  images. DMHelper never overwrites these during an update. New versions may ship updated copies, but you keep yours.

**Reset File Locations** in **Options** puts *every* file back to the shipped version, including your bestiary,
spellbook and tables. Any file you had changed is moved to the `backup` folder first, with `reset` in its name, so
you can copy back anything you want to keep.

## Decision log

| Date | Decision |
|---|---|
| 2026-12-01 | Split shipped data files into app-owned and user data, as in the ownership table. |
| 2026-12-01 | App-owned files (`ruleset.xml`, `monster*`, `character*`, `conditions*`, `spell5e.xml`, and shipped `ui/` files) are refreshed when the app version changes, with a backup of any differing user copy. |
| 2026-12-01 | `tables/` and `Images/` become copy-if-missing (previously replaced when the shipped file was newer). |
| 2026-12-01 | Bestiaries, the spellbook and reference data stay copy-if-missing. |
| 2026-12-01 | One-off: an unloadable AppData `DMHelperBestiary3-5e.xml` is backed up and replaced (K11). |
| 2026-12-01 | 3.5e ships without conditions or a spellbook, the same as 2e. |
| 2026-12-05 | Share on network's `mediamtx/mediamtx.yml` and `mediamtx/mediamtx.pid` are runtime-generated, not shipped data. |
| 2026-12-05 | **Reset File Locations** backs up differing user copies (tag `reset`) instead of deleting them, and its confirmation says so (K22). |
| 2026-12-23 | The per-ruleset DM Screen files (`dmscreen*.xml`) are app-owned; `equipment.xml` stays user data and now only feeds Market Gen. |
| 2027-01-01 | Shadowdark and Deathbringer added. Their templates and sheets match the existing app-owned patterns (`character*`, `monster*`, `ui/*`), so `APP_OWNED_CORE_DATA_PATTERNS` is unchanged; their bestiaries are user data like all `DMHelperBestiary*.xml`. Shipped bestiaries must carry the current `BESTIARY_MINOR_VERSION`, or DMHelper converts, backs up and rewrites them on load. |
| 2027-01-02 | Shadowdark and Deathbringer removed again before any release shipped them, so no installed copies need cleaning up. The rule about `BESTIARY_MINOR_VERSION` in shipped bestiaries still applies. |
| 2026-12-01 | No install-hash tracking. Recording each installed file's hash would let an unedited old shipped copy be replaced without a backup, but the extra backups are rare and harmless, so it isn't worth the added state. The byte comparison already skips unchanged files. |
