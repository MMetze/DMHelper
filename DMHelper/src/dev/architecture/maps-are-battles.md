# Maps are battles

Status: decided and implemented 2026-12-08 (v3.1 file format, Prep/Play plan Phases 5a–5c,
[../plans/prep-play-layout.md](../plans/prep-play-layout.md)).

## Decision

- There is one kind of map-like entry: `EncounterBattle`. A *map* is a battle whose token layers hold no combatants
  and no effects; a token layer that carries only the party icon does not count (`EncounterBattle::isMap()`). The
  tree shows the map icon for such a battle and switches to the battle icon as soon as it stops being one.
- `Map` and `MapFrame` are gone from the active code. `Map` remains only to read v3.0 and older files; it is never
  created, edited or saved.
- **New entries.** Map and Media in New Entry create a battle without token layers, with initiative type
  `InitiativeType_None` and the initiative panel collapsed (`newentrydialog.cpp`). Media has one picture/video layer.
  Map (since 2026-12-30) takes an optional map file and optional layers, but needs a map file or a blank layer, because
  one of them sets the scene size. Order from the bottom: blank, picture/video, grid, drawing, FoW, cloud, particle.
  The effects sit above the fog because a token layer added later goes below the fog and must be below the weather.
- **Picture files belong to layers.** Change, reload and colourise are image-layer actions
  (`LayerImage::editSettings`: Change Image File…, Reload Image File, Colorize…). The Map tab's Edit File and the
  tree's Edit File… were removed.
- **Distance scale.** Superseded 2026-12-29 (see [workspace-modes.md](workspace-modes.md), Ribbon simplification):
  measuring uses the nearest grid's distance per square (`GridConfig::getDistancePerSquare`, default 5). The old
  per-battle `BattleDialogModel::distanceScale` (units per `MAP_DISTANCE_SCALE_PIXELS` = 1000 scene pixels) has no UI;
  on load it becomes each grid's distance per square, and only a battle without a grid still measures with it
  (`BattleDialogGraphicsScene::applyDistanceScale`).
- **Party icon.** It is a token on a token layer (normally one called "Party", added on top when Show Party is first
  turned on and there is no token layer). Its size is the grid scale of the grid nearest the selected layer, so the
  grid's Size and Resize set it (the World Map tab's own Scale and Resize were removed 2026-12-29). Show Party
  starts off where there is no party icon.
- **Adding tokens to a map.** Adding a combatant, effect or spell where there is no token layer asks to create one
  (`BattleFrame::validateTokenLayerExists`). It goes directly below the first fog of war layer, so fog still hides
  tokens from the players, or on top if there is no fog.
- **Markers** live on the battle model and work on maps and battles alike. Icon scale 100 is one grid square.
- **Battles built on a map, in any tree order** (2027-01-01). A battle shows the map's picture and fog through
  `LayerReference` layers, saved as the map's id and the layer's id. Entries are post-processed in file order and a
  battle builds its layers during its own visit, so a battle above its map used to find the map without layers: the
  reference stayed empty and the battle showed no picture and no fog. A reference that can't find its layer now
  registers with the campaign (`Campaign::addUnresolvedLayerReference`), and `Campaign::resolveLayerReferences` looks
  again once every entry is read: at the end of `Campaign::postProcessXML` when opening, and at the end of
  `ObjectImportWorker::postProcessBattles` when importing (imported battles are read after the campaign's own
  post-processing). The late lookup also copies the layer's position and size, resolves a reference it points at
  first, and updates the scene's layer scales. It emits no `dirty()`. Nothing depends on the tree order, and files
  saved while broken recover, because the ids were always kept. Smoke checks: `layer_reference_before_target_*`.
- **Conversion.** Opening a campaign older than v3.1 warns the user, then `LegacyMapConverter::convert` replaces
  every `Map` with a battle that keeps its ID, tree position, children, layers, markers (rescaled to keep their size),
  party icon, camera, background colour, audio track and distance scale; references to the map are re-pointed to the
  battle. The campaign is marked dirty, and the first save writes a `pre-v3-1` backup and the v3.1 version stamp, which
  older builds refuse (see [campaign-file-version.md](campaign-file-version.md)).

## Why

Maps and battles had grown two copies of the same machinery (layers, fog, camera, publishing, markers, measuring),
each with its own frame and ribbon wiring, and features added to one were missing from the other (drawing, the grid,
markers on battles). A single model and a single frame removes that duplication, lets a map become a battle by adding
tokens, and is required by the Prep/Play layout, where any entry must open in either pane with one set of controls.

## User-facing summary

Maps are battles with no combatants. They open with the same View, Map, Combat and World Map tabs, and everything you
can do on a map you can do on a battle. Add a token layer and a map becomes a battle. Pictures are changed,
reloaded and colourised from the picture layer's settings. The distance Scale is 0 to measure by the grid, or the
distance that 1,000 pixels represent. Campaigns from older versions are converted when opened, and a `pre-v3-1`
backup is kept when they are first saved.

## Code

`encounterbattle.h/.cpp` (`isMap`, map icon), `legacymapconverter.h/.cpp`, `newentrydialog.cpp`, `battleframe.cpp`
(party icon, markers, world map settings), `battledialoggraphicsscene.cpp` (`applyDistanceScale`), `layerimage.cpp`
(`editSettings`, `changeFile`, `reloadFile`, `colorize`), `campaigntreemodel.cpp` (map icon), `mainwindow.cpp`
(`openCampaign` conversion and warning, `doSaveCampaign` backup), `layerreference.cpp` (`resolveReference`),
`campaign.cpp` (`resolveLayerReferences`), `objectimportworker.cpp` (`postProcessBattles`). User guide: `doc-src/users-guide/05-maps.md`,
`06-layers.md`.
