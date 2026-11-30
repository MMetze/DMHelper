# DMHelper campaign and related feature audit

**Scope:** Read-only feature inventory of `DMHelper/src`. Included campaign creation/object lifecycle, campaign file save/load/export/import and asset paths; encounter text, linked text, formatting, publishing and translation; party management excluding character-template mechanics; audio tracks, soundboard and external audio integrations; campaign calendar/time. `mainwindow.cpp` was read only for those features' wiring and entry points. Mapframe-owned navigation, markers, map editing, travel and other map behavior are excluded.

**Method/caveat:** Static source/UI-connection review only; no runtime testing was performed. “Active” means the inspected source wires a user-visible path, not that it was exercised here. “Conditional” denotes an external-file, external-service or platform dependency. “Legacy” denotes compatibility behavior for old campaign data. Some secondary action slots are stubbed or unverified as called out below.

**Inventory:** 19 stable entries: 16 Active, 2 Conditional, 1 Legacy.

## Campaign creation, tree, file and content operations

### C01 — Create a campaign
- **Availability:** Active.
- **UI entry:** File tab → New; the New Campaign dialog asks for a campaign name and ruleset/template. It pre-fills initiative, movement, character/monster data and UI template paths, bestiary and combatant options from the selected ruleset.
- **Operation:** Accepting creates a campaign, configures its ruleset/factories, and seeds `Notes`, `Party`, `Adventures` and `World` entries; Daggerheart campaigns also start with a Fear overlay. The new campaign is marked dirty and remains unsaved until Save/Save As.
- **Persistence/caveats:** Campaign settings and objects are serialized in campaign XML. The dialog’s file pickers select rule/template inputs; those resources are not copied into the campaign by this workflow. [newcampaigndialog.cpp](../newcampaigndialog.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L814), [campaign.cpp](../campaign.cpp#L608)

### C02 — Browse and manage campaign objects
- **Availability:** Active.
- **UI entry:** Campaign tree; Campaign ribbon and tree context menu expose creation, import/export, removal, notes and overlays. Tree labels are editable; F2 starts editing. Selecting an entry activates its corresponding encounter/object frame.
- **Operation:** Rename tree entries, expand/collapse branches, reorder/reparent entries by drag/drop, select objects, and remove an entry after confirmation. Reparenting updates the object’s `QObject` parent; row order and expanded state are tracked. The tree check box on a party character is the active/inactive toggle.
- **Persistence/caveats:** Parent/child hierarchy, names, IDs, row order, expanded state and custom icons are written with the objects. [campaigntree.cpp](../campaigntree.cpp#L20), [campaigntree.cpp](../campaigntree.cpp#L104), [campaigntreemodel.cpp](../campaigntreemodel.cpp#L114), [campaigntreemodel.cpp](../campaigntreemodel.cpp#L290), [campaigntreemodel.cpp](../campaigntreemodel.cpp#L445), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L330), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L413), [campaigntreeitem.cpp](../campaigntreeitem.cpp#L122), [mainwindow.cpp](../mainwindow.cpp#L1101), [mainwindow.cpp](../mainwindow.cpp#L2503)

### C03 — Drop files onto the campaign tree
- **Availability:** Active for the implemented local-file types.
- **UI entry:** Drag one local file onto the Campaign tree.
- **Operation:** XML opens as a campaign; an image/video starts the New Map workflow at the drop target; Markdown creates a linked-text entry; other `text/*` creates an embedded text entry. The tree accepts image, video, text and XML MIME types.
- **Persistence/caveats:** XML opens the selected campaign rather than becoming a child object. The map editor itself is outside this audit. [campaigntree.cpp](../campaigntree.cpp#L61), [campaigntree.cpp](../campaigntree.cpp#L104), [mainwindow.cpp](../mainwindow.cpp#L2561), [mainwindow.cpp](../mainwindow.cpp#L1974)

### C04 — Save, Save As, open, recent files and close
- **Availability:** Active.
- **UI entry:** File tab New/Open/Save/Save As/Close; Ctrl+O and Ctrl+S; recent-file menu and Welcome screen links.
- **Operation:** Save writes UTF-8 campaign XML to the current campaign path (or asks for one on first save). Save As temporarily clears the current path and restores it if saving is cancelled/fails. Open validates XML root/campaign, checks compatibility, loads campaign ruleset/content and remembers the selected tree object. Closing a dirty campaign prompts Save/Discard/Cancel; saving a campaign also writes associated bestiary/spellbook data where applicable. Successful opens/saves update MRU.
- **Persistence/caveats:** The campaign stores last-selected item, campaign date/time, ruleset settings, notes, objects and soundboard; the file is a standalone XML document with paths for external assets. The source includes a pre-v3 backup on first save after an older campaign is opened. Newer unsupported major/minor versions are rejected; older versions can trigger a one-way upgrade warning. [ribbontabfile.cpp](../ribbontabfile.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L322), [mainwindow.cpp](../mainwindow.cpp#L871), [mainwindow.cpp](../mainwindow.cpp#L893), [mainwindow.cpp](../mainwindow.cpp#L1773), [mainwindow.cpp](../mainwindow.cpp#L2048), [mainwindow.cpp](../mainwindow.cpp#L2147), [campaign.cpp](../campaign.cpp#L106), [campaign.cpp](../campaign.cpp#L613), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L31)

### C05 — Campaign notes and overlays
- **Availability:** Active.
- **UI entry:** Campaign ribbon → Notes / Overlays; Ctrl+Alt+N adds a note. Notes opens a modal editor; overlays opens an editor dialog.
- **Operation:** Notes are newline-separated text and can be replaced in the Notes dialog or appended one at a time. Overlay controls add Counter, Timer or Fear, delete the selected overlay, and move it up/down.
- **Persistence/caveats:** Notes are stored as campaign XML CDATA; overlay objects are serialized in the campaign’s `<overlays>` element. Overlay runtime/display behavior is outside this inventory. [mainwindow.cpp](../mainwindow.cpp#L1167), [mainwindow.cpp](../mainwindow.cpp#L1180), [mainwindow.cpp](../mainwindow.cpp#L1199), [campaign.cpp](../campaign.cpp#L522), [campaign.cpp](../campaign.cpp#L613), [overlayseditdialog.cpp](../overlayseditdialog.cpp#L61), [overlayseditdialog.cpp](../overlayseditdialog.cpp#L86), [overlayseditdialog.cpp](../overlayseditdialog.cpp#L109)

### C06 — Export campaign content
- **Availability:** Active.
- **UI entry:** Select a tree object → Campaign ribbon or context menu → Export Item.
- **Operation:** The Export dialog presents the campaign tree with check boxes, preselects the requested object, and offers campaign XML, referenced assets, soundboard, monsters and spells options. Selected items and descendants are traversed; supported referenced files are copied into the selected export directory, and the XML uses the export name.
- **Persistence/caveats:** Asset handling covers campaign maps, party/character icons, text images, local audio and battle effect files in the inspected worker. Linked-text export is marked TODO; battle layer/reference export is also TODO in the separate `CampaignExporter` helper. That helper was not found wired into the active Export dialog path; the dialog uses `ExportWorker`. [mainwindow.cpp](../mainwindow.cpp#L1264), [exportdialog.cpp](../exportdialog.cpp#L30), [exportdialog.cpp](../exportdialog.cpp#L160), [exportworker.cpp](../exportworker.cpp#L66), [exportworker.cpp](../exportworker.cpp#L94), [exportworker.cpp](../exportworker.cpp#L278), [exportworker.cpp](../exportworker.cpp#L309), [campaignexporter.cpp](../campaignexporter.cpp#L42), [campaignexporter.cpp](../campaignexporter.cpp#L90)

### C07 — Import an exported campaign object
- **Availability:** Active.
- **UI entry:** Campaign ribbon/context menu → Import Item.
- **Operation:** Choose an XML export, destination parent, asset directory and whether same-name assets may be replaced. The worker reads the export, instantiates its campaign objects, imports assets, merges objects with matching IDs via `copyValues`, reparents new objects, and post-processes imported battles. Completion/failure is shown to the user.
- **Persistence/caveats:** Imported object changes become campaign data for the next campaign save. Asset copying is filename-based into the chosen folder. The import worker marks map layers and linked-text asset transfer as TODO; do not assume those dependencies are bundled. [mainwindow.cpp](../mainwindow.cpp#L1001), [objectimportdialog.cpp](../objectimportdialog.cpp#L87), [objectimportdialog.cpp](../objectimportdialog.cpp#L150), [objectimportworker.cpp](../objectimportworker.cpp#L50), [objectimportworker.cpp](../objectimportworker.cpp#L113), [objectimportworker.cpp](../objectimportworker.cpp#L166), [objectimportworker.cpp](../objectimportworker.cpp#L232), [objectimportworker.cpp](../objectimportworker.cpp#L289)

### C08 — Campaign and asset path behavior
- **Availability:** Active, but dependent on external local files remaining available.
- **UI entry:** Save/Open, Export/Import Item, New Linked Entry, and file pickers for assets.
- **Operation:** Campaign load sets the process current directory to the campaign file’s parent; serializers write several asset references relative to the campaign/export directory. Object import sets its current directory to the source export folder and copies supported assets to the chosen asset directory.
- **Persistence/caveats:** Campaign XML stores relative references for text background images, linked-text source files, and local audio URLs; other object types also persist their own path attributes. In the inspected importer, supported copied assets include party/combatant icons, text images and local audio; map layer transfer and linked-text file copying are explicitly unfinished. [mainwindow.cpp](../mainwindow.cpp#L2147), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L465), [encountertext.cpp](../encountertext.cpp#L348), [encountertextlinked.cpp](../encountertextlinked.cpp#L172), [audiotrack.cpp](../audiotrack.cpp#L89), [objectimportworker.cpp](../objectimportworker.cpp#L81), [objectimportworker.cpp](../objectimportworker.cpp#L166), [exportworker.cpp](../exportworker.cpp#L94)

## Encounter text, formatting, translation and publishing

### C09 — Create and edit an embedded text encounter
- **Availability:** Active.
- **UI entry:** Campaign → New Text/New Entry, or tree context menu → New Entry. Enter a required name and rich text; an existing text/HTML/Markdown file may be loaded into the new entry.
- **Operation:** The selected text editor supports embedded HTML/rich text and stores the edited document back to the encounter after edits/deactivation. Text encounters may also have background layers/images and a background color.
- **Persistence/caveats:** Embedded body content, translation state/text, width, scroll speed, animation state, background color and layer scene serialize with the campaign. The editor’s delayed store means save after editing or change selection/deactivate before treating the XML as the persisted copy. [mainwindow.cpp](../mainwindow.cpp#L1023), [newentrydialog.cpp](../newentrydialog.cpp#L296), [newentrydialog.cpp](../newentrydialog.cpp#L708), [encountertextedit.cpp](../encountertextedit.cpp#L148), [encountertextedit.cpp](../encountertextedit.cpp#L632), [encountertext.cpp](../encountertext.cpp#L231), [encountertext.cpp](../encountertext.cpp#L348)

### C10 — Link text to an external file
- **Availability:** Conditional on a readable/writable local `.txt`, `.htm`, `.html` or `.md` file.
- **UI entry:** Campaign → New Linked Entry; browse/select or drop a supported source file. Linked entry selection exposes code view for HTML/Markdown.
- **Operation:** The linked object reads the external file, watches for changes while active and reloads it after a debounced filesystem notification. Editing writes through to the linked file. Markdown front matter is separated from the rendered body and retained as metadata.
- **Persistence/caveats:** The campaign stores the linked-file path and text presentation properties, not an authoritative embedded body copy; the file is the content source. The import/export worker does not currently bundle linked text files. [mainwindow.cpp](../mainwindow.cpp#L1028), [newentrydialog.cpp](../newentrydialog.cpp#L307), [newentrydialog.cpp](../newentrydialog.cpp#L750), [encountertextlinked.cpp](../encountertextlinked.cpp#L65), [encountertextlinked.cpp](../encountertextlinked.cpp#L92), [encountertextlinked.cpp](../encountertextlinked.cpp#L144), [encountertextlinked.cpp](../encountertextlinked.cpp#L178), [encountertextlinked.cpp](../encountertextlinked.cpp#L221), [encountertextlinked.cpp](../encountertextlinked.cpp#L263)

### C11 — Rich formatting, hyperlinks and checklist marks
- **Availability:** Active.
- **UI entry:** Text ribbon, formatting controls embedded in the text editor, and Ctrl+B/Ctrl+I/Ctrl+U.
- **Operation:** Choose font family, point size, bold, italic, underline, foreground color and paragraph alignment; choose whether rich paste is accepted; add/remove a hyperlink on selected/current text; add/remove a checkbox mark at the paragraph start. Encounter links are routed through the application’s link activation handler.
- **Persistence/caveats:** Formatting is stored in the embedded HTML or external linked file according to entry type. Rich-paste preference is an application option, not campaign content. [ribbontabtext.cpp](../ribbontabtext.cpp#L8), [ribbonframetext.cpp](../ribbonframetext.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L486), [mainwindow.cpp](../mainwindow.cpp#L496), [encountertextedit.cpp](../encountertextedit.cpp#L254), [encountertextedit.cpp](../encountertextedit.cpp#L344), [encountertextedit.cpp](../encountertextedit.cpp#L379), [encountertextedit.cpp](../encountertextedit.cpp#L384), [texteditformatterframe.cpp](../texteditformatterframe.cpp#L73), [texteditformatterframe.cpp](../texteditformatterframe.cpp#L148)

### C12 — Translate/obfuscate encounter text
- **Availability:** Active; this is an in-app text transformation workflow, not a network translation service.
- **UI entry:** Text ribbon → Translate Text for an embedded text encounter.
- **Operation:** The dialog presents original and translated panes, target DC and die roll (including Roll d20), font/color/weight/italic/underline choices, and options for how original/translated words appear. Its transform preserves words according to the roll/DC probability and substitutes letters in other words. Accept stores translated HTML and enables translated display; cancel rejects the new state.
- **Persistence/caveats:** Original text, translated text and the translated-active flag serialize with the campaign. [ribbontabtext.cpp](../ribbontabtext.cpp#L22), [mainwindow.cpp](../mainwindow.cpp#L498), [encountertextedit.cpp](../encountertextedit.cpp#L460), [texttranslatedialog.cpp](../texttranslatedialog.cpp#L10), [texttranslatedialog.cpp](../texttranslatedialog.cpp#L96), [texttranslatedialog.cpp](../texttranslatedialog.cpp#L112), [encountertext.cpp](../encountertext.cpp#L312), [encountertext.cpp](../encountertext.cpp#L323), [encountertext.cpp](../encountertext.cpp#L348)

### C13 — Animate and publish text to the player window
- **Availability:** Active.
- **UI entry:** Select a text entry → Publish ribbon; Text ribbon provides animation on/off, speed, width, rewind and play/pause; layer menu exposes the text encounter’s layers.
- **Operation:** Publishing creates a text renderer for the player display, with background and layer scene. Animated text can be rewound and played/paused; publish button color and rotation are shared by ribbon tabs. The Players Window toggle shows/hides the separate output window.
- **Persistence/caveats:** Text animation/width/speed/background and layers are campaign data; renderer playback position and open-window state are session/runtime behavior. The Text Publish dialog is a separate static-image preview/publish path. [encountertextedit.cpp](../encountertextedit.cpp#L427), [encountertextedit.cpp](../encountertextedit.cpp#L448), [encountertextedit.cpp](../encountertextedit.cpp#L508), [encountertextedit.cpp](../encountertextedit.cpp#L565), [mainwindow.cpp](../mainwindow.cpp#L478), [publishgltextrenderer.cpp](../publishgltextrenderer.cpp#L190), [publishgltextrenderer.cpp](../publishgltextrenderer.cpp#L299), [publishgltextrenderer.cpp](../publishgltextrenderer.cpp#L333), [publishbuttonribbon.cpp](../publishbuttonribbon.cpp#L8), [publishbuttonribbon.cpp](../publishbuttonribbon.cpp#L92), [publishwindow.cpp](../publishwindow.cpp#L11), [textpublishdialog.cpp](../textpublishdialog.cpp#L11)

## Party management

### C14 — Create parties and manage party membership
- **Availability:** Active for local/manual membership; Conditional for D&D Beyond import.
- **UI entry:** Campaign ribbon → New Party / New Character; tree context menu has New Party and context-sensitive New PC/New NPC. The ribbon’s character button label follows whether the selected item is a Party or inside one.
- **Operation:** Create a party, optionally select its icon, create characters and place them under the Party in the tree, toggle active status with the character tree checkbox, and import a character through the character-import dialog or D&D Beyond URL/ID path.
- **Persistence/caveats:** Party, icon and child membership live in campaign XML; character active state is on the character data object. D&D Beyond requires a successful external HTTPS request. Character template/stat conversion internals are intentionally outside scope. [ribbontabcampaign.cpp](../ribbontabcampaign.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L338), [mainwindow.cpp](../mainwindow.cpp#L978), [mainwindow.cpp](../mainwindow.cpp#L985), [mainwindow.cpp](../mainwindow.cpp#L1016), [mainwindow.cpp](../mainwindow.cpp#L2503), [newentrydialog.cpp](../newentrydialog.cpp#L324), [characterimporter.cpp](../characterimporter.cpp#L74), [characterimporter.cpp](../characterimporter.cpp#L1383)

### C15 — View and publish a party roster
- **Availability:** Active roster display/publish; some adjacent controls are visibly incomplete.
- **UI entry:** Select a Party tree entry; the Party frame shows its icon and child-character cards. Double-clicking a card opens that character; clicking the party image allows replacing it. Publish outputs the party icon image.
- **Operation:** Cards show character name, race/class, HP, AC, initiative, speed, passive perception, abilities, icon and condition badges. The frame adapts the card grid to width.
- **Persistence/caveats:** The party icon is campaign data. Party roster and active flags derive from campaign children. “Update All” and per-character D&D Beyond sync callbacks are present but their bodies are commented out; encounter thresholds are currently rendered from zeroed values because the party-member aggregation is commented out. [partyframe.cpp](../partyframe.cpp#L36), [partyframe.cpp](../partyframe.cpp#L154), [partyframe.cpp](../partyframe.cpp#L220), [partyframe.cpp](../partyframe.cpp#L291), [partyframe.cpp](../partyframe.cpp#L326), [partycharactergridframe.cpp](../partycharactergridframe.cpp#L32), [partycharactergridframe.cpp](../partycharactergridframe.cpp#L67), [partycharactergridframe.cpp](../partycharactergridframe.cpp#L88), [party.cpp](../party.cpp#L90)

## Audio tracks and soundboard

### C16 — Add/play campaign audio tracks and external sound links
- **Availability:** Local audio is Active; Syrinscape/Syrinscape Online/YouTube are Conditional on platform/service/network availability.
- **UI entry:** Campaign ribbon → New Sound / Syrinscape / Syrinscape Online / YouTube; select a track tree item for the Audio ribbon’s transport, repeat, mute and volume controls.
- **Operation:** New Sound selects a local file. URL classification creates local-file, Syrinscape URI, Syrinscape Online remote-control or YouTube track types. Local audio supports play/pause/stop, repeat, volume, mute and progress; YouTube uses a DMHelper URL-resolution network endpoint and libVLC; Syrinscape desktop links open through the OS URL handler. Syrinscape Online sends play/stop requests; its volume/mute/repeat setters are no-ops.
- **Persistence/caveats:** Track name/type/URL and applicable volume/repeat/mute settings serialize with the campaign. Local audio retains an external path and is not embedded unless included as an export asset. Syrinscape desktop integration is explicitly reported unsupported on macOS; the online and YouTube routes require network/service compatibility. [mainwindow.cpp](../mainwindow.cpp#L345), [mainwindow.cpp](../mainwindow.cpp#L1048), [mainwindow.cpp](../mainwindow.cpp#L1056), [mainwindow.cpp](../mainwindow.cpp#L1071), [mainwindow.cpp](../mainwindow.cpp#L1086), [audiofactory.cpp](../audiofactory.cpp#L11), [audiofactory.cpp](../audiofactory.cpp#L112), [audiotrack.cpp](../audiotrack.cpp#L89), [audiotrackfile.cpp](../audiotrackfile.cpp#L83), [audiotrackfile.cpp](../audiotrackfile.cpp#L148), [audiotracksyrinscape.cpp](../audiotracksyrinscape.cpp#L22), [audiotracksyrinscapeonline.cpp](../audiotracksyrinscapeonline.cpp#L30), [audiotracksyrinscapeonline.cpp](../audiotracksyrinscapeonline.cpp#L90), [audiotrackyoutube.cpp](../audiotrackyoutube.cpp#L117), [audiotrackyoutube.cpp](../audiotrackyoutube.cpp#L233), [ribbontabaudio.cpp](../ribbontabaudio.cpp#L8), [audiotrackedit.cpp](../audiotrackedit.cpp#L85)

### C17 — Organize and play soundboard groups/playlists
- **Availability:** Active.
- **UI entry:** Tools → Soundboard; add group, local sound, YouTube or Syrinscape. Drag campaign audio tracks into a group.
- **Operation:** Groups can expand/collapse, be removed, muted and have group volume; each track can be played/stopped, muted, have volume adjusted and display progress. Group mute state propagates to child controls. Multiple groups can reference campaign tracks; group/track ordering follows the soundboard model.
- **Persistence/caveats:** Campaign XML has a `<soundboard>` section; groups store name/volume/mute and references to track IDs with group-specific volume/mute. The audio tracks themselves remain campaign objects. [ribbontabtools.cpp](../ribbontabtools.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L2611), [soundboardframe.cpp](../soundboardframe.cpp#L8), [soundboardframe.cpp](../soundboardframe.cpp#L58), [soundboardframe.cpp](../soundboardframe.cpp#L167), [soundboardframe.cpp](../soundboardframe.cpp#L249), [soundboardgroupframe.cpp](../soundboardgroupframe.cpp#L13), [soundboardgroupframe.cpp](../soundboardgroupframe.cpp#L188), [soundboardgroupframe.cpp](../soundboardgroupframe.cpp#L200), [soundboardtrackframe.cpp](../soundboardtrackframe.cpp#L21), [soundboardtrackframe.cpp](../soundboardtrackframe.cpp#L73), [soundboardgroup.cpp](../soundboardgroup.cpp#L32), [soundboardgroup.cpp](../soundboardgroup.cpp#L127), [campaign.cpp](../campaign.cpp#L613)

## Campaign calendar/time

### C18 — Set campaign calendar date and time
- **Availability:** Active when a calendar data file is loaded.
- **UI entry:** Tools → Time & Date; campaign changes are connected to the widget. The calendar data source is configured through application options.
- **Operation:** Choose an available calendar, edit day/month/year, advance Next Day, set time in the time editor or rotate the clock face. Next Day advances the date and sets time to 07:00. The UI shows configured month alternatives and special-day names.
- **Persistence/caveats:** Active calendar name, date and time are saved in campaign XML; calendar definitions remain external application data. Campaign date/time changes mark the campaign dirty. Mapframe-owned travel/navigation behavior is not covered. [ribbontabtools.cpp](../ribbontabtools.cpp#L8), [mainwindow.cpp](../mainwindow.cpp#L744), [mainwindow.cpp](../mainwindow.cpp#L2629), [mainwindow.cpp](../mainwindow.cpp#L2323), [timeanddateframe.cpp](../timeanddateframe.cpp#L10), [timeanddateframe.cpp](../timeanddateframe.cpp#L92), [timeanddateframe.cpp](../timeanddateframe.cpp#L100), [timeanddateframe.cpp](../timeanddateframe.cpp#L114), [basicdateserver.cpp](../basicdateserver.cpp#L41), [basicdateserver.cpp](../basicdateserver.cpp#L240), [basicdate.cpp](../basicdate.cpp#L42), [campaign.cpp](../campaign.cpp#L502), [campaign.cpp](../campaign.cpp#L613)

### C19 — Read legacy campaign formats and upgrade on save
- **Availability:** Legacy.
- **UI entry:** Open a campaign XML through File → Open or by dropping it on the campaign tree; older campaigns may show a compatibility/upgrade prompt.
- **Operation:** Compatibility factories accept old node/tag forms for text, parties, campaigns and older entries; integer IDs are resolved for older formats. Older supported campaign versions can load, while versions newer than the running build are rejected.
- **Persistence/caveats:** Saving a pre-v3 campaign writes the current campaign schema/version and a one-time pre-v3 backup. Treat that save as a one-way compatibility change for older DMHelper versions. [mainwindow.cpp](../mainwindow.cpp#L2080), [mainwindow.cpp](../mainwindow.cpp#L2098), [campaign.cpp](../campaign.cpp#L106), [campaign.cpp](../campaign.cpp#L768), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L488), [encounterfactory.cpp](../encounterfactory.cpp#L36), [mainwindow.cpp](../mainwindow.cpp#L1773)

## Reproducible smoke scenarios

These are proposed manual tests, not tests executed during this audit.

1. **New/save/reopen:** Create a campaign with a non-default name/ruleset; Save As to a fresh directory; close and reopen. Assert campaign name/ruleset and seeded `Notes`, `Party`, `Adventures`, `World` entries remain; XML contains the current version and selected `lastElement`.
2. **Tree lifecycle:** Create a text object under `World`, rename it, move it under another parent, collapse that parent, save/reopen. Assert exactly one object exists at the new parent with the new name and saved row/expanded state.
3. **File drop matrix:** Drop one `.xml`, `.md`, `.txt`, image and video file on a campaign tree item. Assert XML opens as a campaign, Markdown creates a Linked Entry, text creates embedded Text Entry, and image/video launch the New Map entry flow with a proposed file.
4. **Embedded text persistence:** Create text with bold/color/alignment and a hyperlink; edit and change selection, save/reopen. Assert text and formatting survive and link text remains clickable through the app’s link activation path.
5. **Linked-file round trip:** Link a temp `.txt` file, modify it externally while selected, then edit within DMHelper. Assert external change appears in the frame and editor change is written to the same file. Save/reopen and assert linked path/content still resolve. Repeat for `.html` and `.md` code/render modes.
6. **Translation toggle:** Create embedded prose, open Translate Text, set DC/roll and accept a translation. Assert translated mode displays translated text, toggling off displays original, and save/reopen retains both bodies and current mode. Also cancel once and assert no accepted translation state was introduced.
7. **Export/import assets:** Export a campaign object with a local image/audio reference and descendants to a fresh directory with campaign and references enabled. Import into another parent with an asset folder selected. Assert object hierarchy and supported assets exist under the chosen folder and the import completion message reports success.
8. **Party membership/dashboard:** Create a party and two characters under it; check/uncheck active state in the tree; select party. Assert two roster cards appear, double-click opens the selected character, party icon replacement updates the tree/frame, and state survives campaign save/reopen. Confirm “Update All” is not assumed to refresh remote data.
9. **Audio transport/soundboard:** Add a local audio file, verify track appears in campaign tree and Soundboard, add it to a group, adjust volume/mute/repeat, play/pause/stop, save/reopen. Assert group references the same campaign track ID and saved controls restore. Test external track types only with valid service URLs/accounts.
10. **Calendar persistence:** Open Tools → Time & Date, choose another configured calendar, change to a valid date/time, advance one day. Assert date advances by one and time becomes 07:00; save/reopen and verify calendar/date/time restore.
11. **Close dirty prompt and version path:** Change a saved campaign then close and verify Yes saves, No discards and Cancel leaves it open. Open a supported pre-v3 sample, accept upgrade warning, save, and verify a pre-v3 backup is present; confirm a newer unsupported version is rejected.

## Documentation chapter suggestions

1. Campaign lifecycle: create, ruleset choice, save/open/recent, dirty close prompt, version upgrades/backups.
2. Campaign tree: hierarchy, rename/reorder, create/remove, active party member checkbox, OS file drops.
3. Object exchange and portability: export selections/options, import destination/assets, relative paths, linked-file and map-layer limitations.
4. Encounter text authoring: embedded versus linked files, supported formats, rich formatting, hyperlinks, checkboxes and code view.
5. Translation and player presentation: translate workflow, animated scroll controls, layers, publishing and Players Window.
6. Party management: create parties/PCs/NPCs, membership/active toggle, roster/publish, explicit D&D Beyond and threshold limitations.
7. Audio: campaign track types, transport controls, external service requirements, soundboard groups/playlists and persistence.
8. Campaign calendar: configured calendars, date/time editing, Next Day semantics and campaign persistence.

## Inspected `.cpp` files

All links below point to inspected implementation files; ranges were read where needed for large files.

**Campaign/object lifecycle and file operations (23):** [campaign.cpp](../campaign.cpp#L106), [campaignobjectbase.cpp](../campaignobjectbase.cpp#L31), [campaignobjectfactory.cpp](../campaignobjectfactory.cpp#L11), [campaignobjectframe.cpp](../campaignobjectframe.cpp#L1), [campaignobjectframestack.cpp](../campaignobjectframestack.cpp#L1), [campaigntree.cpp](../campaigntree.cpp#L20), [campaigntreeitem.cpp](../campaigntreeitem.cpp#L1), [campaigntreemodel.cpp](../campaigntreemodel.cpp#L114), [newcampaigndialog.cpp](../newcampaigndialog.cpp#L8), [newentrydialog.cpp](../newentrydialog.cpp#L1), [encounterfactory.cpp](../encounterfactory.cpp#L1), [campaignexporter.cpp](../campaignexporter.cpp#L6), [exportdialog.cpp](../exportdialog.cpp#L1), [exportworker.cpp](../exportworker.cpp#L1), [objectimportdialog.cpp](../objectimportdialog.cpp#L1), [objectimportworker.cpp](../objectimportworker.cpp#L1), [campaignnotesdialog.cpp](../campaignnotesdialog.cpp#L1), [overlayseditdialog.cpp](../overlayseditdialog.cpp#L1), [emptycampaignframe.cpp](../emptycampaignframe.cpp#L1), [ribbontabfile.cpp](../ribbontabfile.cpp#L1), [ribbontabcampaign.cpp](../ribbontabcampaign.cpp#L1), [ribbonmain.cpp](../ribbonmain.cpp#L1), [mainwindow.cpp](../mainwindow.cpp#L322).

**Encounter text and publishing (12):** [encountertext.cpp](../encountertext.cpp#L20), [encountertextlinked.cpp](../encountertextlinked.cpp#L15), [encountertextedit.cpp](../encountertextedit.cpp#L29), [texteditformatterframe.cpp](../texteditformatterframe.cpp#L6), [textpublishdialog.cpp](../textpublishdialog.cpp#L8), [texttranslatedialog.cpp](../texttranslatedialog.cpp#L10), [ribbontabtext.cpp](../ribbontabtext.cpp#L1), [ribbonframetext.cpp](../ribbonframetext.cpp#L1), [publishbuttonproxy.cpp](../publishbuttonproxy.cpp#L1), [publishbuttonribbon.cpp](../publishbuttonribbon.cpp#L1), [publishgltextrenderer.cpp](../publishgltextrenderer.cpp#L1), [publishwindow.cpp](../publishwindow.cpp#L1).

**Party management (5):** [party.cpp](../party.cpp#L8), [partyframe.cpp](../partyframe.cpp#L13), [partycharactergridframe.cpp](../partycharactergridframe.cpp#L11), [partyframecharacter.cpp](../partyframecharacter.cpp#L6), [characterimporter.cpp](../characterimporter.cpp#L74).

**Audio and soundboard (15):** [audiofactory.cpp](../audiofactory.cpp#L11), [audioplaybackframe.cpp](../audioplaybackframe.cpp#L8), [audiotrack.cpp](../audiotrack.cpp#L8), [audiotrackedit.cpp](../audiotrackedit.cpp#L7), [audiotrackfile.cpp](../audiotrackfile.cpp#L10), [audiotracksyrinscape.cpp](../audiotracksyrinscape.cpp#L7), [audiotracksyrinscapeonline.cpp](../audiotracksyrinscapeonline.cpp#L9), [audiotrackurl.cpp](../audiotrackurl.cpp#L3), [audiotrackyoutube.cpp](../audiotrackyoutube.cpp#L14), [ribbontabaudio.cpp](../ribbontabaudio.cpp#L1), [soundboardframe.cpp](../soundboardframe.cpp#L1), [soundboardgroup.cpp](../soundboardgroup.cpp#L1), [soundboardgroupframe.cpp](../soundboardgroupframe.cpp#L13), [soundboardtrack.cpp](../soundboardtrack.cpp#L1), [soundboardtrackframe.cpp](../soundboardtrackframe.cpp#L1).

**Calendar/time (5):** [basicdate.cpp](../basicdate.cpp#L5), [basicdateserver.cpp](../basicdateserver.cpp#L11), [timeanddateframe.cpp](../timeanddateframe.cpp#L10), [ribbontabtools.cpp](../ribbontabtools.cpp#L1), [ribbontabworldmap.cpp](../ribbontabworldmap.cpp#L1).

**Total: 60 `.cpp` files inspected.** MainWindow review was restricted to in-scope wiring/handlers; `MapFrame` was not inspected.

## Plausible owned files not inspected

These are adjacent implementation/UI files that may contain additional behavior; they were not read, so any behavior outside the cited paths remains explicitly unverified:

- Campaign/tree/asset: `mruhandler.cpp`, `mruaction.cpp`, `optionscontainer.cpp`, `dmhfilereader.cpp`, `campaignobjectbase`/`Campaign` headers for declarations not needed by cited implementations.
- Encounter/publishing: `publishglframe.cpp`, `publishglrenderer.cpp`, `publishglimage.cpp`, `publishbuttonframe.cpp`, `layerseditdialog.cpp`, `textbrowsermargins.cpp`, and `linkActivated` implementation in `mainwindow.cpp`.
- Party import integration: `characterimportdialog.cpp` and `characterimportheroforgedialog.cpp`; D&D Beyond network processing beyond the inspected import entry/request handoff was not audited.
- Soundboard/access surfaces: `popupaudio.cpp`, `popupspreviewframe.cpp`, `ribbontabtools` UI resources and the soundboard `.ui` files.
- Calendar configuration: `optionsdialog.cpp`, `optionscontainer.cpp`, `clockframe.cpp`, and the calendar XML data file; only the calendar loader, campaign date/time model and Time & Date UI implementation were traced.
- Map-specific navigation/travel and mapframe behavior were intentionally not inspected (maps agent owns that boundary).
