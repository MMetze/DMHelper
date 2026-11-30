# Maps, layers and player presentation — feature audit

Audit date: 2026-10-11. Read-only source audit of `DMHelper\src`; no Git operations, repository changes, builds, runtime execution, or bug hunt. The applicable `src\.github\instructions\cpp-qt.instructions.md` was read. This is a feature/documentation section for integration into `src\doc`: all source links below intentionally use a parent-relative source filename and line anchor, **not** the physical location of this session artifact.

**Coverage:** 68 stable feature IDs, 14 proposed smoke cases, 6 conditional cases, 78 owned `.cpp` files inspected at full-file, selected-range, or focused symbol/persistence/UI-index level; 25 owned `.cpp` candidates remain index-only/uninspected. Four additional integration `.cpp` files were sampled. “Inspected” does not mean every line was read. Proposed tests have not been executed.

**Human-supplied manifest baseline:** audited branch `v3.12`, HEAD `398d167f9f0d3c6aee720c3047160b445100715e`; 336 registered local `.cpp` files, or 350 including 14 archived shared references. Two additional disk files are unregistered: `characterframe.cpp` and `mapvideothumbnailgrabber.cpp`. This baseline was supplied by the coordinator, not independently inspected through Git. The 78-file inspection count includes the latter as **unregistered/nonactive source evidence**, not an active-build feature. Session/agent workspace evidence may differ from the audited baseline; retain the supplied baseline when assembling the audit. Deliverables remain session artifacts, with no repository edits.

Ownership: map*, layer*, grid*, movementmodehelper, fow*, undo*, camera*, publish*, overlay*, video*, Map/World Map/Battle Map/Battle View ribbons. Combat creation, initiative, combatant/effect model editing and battle-frame mechanics are the combat audit's responsibility; campaign/content editing is the campaign audit's responsibility. Battle-frame inspection here is restricted to presentation wiring and renderer selection.

## Availability and persistence conventions

- **Active** = a visible UI entry and source wiring were found; this is not a runtime pass.
- **Contextual** = available only with a map, battle, campaign, media file, layer type, or hardware context.
- **Limited** = implementation exists but UI reachability or a particular context is absent/stubbed.
- **Disabled/legacy** = not an ordinary current user-facing path; do not turn a compile flag on to test it.
- **Campaign XML** means serialization fields were found, not a verified save/reload result. Media and textures generally remain external files referenced by paths; saving is not the same as embedding/copying all assets.
- General layer serialization covers name/order, DM/player visibility, link-up, opacity, x/y/w/h and object IDs ([Layer](../layer.cpp#L317)); scene serialization/loading covers selected layer, scale and typed layer children ([LayerScene](../layerscene.cpp#L42)). Specialized rows identify additional state.
- Tool modes, transient previews, running playback, window placement/fullscreen, and undo history must not automatically be described as durable campaign data.

## Feature inventory

### Map creation, source files and Maps Manager

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M01 | Campaign New Map → New Entry Map page: name, browse/type a local image or video path, preview; optional FoW; dropped file on preview is also accepted. | Contextual: campaign required; recognized image/video source required. Creates an image/video layer and optional FoW, with inferred scene scale; map name/base data and layers saved. This is not a web-map downloader. | [New Map](../mainwindow.cpp#L1038), [Map page wiring](../newentrydialog.cpp#L101), [creation](../newentrydialog.cpp#L420), [drop handling](../newentrydialog.cpp#L249) |
| M02 | Blank map: combat map selector “Create Blank Map…” → color and width/height dialog; also Layers → New → Blank. | Contextual. Blank color/size are saved as a blank layer. The direct New Entry **Map** page requires a media file; do not advertise a standalone blank world-map creation button there. Width/height dialog validators cover 1–9999. Combat creation mechanics belong to combat audit. | [selector entries](../mapselectdialog.cpp#L118), [blank selection](../newentrydialog.cpp#L999), [blank dialog](../mapblankdialog.cpp#L5), [blank layer creation](../layerseditdialog.cpp#L158) |
| M03 | Map ribbon Edit File, or map right-click Edit File: replace selected image/video source; fallback to priority image then video. Battle Map ribbon Reload Map is separately routed to battle frame. | Contextual. Replacing does not automatically switch an image layer into a video layer or vice versa. Layer stack is retained; source paths saved. Blank-only maps have no media source to replace. Battle reload details need combat audit confirmation. | [replacement](../mapframe.cpp#L486), [context menu](../mapframescene.cpp#L149), [battle reload wiring](../mainwindow.cpp#L585) |
| M04 | Map ribbon Colorize: original/result preview, Apply, Reset; Sepia, Greyscale, Darkness, Morning presets; RGB mixing matrix and channel scaling; optional color overlay/opacity. | Contextual to map background imagery. Dialog acceptance applies filter to map imagery; filter coefficients/overlay settings saved on image layers, not destructive edits to the external image. Video has separate Effect Video controls. | [entry](../mapframe.cpp#L290), [controls/presets](../mapcolorizedialog.cpp#L21), [filter serialization](../layerimage.cpp#L374) |
| M05 | Tools → Maps Manager: Browse to add root directories; remove selected root directory. | Active even without campaign for browsing. Directory list written to options/settings, not campaign. Duplicate roots ignored; removal is a library-root operation, not deleting map files. | [entry](../mainwindow.cpp#L368), [root add/remove](../mapmanagerdialog.cpp#L170) |
| M06 | Maps Manager Refresh; recursive incremental directory scan, hierarchical library with file-type icons and grouped filename variants. | Active. Scanning status is transient; directory models/tags cached separately. Grouping needs at least three candidates and skips very large directories (>500 files). Recognized library classes also include audio/documents, but map creation actions are image/video-only. | [scan/refresh](../mapmanagerdialog.cpp#L229), [classification](../mapmanagerdialog.cpp#L984), [variants](../mapmanagerdialog.cpp#L1068) |
| M07 | Maps Manager tags editor: edit one entry; select multiple entries and add combined tags; commit with Enter or focus loss. | Active. Single-entry editing replaces that entry's tag list; multi-entry editing adds tags without erasing each entry's existing tags. Cached library metadata, not campaign XML. | [commit filter](../mapmanagerdialog.cpp#L670), [single/multiple tag edits](../mapmanagerdialog.cpp#L932) |
| M08 | Maps Manager Auto Tag: generate tags from filenames/directories/type conventions for selected items. | Active. Tagging is library metadata, not image modification. Existing tags are preserved when generated tags are appended. | [Auto Tag wiring](../mapmanagerdialog.cpp#L61), [implementation](../mapmanagerdialog.cpp#L341), [tag extraction](../mapmanagerdialog.cpp#L1262) |
| M09 | Maps Manager search/filter, Browse Tags chooser, Clear Filter. | Active. `#tag` tokens force tags; recognized plain tag tokens are tags; remaining words form free-text search. Clear resets search/tags and scrolls selection into view. Filtering is transient. | [search parser](../mapmanagerdialog.cpp#L454), [tag chooser](../mapmanagerdialog.cpp#L402), [clear](../mapmanagerdialog.cpp#L64) |
| M10 | Maps Manager selection preview; image double-click or preview magnifier opens scrollable image window; Escape/Return closes it. | Active for readable images. Selected videos use generated still thumbnails; the full preview window uses `QPixmap(file)` and is not a movie player. Multi-selection says no preview. Cached stills are separate from campaign. | [image preview](../mapmanagerdialog.cpp#L132), [video thumbnail](../mapmanagerdialog.cpp#L873), [multi-selection](../mapmanagerdialog.cpp#L908) |
| M11 | Maps Manager Create Entry creates a map using selected image/video. | Contextual: campaign open and single media selection. Opens ordinary new-entry creation under the current campaign object; creates campaign data rather than moving library files. | [button availability](../mapmanagerdialog.cpp#L692), [signal](../mapmanagerdialog.cpp#L633), [receiver](../mainwindow.cpp#L2940) |
| M12 | Maps Manager Add Layer appends selected image/video to current map. | Contextual: selected campaign object must be a **Map**; not enabled for a selected battle. New layer and external source path saved. Appends without replacing existing layers. | [availability](../mainwindow.cpp#L2914), [add receiver](../mainwindow.cpp#L2952), [button gating](../mapmanagerdialog.cpp#L692) |

### World-map party travel and markers

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M13 | World Map ribbon Show Party toggle. | Contextual: map selected; party or alternate icon must exist. Show-party state saved; actual icon item created/removed according to model state. | [ribbon](../ribbontabworldmap.cpp#L14), [model binding](../mainwindow.cpp#L655), [icon lifecycle](../mapframe.cpp#L2022) |
| M14 | Show Party dropdown: campaign party icons, Default Icon, Choose icon… local image. | Contextual. Party reference/alternate icon saved; dropdown tracks parties as registered/removed. Custom icon remains external. This selects a presentation token, not party membership. | [choices](../ribbontabworldmap.cpp#L20), [selection](../ribbontabworldmap.cpp#L152), [serialization](../map.cpp#L821) |
| M15 | World Map Scale spin; drag party icon in DM view to represent travel. | Contextual. Scale changes token size and scene scale used by related map tools; position saved via model and at deactivation. This is manual travel depiction, not route planning or calendar advancement. | [scale](../ribbontabworldmap.cpp#L15), [drag tracking](../mapframe.cpp#L2184), [icon sizing](../mapframe.cpp#L2022), [position XML](../map.cpp#L824) |
| M16 | Drag the party token in the player window. | Contextual: current map published, party shown, valid camera/scissor geometry. Converts player coordinates back into map space and updates the same party position. Do not generalize this to moving every layer or editing markers on player display. | [player interaction](../mapframe.cpp#L723), [coordinate conversion](../mapframe.cpp#L2207) |
| M17 | World Map Add Marker adds at visible viewport center; right-click background Add Marker… adds at clicked map position. | Contextual: map scene. Dialog acceptance adds marker and turns Show Markers on. Marker data saved separately from layer stack. | [ribbon/center creation](../mapframe.cpp#L391), [right-click](../mapframescene.cpp#L141) |
| M18 | Marker double-click/right-click Edit Marker…; right-click Delete Marker or dialog Delete; delete confirmation. Edit title, description, icon, color/colorize, icon scale, player visibility and linked encounter. | Contextual. Campaign XML stores marker properties/position. Built-in pin/banner/flag icons plus chosen files; recent icon choices saved in settings. Deletion is not a promised undoable action. | [edit/delete](../mapframe.cpp#L418), [dialog controls](../mapmarkerdialog.cpp#L22), [marker XML](../undomarker.cpp#L49) |
| M19 | Drag markers; click toggles description; Ctrl-click activates linked encounter. | Contextual: map and valid linked encounter. Drag stores position; description-expanded UI state is transient. Link navigates campaign selection rather than publishing a new entry by itself. | [mouse actions](../mapmarkergraphicsitem.cpp#L178), [position](../mapmarkergraphicsitem.cpp#L150), [navigation](../mapframe.cpp#L178), [receiver](../mapframe.cpp#L2169) |
| M20 | World Map Show Markers toggle; per-marker “Player Visible”. | Contextual. Global show flag saved. DM can inspect private markers; player renderer creates tokens only for individually player-visible markers and paints them only when global Show Markers is on. Privacy should be demonstrated with both views. | [show flag](../mapframe.cpp#L385), [player filtering](../publishglmaprenderer.cpp#L533), [paint gate](../publishglmaprenderer.cpp#L312) |

### Grid, calibration, view, camera and measurement

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M21 | Battle Map Grid dropdown: Square, Isometric, Hex, Isometric Hex. | Contextual to battle grid controls; world map can contain Grid layers but its ribbon is not the full Battle Map grid editor. Type saved in GridConfig. | [four choices](../ribbontabbattlemap.cpp#L24), [binding](../mainwindow.cpp#L585), [XML](../gridconfig.cpp#L44) |
| M22 | Battle Map grid scale and angle numeric controls. | Contextual. Ribbon debounces numeric changes (750 ms), with type-sensitive controls; GridConfig saves scale/angle. Angle is grid geometry, not player-screen rotation. | [numeric wiring](../ribbontabbattlemap.cpp#L37), [debounce](../ribbontabbattlemap.cpp#L237), [configuration](../gridconfig.cpp#L44) |
| M23 | Battle Map X/Y offset sliders, line color and width, Snap to Grid. | Contextual. Offsets are percentages of grid spacing; style and snap saved. Snap relates to battle placement/movement, not a guarantee all world-map icons snap. | [controls](../ribbontabbattlemap.cpp#L40), [bindings](../mainwindow.cpp#L592), [saved state](../gridconfig.cpp#L44) |
| M24 | World Map/Battle Map Resize Grid: movable five-by-five calibration overlay, lower-right resize handle, accept/reject. | Contextual. World-map acceptance changes party/scene scale and nearest Grid layer scale/offset. Existing DM grids temporarily hidden and restored; world-map overlay capped against map bounds. Escape cancels; map key handling also accepts a pending sizer on non-Escape keypress. | [world-map setup](../mapframe.cpp#L342), [handles](../gridsizer.cpp#L170), [accept/restore](../mapframe.cpp#L2058), [key behavior](../mapframe.cpp#L1078) |
| M25 | Battle Map Grid Count control to calibrate by selecting map extent/cell count. | Contextual, UI route confirmed; detailed selection/count interaction belongs to battle-frame audit. Do not present a corresponding world-map Count button. Result is battle grid scale. | [button](../ribbontabbattlemap.cpp#L39), [receiver wiring](../mainwindow.cpp#L590) |
| M26 | Tools Lock Ratio; Lock Grid; Configure Grid Lock opens physical-display calibration with grid type, size, angle, drag-resize sizer, Auto Fit and Fullscreen. | Contextual. Options persist global lock/calibration values; Auto Fit depends on reported monitor physical dimensions. Locked battle grid disables camera full-map/couple/visible/select controls; it is not a world-map-only setting. Do not claim measured inches were runtime verified. | [tools wiring](../mainwindow.cpp#L373), [dialog](../configurelockedgriddialog.cpp#L28), [Auto Fit](../configurelockedgriddialog.cpp#L130), [camera gating](../ribbontabbattleview.cpp#L83) |
| M27 | View ribbon Zoom In, Zoom Out, Full Map/Fit, Select Zoom rectangle; Ctrl-wheel zoom. | Active for maps and routed to battle when battle selected. DM viewport zoom is independent of player camera. World-map view rectangle stored; `zoomOne()` exists but no ordinary 1:1 button route was established. | [ribbon](../ribbontabbattleview.cpp#L14), [routing](../mainwindow.cpp#L1643), [Ctrl-wheel](../mapframe.cpp#L190), [zoom implementation](../mapframe.cpp#L531) |
| M28 | Pan by map drag in move mode; Space/Ctrl drag or middle-button drag; scrollbars; right-click Center View. Escape/tab change returns to Move/cancels selection. | Active. Map viewport rectangle stored; transient mode/drag state is not saved. Modifier-panning temporarily overrides editing tools. | [pan override](../mapframe.cpp#L1227), [context Center](../mapframescene.cpp#L153), [cancel](../mapframe.cpp#L576), [view persistence](../mapframe.cpp#L1991) |
| M29 | Camera Visible sets player camera to revealed area. | Contextual. World-map calculation intersects visible FoW-layer revealed bounding rectangles with map bounds; empty result is ignored. This is a bounding viewport, not a per-token line-of-sight system. Camera rectangle saved. | [visible calculation](../mapframe.cpp#L654), [camera XML](../map.cpp#L832) |
| M30 | Camera Full Map; Camera Couple/Match DM View. | Contextual. Full Map uses layer-scene bounds. World-map Couple copies the current DM-visible rectangle; do not document it as permanent follow mode without battle-specific evidence. Camera saved separately from DM viewport. | [map/couple](../mapframe.cpp#L639), [view-copy](../mapframe.cpp#L2250), [ribbon](../ribbontabbattleview.cpp#L19) |
| M31 | Camera Select rectangle; Edit Camera drag body/edge/corner handles. | Contextual. Edit handles obey ratio/size locks; camera highlight reflects publish/lock state. Map camera rectangle saved. Cancel/Escape exits mode. | [modes](../mapframe.cpp#L679), [rectangle handling](../mapframe.cpp#L1773), [camera handles](../camerarect.cpp#L96) |
| M32 | Shared Publish controls rotate CW/CCW and choose background color. | Active with publishable current object. Rotation affects player renderer, not source image file or DM grid angle; proxy retains rotation while switching frames. Background color saved per map; map XML does not include rotation. Treat rotation as session presentation state. | [buttons](../publishbuttonribbon.cpp#L18), [proxy rotation](../publishbuttonproxy.cpp#L5), [map rotation](../mapframe.cpp#L814), [background XML](../map.cpp#L838) |
| M33 | View Distance straight ruler; Free Distance draws a route/path; world-map distance scale entry. | Contextual. World-map ruler uses pixel length × map scale / 1000 (fallback scene/party scale for straight ruler); free-path interaction requires positive map scale. Measurement graphics are temporary, not durable travel routes. Map scale saved. | [rulers](../mapframe.cpp#L1620), [free path](../mapframe.cpp#L1693), [scale entry](../ribbontabbattleview.cpp#L32), [XML](../map.cpp#L826) |
| M34 | Ruler pen color, width, Solid/Dashed/Dotted/Dash Dot/Dash Dot Dot styles; battle-only height-difference controls. | Contextual. Map ruler pen properties saved; battle height controls shown only for battle; world-map scale replaces them. Combat distance/height semantics belong to combat audit. | [line choices](../ribbontabbattleview.cpp#L37), [context visibility](../ribbontabbattleview.cpp#L70), [map XML](../map.cpp#L813) |
| M35 | View Pointer toggle; map `A` hotkey; configured pointer image appears at pointer positions in player presentation. | Contextual: pointer mode, active publish renderer. Pointer file comes from options; cursor position/mode transient. Not the old QLabel-arrow publishing path. | [toggle](../ribbontabbattleview.cpp#L51), [hotkey](../mapframe.cpp#L1098), [pointer interaction](../mapframe.cpp#L1855), [renderer connection](../mapframe.cpp#L2098) |

### Layer stack and type-specific presentation controls

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M36 | Publish Layers button/menu → Edit Layers…: add, remove with confirmation, move selected layer Up/Down; scene dimensions displayed. | Contextual to layered current object. New choices: Image, Video, Effect Video, FoW, Grid, Blank, Cloud Effect, Particle Effect, Drawing Layer; Tokens only when battle model supplied. Mutations are live, not a transactional Cancel/revert editor. Layer stack saved. | [menu](../publishbuttonribbon.cpp#L116), [current-frame routing](../mainwindow.cpp#L3116), [add types](../layerseditdialog.cpp#L99), [remove](../layerseditdialog.cpp#L190) |
| M37 | Select layer in dropdown or layer row; rename layer. | Contextual. Topmost layer appears first in dropdown/editor; selected index saved. Selection determines nearby FoW/Grid tool target, not necessarily the clicked media layer itself. | [reverse menu](../publishbuttonribbon.cpp#L131), [row selection](../layerseditdialog.cpp#L54), [name binding](../layerframe.cpp#L30), [FoW target](../mapframe.cpp#L760) |
| M38 | Layer DM Visible, Player Visible, combined visibility checkbox. | Active for layer rows. States independent and saved; hide DM need not hide player and vice versa. Hiding player video cleans up its active playback object. | [visibility wiring](../layerframe.cpp#L15), [saved flags](../layer.cpp#L323), [video hide](../layervideo.cpp#L106) |
| M39 | Layer Link Up follows visibility of layer above. | Contextual: non-top row with an above neighbor. Updates combined/DM/player visibility through editor propagation; this is not merging layers or linking their transforms. Link-up flag saved. | [propagation](../layerseditdialog.cpp#L239), [link initialization](../layerseditdialog.cpp#L261), [XML](../layer.cpp#L327) |
| M40 | Layer opacity slider/spin; x/y position; width/height; ratio lock for resize. | Contextual and type-sensitive. Name/geometry/opacity saved; reference geometry disabled and token width/height disabled. Draw/effect-specific implementation may not apply every generic geometry field visually. Ratio checkbox is editor behavior, not an identified serialized layer property. | [controls/gating](../layerframe.cpp#L39), [resize ratio](../layerframe.cpp#L286), [base XML](../layer.cpp#L329) |
| M41 | New Image layer: select source image, size/position/opacity/visibility; map Edit File/Colorize on media. | Contextual. DM pixmap and player texture are separate render paths. Source/filter settings saved; image files external. No dedicated image “Settings” dialog was found on LayerImage. | [add](../layerseditdialog.cpp#L116), [DM/player](../layerimage.cpp#L175), [image XML](../layerimage.cpp#L374) |
| M42 | New Video layer: local media file; row Audio and Looping toggles plus geometry/visibility. | Contextual, VLC/media required. Both toggle states saved; defaults on. DM shows still screenshot; player animates. No row transport timeline/seek/play-pause UI found. Hide/show publication can recreate/restart playback. | [add](../layerseditdialog.cpp#L128), [row controls](../layerframe.cpp#L68), [defaults](../layervideo.cpp#L38), [XML](../layervideo.cpp#L481) |
| M43 | New Blank layer with color and dimensions; row Settings reopens blank settings. | Active in layer editor. Color/geometry saved; paints plain background in both views. This is a layer, not generated terrain. | [new](../layerseditdialog.cpp#L158), [settings](../layerblank.cpp#L220), [XML](../layerblank.cpp#L244) |
| M44 | Reference layers appear when combat selects an existing campaign map; linked icon, shared source name/content; ordinary layer visibility controls. | Contextual. No New Reference choice in Layers editor. Serialized object/layer IDs resolved after loading; player/DM methods delegate to referenced layer. Geometry row controls disabled. Do not call these independent image copies; retain source map/assets. | [creation](../newentrydialog.cpp#L477), [resolution](../layerreference.cpp#L33), [delegate](../layerreference.cpp#L230), [row gating](../layerframe.cpp#L54) |
| M45 | Tokens layer, separately ordered/visible/positioned relative to other layers; New Tokens only in battle editor. | Contextual to battle model; not a generic world-map token-spawning UI. LayerTokens paints model combatants/effects; token membership/model mechanics belong to combat audit. Width/height disabled. | [new gate](../layerseditdialog.cpp#L103), [row gate](../layerframe.cpp#L61), [DM/player methods](../layertokens.cpp#L362), [membership XML](../layertokens.cpp#L1159) |
| M46 | Grid layer can be added, reordered, hidden independently in DM/player views. | Active in editor. Battle Map ribbon is detailed config entry; world-map Resize Grid targets nearest Grid if present. GridConfig saved under layer; no dedicated LayerGrid Settings dialog identified. | [add](../layerseditdialog.cpp#L154), [DM grid](../layergrid.cpp#L121), [XML](../layergrid.cpp#L288), [world-map targeting](../mapframe.cpp#L2070) |
| M47 | FoW layer Settings: color, Transparent background checkbox, texture file/browse, texture scale and preview. | Active for FoW layer. Appearance saved separately from reveal actions. Transparent here affects FoW presentation color alpha; not the circle erase toggle. Settings are read after dialog execution, so do not promise Cancel rolls back this dialog. | [settings](../layerfow.cpp#L770), [controls](../layerfowsettings.cpp#L17), [appearance/action XML](../layerfow.cpp#L1008) |
| M48 | Cloud Effect layer Settings: width/height noise frequencies, thickness, direction, speed, morph and color. | Active. DM uses static noise preview; player uses animated procedural effect. Settings change layer live, with preview rebuilt after dialog; values saved. Not battle spell-area creation. | [settings binding](../layereffect.cpp#L406), [controls](../layereffectsettings.cpp#L16), [player paint](../layereffect.cpp#L323), [XML](../layereffect.cpp#L523) |
| M49 | Particle Effect layer Settings: Custom/Rain/Snow presets; count, speed, direction, angle, length, opacity, width, movement, color. | Active. Preset applies values then returns combo to Custom. DM rain/snow preview is still; player animates particles. Settings fields saved, random current particle positions are not durable artwork. | [controls](../layerparticlesettings.cpp#L13), [presets](../layerparticlesettings.cpp#L149), [DM preview](../layerparticle.cpp#L182), [XML](../layerparticle.cpp#L477) |
| M50 | Drawing Layer + View Draw opens floating tool palette: freehand path, eraser, ellipse, rectangle, straight line, text; pen style/color/width, fill toggle/color, font family/size. | **Battle-context active**, via View routing/LayerDrawEngine. World-map `MapFrame::setDrawOn` is empty; adding a Draw layer does not establish interactive world-map drawing. Text prompts for text; fill/font controls enabled only for applicable tools. | [battle View binding](../mainwindow.cpp#L1667), [world-map stub](../mapframe.cpp#L713), [palette](../layerdrawtooldialog.cpp#L43), [engine](../layerdrawengine.cpp#L30) |
| M51 | Drawing objects selectable/movable; erase/delete selected objects; drawing content saved. | Contextual to active battle draw engine. Objects have separate paths/shapes/text and positions; add uses UndoDrawAddObject stack. Whole-object eraser is not a raster-brush claim. Tool palette settings/session selection not automatically persisted. | [graphics items](../layerdraw.cpp#L118), [Delete](../layerdrawengine.cpp#L125), [add undo](../layerdraw.cpp#L378), [object XML](../layerdrawobject.cpp#L108), [draw state XML](../layerdrawstate.cpp#L61) |

### FoW editing and undo availability

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M52 | Map/Battle Map Edit FoW, erase/re-cover toggle, Smooth toggle, brush size, circle/square brush drag. | Contextual to available nearest FoW layer. Map brush radius scales with party/scene scale; changes stored as layer action commands. World-map editing dims nonactive FoW layers and raises target for clarity. No automatic LOS implied. | [ribbon](../ribbontabmap.cpp#L12), [brush stroke](../mapframe.cpp#L1524), [layer focus](../mapframe.cpp#L760), [battle route](../mainwindow.cpp#L603) |
| M53 | Rectangular selection reveal/cover; polygon tool click vertices, double-click or right-click to finish; Escape cancels unfinished polygon. | Active FoW tools. Polygon requires at least three vertices. Map operations subtract layer position before saving coordinates; rectangle/polygon are hard-edge operations independent of the smooth brush setting. | [rectangle/polygon](../mapframe.cpp#L1374), [polygon XML](../undofowpolygon.cpp#L16) |
| M54 | Fill/Clear whole FoW button changes label/action according to erase mode; right-click Clear Fog of War. | Contextual. Confirmation precedes whole-layer fill/clear; action saved. Target is nearest FoW to selected layer, not necessarily every fog layer. | [label](../ribbontabmap.cpp#L94), [fill/clear](../mapframe.cpp#L236), [context](../mapframescene.cpp#L157) |
| M55 | Layer-specific FoW undo command infrastructure; brush/fill/rectangle/polygon action replay on load. | **Limited UI claim:** MapFrame `getUndoAction`/`getRedoAction` return null and `undoPaint` is stubbed. Do not advertise working world-map Ctrl+Z/Ctrl+Y from command classes alone. Battle undo UI must be confirmed by combat audit. Save records applied nonremoved actions and can discard commands hidden by a later fill; full redo tail/history not promised across reload. Marker UndoMarker is a QObject wrapper, not current QUndoCommand implementation. | [map action stubs](../mapframe.cpp#L220), [undo base](../undofowbase.cpp#L15), [saved actions](../layerfow.cpp#L1008), [marker wrapper](../undomarker.cpp#L10) |

### Player window, overlays and playback paths

| ID | Operations and UI entry | Availability, persistence and caveats | Source evidence |
|---|---|---|---|
| M56 | Publish shared ribbon/Ctrl+P; Player's Window show/hide toggle; select another publishable object. | Active. Current frame wired dynamically; proxy forces toggle/checkable behavior even if a frame requests otherwise. World maps use PublishGLMapRenderer; player central widget is PublishGLFrame. Visibility does not itself equal publish cancellation. Runtime renderer/window state not campaign content. | [shortcut](../mainwindow.cpp#L1635), [dynamic wiring](../mainwindow.cpp#L3116), [forced toggle](../publishbuttonproxy.cpp#L75), [map publish](../mapframe.cpp#L788), [window](../publishwindow.cpp#L17) |
| M57 | Toggle Publish off freezes last player content; toggle on resumes current object's live publishing. | Active. Renderer-null transition captures framebuffer into static image renderer instead of clearing window. Overlays remain a separate live composition. It is a presentation freeze, not pausing timers or saving a screenshot file. Frozen image not serialized campaign data. | [freeze transition](../publishglframe.cpp#L57), [unpublish](../mapframe.cpp#L788) |
| M58 | Player window `F` toggles fullscreen; Escape leaves fullscreen; standard movable/resizable window supports external display placement. | Active keyboard/window behavior. **No dedicated monitor/display selector found** in owned player UI/ribbon wiring; move window with OS facilities before fullscreen. Window placement/fullscreen persistence was not established. Multi-display behavior conditional on hardware. | [keys](../publishwindow.cpp#L94), [show/hide](../publishwindow.cpp#L109), [window creation](../mainwindow.cpp#L400) |
| M59 | Screenshot terminology: framebuffer capture for Freeze; media thumbnails/stills for maps/video previews. | Limited: **no player Screenshot/Save Screenshot UI found** in sampled current player window/ribbons/mainwindow. Internal `grabFramebuffer` and thumbnail caching are not a user-export command. Use OS screenshot facilities if needed; do not invent an in-app save button. | [frame capture](../publishglframe.cpp#L68), [thumbnail route](../layervideo.cpp#L437), [cache save](../videoplayerscreenshot.cpp#L44) |
| M60 | Campaign → Overlays editor: New Counter/Timer/Fear; select, rename, show/hide, delete, Up/Down ordering. | Contextual: campaign. Overlay list and subtype data saved; overlays paint separately on top of presentation, arranged vertically in list order. Delete mutates live campaign; no deletion confirmation identified. | [entry](../mainwindow.cpp#L351), [editor](../overlayseditdialog.cpp#L22), [types](../overlayseditdialog.cpp#L61), [layout](../overlayrenderer.cpp#L205), [base XML](../overlay.cpp#L39) |
| M61 | Counter overlay: editable integer and dynamic plus/minus buttons. | Active in overlay row. New default 10. Current counter saved; changing value redraws player icon. Not tied to initiative or a particular combatant unless user uses it that way. | [dynamic controls](../overlaycounter.cpp#L36), [value](../overlaycounter.cpp#L89), [XML](../overlaycounter.cpp#L119) |
| M62 | Timer overlay: seconds entry and dynamic Play/Stop toggle; player icon displays minutes:seconds; countdown stops at expiration. | Active. New default 600 seconds. Current seconds saved, running timer ID not serialized. Timer can keep running while map presentation is frozen/hidden; freeze does not call timer stop. No automatic encounter action/alarm was established from `timerExpired` alone. | [row](../overlaytimer.cpp#L36), [start/stop/expiration](../overlaytimer.cpp#L113), [XML](../overlaytimer.cpp#L152), [display](../overlaytimer.cpp#L197) |
| M63 | Fear overlay inserts FearFrame and displays campaign fear count with tinted icon. | Contextual: campaign reference required. Campaign's fear value drives renderer; fear-management specifics belong to campaign audit. It is not an independent counter value stored on each fear overlay. | [frame](../overlayfear.cpp#L23), [campaign signal](../overlayfear.cpp#L50), [rendered value](../overlayfear.cpp#L100) |
| M64 | Generic overlay scale/opacity/settings and redundant increase/decrease/play controls exist in shell. | **Not ordinary visible controls:** OverlayFrame explicitly hides them; counter/timer controls instead inserted dynamically. Base XML stores scale/opacity, but current UI does not justify advertising adjustable positioning/scale/opacity. Overlay renderer stacks visible overlays, not drag-position widgets. | [hidden controls](../overlayframe.cpp#L75), [base XML](../overlay.cpp#L44), [stacking](../overlayrenderer.cpp#L228) |
| M65 | Active layered video playback: VLC decodes CPU RGBA buffers → VideoPlayer → GL texture uploads; DM still preview versus animated player image; Audio/Looping toggles. | Active for ordinary Video and Effect Video layers. Requires local supported file and bundled/working VLC. Video layer uses `VideoPlayer`, not `VideoPlayerGLPlayer`, with queued renderer updates. GL texture presentation remains active even though GPU **decode** flag is disabled. Transport API capabilities alone do not imply a seek/volume UI on map ribbons. | [active creation](../layervideo.cpp#L542), [paint/upload](../layervideo.cpp#L234), [audio/loop API](../videoplayer.cpp#L164), [DM still](../layervideo.cpp#L168) |
| M66 | Effect Video layer Settings: no transparency, red/green/blue channel transparency, chosen transparent color with tolerance, colorize checkbox/color; preview; Audio/Looping inherited. | Active; **not** gated by disabled GPU decode flag. Acceptance commits effect parameters; cancel does not commit. Saved effect data plus video/base-layer XML. Player uses custom shader; preview processed from captured still. | [creation](../layerseditdialog.cpp#L139), [choices](../layervideoeffectsettings.cpp#L19), [commit](../layervideoeffect.cpp#L277) |
| M67 | Disabled GPU LayerVideo path and legacy publishers. | `LAYERVIDEO_USE_OPENGL` is commented out; GPU layer branch contains incomplete positioning/visibility handling and is not a normal test feature. PublishWindow currently uses PublishGLFrame, not old QLabel/QScrollArea PublishFrame. Battle still instantiates Image/Video renderer subclasses, but current base renderer paints LayerScene; legacy `initializeBackground`/`paintBackground` routines were not invoked by sampled current base path. Do not mark the whole battle publisher disabled merely because old routines remain. | [flag](../layervideo.h#L7), [incomplete alternate branch](../layervideo.cpp#L240), [legacy frame](../publishframe.cpp#L11), [battle class selection](../battleframe.cpp#L2817), [current layer paint](../publishglbattlerenderer.cpp#L346), [empty base updateBackground](../publishglbattlerenderer.cpp#L567) |
| M68 | Video screenshot helpers and caches: VideoPlayerScreenshot for ordinary layer/new-entry/manager stills; alternate GL screenshot/helper classes; unregistered MapVideoThumbnailGrabber source. | Active ordinary screenshot route confirmed. Still caches are not campaign media or frame-by-frame recording. GL helper presence is not evidence active LayerVideo GPU decode. **MapVideoThumbnailGrabber is unregistered and not active in the supplied build manifest**; its sampled implementation is not a user-facing feature or current Maps Manager path. External library decoding/cache behavior needs codec tests. | [ordinary cache](../videoplayerscreenshot.cpp#L17), [layer branch](../layervideo.cpp#L451), [new-entry still](../newentrydialog.cpp#L1109), [manager still](../mapmanagerdialog.cpp#L873), [alternate helper](../videoplayerglscreenshot.cpp#L37), [unregistered thumbnail source](../mapvideothumbnailgrabber.cpp#L86) |

### Movement helper scope note

`MovementModeHelper` parses comma-separated movement text, labels Walk/Custom/other modes, supplies fallback speed/default mode and common-mode intersections; effective custom speed comes from the combatant. It has **no standalone map UI**. Semantic references to `effectiveMovementSpeedFt` were found in `battledialoggraphicsscene.cpp` and `battleframe.cpp`; presentation consequences and mode-selection UI belong to the combat audit, rather than creating an extra world-map travel feature ([helper](../movementmodehelper.cpp#L39), [effective speed](../movementmodehelper.cpp#L149)). A zero-reference result for the namespace itself was not treated as proof of unreachability.

## Proposed smoke cases — not executed

Each case assumes a disposable test campaign and copied/local fixture assets. “Reload” means save explicitly, close and reopen the campaign; do not rely solely on whether an unsaved-change prompt appears.

| Case | Setup | Actions | Observable assertions / feature IDs |
|---|---|---|---|
| MS01 Import and replace | Campaign; asymmetric PNG/JPEG with recognizable corners; second image. | New Map, browse first image, enable FoW, accept; select image layer; Edit File to second image; save/reload. | Entry shows second image and retained stack/FoW; source path resolves after reopen; Cancel file picker changes nothing. M01/M03. |
| MS02 Blank and colorize | Battle creation UI plus blank dimensions; image map. | Choose Blank in combat selector, set color/size; separately add Blank layer to map; colorize image with Greyscale then Reset, accept selected result; reload. | Blank region dimensions/color visible; no false standalone blank Map-page button expected; image filter result survives reload without altering original file. M02/M04/M43. |
| MS03 Maps Manager library | Small folder with image, video, nonmedia file, subfolder, three similarly named variants. | Tools Maps Manager; Browse, Refresh, select entries; Auto Tag; edit single/multiple tags; search filename and `#tag`; Clear; preview image. | Roots/tree and applicable grouping appear; tag/filter results distinguish entries; clear restores tree; image preview scrolls/closes; nonmedia cannot create map. Reopen manager preserves roots/tags. M05–M10. |
| MS04 Manager campaign insertion | Open campaign with selected Map and library image. | Create Entry; select original Map; Add Layer; change campaign selection to battle/non-map and reopen manager. | New named map created via entry dialog; original map gains media layer; Add Layer unavailable for non-map/battle; reopening without campaign still allows browsing but not Create Entry. M11/M12. |
| MS05 Party travel | World map, campaign party or known custom icon; publish enabled. | Show Party; change dropdown/default/custom icon; scale and drag in DM; drag same icon in player window; save/reload. | Icon visibility/size choices reflected; both views share moved position; reload restores icon/position. Movement is manual, no invented travel-time side effect. M13–M16. |
| MS06 Marker privacy/navigation | Map with two markers, one player-visible and one private; linked encounter. | Add via ribbon and right-click; edit properties; drag; click details; Ctrl-click linked marker; publish; toggle Show Markers; delete one and confirm; reload. | Center versus clicked creation positions; details toggle only on DM; linked selection activates; private marker absent on player; global hide removes visible markers; confirmed deletion durable. M17–M20. |
| MS07 Grid configurations | Battle with Grid layer; world map with Grid layer; physical lock off. | Switch four grid types; adjust scale/angle/offset/pen/snap; World Map Resize Grid drag/resize and reject, repeat accept; save/reload. | Grid visibly changes; reject restores previous grid visibility/scale; accept aligns scale/offset to calibration; config saved. Use positive normal sizes. Battle Count semantics checked with combat audit. M21–M25/M46. |
| MS08 Zoom/camera/rotation | Asymmetric map, partially revealed FoW, player window. | Zoom in/out/fit/Ctrl-wheel/select zoom; pan; camera full-map/couple/visible; select camera rectangle and resize; rotate CW/CCW and background color. | DM zoom/pan distinct from player crop; coupled action copies current view; camera visible crops to revealed bounds; handles update player crop; rotation does not rotate source file; background color and camera survive reload. M27–M32. |
| MS09 Ruler and pointer | World map with positive distance scale and visible party token. | Straight ruler then free path; change pen styles/color/width; toggle Pointer and press A; move pointer while published; Escape. | Distance increases with path length; line styles change; player sees configured pointer; Escape cancels mode; no permanent travel-route object after reload. M33–M35. |
| MS10 Layer stack controls | Map with two contrasting image/blank layers plus FoW/Grid. | Add/reorder/rename/select; toggle DM-only and player-only; Link Up and change above layer visibility; alter opacity/position/size/ratio; remove and decline then confirm; reload. | Order/composition and independent visibility observable in both views; link-up follows visibility rather than transforms; decline keeps row, confirm removes; saved stack/state restored; source files untouched. M36–M41/M46. |
| MS11 FoW tools and limits | Two FoW layers at different offsets; map published. | Select target, erase/re-cover circle/square strokes with smooth on/off; rectangle; polygon ≥3 vertices, right-click finish; Escape unfinished polygon; Fill/Clear with confirm/cancel; reload. | Nearest target affects intended region; local offset correct; preview cancellation leaves no committed polygon; full clear/fill confirmation respected; revealed shapes retained after reload. Record world-map Undo/Redo as unavailable, not a pass/fail shortcut expectation. M47/M52–M55. |
| MS12 Drawing and procedural layers | Battle with Draw layer and local copied map; add Cloud/Particle layers. | Draw path/line/rectangle/ellipse/text; alter fill/font/pen; move object then delete/erase; tune Cloud; select Rain/Snow and customize Particle; publish and reload. | Battle palette reachable; object edits and saved drawings visible; Cloud/Particle animated in player, still previews in DM; selected settings survive explicit save/reload. World Map Draw is recorded as stub, not expected to draw. M48–M51. |
| MS13 Publish freeze/window | Published map with moving particle effect and visible timer overlay. | Ctrl+P off/on; toggle Player Window hide/show; focus player, F fullscreen, Escape; resize; switch published entry. | Unpublish retains static last map content rather than blanking; timer can continue independently; hide/show does not silently replace object; fullscreen exits; resizing preserves coherent crop; publish controls route to current object. No in-app screenshot export button expected. M56–M59. |
| MS14 Overlay operations | Campaign; published map. | Open Overlays; add Counter/Timer/Fear; rename, toggle visibility, reorder; Counter plus/minus/type; set timer to 3 sec, start/stop/restart; change fear via campaign UI; delete overlay; save/reload. | Visible overlay order updates; counter displayed value correct; timer counts and stops at expiration; fear matches campaign count; deleted overlay absent; generic hidden scale/opacity controls not expected; saved values restored without assuming timer auto-runs. M60–M64. |

## Conditional smoke cases

| Case | Condition/setup | Actions | Observable assertions / skip criterion |
|---|---|---|---|
| MC01 Layered video/audio | Working VLC, short supported local movie with obvious motion and audio; audio output available. | Add Video and Effect Video; publish; toggle Audio and Looping; hide/re-show player video; freeze/resume; key/color transparency and colorize, accept/cancel; save/reload. | DM still thumbnail; player motion/audio obey settings; looping repeats only when enabled; effect preview/result changes on acceptance; cancel preserves prior effect; save retains source/toggles/effect state. No seek timeline expected. Skip if VLC/media/audio fixture unavailable; record reason. M42/M65/M66/M68. |
| MC02 Physical grid and second display | Two displays or tabletop display with usable reported physical size. | Move player window to intended display, F; Tools Configure Grid Lock Auto Fit/manual sizer; enable Lock Grid; adjust battle camera controls; leave fullscreen. | OS placement reaches correct display; no invented display-picker button; calibration shown on intended monitor; lock disables named camera controls; manual calibration usable when Auto Fit physical dimensions absent. Skip second-display assertion on single-monitor setup. M26/M58. |
| MC03 Referenced map layers | Existing campaign Map with image and FoW; create battle choosing it. | Inspect reference icons/disabled geometry; edit source map content/FoW and open battle; explicit save/reload. | References remain identifiable and resolve to source layer rather than becoming disconnected imported images; expected shared content reflected. Coordinate with combat audit for battle creation mechanics. M44. |
| MC04 Movement-aware combat presentation | Ruleset with movement rules plus combatant text containing multiple speeds and a custom speed. | Combat audit exercises mode selector/custom speed and path/movement preview with supplied fixtures. | Parsed modes, Walk/default fallback and custom effective speed produce documented battle movement presentation. No claim world-map party drag uses these modes. Skip when ruleset/control unavailable. Movement helper scope note. |
| MC05 Undo context handoff | Battle with drawing/FoW undo UI confirmed by combat audit. | Perform one isolated operation per layer, invoke supported Undo/Redo, switch target layer, save/reload. | Supported battle action changes correct layer; save restores applied state without promising complete redo history. **Do not run as mandatory world-map Ctrl+Z test** because MapFrame action getters return null. M51/M55. |
| MC06 Legacy/alternate rendering | Human-provided existing compatibility fixture/build explicitly identifies old publisher/GL helper use. | Verify only documented compatibility route without editing flags. | Do not use legacy helper presence as evidence active ordinary video decoding; active LayerScene route still correct. Skip disabled `LAYERVIDEO_USE_OPENGL` branch; no flag changes permitted. M67/M68. |

## Documentation chapter placement

These are **proposed chapter headings/cross-links**, not asserted existing PDF headings. Existing `doc` resources found: `DM Helper Getting Started.pdf`, `DM Helper Users Guide.pdf`, `DM Helper Ruleset and Templates.{md,html,pdf,docx}`, and `readme.txt`. The PDF chapter text was not decoded; no documentation was changed.

1. **Maps and local assets:** M01–M04, external-file portability and blank map distinctions.
2. **Maps Manager library:** M05–M12, roots, cached tags, filtering, variants, preview and insertion gates.
3. **World-map party and location markers:** M13–M20, DM/player privacy and linked-entry navigation.
4. **Grid calibration and tabletop displays:** M21–M26/M46, five-cell calibration, numeric grid style, global locks and hardware-dependent Auto Fit.
5. **DM viewport versus player camera:** M27–M35/M58, zoom/pan/crop, ruler scale, rotation and pointer.
6. **Layers and presentation effects:** M36–M51/M66, ordering/visibility/link-up, reference/token context, live settings versus acceptance.
7. **Fog of War:** M47/M52–M55, brush/selection/polygon/confirmations and explicit world-map undo limitation.
8. **Publishing and overlays:** M56–M64, freeze versus hide versus fullscreen, timer independence, absent screenshot-export/display-picker claims.
9. **Video troubleshooting and compatibility:** M42/M65–M68, DM still/player movie, audio/loop, codec/VLC/caches, disabled GPU decode versus active GL presentation.
10. **Ruleset movement cross-reference:** helper note/MC04 handed to combat chapter; avoid conflating combat speed modes with manual world-map travel.

## Inspection ledger

### Owned `.cpp` inspected (78)

Full-file, selected-range or focused evidence inspection; small helper files sampled by method/persistence index are included. This ledger is not a claim of line-by-line review.

`mapvideothumbnailgrabber.cpp` below is the one inspected **unregistered/nonactive** owned disk file. Inspection totals are disk-source coverage, not registered-build counts. The other unregistered disk file, `characterframe.cpp`, is outside this audit's ownership.

```text
camerarect.cpp
camerascene.cpp
fowgraphicsitem.cpp
grid.cpp
gridconfig.cpp
gridsizer.cpp
layer.cpp
layerblank.cpp
layerdraw.cpp
layerdrawengine.cpp
layerdrawobject.cpp
layerdrawstate.cpp
layerdrawtooldialog.cpp
layereffect.cpp
layereffectsettings.cpp
layerfow.cpp
layerfowsettings.cpp
layerframe.cpp
layergrid.cpp
layerimage.cpp
layerparticle.cpp
layerparticlesettings.cpp
layerreference.cpp
layerscene.cpp
layerseditdialog.cpp
layertokens.cpp
layervideo.cpp
layervideoeffect.cpp
layervideoeffectsettings.cpp
map.cpp
mapblankdialog.cpp
mapcolorizedialog.cpp
mapcontent.cpp
mapfactory.cpp
mapframe.cpp
mapframescene.cpp
mapmanagerdialog.cpp
mapmarkerdialog.cpp
mapmarkergraphicsitem.cpp
mappartyiconitem.cpp
mapselectdialog.cpp
mapvideothumbnailgrabber.cpp
movementmodehelper.cpp
overlay.cpp
overlaycounter.cpp
overlayfear.cpp
overlayframe.cpp
overlayrenderer.cpp
overlayseditdialog.cpp
overlaytimer.cpp
publishbuttonproxy.cpp
publishbuttonribbon.cpp
publishframe.cpp
publishglbattleimagerenderer.cpp
publishglbattlerenderer.cpp
publishglbattlevideorenderer.cpp
publishglframe.cpp
publishglmaprenderer.cpp
publishglrenderer.cpp
publishwindow.cpp
ribbontabmap.cpp
ribbontabworldmap.cpp
ribbontabbattlemap.cpp
ribbontabbattleview.cpp
undodrawaddobject.cpp
undofowbase.cpp
undofowfill.cpp
undofowpath.cpp
undofowpoint.cpp
undofowpolygon.cpp
undofowshape.cpp
undomarker.cpp
videoplayer.cpp
videoplayergl.cpp
videoplayerglplayer.cpp
videoplayerglvideo.cpp
videoplayerglscreenshot.cpp
videoplayerscreenshot.cpp
```

Additional integration `.cpp` sampled, not added to owned count: `mainwindow.cpp` (UI entries/bindings), `newentrydialog.cpp` (map/blank/reference creation boundary), `configurelockedgriddialog.cpp` (physical display UI), `battleframe.cpp` (publish class selection only). `campaignobjectframe.cpp` searched only for undo availability; no implementation claims based on its no-match output. Headers checked include `layervideo.h` disabled flag and semantic `movementmodehelper.h` references.

### Owned index-only/uninspected `.cpp` candidates (25)

Initial broad method indexing was not treated as substantive inspection. These are follow-up **feature evidence candidates**, not bug findings. Rendering helpers primarily require deeper review only if a particular presentation detail becomes a documentation claim.

```text
layerdrawshape.cpp
layertokensdarkeneffect.cpp
mapcolorizefilter.cpp
publishbuttonframe.cpp
publishglbattlebackground.cpp
publishglbattleeffect.cpp
publishglbattleeffectanimated.cpp
publishglbattleeffectfire.cpp
publishglbattleeffectlight.cpp
publishglbattleeffectsmoke.cpp
publishglbattleeffectsparks.cpp
publishglbattleeffectvideo.cpp
publishglbattlegrid.cpp
publishglbattleobject.cpp
publishglbattletoken.cpp
publishglimage.cpp
publishglimagerenderer.cpp
publishglobject.cpp
publishglrect.cpp
publishglscene.cpp
publishgltextrenderer.cpp
publishgltokenhighlight.cpp
publishgltokenhighlighteffect.cpp
publishgltokenhighlighthealthbar.cpp
publishgltokenhighlightref.cpp
```

### Explicit limits and handoffs

- Source inventory is exhaustive at the grouped operation level for the established owned UI routes; renderer internals and uninspected candidates are not an exhaustive behavior proof.
- Battle Grid Count/reload, battle FoW Undo/Redo, drawing engine selection, combat movement modes and token/effect manipulation need combat-audit integration.
- FearFrame specifics, campaign overlay serialization connections, media portability/export and general campaign creation UI need campaign-audit integration.
- Dedicated player display selection and user screenshot-export UI were **not found in inspected routes**; this is scoped negative evidence, not proof no other application/plugin route can exist.
- Legacy battle subclass names remain instantiated but current layer-rendering path should not be replaced in documentation by obsolete background-renderer descriptions.
- No build/test results are claimed; all smoke cases above are proposals requiring human/runtime execution.
