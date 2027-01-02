# Campaign file version and older builds

Status: decided 2026-12-08 (with the v3.1 file format, Prep/Play plan Phase 5).

## Decision

- Campaign files carry `majorVersion` and `minorVersion` on the campaign element (`dmversion.h`,
  `CAMPAIGN_MAJOR_VERSION` / `CAMPAIGN_MINOR_VERSION`). Version 3.1 is the first in which maps are stored as
  battles (`LegacyMapConverter`).
- **From v3.1 the campaign element is written as `<campaign-v3>`** (`Campaign::CAMPAIGN_ELEMENT_NAME`) instead of
  `<campaign>`. Every reader uses `Campaign::findCampaignElement()`, which accepts both names.
- A file whose version is newer than the running build is refused with a message
  (`Campaign::isVersionSupported`, checked in `MainWindow::openCampaign` and `ObjectImportWorker::doWork`).
- Opening an older file shows a one-way upgrade warning, and the first save writes a backup
  (`<name>_pre-v<major>-<minor>.xml` in the backup folder; no dot in the label because
  `OptionsContainer::backupFile` splits names at the first dot).

## Why

Builds before v3.1 do not refuse a file with a newer version: `Campaign::inputXML` stops reading, but the main
window still opens the empty campaign, and saving (or the autosave) overwrites the user's file. A higher major
version behaves the same way, so it gives no protection. Those builds do refuse a file without a `<campaign>`
element ("Unable to find the campaign entry"), before anything is created, so renaming the element is what keeps
released builds from destroying v3.1 files.

A future format change only needs the version bump: builds from v3.1 on refuse newer files themselves. The element
name only has to change again if a future format must also be kept away from builds before v3.1, which it already is.

## User-facing summary

Campaigns saved by this version can't be opened by older versions of DM Helper; older versions report that they
can't find the campaign in the file and don't change it. The first time an older campaign is saved, DM Helper keeps
a backup of the original in its backup folder.

## Code

`campaign.h/.cpp` (`CAMPAIGN_ELEMENT_NAME`, `findCampaignElement`, `isVersionSupported`, `isVersionOlder`),
`mainwindow.cpp` (`openCampaign`, `doSaveCampaign`), `objectimportworker.cpp`, `smoketestrunner.cpp`.
