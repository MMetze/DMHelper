# Maps are battles

Status: decided and implemented 2026-12-08 (v3.1 file format, Prep/Play plan Phases 5a–5c,
[../plans/prep-play-layout.md](../plans/prep-play-layout.md)).

## Decision

- There is one kind of map-like entry: `EncounterBattle`. A *map* is a battle whose token layers hold no combatants
  and no effects; a token layer that carries only the party icon does not count (`EncounterBattle::isMap()`). The
  tree shows the map icon for such a battle and switches to the battle icon as soon as it stops being one.
- `Map` and `MapFrame` are gone from the active code. `Map` remains only to read v3.0 and older files; it is never
  created, edited or saved.
- **New entries.** Map and Media in New Entry create a battle with a picture/video layer (plus a FoW layer for Map),
  initiative type `InitiativeType_None` and the initiative panel collapsed (`newentrydialog.cpp`).
- **Picture files belong to layers.** Change, reload and colourise are image-layer actions
  (`LayerImage::editSettings`: Change Image File…, Reload Image File, Colorize…). The Map tab's Edit File and the
  tree's Edit File… were removed.
- **Distance scale.** `BattleDialogModel::distanceScale` is per battle: 0 means "use the grid scale"; a value above 0
  is units per `MAP_DISTANCE_SCALE_PIXELS` (1000) scene pixels (`BattleDialogGraphicsScene::applyDistanceScale`). It
  is edited in the View tab's Scale box.
- **Party icon.** It is a token on a token layer (normally one called "Party", added on top when Show Party is first
  turned on and there is no token layer). Its size is the grid scale of the grid nearest the selected layer, so the
  World Map tab's Scale and Resize edit that grid (`BattleFrame::setPartyScale`, `getCurrentGridScale`). Show Party
  starts off where there is no party icon.
- **Adding tokens to a map.** Adding a combatant, effect or spell where there is no token layer asks to create one
  (`BattleFrame::validateTokenLayerExists`). It goes directly below the first fog of war layer, so fog still hides
  tokens from the players, or on top if there is no fog.
- **Markers** live on the battle model and work on maps and battles alike. Icon scale 100 is one grid square.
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
(`openCampaign` conversion and warning, `doSaveCampaign` backup). User guide: `doc-src/users-guide/05-maps.md`,
`06-layers.md`.
