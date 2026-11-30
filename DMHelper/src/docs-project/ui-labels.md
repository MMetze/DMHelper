# UI label harvest (generated, WP0.4)

Auto-extracted from the top-level `.ui` files (not `resources/ui` templates) and from `QKeySequence` uses in `.cpp`.
Ribbon tabs come first. `text` is the visible label, `toolTip` the hover text. Use these exact strings in guides.
Labels set in code at runtime are **not** captured here. Confirm those in the app.

## Curated summary (Claude, 2026-11-30): use this in the guides

Regenerate the raw tables below with `scratchpad/ui_harvest.py <src> <out>`. The script is kept in the session
scratchpad only. If you need it again, ask Claude to recreate it.

### Ribbon tab names (from each frame's `windowTitle`; `dmhelperribbon.cpp:22`)

| Always shown | Contextual (appear with the active object) |
|---|---|
| **DMHelper** (file/app tab: New, Open, Save, Save As, Close, User Guide, Get Started, Options, Updates, Help, About) | **Map** (map FoW tools) · **World Map** (party icon, markers, scale) · **Combat** (battle) · **Map** (battle grid/FoW: same caption as the map tab) · **View** (zoom, camera, ruler, pointer, draw) · **Entry** (text) · **Track** (audio) |
| **Campaign** · **Tools** | |

Ribbon buttons are icon buttons. Their visible caption is the sibling `lbl*` QLabel (e.g. `btnAddMonsters` → "Monsters").
The publish strip (Player's Window, rotate CW/CCW, background colour, Publish, layer selector) shows on every tab.
The Copilot inventory calls the first tab "File"; **its real caption is "DMHelper"**.

### Verified keyboard shortcuts (from code; confirm in the app before publishing)

| Keys | Action | Scope | Source |
|---|---|---|---|
| Ctrl+O / Ctrl+S / Ctrl+Q | Open / Save / Quit | Main window | `mainwindow.cpp:324–333` |
| Ctrl+N | **New text entry** (not "next combatant", which the 2020 guide claimed) | Main window | `mainwindow.cpp:582` |
| Ctrl+Alt+N | Add a quick campaign note | Main window | `:352` |
| Ctrl+M / Ctrl+H | Bestiary / Spellbook | Main window | `:361`, `:366` |
| Ctrl+D | Roll Dice | Main window | `:370` |
| Ctrl+E / Ctrl+T / Ctrl+R / Ctrl+G / Ctrl+K | DM Screen / Tables / Quick Reference / Soundboard / Calendar | Main window | `:729–745` |
| Ctrl+F | Search | Main window | `:751` |
| Ctrl+P | Publish (also inside the Bestiary dialog) | Main window, Bestiary | `:1636`, `bestiarytemplatedialog.cpp:43` |
| Alt+Left / Alt+Right | Navigate back / forward through visited entries | Main window, battle | `mainwindow.cpp:1519`, `battleframe.cpp:1969` |
| F2 | Rename the selected campaign-tree item | Campaign tree | `campaigntree.cpp:139` |
| Esc | Cancel the current selection/tool mode | Map, battle, dialogs | `mapframe.cpp:1083`, `battleframe.cpp:1918` |
| A | Toggle pointer mode | Map, battle | `mapframe.cpp:1098`, `battleframe.cpp:1942` |
| Hold Space (or Ctrl on maps) | Temporarily pan / move the map | Map, battle | `mapframe.cpp:1091`, `battledialoggraphicsscene.cpp:1581` |
| Enter | Apply the polygon while editing fog | Battle FoW edit | `battleframe.cpp:1926` |
| Delete / Backspace | Delete selected **effects** (not combatants) | Battle scene | `battledialoggraphicsscene.cpp:1588` |
| Delete | Delete selected drawing | Draw layer | `layerdrawengine.cpp:138` |
| Ctrl+C / Ctrl+V | Copy / paste selected monsters | Battle | `battleframe.cpp:1947–1953` |
| Ctrl+B / Ctrl+I / Ctrl+U | Bold / italic / underline | Text entries, template sheets | `encountertextedit.cpp:271`, `templateframe.cpp:185` |
| `[` / `]` | Typing brackets refreshes entry links/anchors | Text entries | `encountertextedit.cpp:265` |
| + / − | Increment / decrement the focused number field | Template number fields | `intfieldkeyhandler.cpp:46` |
| Left / Right | Previous / next monster or spell | Bestiary, Spellbook | `.ui` shortcut properties |
| F / Esc | Toggle / leave fullscreen | Player's Window | `publishwindow.cpp:90–94` |

**Not shortcuts any more (2020 guide):** Ctrl+N "Next combatant" has no key binding; use the **Next** button.
Ctrl+W "Preview window" isn't bound. Space for the pointer was replaced by **A** (Space now pans). The old
Space-toggles-pointer code survives only in `PublishFrame`, which nothing references.

### Designer defects found (fix in Qt Designer if wanted; they affect docs accuracy)

| .ui / widget | Problem | Suggested change |
|---|---|---|
| `ribbontabfile.ui` › `btnPreferences` | `shortcut` property = **Ctrl+S**, which collides with the global Save QShortcut. When the DMHelper tab is visible, Ctrl+S may be ambiguous (Qt then fires neither). **Verify: press Ctrl+S with the DMHelper tab showing.** | Clear the shortcut property |
| `ribbontabcampaign.ui` › `btnNewParty` | Tooltip "Add an adventure to the campaign" | "Add a party to the campaign" |
| `ribbontabcampaign.ui` › `btnOverlays` | Tooltip copied from Notes | "View and edit the campaign overlays" |
| `ribbontabmap.ui` › `btnColorize` | Tooltip "Fill the Fog of War" | Describe colourize |
| `ribbontabtools.ui` › `btnLockedRatio` / `btnLockedGrid` | Identical tooltips | Distinguish ratio lock vs grid lock |
| `ribbontabcampaign.ui` › `btnImportCharacter` | Tooltip says D&D Beyond only; the import dialog may support more | Check against `characterimportdialog` |
| Save-roller dialog › `btnApplyConditions` / `btnApplyEffect` / `btnApplyEffectandDelete` | All share the "apply the damage…" tooltip | Distinct tooltips |

### Spellbook import/export (K10)
No `.ui` button or connect reaches `MainWindow::exportSpellbook/importSpellbook`. The stubs are unreachable, so nothing is user-visible to hide.

---

## Keyboard shortcuts found in code

| Shortcut | File:line | Code |
|---|---|---|
| `Key_Space` | battledialoggraphicsscene.cpp:1581 | `if((!_spaceDown) && (keyEvent) && (!keyEvent->isAutoRepeat()) && (keyEvent->key() == Qt::Key_Space))` |
| `Key_Delete` | battledialoggraphicsscene.cpp:1588 | `((keyEvent->key() == Qt::Key_Delete) \|\| (keyEvent->key() == Qt::Key_Backspace)))` |
| `Key_Backspace` | battledialoggraphicsscene.cpp:1588 | `((keyEvent->key() == Qt::Key_Delete) \|\| (keyEvent->key() == Qt::Key_Backspace)))` |
| `Key_Space` | battledialoggraphicsscene.cpp:1617 | `if((_spaceDown) && (keyEvent) && (!keyEvent->isAutoRepeat()) && (keyEvent->key() == Qt::Key_Space))` |
| `Key_Escape` | battleframe.cpp:1918 | `if(event->key() == Qt::Key_Escape)` |
| `Key_Return` | battleframe.cpp:1926 | `if((event->key() == Qt::Key_Return) \|\| (event->key() == Qt::Key_Enter))` |
| `Key_Enter` | battleframe.cpp:1926 | `if((event->key() == Qt::Key_Return) \|\| (event->key() == Qt::Key_Enter))` |
| `Key_A` | battleframe.cpp:1942 | `if(event->key() == Qt::Key_A)` |
| `Key_C` | battleframe.cpp:1947 | `else if((event->key() == Qt::Key_C) && (event->modifiers() == Qt::ControlModifier))` |
| `Key_V` | battleframe.cpp:1951 | `else if((event->key() == Qt::Key_V) && (event->modifiers() == Qt::ControlModifier))` |
| `Key_Left` | battleframe.cpp:1969 | `if(keyEvent->key() == Qt::Key_Left)` |
| `Key_Right` | battleframe.cpp:1971 | `else if(keyEvent->key() == Qt::Key_Right)` |
| `Ctrl+P` | bestiarytemplatedialog.cpp:43 | `QShortcut* publishShortcut = new QShortcut(QKeySequence(tr("Ctrl+P", "Publish")), this);` |
| `Key_F2` | campaigntree.cpp:139 | `else if(event->key() == Qt::Key_F2)` |
| `Key_BracketLeft` | encountertextedit.cpp:265 | `if((keyEvent->key() == Qt::Key_BracketLeft) \|\| (keyEvent->key() == Qt::Key_BracketRight))` |
| `Key_BracketRight` | encountertextedit.cpp:265 | `if((keyEvent->key() == Qt::Key_BracketLeft) \|\| (keyEvent->key() == Qt::Key_BracketRight))` |
| `Key_B` | encountertextedit.cpp:271 | `if(keyEvent->key() == Qt::Key_B)` |
| `Key_I` | encountertextedit.cpp:276 | `else if(keyEvent->key() == Qt::Key_I)` |
| `Key_U` | encountertextedit.cpp:281 | `else if(keyEvent->key() == Qt::Key_U)` |
| `Key_Plus` | intfieldkeyhandler.cpp:46 | `if((keyEvent->key() == Qt::Key_Plus) \|\| (keyEvent->key() == Qt::Key_Minus))` |
| `Key_Minus` | intfieldkeyhandler.cpp:46 | `if((keyEvent->key() == Qt::Key_Plus) \|\| (keyEvent->key() == Qt::Key_Minus))` |
| `Key_Delete` | layerdrawengine.cpp:138 | `if(event->key() == Qt::Key_Delete)` |
| `Key_Return` | layerseditdialog.cpp:344 | `if((keyEvent->key() == Qt::Key_Return) \|\| (keyEvent->key() == Qt::Key_Enter))` |
| `Key_Enter` | layerseditdialog.cpp:344 | `if((keyEvent->key() == Qt::Key_Return) \|\| (keyEvent->key() == Qt::Key_Enter))` |
| `Ctrl+O` | mainwindow.cpp:324 | `QShortcut* openShortcut = new QShortcut(QKeySequence(tr("Ctrl+O", "Open")), this);` |
| `Ctrl+S` | mainwindow.cpp:327 | `QShortcut* saveShortcut = new QShortcut(QKeySequence(tr("Ctrl+S", "Save")), this);` |
| `Ctrl+Q` | mainwindow.cpp:332 | `QShortcut* quitShortcut = new QShortcut(QKeySequence(tr("Ctrl+Q", "Quit")), this);` |
| `Ctrl+Alt+N` | mainwindow.cpp:352 | `QShortcut* notesShortcut = new QShortcut(QKeySequence(tr("Ctrl+Alt+N", "Add Note")), this);` |
| `Ctrl+M` | mainwindow.cpp:361 | `QShortcut* bestiaryShortcut = new QShortcut(QKeySequence(tr("Ctrl+M", "Open Bestiary")), this);` |
| `Ctrl+H` | mainwindow.cpp:366 | `QShortcut* openSpellbookShortcut = new QShortcut(QKeySequence(tr("Ctrl+H", "Open Spellbook")), this);` |
| `Ctrl+D` | mainwindow.cpp:370 | `QShortcut* diceRollShortcut = new QShortcut(QKeySequence(tr("Ctrl+D", "Roll Dice")), this);` |
| `Ctrl+N` | mainwindow.cpp:582 | `QShortcut* nextShortcut = new QShortcut(QKeySequence(tr("Ctrl+N", "New Entry")), this);` |
| `Ctrl+E` | mainwindow.cpp:729 | `QShortcut* dmScreenShortcut = new QShortcut(QKeySequence(tr("Ctrl+E", "DM Screen")), this);` |
| `Ctrl+T` | mainwindow.cpp:733 | `QShortcut* tablesShortcut = new QShortcut(QKeySequence(tr("Ctrl+T", "Tables")), this);` |
| `Ctrl+R` | mainwindow.cpp:737 | `QShortcut* referenceShortcut = new QShortcut(QKeySequence(tr("Ctrl+R", "Reference")), this);` |
| `Ctrl+G` | mainwindow.cpp:741 | `QShortcut* soundboardShortcut = new QShortcut(QKeySequence(tr("Ctrl+G", "Soundboard")), this);` |
| `Ctrl+K` | mainwindow.cpp:745 | `QShortcut* calendarShortcut = new QShortcut(QKeySequence(tr("Ctrl+K", "Calendar")), this);` |
| `Ctrl+F` | mainwindow.cpp:751 | `QShortcut* searchShortcut = new QShortcut(QKeySequence(tr("Ctrl+F", "Search")), this);` |
| `Key_Left` | mainwindow.cpp:1519 | `if(event->key() == Qt::Key_Left)` |
| `Key_Right` | mainwindow.cpp:1521 | `else if(event->key() == Qt::Key_Right)` |
| `Ctrl+P` | mainwindow.cpp:1636 | `QShortcut* publishShortcut = new QShortcut(QKeySequence(tr("Ctrl+P", "Publish")), this);` |
| `Key_Escape` | mapframe.cpp:1083 | `if(event->key() == Qt::Key_Escape)` |
| `Key_Space` | mapframe.cpp:1091 | `if((event->key() == Qt::Key_Space) \|\| (event->key() == Qt::Key_Control))` |
| `Key_Control` | mapframe.cpp:1091 | `if((event->key() == Qt::Key_Space) \|\| (event->key() == Qt::Key_Control))` |
| `Key_A` | mapframe.cpp:1098 | `else if(event->key() == Qt::Key_A)` |
| `Key_Space` | mapframe.cpp:1112 | `if((event->key() == Qt::Key_Space) \|\| (event->key() == Qt::Key_Control))` |
| `Key_Control` | mapframe.cpp:1112 | `if((event->key() == Qt::Key_Space) \|\| (event->key() == Qt::Key_Control))` |
| `Key_Escape` | mapframe.cpp:1364 | `if(keyEvent->key() == Qt::Key_Escape)` |
| `Key_Escape` | mapframe.cpp:1427 | `if(keyEvent->key() == Qt::Key_Escape)` |
| `Key_Escape` | mapframe.cpp:1517 | `if(keyEvent->key() == Qt::Key_Escape)` |
| `Key_Escape` | mapframe.cpp:1823 | `if(keyEvent->key() == Qt::Key_Escape)` |
| `Key_Space` | mapframescene.cpp:184 | `if((keyEvent) && (keyEvent->key() == Qt::Key_Space))` |
| `Key_Space` | mapframescene.cpp:192 | `if((keyEvent) && (keyEvent->key() == Qt::Key_Space))` |
| `Key_Escape` | mapmanagerdialog.cpp:157 | `QShortcut* escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), imageWindow, SLOT(close()));` |
| `Key_Return` | mapmanagerdialog.cpp:158 | `QShortcut* returnShortcut = new QShortcut(QKeySequence(Qt::Key_Return), imageWindow, SLOT(close()));` |
| `Key_Return` | mapmanagerdialog.cpp:677 | `if((keyEvent->key() == Qt::Key_Return) \|\| (keyEvent->key() == Qt::Key_Enter))` |
| `Key_Enter` | mapmanagerdialog.cpp:677 | `if((keyEvent->key() == Qt::Key_Return) \|\| (keyEvent->key() == Qt::Key_Enter))` |
| `Key_Space` | publishframe.cpp:157 | `if(event->key() == Qt::Key_Space)` |
| `Key_Escape` | publishwindow.cpp:90 | `if(event->key() == Qt::Key_Escape)` |
| `Key_F` | publishwindow.cpp:94 | `else if(event->key() == Qt::Key_F)` |
| `Key_B` | templateframe.cpp:185 | `if(keyEvent->key() == Qt::Key_B)` |
| `Key_I` | templateframe.cpp:190 | `else if(keyEvent->key() == Qt::Key_I)` |
| `Key_U` | templateframe.cpp:195 | `else if(keyEvent->key() == Qt::Key_U)` |
| `Key_Escape` | textpublishdialog.cpp:67 | `if(event->key() == Qt::Key_Escape)` |
| `Key_Escape` | texttranslatedialog.cpp:175 | `if(event->key() == Qt::Key_Escape)` |

## ribbonframetext.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonFrameText | QFrame | Frame |  |  |
| cmbFont | QFontComboBox |  | Set the text font |  |
| edtSize | QLineEdit |  | Set the text size |  |
| btnBold | QPushButton |  | Set the text to bold (Ctrl+B) |  |
| btnItalics | QPushButton |  | Set the text to italics (Ctrl+I) |  |
| btnUnderline | QPushButton |  | Set the text to underlined (Ctrl+U) |  |
| btnColor | ColorPushButton |  | Set the text color |  |
| btnLeftText | QPushButton |  | Left-align the text |  |
| btnCenterText | QPushButton |  | Center the text |  |
| btnRightText | QPushButton |  | Right-align the text |  |
| lblFont | QLabel | Font |  |  |

## ribbontabaudio.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabAudio | QFrame | Track |  |  |
| btnPlay | QPushButton |  | Play audio |  |
| lblPlay | QLabel | Play |  |  |
| btnPause | QPushButton |  | Pause audio |  |
| lblPause | QLabel | Pause |  |  |
| btnStop | QPushButton |  | Stop audio |  |
| lblStop | QLabel | Stop |  |  |
| btnRepeat | QPushButton |  | Repeat audio |  |
| lblRepeat | QLabel | Repeat |  |  |
| btnMute | QPushButton |  | Mute audio |  |
| lblMute | QLabel | Mute |  |  |
| lblVolume | QLabel | Volume |  |  |

## ribbontabbattle.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabBattle | QFrame | Combat |  |  |
| btnAddCharacter | QPushButton |  | Add a character to the battle |  |
| lblAddCharacter | QLabel | Add PC |  |  |
| btnAddMonsters | QPushButton |  | Add monsters to the battle |  |
| lblAddMonsters | QLabel | Monsters |  |  |
| btnAddNPC | QPushButton |  | Add an NPC to the battle |  |
| lblAddNPC | QLabel | Add NPC |  |  |
| btnAddObject | QPushButton |  | Add an object to the battle |  |
| lblAddObject | QLabel | Add Object |  |  |
| btnCastSpell | QPushButton |  | Add a spell effect to the battle |  |
| lblCastSpell | QLabel | Cast Spell |  |  |
| btnEffects | QToolButton |  | Add an effect to the scene |  |
| lblEffects | QLabel | Effects |  |  |
| btnDuplicate | QPushButton |  | Duplicate the selected effect |  |
| lblDuplicate | QLabel | Duplicate |  |  |
| btnShowLiving | QPushButton |  | Show all living combatants in the battle |  |
| lblShowLiving | QLabel | Show Living |  |  |
| btnShowDead | QPushButton |  | Show all dead combatants in the battle |  |
| lblShowDead | QLabel | Show Dead |  |  |
| btnShowEffects | QPushButton |  | Show all effects in the battle |  |
| lblShowEffects | QLabel | Show Effects |  |  |
| btnShowMovement | QPushButton |  | Show the movement circle when moving a combatant |  |
| lblShowMovement | QLabel | Movement |  |  |
| btnLairActions | QPushButton |  | Inform the DM when lair actions should occur (Initiative 20) |  |
| lblLairActions | QLabel | Lair Actions |  |  |
| btnAddEvent | QPushButton |  | Add an initiative event to the combat |  |
| lblAddEvent | QLabel | Add Event |  |  |
| btnStatistics | QPushButton |  | Show the battle statistics |  |
| lblStatistics | QLabel | Statistics |  |  |

## ribbontabbattlemap.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabBattleMap | QFrame | Map |  |  |
| btnReloadMap | QPushButton |  | Refresh the map |  |
| lblReloadMap | QLabel | Refresh |  |  |
| btnGrid | QToolButton |  | Select the grid for the map |  |
| lblGrid | QLabel | Grid |  |  |
| btnGridResize | QPushButton |  | Resize the grid for the map |  |
| lblGridResize | QLabel | Resize |  |  |
| lblGridScale | QLabel | Size | Set the scale of the grid. The larger the number, the larger the grid squares |  |
| spinGridScale | QSpinBox |  | The size of the grid |  |
| btnGridCount | QPushButton | ... |  |  |
| lblGridAngle | QLabel | Angle | Set the scale of the grid. The larger the number, the larger the grid squares |  |
| spinGridAngle | QSpinBox |  | The isometric angle of the map grid |  |
| lblSliderX | QLabel | H-Shift |  |  |
| sliderX | QSlider |  | Shift the grid horizontally |  |
| lblSliderY | QLabel | V-Shift |  |  |
| sliderY | QSlider |  | Shift the grid vertically |  |
| btnGridColor | ColorPushButton |  | Select the line color |  |
| lblGridColor | QLabel | Color |  |  |
| spinGridWidth | QSpinBox |  | Set the scale of the party icon |  |
| lblGridWidth | QLabel | Width |  |  |
| btnSnapToGrid | QPushButton |  | Toggle snapping icons to the grid |  |
| lblSnapToGrid | QLabel | Snap |  |  |
| btnMapEdit | QPushButton |  | Edit the Fog of War |  |
| lblMapEdit | QLabel | Fog of War |  |  |
| btnFoWErase | QPushButton |  | Toggle Fog of War erase/draw |  |
| lblFoWErase | QLabel | Draw/Erase |  |  |
| btnSmooth | QPushButton |  | Smooth the edges of the Fog of War brush |  |
| lblSmooth | QLabel | Smooth |  |  |
| btnBrushCircle | QPushButton |  | Fog of War circular brush |  |
| btnBrushSquare | QPushButton |  | Fog of War square brush |  |
| btnBrushSelect | QPushButton |  | Remove a rectangular area of Fog of War |  |
| btnBrushPolygon | QPushButton |  | Remove a polygonal area of Fog of War |  |
| lblSize | QLabel | Size |  |  |
| spinSize | QSpinBox |  | Fog of War brush size |  |
| lblBrush | QLabel | Brush |  |  |
| btnFillFoW | QPushButton |  | Fill or Clear the Fog of War |  |
| lblFillFoW | QLabel | Fill |  |  |

## ribbontabbattleview.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabBattleView | QFrame | View |  |  |
| btnZoomIn | QPushButton |  | Zoom in |  |
| btnZoomOut | QPushButton |  | Zoom out |  |
| btnZoomFull | QPushButton |  | Zoom to fit the entire battle |  |
| btnZoomSelect | QPushButton |  | Select an area to zoom into |  |
| lblZoom | QLabel | Zoom |  |  |
| btnEditCamera | QPushButton |  | Move and edit the camera rectangle |  |
| btnCameraFullMap | QPushButton |  | Set the camera rectangle to cover the whole map |  |
| btnCameraCouple | QPushButton |  | Match the camera rectangle to the current zoom |  |
| btnCameraVisible | QPushButton |  | Match the camera rectangle to the visible parts of the map |  |
| btnCameraSelect | QPushButton |  | Select an area for the camera |  |
| lblCamera | QLabel | Player Camera |  |  |
| btnDistance | QPushButton |  | Drag to show the distance between two points |  |
| lblDistance | QLabel | Line |  |  |
| btnFreeDistance | QPushButton |  | Drag to show the distance along a line |  |
| lblFreeDistance | QLabel | Path |  |  |
| btnLineColor | ColorPushButton |  | Select the line color |  |
| lblLineColor | QLabel | Color |  |  |
| spinLineWidth | QSpinBox |  | Set the line width |  |
| lblLineWidth | QLabel | Width |  |  |
| btnLineType | QToolButton |  | Select the line type |  |
| lblLineType | QLabel | Style |  |  |
| lblMeasurement | QLabel |  | The distance between two points |  |
| edtMeasurement | QLineEdit |  | The distance between two points |  |
| btnHeight | QPushButton |  | The vertical distance included |  |
| edtHeightDiff | QLineEdit |  | The vertical distance included |  |
| lblDistanceScale | QLabel | Scale | The scale to apply to the map for measurements |  |
| edtDistanceScale | QLineEdit |  | The scale to apply to the map for measurements |  |
| btnPointer | QPushButton |  | Show a pointer on the Player's Window |  |
| lblPointer | QLabel | Pointer |  |  |
| btnDraw | QPushButton |  | Draw on a editor layer |  |
| lblDraw | QLabel | Draw |  |  |

## ribbontabcampaign.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabCampaign | QFrame | Campaign |  |  |
| btnNewText | QPushButton |  | Add a text encounter to the campaign |  |
| lblNewText | QLabel | Entry |  |  |
| btnNewLinked | QPushButton |  | Add an external Markdown file to the campaign |  |
| lblNewLinked | QLabel | Linked |  |  |
| btnNewMedia | QPushButton |  | Add a media file to the campaign |  |
| lblNewMedia | QLabel | Media |  |  |
| btnNewParty | QPushButton |  | Add an adventure to the campaign |  |
| lblNewParty | QLabel | Party |  |  |
| btnNewCharacter | QPushButton |  | Add a character to the party |  |
| lblNewCharacter | QLabel | Character |  |  |
| btnNewMap | QPushButton |  | Add a map to the campaign |  |
| lblNewMap | QLabel | Map |  |  |
| btnNewBattle | QPushButton |  | Add a battle to the campaign |  |
| lblNewBattle | QLabel | Combat |  |  |
| btnAddSound | QPushButton |  | Add a local sound file to the campaign |  |
| lblAddSound | QLabel | Add Sound |  |  |
| btnSyrinscape | QPushButton |  | Add a Syrinscape sound to the campaign |  |
| lblSyrinscape | QLabel | Syrinscape |  |  |
| btnSyrinscapeOnline | QPushButton |  | Add a Syrinscape Online sound to the campaign |  |
| lblSyrinscapeOnline | QLabel | Syrin Online |  |  |
| btnYouTube | QPushButton |  | Add a YouTube sound file to the campaign |  |
| lblYouTube | QLabel | YouTube |  |  |
| btnRemove | QPushButton |  | Remove the current item from the campaign |  |
| lblRemove | QLabel | Remove |  |  |
| btnNotes | QPushButton |  | View the campaign's quick notes (Ctrl+Alt+N to create a short note) |  |
| lblNotes | QLabel | Notes |  |  |
| btnOverlays | QPushButton |  | View the campaign's quick notes (Ctrl+Alt+N to create a short note) |  |
| lblOverlays | QLabel | Overlays |  |  |
| btnExportItem | QPushButton |  | Export the selected campaign item |  |
| lblExportItem | QLabel | Export |  |  |
| btnImportItem | QPushButton |  | Import the selected campaign item |  |
| lblImportItem | QLabel | Import |  |  |
| btnImportCharacter | QPushButton |  | Import a PC from DnD Beyond |  |
| lblImportCharacter | QLabel | Import PC |  |  |
| btnUndo | QPushButton |  | Undo |  |
| lblUndo | QLabel | Undo |  |  |
| btnRedo | QPushButton |  | Redo |  |
| lblRedo | QLabel | Redo |  |  |

## ribbontabfile.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabFile | QFrame | DMHelper |  |  |
| btnNew | QPushButton |  | Create a new campaign |  |
| lblNew | QLabel | New |  |  |
| btnOpen | QPushButton |  | Open an existing campaign (Ctrl+O) |  |
| btnRecent | QPushButton |  | Open a recent campaign... |  |
| lblOpen | QLabel | Open |  |  |
| btnSave | QPushButton |  | Save the campaign (Ctrl+S) |  |
| lblSave | QLabel | Save |  |  |
| btnSaveAs | QPushButton |  | Save the campaign to a new location |  |
| lblSaveAs | QLabel | Save As |  |  |
| btnClose | QPushButton |  | Close the campaign |  |
| lblClose | QLabel | Close |  |  |
| btnUsersGuide | QPushButton |  | Open the User's Guide |  |
| lblUsersGuide | QLabel | User Guide |  |  |
| btnGettingStarted | QPushButton |  | Open the Getting Started Guide |  |
| lblGettingStarted | QLabel | Get Started |  |  |
| btnPreferences | QPushButton |  | Open the DMHelper preferences window | Ctrl+S |
| lblPreferences | QLabel | Options |  |  |
| btnCheckForUpdates | QPushButton |  | Check for available updates |  |
| lblCheckForUpdates | QLabel | Updates |  |  |
| btnHelp | QPushButton |  | Help with DMHelper |  |
| lblHelp | QLabel | Help |  |  |
| btnAbout | QPushButton |  | About DMHelper |  |
| lblAbout | QLabel | About |  |  |

## ribbontabmap.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabMap | QFrame | Map |  |  |
| btnEditFile | QPushButton |  | Edit the map file |  |
| lblEditFile | QLabel | Edit File |  |  |
| btnMapEdit | QPushButton |  | Edit the Fog of War |  |
| lblMapEdit | QLabel | Fog of War |  |  |
| btnFoWErase | QPushButton |  | Toggle Fog of War erase/draw |  |
| lblFoWErase | QLabel | Draw/Erase |  |  |
| btnSmooth | QPushButton |  | Smooth the edges of the Fog of War brush |  |
| lblSmooth | QLabel | Smooth |  |  |
| btnBrushCircle | QPushButton |  | Fog of War circular brush |  |
| btnBrushSquare | QPushButton |  | Fog of War square brush |  |
| btnBrushSelect | QPushButton |  | Remove a rectangular area of Fog of War |  |
| btnBrushPolygon | QPushButton |  | Remove a polygonal area of Fog of War |  |
| lblSize | QLabel | Size |  |  |
| spinSize | QSpinBox |  | Fog of War brush size |  |
| lblBrush | QLabel | Brush |  |  |
| btnFillFoW | QPushButton |  | Fill the Fog of War |  |
| lblFillFoW | QLabel | Fill |  |  |
| btnColorize | QPushButton |  | Fill the Fog of War |  |
| lblColorize | QLabel | Colorize |  |  |

## ribbontabtext.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabText | QFrame | Entry |  |  |
| sliderWidth | QSlider |  | Set the width of the text relative to the image |  |
| lblSliderWidth | QLabel | Text Width |  |  |
| btnPasteRich | QPushButton |  | Paste rich text including formatting or only as plain text |  |
| lblPasteRich | QLabel | Paste Rich |  |  |
| btnHyperlink | QPushButton |  | Add a hyperlink |  |
| lblHyperlink | QLabel | Hyperlink |  |  |
| btnCheckbox | QPushButton |  | Add a checkbox |  |
| lblCheckbox | QLabel | Checkbox |  |  |
| btnAnimation | QPushButton |  | Toggle animation |  |
| lblAnimation | QLabel | Animation |  |  |
| spinSpeed | QSpinBox |  | Set the speed of the animation |  |
| lblSpeed | QLabel | Speed |  |  |
| btnPlayPause | QPushButton |  | Play or pause the animation |  |
| lblPlayPause | QLabel | Play |  |  |
| btnRewind | QPushButton |  | Restart the animation |  |
| lblRewind | QLabel | Rewind |  |  |
| btnTranslateText | QPushButton |  | Open the random text translation dialog |  |
| lblTranslateText | QLabel | Translate |  |  |
| btnCode | QPushButton |  | Show the code view for the current content |  |
| lblCode | QLabel | Code |  |  |

## ribbontabtools.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabTools | QFrame | Tools |  |  |
| btnBestiary | QPushButton |  | Open the Bestiary (Ctrl+M) |  |
| lblBestiary | QLabel | Bestiary |  |  |
| btnImportBestiary | QPushButton |  | Import monsters into the Bestiary |  |
| lblImportBestiary | QLabel | Import |  |  |
| btnExportBestiary | QPushButton |  | Export monsters from the Bestiary |  |
| lblExportBestiary | QLabel | Export |  |  |
| btnSpellbook | QPushButton |  | Open the Spellbook (Ctrl+H) |  |
| lblSpellbook | QLabel | Spellbook |  |  |
| btnSoundboard | QPushButton |  | Open the Soundboard (Ctrl+G) |  |
| lblSoundboard | QLabel | Soundboard |  |  |
| btnScreen | QPushButton |  | Open the DM Screen (Ctrl+E) |  |
| lblScreen | QLabel | DM Screen |  |  |
| btnTables | QPushButton |  | Open the custom table dialog (Ctrl+T) |  |
| lblTables | QLabel | Tables |  |  |
| btnQuickRef | QPushButton |  | Open the quick reference list (Ctrl+R) |  |
| lblQuickRef | QLabel | Reference |  |  |
| btnSearch | QPushButton |  | Open search |  |
| lblSearch | QLabel | Search |  |  |
| btnMapManager | QPushButton |  | Open the map management dialog |  |
| lblMapManager | QLabel | Maps |  |  |
| btnRollDice | QPushButton |  | Open the dice rolling dialog (Ctrl+D) |  |
| lblRollDice | QLabel | Roll Dice |  |  |
| btnRandomMarket | QPushButton |  | Open the random market generator |  |
| lblRandomMarket | QLabel | Market Gen |  |  |
| btnTimeDate | QPushButton |  | Open the time & date calendar (Ctrl+K) |  |
| lblTimeDate | QLabel | Calendar |  |  |
| btnCountdown | QPushButton |  | Open the countdown timer |  |
| lblCountdown | QLabel | Countdown |  |  |
| btnLockedRatio | QPushButton |  | Lock the grid in combat to the configured size |  |
| lblLockedRatio | QLabel | Lock Ratio |  |  |
| btnLockedGrid | QPushButton |  | Lock the grid in combat to the configured size |  |
| lblLockedGrid | QLabel | Lock Grid |  |  |
| btnConfigureGrid | QPushButton |  | Configure the size of the grid for your table |  |
| lblConfigureGrid | QLabel | Configure |  |  |

## ribbontabworldmap.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RibbonTabWorldMap | QFrame | World Map |  |  |
| btnShowParty | QToolButton |  | Show the party icon |  |
| lblShowParty | QLabel | Show Party |  |  |
| spinScale | QSpinBox |  | Set the scale of the party icon |  |
| lblScale | QLabel | Scale |  |  |
| btnGridResize | QPushButton |  | Use a grid to resize the map scale |  |
| lblGridResize | QLabel | Resize |  |  |
| btnShowMarkers | QPushButton |  | Show/Hide markers |  |
| lblShowMarkers | QLabel | Show Markers |  |  |
| btnAddMarker | QPushButton |  | Add a new marker |  |
| lblAddMarker | QLabel | Add Marker |  |  |

## aboutdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| AboutDialog | QDialog | About DMHelper |  |  |
| label_3 | QLabel | DMHelper |  |  |
| label_4 | QLabel | Application Version: |  |  |
| lblVersion | QLabel | XXX |  |  |
| label_5 | QLabel | Supported Bestiary Version: |  |  |
| lblBestiaryVersion | QLabel | XXX |  |  |
| label_6 | QLabel | <html><head/><body><p><span style=" font-weight:600;">Contact</span></p><p>Discord: <a href="https://discord.gg/Uzum3mCeDG"><span style=" text-decoration: underline; color:#0000ff;">https://discord.gg/Uzum3mCeDG</span></a><br/>Website: <a href="https://www.dm-helper.com/"><span style=" text-decoration: underline; color:#0000ff;">https://www.dm-helper.com/</span></a><br/>Email: info@dm-helper.com<br/><br/>If you would like to support us in our efforts to continually improve and expand DMHelper, please support our Patreon here: <a href="www.patreon.com/dmhelper"><span style=" text-decoration: underline; color:#0000ff;">www.patreon.com/dmhelper</span></a></p><p><span style=" font-weight:600;">Download</span>: <a href="https://dm-helper.itch.io/dm-helper"><span style=" text-decoration: underline; color:#0000ff;">https://dm-helper.itch.io/dm-helper</span></a></p></body></html> |  |  |
| label | QLabel | Acknowledgements and Licenses |  |  |

## audioplaybackframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| AudioPlaybackFrame | QFrame | Frame |  |  |
| lblCurrent | QLabel | No Track |  |  |
| lblPlayed | QLabel | 0:00 |  |  |
| lblLength | QLabel | 0:00 |  |  |
| label | QLabel | Volume |  |  |
| label_2 | QLabel | Min |  |  |
| label_3 | QLabel | Max |  |  |

## audiotrackedit.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| AudioTrackEdit | QFrame | Frame |  |  |

## battlecombatantwidget.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleCombatantWidget | QWidget | Form |  |  |
| label | QLabel | HP: |  |  |
| edtHP | QLineEdit | 0 |  |  |

## battledialogeffectsettings.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettings | QDialog | Battle Dialog Effect Settings |  |  |
| lblName | QLabel | Name |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| lblSize | QLabel | Size |  |  |
| edtSize | QLineEdit | 30 | Size of the effect in feet |  |
| lblWidth | QLabel | Width |  |  |
| edtWidth | QLineEdit | 5 | The width of the effect in feet |  |
| lblRotation | QLabel | Rotation |  |  |
| edtRotation | QLineEdit | 0 | Rotation of the effect in degrees |  |
| lblColor | QLabel | Color |  |  |
| lblOpacity | QLabel | Opacity |  |  |

## battledialogeffectsettingsfire.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettingsFire | QDialog | Fire Effect Settings |  |  |
| lblName | QLabel | Name |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| lblSize | QLabel | Radius |  |  |
| edtSize | QLineEdit |  | Size of the effect in feet |  |
| lblRotation | QLabel | Rotation |  |  |
| edtRotation | QLineEdit |  | Rotation of the effect in degrees |  |
| lblOpacity | QLabel | Opacity |  |  |
| lblIntensity | QLabel | Intensity |  |  |
| spinIntensity | QDoubleSpinBox |  | Fire intensity (turbulence/raging) |  |
| lblDarkColor | QLabel | Dark Color |  |  |
| btnDarkColor | ColorPushButton |  | Color at fire edges (cooler) |  |
| lblLightColor | QLabel | Light Color |  |  |
| btnLightColor | ColorPushButton |  | Color at fire center (hotter) |  |
| lblFlickerSpeed | QLabel | Flicker Speed |  |  |
| spinFlickerSpeed | QDoubleSpinBox |  | Speed of flame flickering |  |

## battledialogeffectsettingslight.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettingsLight | QDialog | Light Effect Settings |  |  |
| lblName | QLabel | Name |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| lblSize | QLabel | Radius |  |  |
| edtSize | QLineEdit |  | Size of the effect in feet |  |
| lblRotation | QLabel | Rotation |  |  |
| edtRotation | QLineEdit |  | Rotation of the effect in degrees |  |
| lblColor | QLabel | Color |  |  |
| btnColor | ColorPushButton |  | Light color |  |
| lblOpacity | QLabel | Opacity |  |  |
| lblGradientType | QLabel | Gradient Type |  |  |
| cmbGradientType | QComboBox |  | Light falloff curve |  |
| chkFlickerEnabled | QCheckBox | Flicker Enabled | Enable light flickering animation |  |
| lblFlickerFrequency | QLabel | Flicker Frequency |  |  |
| spinFlickerFrequency | QDoubleSpinBox |  | Speed of flicker (Hz) |  |
| lblDimAmplitude | QLabel | Dim Amplitude |  |  |
| spinDimAmplitude | QDoubleSpinBox |  | How much the light dims during flicker |  |

## battledialogeffectsettingsobjectvideo.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettingsObjectVideo | QDialog | Video Effect Settings |  |  |
| groupBox_3 | QGroupBox | Effect Settings |  |  |
| label_4 | QLabel | Name: |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkPlayAudio | QCheckBox | Play Audio |  |  |
| lblWidth | QLabel | Width: |  |  |
| edtHeight | QLineEdit | 30 | Height of the effect in feet |  |
| edtRotation | QLineEdit | 0 | Rotation of the effect in degrees |  |
| label_2 | QLabel | Rotation: |  |  |
| lblHeight | QLabel | Height: |  |  |
| edtWidth | QLineEdit | 5 | The width of the effect in feet |  |
| label_3 | QLabel | Color: |  |  |
| label_5 | QLabel | Opacity: |  |  |
| grpTransparency | QGroupBox | Video Effects |  |  |
| chkColorize | QCheckBox | Colorize |  |  |
| btnNoTransparency | QRadioButton | No Transparency |  |  |
| btnRed | QRadioButton | Red Channel |  |  |
| btnGreen | QRadioButton | Green Channel |  |  |
| btnBlue | QRadioButton | Blue Channel |  |  |
| btnTransparent | QRadioButton | Transparent Color |  |  |

## battledialogeffectsettingssmoke.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettingsSmoke | QDialog | Smoke Effect Settings |  |  |
| lblName | QLabel | Name |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| lblSize | QLabel | Radius |  |  |
| edtSize | QLineEdit |  | Size of the effect in feet |  |
| lblRotation | QLabel | Rotation |  |  |
| edtRotation | QLineEdit |  | Rotation of the effect in degrees |  |
| lblOpacity | QLabel | Opacity |  |  |
| lblDensity | QLabel | Density |  |  |
| spinDensity | QDoubleSpinBox |  | Smoke density threshold |  |
| lblCenterColor | QLabel | Center Color |  |  |
| btnCenterColor | ColorPushButton |  | Color at the center of smoke |  |
| lblEdgeColor | QLabel | Edge Color |  |  |
| btnEdgeColor | ColorPushButton |  | Color at the edge of smoke |  |
| lblBillowFactor | QLabel | Billow Factor |  |  |
| spinBillowFactor | QDoubleSpinBox |  | Amount of turbulent billowing |  |
| lblWindDirection | QLabel | Wind Direction |  |  |
| spinWindDirection | QDoubleSpinBox |  | Wind direction in degrees |  |
| lblWindStrength | QLabel | Wind Strength |  |  |
| spinWindStrength | QDoubleSpinBox |  | Wind speed |  |

## battledialogeffectsettingssparks.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogEffectSettingsSparks | QDialog | Sparks Effect Settings |  |  |
| lblName | QLabel | Name |  |  |
| edtName | QLineEdit |  | The name of the effect |  |
| chkVisible | QCheckBox | Visible | Invisible effects will not be shown to players |  |
| chkActive | QCheckBox | Active | Inactive effects will not highlight combatants |  |
| lblSize | QLabel | Radius |  |  |
| edtSize | QLineEdit |  | Size of the effect in feet |  |
| lblRotation | QLabel | Rotation |  |  |
| edtRotation | QLineEdit |  | Rotation of the effect in degrees |  |
| lblPresets | QLabel | Presets |  |  |
| lblColor | QLabel | Color |  |  |
| btnColor | ColorPushButton |  | Spark color |  |
| lblOpacity | QLabel | Opacity |  |  |
| lblParticleCount | QLabel | Particle Count |  |  |
| spinParticleCount | QSpinBox |  | Number of spark particles |  |
| lblGlowRadius | QLabel | Glow Radius |  |  |
| spinGlowRadius | QDoubleSpinBox |  | Size of each spark's glow |  |
| lblGlowOpacity | QLabel | Glow Opacity |  |  |
| spinGlowOpacity | QDoubleSpinBox |  | Brightness of the glow |  |
| chkArcFalloff | QCheckBox | Arc Falloff | Gravity arc (sparks fall back down) |  |
| chkFadeDistance | QCheckBox | Fade Distance | Fade particles over distance/lifetime |  |
| lblSparkSpeed | QLabel | Spark Speed |  |  |
| spinSparkSpeed | QDoubleSpinBox |  | Speed of spark movement |  |
| lblWindDirection | QLabel | Wind Direction |  |  |
| spinWindDirection | QDoubleSpinBox |  | Wind direction in degrees |  |
| lblWindStrength | QLabel | Wind Strength |  |  |
| spinWindStrength | QDoubleSpinBox |  | Wind speed |  |

## battledialoglogview.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BattleDialogLogView | QDialog | Battle Statistics |  |  |
| label_5 | QLabel | Rounds |  |  |
| lblRounds | QLabel | Rounds |  |  |
| label_6 | QLabel | Experience |  |  |
| lblExperience | QLabel | Rounds |  |  |
| label | QLabel | Party |  |  |
| label_2 | QLabel | Total Damage |  |  |
| lblDamageParty | QLabel | TextLabel |  |  |
| label_3 | QLabel | Enemies |  |  |
| label_4 | QLabel | Total Damage |  |  |
| lblDamageEnemies | QLabel | TextLabel |  |  |

## battleframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| btnRoll | QPushButton |  | Roll for Initiative! |  |
| lblRoll | QLabel | Roll |  |  |
| btnNext | QPushButton |  | Set the next combatant to active |  |
| lblNext | QLabel | Next |  |  |
| btnTop | QPushButton |  | Go to the top of the order |  |
| lblTop | QLabel | Top |  |  |
| btnSort | QPushButton |  | Sort combatants by initiative |  |
| lblSort | QLabel | Sort |  |  |
| btnClear | QPushButton |  | Clear the Done flag from all combatants |  |
| lblClear | QLabel | Clear |  |  |
| edtRounds | QLineEdit | 0 | Time left for the active combatant |  |
| lblRound | QLabel | Round |  |  |
| edtCountdown | QLineEdit | 0 | Time left for the active combatant |  |
| lblCountdown | QLabel | Countdown |  |  |

## bestiaryexportdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BestiaryExportDialog | QDialog | Bestiary Export |  |  |
| btnExport | QPushButton | Export... |  |  |
| btnSelectAll | QPushButton | Select All |  |  |
| btnSelectNone | QPushButton | Select None |  |  |

## bestiaryfindtokendialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BestiaryFindTokenDialog | QDialog | Search for Tokens |  |  |
| btnCustomize | QPushButton | Customize Search... |  |  |
| groupBox | QGroupBox | Token Creation |  |  |
| chkFill | QCheckBox | Fill Background Color |  |  |
| chkTransparent | QCheckBox | Transparent Color |  |  |
| chkMask | QCheckBox | Apply Mask |  |  |
| btnBrowseMaskImage | QPushButton | ... |  |  |
| chkFrame | QCheckBox | Apply Frame |  |  |
| btnBrowseFrameImage | QPushButton | ... |  |  |
| chkEditTokens | QCheckBox | Open Token Editor |  |  |

## bestiarypopulatetokensdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BestiaryPopulateTokensDialog | QDialog | Populate Bestiary |  |  |
| label | QLabel | Missing Tokens: |  |  |
| groupBox | QGroupBox | Token Creation |  |  |
| chkFill | QCheckBox | Fill Background Color |  |  |
| chkTransparent | QCheckBox | Transparent Color |  |  |
| chkMask | QCheckBox | Apply Mask |  |  |
| btnBrowseMaskImage | QPushButton | ... |  |  |
| chkFrame | QCheckBox | Apply Frame |  |  |
| btnBrowseFrameImage | QPushButton | ... |  |  |
| btnPopulate | QPushButton | Populate Bestiary... |  |  |
| btnClose | QPushButton | Close |  |  |

## bestiarytemplatedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| BestiaryTemplateDialog | QDialog | DMHelper - Bestiary |  |  |
| btnLeft | QPushButton |  | Previous Monster | Left |
| btnRight | QPushButton |  | Next Monster | Right |
| btnPreviousToken | QPushButton |  | Previous Token |  |
| btnAddToken | QPushButton |  | Add Token |  |
| btnEditIcon | QPushButton |  | Edit the current token... |  |
| btnSearchToken | QPushButton |  | Search for online tokens |  |
| btnReload | QPushButton |  | Reload Tokens |  |
| btnClear | QPushButton |  | Delete Token |  |
| btnNextToken | QPushButton |  | Next Token |  |
| btnNewMonster | QPushButton | &New Monster |  |  |
| btnDeleteMonster | QPushButton | &Delete Monster |  |  |
| btnPopulateTokens | QPushButton | Populate Missing Tokens... |  |  |

## campaignnotesdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CampaignNotesDialog | QDialog | Campaign Notes |  |  |
| btnClear | QPushButton | Clear Notes |  |  |

## characterimportdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CharacterImportDialog | QDialog | Import D&D Beyond Character |  |  |
| label | QLabel | Enter the shared URL of the character from D&D Beyond here: |  |  |

## characterimportheroforgedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CharacterImportHeroForgeDialog | QDialog | Import Hero Forge Icon |  |  |

## charactertemplateframe.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| lblIcon | QLabel | [ICON] |  |  |
| btnPreviousToken | QPushButton |  | Previous Token |  |
| btnAddToken | QPushButton |  | Add Token |  |
| btnEditIcon | QPushButton |  | Edit the character icon... |  |
| btnReload | QPushButton |  | Reload Tokens |  |
| btnClear | QPushButton |  | Delete Token |  |
| btnNextToken | QPushButton |  | Next Token |  |
| btnSync_2 | QPushButton |  | D&D Beyond Sync |  |
| btnHeroForge_2 | QPushButton |  | Load Hero Forge icon |  |
| lblDndBeyondLink | QLabel | TextLabel |  |  |
| label_61 | QLabel | Conditions: |  |  |

## combatantdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CombatantDialog | QDialog | Add Monsters |  |  |
| label_7 | QLabel | Number of Monsters: |  |  |
| edtCount | QLineEdit | 1 |  |  |
| label_16 | QLabel | Layer: |  |  |
| label_2 | QLabel | Class: |  |  |
| btnOpenMonster | QPushButton | ... |  |  |
| btnCustomToken | QPushButton |  | Select a custom token for the monsters |  |
| groupBox | QGroupBox | Default Monster Values |  |  |
| label | QLabel | Name: |  |  |
| label_5 | QLabel | Hit Dice: |  |  |
| groupBox_2 | QGroupBox | Override Values |  |  |
| label_8 | QLabel | Name: |  |  |
| chkUseAverage | QCheckBox | Use Average HP |  |  |
| chkRandomInitiative | QCheckBox | Use Random Initiative |  |  |
| chkSortInitiative | QCheckBox | Sort Initiative |  |  |
| chkRandomTokens | QCheckBox | Use Random Tokens |  |  |
| label_6 | QLabel | Hit Points: | User-defined HP. Leave blank for random HP |  |
| label_13 | QLabel | Initiative: |  |  |
| edtHitPointsLocal | QLineEdit |  | Leave blank for random HP |  |
| edtInitiative | QLineEdit | 10 |  |  |
| label_10 | QLabel | Visible |  |  |
| label_11 | QLabel | Known |  |  |
| label_12 | QLabel | Size |  |  |
| label_14 | QLabel | squares |  |  |

## combatantgroupwidget.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| btnCollapse | QToolButton |  | Expand/Collapse Group |  |
| chkVisible | QCheckBox |  | Group Visibility |  |
| chkKnown | QCheckBox |  | Group Known |  |
| edtGroupName | QLineEdit | Group Name | Group Name |  |
| label_2 | QLabel | Init: |  |  |
| edtGroupInit | QLineEdit |  | Group Initiative |  |

## combatantselectdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CombatantSelectDialog | QDialog | Select Combatant |  |  |

## combatantwidgetbase.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| label_3 | QLabel |  | Is this character visible? |  |
| chkVisible | QCheckBox |  | Is this character visible? |  |
| label_4 | QLabel |  | Is this character known? |  |
| chkKnown | QCheckBox |  | Is this character known? |  |
| lblDone | QLabel |  | Did this character go yet? |  |
| chkDone | QCheckBox |  | Did this character go yet? |  |

## conditionseditdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ConditionsEditDialog | QDialog | DMHelper Conditions |  |  |

## configurelockedgriddialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ConfigureLockedGridDialog | QDialog | Configure Locked Grid |  |  |
| label | QLabel | Position this window as you would positon the Player's Window and set the grid size to fit your desired layout. |  |  |
| label_2 | QLabel | Grid Size |  |  |
| lblGridAngle | QLabel | Angle | Set the scale of the grid. The larger the number, the larger the grid squares |  |
| spinGridAngle | QSpinBox |  | The isometric angle of the map grid |  |
| btnGrid | QToolButton |  | Select the grid |  |
| lblGrid | QLabel | Grid Type |  |  |
| btnAutoFit | QPushButton |  | Auto-fit the size of the grid |  |
| lblAutoFit | QLabel | Auto-Fit |  |  |
| btnFullscreen | QPushButton |  | Toggle this dialog between fullscreen mode |  |
| lblGridResize | QLabel | Fullscreen |  |  |
| label_3 | QLabel | Note: Press "F" in the Player's Window to toggle fullscreen publishing |  |  |

## countdownframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| btnPublish | QPushButton | Publish |  |  |
| btnStartStop | QPushButton | Start |  |  |
| btnReset | QPushButton | Reset |  |  |

## countdownsubframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| edtHours | QLineEdit | 0 |  |  |
| label | QLabel | Hours |  |  |
| edtMinutes | QLineEdit | 5 |  |  |
| label_3 | QLabel | Minutes |  |  |
| edtSeconds | QLineEdit | 0 |  |  |
| label_2 | QLabel | Seconds |  |  |

## customtableframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| CustomTableFrame | QFrame | Frame |  |  |

## dicerolldialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| DiceRollDialog | QDialog | Dice Rolling |  |  |
| editDiceCount | QLineEdit | 1 |  |  |
| label_3 | QLabel | d |  |  |
| editDiceType | QLineEdit | 20 |  |  |
| label_2 | QLabel | + |  |  |
| editBonus | QLineEdit | 0 |  |  |
| label_4 | QLabel | Target: |  |  |
| editTarget | QLineEdit | 15 |  |  |
| label | QLabel | # of rolls: |  |  |
| editRollCount | QLineEdit | 1 |  |  |
| btnRoll | QPushButton | Roll |  |  |
| btnClearHistory | QPushButton | Clear History |  |  |

## dicerolldialogcombatants.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| DiceRollDialogCombatants | QDialog | Apply Effects |  |  |
| groupBox_2 | QGroupBox | Roll |  |  |
| edtDiceCount | QLineEdit | 1 | The number of dice to roll |  |
| label_3 | QLabel | d |  |  |
| edtDiceType | QLineEdit | 20 | The type of dice to roll |  |
| label_2 | QLabel | + |  |  |
| edtBonus | QLineEdit | 0 | The modifier for the roll |  |
| label_4 | QLabel | Target DC |  |  |
| edtTarget | QLineEdit | 15 | The target DC to evaluate the dice roll as a saving throw or ability check |  |
| label | QLabel | Check Type |  |  |
| cmbType | QComboBox |  | The specific check or saving throw to be used. Modifiers for all combatants will be taken from their descriptions |  |
| chkIncludeDead | QCheckBox | Include Dead | Determines whether dead combatants are shown and included or not |  |
| btnRoll | QPushButton | Roll | Roll and evaluate the saving throw or ability check |  |
| groupBox | QGroupBox | Effects |  |  |
| groupBox_3 | QGroupBox | Damage |  |  |
| label_5 | QLabel | Damage: |  |  |
| edtDamage | QLineEdit | 0 | The total damage to apply to those failing their saving throw or ability check |  |
| edtDamageDiceCount | QLineEdit | 1 | The number of dice to roll |  |
| label_8 | QLabel | d |  |  |
| edtDamageDiceType | QLineEdit | 8 | The type of dice to roll |  |
| label_9 | QLabel | + |  |  |
| edtDamageBonus | QLineEdit | 0 | The modifier for the roll |  |
| chkHalfDamage | QCheckBox | Half Damage on Save | Whether combatants receive half damage or no damage on a successful saving throw or ability check |  |
| btnApplyConditions | QPushButton | Apply Conditions... | Apply the damage to those combatants who failed their saving throw or ability check |  |
| btnApplyEffect | QPushButton | Apply Effect | Apply the damage to those combatants who failed their saving throw or ability check |  |
| btnApplyEffectandDelete | QPushButton | Apply && Delete Effect | Apply the damage to those combatants who failed their saving throw or ability check |  |

## dicerollframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| DiceRollFrame | QFrame | Frame |  |  |
| editDiceCount | QLineEdit | 1 |  |  |
| label_3 | QLabel | d |  |  |
| editDiceType | QLineEdit | 20 |  |  |
| label_2 | QLabel | + |  |  |
| editBonus | QLineEdit | 0 |  |  |
| label_4 | QLabel | Target: |  |  |
| editTarget | QLineEdit | 15 |  |  |
| label | QLabel | # of rolls: |  |  |
| editRollCount | QLineEdit | 1 |  |  |
| btnRoll | QPushButton | Roll |  |  |

## dmhwaitingdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| DMHWaitingDialog | QDialog | DMHelper |  |  |

## dmscreentabwidget.ui  (QTabWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| DMScreenTabWidget | QTabWidget | TabWidget |  |  |
| tab | QWidget | tab: Weapons |  |  |
| label_1156 | QLabel | Simple Melee Weapons |  |  |
| label_91 | QLabel | Name |  |  |
| label_1157 | QLabel | Cost |  |  |
| label_1158 | QLabel | Damage |  |  |
| label_1159 | QLabel | Weight |  |  |
| label_1160 | QLabel | Properties |  |  |
| label_1161 | QLabel | Simple Ranged Weapons |  |  |
| label_1162 | QLabel | Name |  |  |
| label_1163 | QLabel | Cost |  |  |
| label_1164 | QLabel | Damage |  |  |
| label_1165 | QLabel | Weight |  |  |
| label_1170 | QLabel | Properties |  |  |
| label_945 | QLabel | Martial Melee Weapons |  |  |
| label_81 | QLabel | Name |  |  |
| label_1066 | QLabel | Cost |  |  |
| label_1095 | QLabel | Damage |  |  |
| label_1096 | QLabel | Weight |  |  |
| label_1115 | QLabel | Properties |  |  |
| label_1134 | QLabel | Martial Ranged Weapons |  |  |
| label_1135 | QLabel | Name |  |  |
| label_1136 | QLabel | Cost |  |  |
| label_1142 | QLabel | Damage |  |  |
| label_1144 | QLabel | Weight |  |  |
| label_1150 | QLabel | Properties |  |  |
| tab2 | QWidget | tab: Armor |  |  |
| label_1175 | QLabel | Armor Type |  |  |
| label_1176 | QLabel | Light Armor |  |  |
| label_1180 | QLabel | Medium Armor |  |  |
| label_1186 | QLabel | Heavy Armor |  |  |
| label_1191 | QLabel | Shield |  |  |
| label_1193 | QLabel | Cost |  |  |
| label_1211 | QLabel | AC |  |  |
| label_1229 | QLabel | STR |  |  |
| label_1247 | QLabel | Stealth |  |  |
| label_1265 | QLabel | Weight |  |  |
| tab3 | QWidget | tab: Adventuring Gear |  |  |
| label_1283 | QLabel | Adventuring Gear |  |  |
| label_137 | QLabel | Item |  |  |
| label_1626 | QLabel | Cost |  |  |
| label_1652 | QLabel | Weight |  |  |
| label_138 | QLabel | Item |  |  |
| label_1704 | QLabel | Cost |  |  |
| label_1731 | QLabel | Weight |  |  |
| label_139 | QLabel | Item |  |  |
| label_1784 | QLabel | Cost |  |  |
| label_1811 | QLabel | Weight |  |  |
| label_140 | QLabel | Item |  |  |
| label_1864 | QLabel | Cost |  |  |
| label_1891 | QLabel | Weight |  |  |
| tab4 | QWidget | tab: Containers, Tools && Trade Goods |  |  |
| label_1918 | QLabel | Container Capacity |  |  |
| label_1919 | QLabel | Container |  |  |
| label_1933 | QLabel | Capacity |  |  |
| label_1947 | QLabel | * You can also strap items, such as a bedroll or a coil of rope, to the outside of a backpack |  |  |
| label_1948 | QLabel | Tools |  |  |
| label_1949 | QLabel | Item |  |  |
| label_1972 | QLabel | Cost |  |  |
| label_1995 | QLabel | Weight |  |  |
| label_2018 | QLabel | Item |  |  |
| label_2041 | QLabel | Cost |  |  |
| label_2064 | QLabel | Weight |  |  |
| label_2087 | QLabel | Trade Goods |  |  |
| label_2088 | QLabel | Cost |  |  |
| label_2102 | QLabel | Goods |  |  |
| tab5 | QWidget | tab: Travel, Lodging && Service |  |  |
| label_2116 | QLabel | Mounts & Other Animals |  |  |
| label_2118 | QLabel | Item |  |  |
| label_2128 | QLabel | Cost |  |  |
| label_2138 | QLabel | Speed |  |  |
| label_2147 | QLabel | Carrying |  |  |
| label_2148 | QLabel | Capacity |  |  |
| label_2157 | QLabel | Waterborne Vehicles |  |  |
| label_2158 | QLabel | Item |  |  |
| label_2165 | QLabel | Cost |  |  |
| label_2172 | QLabel | Speed |  |  |
| lblTack | QLabel | Tack, Harness & Drawn Vehicles |  |  |
| label_2180 | QLabel | Item |  |  |
| label_2196 | QLabel | Cost |  |  |
| label_2212 | QLabel | Weight |  |  |
| lblFood | QLabel | Food, Drink & Lodging |  |  |
| label_2229 | QLabel | Item |  |  |
| label_2254 | QLabel | Cost |  |  |
| lblServices | QLabel | Services |  |  |
| label_2280 | QLabel | Service |  |  |
| label_2290 | QLabel | Price |  |  |
| tab6 | QWidget | tab: Magic Items |  |  |
| label_2119 | QLabel | Magic Items |  |  |
| label_2121 | QLabel | Item |  |  |
| label_2130 | QLabel | Type |  |  |
| label_2140 | QLabel | Probability |  |  |
| label_2150 | QLabel | Attunement |  |  |
| label_2122 | QLabel | Item |  |  |
| label_2131 | QLabel | Type |  |  |
| label_2141 | QLabel | Probability |  |  |
| label_2151 | QLabel | Attunement |  |  |
| label_2123 | QLabel | Item |  |  |
| label_2132 | QLabel | Type |  |  |
| label_2142 | QLabel | Probability |  |  |
| label_2152 | QLabel | Attunement |  |  |

## emptycampaignframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| EmptyCampaignFrame | QFrame | Frame |  |  |

## encountertextedit.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| EncounterTextEdit | QFrame | Frame |  |  |

## expertisedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ExpertiseDialog | QDialog | Expertise Settings |  |  |
| chkAcrobatics | QCheckBox | Acrobatics |  |  |
| chkArcana | QCheckBox | Arcana |  |  |
| label_5 | QLabel | Dexterity |  |  |
| chkHistory | QCheckBox | History |  |  |
| chkPerception | QCheckBox | Perception |  |  |
| chkInsight | QCheckBox | Insight |  |  |
| label_8 | QLabel | Wisdom |  |  |
| chkInvestigation | QCheckBox | Investigation |  |  |
| label_7 | QLabel | Intelligence |  |  |
| chkStealth | QCheckBox | Stealth |  |  |
| chkPerformance | QCheckBox | Performance |  |  |
| chkAnimalHandling | QCheckBox | Animal Handling |  |  |
| label_6 | QLabel | Other |  |  |
| chkReligion | QCheckBox | Religion |  |  |
| chkIntimidation | QCheckBox | Intimidation |  |  |
| chkNature | QCheckBox | Nature |  |  |
| chkMedicine | QCheckBox | Medicine |  |  |
| label_4 | QLabel | Strength |  |  |
| chkPersuasion | QCheckBox | Persuasion |  |  |
| chkJackOfAllTrades | QCheckBox | Jack Of All Trades |  |  |
| chkSurvival | QCheckBox | Survival |  |  |
| chkDeception | QCheckBox | Deception |  |  |
| label_9 | QLabel | Charisma |  |  |
| chkSleightOfHand | QCheckBox | Sleight of Hand |  |  |
| chkAthletics | QCheckBox | Athletics |  |  |

## exportdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ExportDialog | QDialog | DMHelper - Export Data |  |  |
| grpEntries | QGroupBox | Campaign Entries |  |  |
| label | QLabel | Export Name: |  |  |
| groupBox | QGroupBox | Export Content |  |  |
| chkCampaignFile | QCheckBox | Campaign File | Use this to export assets to send to your Players that use DMClient |  |
| chkReferences | QCheckBox | Referenced Files | Use this for sharing your notes, maps, encounters and assets for importing into another DMHelper campaign |  |
| chkSoundboard | QCheckBox | Soundboard |  |  |
| grpMonsters | QGroupBox | Monsters |  |  |
| btnAddMonsters | QPushButton | Add Monsters... |  |  |
| grpSpells | QGroupBox | Spells |  |  |
| btnAddSpells | QPushButton | Add Spells... |  |  |
| btnExport | QPushButton | &Export... |  |  |
| btnCancel | QPushButton | Cancel |  |  |

## globalsearchframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| btnSearch | QPushButton |  |  | Ctrl+F |

## helpdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| HelpDialog | QDialog | DMHelper Help |  |  |
| label_6 | QLabel | <html><head/><body><p><span style=" font-weight:700;">Get Help at our Discord: </span><a href="https://discord.gg/Uzum3mCeDG"><span style=" text-decoration: underline; color:#0000ff;">https://discord.gg/Uzum3mCeDG</span></a></p><p><span style=" font-weight:700;">Get the (free) </span><a href="https://forum.dm-helper.com/t/bestiary-almost-complete-bestiary/35"><span style=" text-decoration: underline; color:#0000ff;">Fan Content Bestiary</span></a><span style=" font-weight:700;"> on our </span><a href="https://forum.dm-helper.com/"><span style=" text-decoration: underline; color:#0000ff;">Community Forums</span></a><br/></p></body></html> |  |  |
| label_3 | QLabel | Open the Getting Started Guide: |  |  |
| btnGettingStarted | QPushButton | Getting Started... |  |  |
| label_4 | QLabel | Open the User's Guide: |  |  |
| btnUsersGuide | QPushButton | User's Guide... |  |  |
| label | QLabel | Open the Logs Directory: |  |  |
| btnOpenLogsDir | QPushButton | Open Logs Directory... |  |  |
| label_2 | QLabel | Open the Backups Directory: |  |  |
| btnOpenBackupDir | QPushButton | Open Backup Directory... |  |  |

## initiativeeventwidget.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| InitiativeEventWidget | QWidget | Form |  |  |
| edtInitiative | QLineEdit | 0 |  |  |

## initiativelistcombatantwidget.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| edtInitiative | QLineEdit | 0 |  |  |

## initiativelistdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| InitiativeListDialog | QDialog | Roll Initiative! |  |  |

## itemselectdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ItemSelectDialog | QDialog | Select Item |  |  |
| lblSelect | QLabel | Select Item: |  |  |

## layerdrawtooldialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayerDrawToolDialog | QDialog | Drawing Tools |  |  |
| btnCircle | QPushButton |  | Ellipse |  |
| btnLine | QPushButton |  | Line |  |
| btnStraightLine | QPushButton |  | Straight Line |  |
| btnRectangle | QPushButton |  | Rectangle |  |
| btnText | QPushButton | T | Text |  |
| btnErase | QPushButton |  | Eraser |  |
| groupBox | QGroupBox | Line |  |  |
| btnColor | ColorPushButton |  | Brush Color |  |
| btnLineType | QToolButton |  | Line Type |  |
| lblSize | QLabel | Width |  |  |
| spinSize | QSpinBox |  | Pen Size |  |
| fillCheck | QCheckBox | Fill |  |  |
| btnFillColor | ColorPushButton |  | Fill Color |  |
| fontLabel | QLabel | Font: |  |  |

## layereffectsettings.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayerEffectSettings | QDialog | Effect Layer Settings |  |  |
| groupBox | QGroupBox | Shape |  |  |
| label_5 | QLabel | Height: |  |  |
| label_4 | QLabel | Width: |  |  |
| label_9 | QLabel | Thickness: |  |  |
| groupBox_2 | QGroupBox | Movement |  |  |
| label_2 | QLabel | Direction: |  |  |
| label_3 | QLabel | Speed: |  |  |
| label_8 | QLabel | Morph: |  |  |
| groupBox_3 | QGroupBox | Color |  |  |
| label | QLabel | Color: |  |  |

## layerfowsettings.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayerFowSettings | QDialog | Fog of War Layer Settings |  |  |
| btnColor | ColorPushButton |  | Select the background color for the Fog of War |  |
| label | QLabel | Fog of War Color |  |  |
| groupBox | QGroupBox | Texture |  |  |
| label_2 | QLabel | Texture File |  |  |
| btnBrowseTexture | QPushButton | Browse... |  |  |
| label_3 | QLabel | Scale |  |  |
| chkTransparent | QCheckBox | Use Transparent Background | If the texture file has transparent parts, those will not be filled by the fog of war |  |

## layerframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| chkVisible | QCheckBox |  | Combined DM/Player Visibility |  |
| chkVisibleDM | QCheckBox |  | DM Visibility |  |
| chkVisiblePlayer | QCheckBox |  | Player Visibility |  |
| chkLinkUp | QCheckBox |  | Link Visibilty to previous layer |  |
| sliderOpacity | QSlider |  | Set the opacity of the layer |  |
| spinOpacity | QSpinBox |  | Set the opacity of the layer |  |
| btnPlayAudio | QPushButton |  | Turn on/off audio for this layer |  |
| btnLooping | QPushButton |  | Turn on/off looping playback for this layer |  |
| btnSettings | QPushButton |  | Edit detailed layer settings |  |
| lblX | QLabel | X: | The layer's X position |  |
| spinX | QSpinBox |  | The layer's X position |  |
| lblY | QLabel | Y: | The layer's Y position |  |
| lblWidth | QLabel |  | The layer's width |  |
| spinWidth | QSpinBox |  | The layer's width |  |
| lblHeight | QLabel |  | The layer's height |  |
| spinHeight | QSpinBox |  | The layer's height |  |
| btnLockRatio | QPushButton |  | Lock the aspect ratio |  |

## layerparticlesettings.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayerParticleSettings | QDialog | Particle Layer Settings |  |  |
| lblPreset | QLabel | Preset: |  |  |
| lblCount | QLabel | Particle Count: |  |  |
| lblSpeed | QLabel | Speed: |  |  |
| lblDirection | QLabel | Direction: |  |  |
| lblAngle | QLabel | Drop Angle: |  |  |
| lblLength | QLabel | Drop Length: |  |  |
| lblOpacity | QLabel | Drop Opacity: |  |  |
| lblColor | QLabel | Rain Color: |  |  |
| lblWidth | QLabel | Drop Width: |  |  |
| lblMovement | QLabel | Movement: |  |  |

## layerseditdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayersEditDialog | QDialog | Layers |  |  |
| btnScaleScene | QPushButton |  | Scale the layer to fit the scene |  |
| btnMinimumExpand | QPushButton |  | Scale the layer to fully fit in the scene, preserving the aspect ratio |  |
| btnMaximumExpand | QPushButton |  | Scale the layer to fully cover the scene, preserving the aspect ratio |  |
| btnScaleOriginal | QPushButton |  | Scale the layer to fit its contents original size |  |
| btnUp | QPushButton |  | Move Layer upwards/backwards |  |
| btnDown | QPushButton |  | Move Layer downwards/forewards |  |
| btnNewLayer | QPushButton |  | Add Layer... |  |
| btnRemoveLayer | QPushButton |  | Remove Layer... |  |
| lblSceneWidth | QLabel |  | The scene's width |  |
| edtSceneWidth | QLineEdit |  | The scene's width |  |
| lblSceneHeight | QLabel |  | The scene's height |  |
| edtSceneHeight | QLineEdit |  | The scene's height |  |
| btnClose | QPushButton |  | Close |  |

## layervideoeffectsettings.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LayerVideoEffectSettings | QDialog | Video Effect Settings |  |  |
| groupBox | QGroupBox | Transparency |  |  |
| btnNoTransparency | QRadioButton | No Transparency |  |  |
| btnRed | QRadioButton | Red Channel |  |  |
| btnGreen | QRadioButton | Green Channel |  |  |
| btnBlue | QRadioButton | Blue Channel |  |  |
| btnTransparent | QRadioButton | Transparent Color |  |  |
| chkColorize | QCheckBox | Colorize |  |  |

## legaldialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| LegalDialog | QDialog | License and Data Usage |  |  |
| label | QLabel | DMHelper License |  |  |
| label_2 | QLabel | Automatic Updates & Data Collection |  |  |
| label_4 | QLabel | DMHelper should check for updates (occasionally at startup) and let me know when a new version is available |  |  |
| label_3 | QLabel | I consent that DMHelper may gather basic usage data in an anonymous manner. |  |  |
| label_5 | QLabel | (We will not use this to track your behavior, only for general statistics and to try to make DMHelper better where we can) |  |  |
| btnOK | QPushButton | OK |  |  |

## mainwindow.ui  (QMainWindow)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MainWindow | QMainWindow | DMHelper |  |  |
| btnBack | QPushButton |  | Backwards (Alt-Left) |  |
| btnForwards | QPushButton |  | Forwards (Alt-Right) |  |
| menu_File | QMenu | &File |  |  |
| menuRecent_Campaigns | QMenu | &Recent Campaigns |  |  |
| menu_Edit | QMenu | &Edit |  |  |
| menu_Campaign | QMenu | &Campaign |  |  |
| menuNew_Encounter | QMenu | New &Encounter |  |  |
| menu_Bestiary | QMenu | &Tools |  |  |
| menu_Help | QMenu | &Help |  |  |
| actionE_xit | QAction | Exit |  |  |
| action_OpenCampaign | QAction | &Open Campaign |  | Ctrl+O |
| actionDice | QAction | &Dice |  | Ctrl+D |
| action_SaveCampaign | QAction | &Save Campaign |  | Ctrl+S |
| action_NewCampaign | QAction | &New Campaign |  |  |
| actionNew_Adventure | QAction | New &Adventure |  |  |
| actionNew_Character | QAction | New &Character |  |  |
| actionClose_Campaign | QAction | &Close Campaign |  |  |
| actionNew_Map | QAction | New &Map |  |  |
| actionSave_Campaign_As | QAction | Save Campaign &As |  |  |
| actionNew_Text_Encounter | QAction | New &Text Encounter |  |  |
| actionNew_Battle_Encounter | QAction | New &Battle Encounter |  |  |
| action_Open_Bestiary | QAction | Open &Bestiary |  |  |
| action_New_Monster | QAction | &New Monster |  |  |
| actionOpen_DM_Screen | QAction | Open DM &Screen |  |  |
| actionPublish_Text | QAction | Publish &Text |  |  |
| actionOptions | QAction | &Options... |  |  |
| actionBattle_Dialog | QAction | &Open Battle Dialog |  |  |
| actionNew_Scrolling_Text_Encounter | QAction | New &Scrolling Text Encounter |  |  |
| actionStart_Battle | QAction | &Start New Battle |  |  |
| action_Import_Character | QAction | I&mport DnD Beyond Character... |  |  |
| actionAbout | QAction | &About... |  |  |
| actionTranslate_Text | QAction | Translate Text |  |  |
| actionImport_Item | QAction | &Import Item... |  |  |
| actionExport_Item | QAction | E&xport Item... |  |  |
| actionOpen_Players_Window | QAction | Open Player's Window |  |  |
| actionRandom_Market | QAction | Random Market... |  |  |
| action_Users_Guide | QAction | Open &User's Guide |  |  |
| action_Getting_Started | QAction | Open &Getting Started |  |  |
| actionExport_Bestiary | QAction | Export Bestiary... |  |  |
| actionImport_Bestiary | QAction | Import Bestiary... |  |  |
| actionImport_NPC | QAction | Import DnD Beyond NPC... |  |  |
| actionPing_Discord | QAction | Ping Discord |  |  |
| actionCheck_For_Updates | QAction | Check For Updates... |  |  |

## mapblankdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapBlankDialog | QDialog | Configure Blank Map |  |  |
| label_3 | QLabel | Map Color: |  |  |
| groupBox_2 | QGroupBox | Map Size |  |  |
| lblWidth | QLabel | Map Width: |  |  |
| lblHeight | QLabel | Map Height: |  |  |
| edtWidth | QLineEdit | 500 |  |  |
| edtHeight | QLineEdit | 500 |  |  |

## mapcolorizedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapColorizeDialog | QDialog | DM Helper Colorize |  |  |
| label_13 | QLabel | Presets |  |  |
| label_4 | QLabel | R |  |  |
| label_5 | QLabel | G |  |  |
| label_6 | QLabel | B |  |  |
| label | QLabel | R |  |  |
| label_2 | QLabel | G |  |  |
| label_3 | QLabel | B |  |  |
| label_9 | QLabel | R |  |  |
| label_8 | QLabel | G |  |  |
| label_7 | QLabel | B |  |  |
| btnReset | QPushButton | Reset |  |  |
| grpOverlay | QGroupBox | Overlay |  |  |
| label_10 | QLabel | Opacity |  |  |

## mapframe.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapFrame | QWidget | Form |  |  |

## mapmanagerdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapManagerDialog | QDialog | DMHelper Map Manager |  |  |
| label_3 | QLabel | Filter |  |  |
| btnClearFilter | QPushButton |  | Clear the current filter |  |
| btnBrowseTags | QPushButton | ... | Select tags to filter |  |
| label | QLabel | Location: |  |  |
| btnBrowse | QPushButton |  | Browse to find another folder |  |
| btnRefresh | QPushButton |  | Refresh the scan of this location |  |
| btnRemoveDir | QPushButton |  | Remove this location from the list to scan |  |
| btnCreateEntry | QPushButton | Create Entry... | Add this file as a new map entry in the campaign |  |
| btnAddLayer | QPushButton | Add Layer... | Add this file as a new layer in the current campaign entry |  |
| btnAutoTag | QPushButton | Auto Tag... |  |  |
| btnClose | QPushButton | Close |  |  |

## mapmarkerdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapMarkerDialog | QDialog | Edit Marker |  |  |
| label | QLabel | Title: |  |  |
| chkPlayerVisible | QCheckBox |  | Is this marker visible to the players? |  |
| label_4 | QLabel | Icon: |  |  |
| btnIcon | QToolButton |  | Show the party icon |  |
| lblScale | QLabel | Scale |  |  |
| spinScale | QSpinBox |  | Set the scale of the party icon |  |
| chkApplyColor | QCheckBox | Apply Color |  |  |
| label_2 | QLabel | Description: |  |  |
| label_3 | QLabel | Encounter: |  |  |
| btnDelete | QPushButton | Delete Marker |  |  |
| btnOK | QPushButton | OK |  |  |
| btnCancel | QPushButton | Cancel |  |  |

## mapselectdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MapSelectDialog | QDialog | Select a Map |  |  |

## monsteractioneditdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MonsterActionEditDialog | QDialog | Edit Action |  |  |
| lblName | QLabel | Name: |  |  |
| lblAttackBonus | QLabel | Attack Bonus: |  |  |
| lblDamage | QLabel | Damage: |  |  |
| lblDamageD | QLabel | d |  |  |
| lblDamagePlus | QLabel | + |  |  |
| lblDescription | QLabel | Description: |  |  |
| btnOk | QPushButton | OK |  |  |
| btnDelete | QPushButton | Delete Action |  |  |
| btnCancel | QPushButton | Cancel |  |  |

## monsteractionframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| MonsterActionFrame | QFrame | Frame |  |  |
| lblName | QLabel | Action Name |  |  |
| lblDescription | QLabel | Action Description |  |  |

## newcampaigndialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| NewCampaignDialog | QDialog | New Campaign |  |  |
| label | QLabel | Campaign Name: |  |  |
| label_5 | QLabel | Rule Template |  |  |
| grpRules | QGroupBox | Rules |  |  |
| label_2 | QLabel | Initiative |  |  |
| label_9 | QLabel | Movement Style |  |  |
| label_3 | QLabel | Character Data Template: |  |  |
| label_4 | QLabel | Character UI Template: |  |  |
| btnBrowseCharacterData | QPushButton | Browse... |  |  |
| btnBrowseCharacterUI | QPushButton | Browse... |  |  |
| label_8 | QLabel | Bestiary File: |  |  |
| label_6 | QLabel | Monster Data Template: |  |  |
| label_7 | QLabel | Monster UI Template: |  |  |
| btnBrowseBestiaryFile | QPushButton | Browse... |  |  |
| btnBrowseMonsterData | QPushButton | Browse... |  |  |
| btnBrowseMonsterUI | QPushButton | Browse... |  |  |
| chkCombatantDone | QCheckBox | Show a checkbox for whether a combatant has been active this round |  |  |
| chkHitPointsCountDown | QCheckBox | Hit Points count downwards as damage is done |  |  |

## newentrydialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| NewEntryDialog | QDialog | New Entry |  |  |
| btnTypeText | QPushButton |  | New Text Entry |  |
| btnTypeLinked | QPushButton |  | New Linked Entry |  |
| btnTypeParty | QPushButton |  | New Party |  |
| btnTypeCharacter | QPushButton |  | New Character (PC/NPC) |  |
| btnTypeMedia | QPushButton |  | New Media |  |
| btnTypeMap | QPushButton |  | New Map |  |
| btnTypeCombat | QPushButton |  | New Combat |  |
| label | QLabel | Name: |  |  |
| label_2 | QLabel | Text Entry: |  |  |
| label_3 | QLabel | Linked File: |  |  |
| btnBrowseLinkedFile | QPushButton | Browse... |  |  |
| label_8 | QLabel | Party: |  |  |
| btnCharacterEditIcon | QPushButton |  | Edit the character icon... |  |
| btnCharacterHeroForge | QPushButton |  | Load Hero Forge icon |  |
| btnCharacterNew | QRadioButton | Blank Character |  |  |
| btnCharacterMonster | QRadioButton | Monster-based |  |  |
| btnCharacterDnDBeyond | QRadioButton | DnD Beyond |  |  |
| label_7 | QLabel | Enter the shared URL of the character from D&D Beyond here: |  |  |
| label_4 | QLabel | Media File: |  |  |
| btnPlayAudio | QPushButton |  | Turn on/off audio for this media |  |
| btnLooping | QPushButton |  | Turn on/off looping playback for this media |  |
| btnMediaBrowse | QPushButton | Browse... |  |  |
| label_5 | QLabel | Map File: |  |  |
| btnMapBrowse | QPushButton | Browse... |  |  |
| chkMapFow | QCheckBox | Add Fow Layer |  |  |
| label_6 | QLabel | Combat Source: |  |  |
| btnCombatBrowse | QPushButton | Browse... |  |  |
| btnCombatSelectMap | QPushButton | Select Source... |  |  |
| chkCombatFow | QCheckBox | Add Fow Layer |  |  |
| chkCombatGrid | QCheckBox | Add Grid Layer |  |  |
| lblCombatGrid | QLabel | Grid Size |  |  |

## objectimportdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| ObjectImportDialog | QDialog | DMHelper Import |  |  |
| label_3 | QLabel | Import Location |  |  |
| btnAssetDirectory | QPushButton | ... |  |  |
| label | QLabel | Import Campaign File |  |  |
| btnImportFile | QPushButton | ... |  |  |
| label_2 | QLabel | Asset Directory |  |  |
| chkOverwriteAssets | QCheckBox | Overwrite Assets |  |  |
| btnImport | QPushButton | Import |  |  |
| btnCancel | QPushButton | Cancel |  |  |

## optionsdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| OptionsDialog | QDialog | DMHelper Options |  |  |
| tabGeneral | QWidget | tab: General |  |  |
| groupBox_2 | QGroupBox | Options |  |  |
| label_2 | QLabel | DMHelper Font: |  |  |
| chkAutosave | QCheckBox | Autosave open campaign |  |  |
| label_16 | QLabel | Recent Save Files: |  |  |
| groupBox_3 | QGroupBox | Player's Window Presentation |  |  |
| label_10 | QLabel | Published Initiative Style: |  |  |
| label_12 | QLabel | Initiative Scale: |  |  |
| label_18 | QLabel | Combatant Token Style: |  |  |
| label | QLabel | Pointer Image: |  |  |
| btnPointer | QPushButton | Browse... |  |  |
| label_6 | QLabel | Selection Icon: |  |  |
| btnSelectedIcon | QPushButton | Browse... |  |  |
| label_7 | QLabel | Active Icon: |  |  |
| btnActiveIcon | QPushButton | Browse... |  |  |
| label_8 | QLabel | Combatant Frame: |  |  |
| btnCombatantFrame | QPushButton | Browse... |  |  |
| chkShowCountdown | QCheckBox | Show Countdown Timer |  |  |
| label_3 | QLabel | Duration |  |  |
| label_9 | QLabel | Countdown Frame: |  |  |
| btnCountdownFrame | QPushButton | Browse... |  |  |
| label_11 | QLabel | Hero Forge Access Key |  |  |
| groupBox | QGroupBox | Automatic Updates / Data Collection |  |  |
| chkEnableUpdates | QCheckBox | DMHelper should check for updates (occasionally at startup) and let me know when a new version is available |  |  |
| label_4 | QLabel | I consent that the DMHelper may gather basic usage data in an anonymous manner. |  |  |
| label_5 | QLabel | (We will not use this to track your behavior, only for general statistics and to try to make the DMHelper better where we can) |  |  |
| tabFileLocations | QWidget | tab: File Locations |  |  |
| btnShops | QPushButton | Browse... |  |  |
| lblEquipment | QLabel | Equipment File |  |  |
| lblBestiary | QLabel | Default Bestiary File |  |  |
| btnSpellbook | QPushButton | Browse... |  |  |
| btnQuickReference | QPushButton | Browse... |  |  |
| lblShops | QLabel | Shops File |  |  |
| btnTables | QPushButton | Browse... |  |  |
| lblTables | QLabel | Tables Directory |  |  |
| lblSpellbook | QLabel | Spellbook File |  |  |
| btnBestiary | QPushButton | Browse... |  |  |
| btnEquipment | QPushButton | Browse... |  |  |
| lblCalendar | QLabel | Calendar File |  |  |
| lblQuickReference | QLabel | Quick Reference File |  |  |
| btnCalendar | QPushButton | Browse... |  |  |
| lblRuleset | QLabel | Custom Ruleset File |  |  |
| btnRuleset | QPushButton | Browse... |  |  |
| btnResetFileLocations | QPushButton | Reset File Locations |  |  |
| tabNetworkClient | QWidget | tab: Network Client |  |  |
| chkEnableNetworkClient | QCheckBox | Enable Network Client |  |  |
| lblURL | QLabel | URL |  |  |
| lblUsername | QLabel | User Name |  |  |
| lblPassword | QLabel | Password |  |  |
| lblSessionID | QLabel | Session ID |  |  |
| lblInviteID | QLabel | Invite ID |  |  |
| chkSavePassword | QCheckBox | Save Password |  |  |
| btnGenerateInvite | QPushButton | Generate Invite... |  |  |
| tabCampaign | QWidget | tab: Campaign |  |  |
| label_15 | QLabel | Campaign Name |  |  |
| groupBox_5 | QGroupBox | Rules |  |  |
| label_14 | QLabel | Initiative |  |  |
| label_17 | QLabel | Movement Style |  |  |
| lblCharacterData | QLabel | Character Data Template: |  |  |
| lblCharacterUI | QLabel | Character UI Template: |  |  |
| btnCharacterData | QPushButton | Browse... |  |  |
| btnCharacterUI | QPushButton | Browse... |  |  |
| lblBestiaryFile | QLabel | Bestiary File: |  |  |
| lblMonsterData | QLabel | Monster Data Template: |  |  |
| lblMonsterUI | QLabel | Monster UI Template: |  |  |
| btnBestiaryFile | QPushButton | Browse... |  |  |
| btnMonsterData | QPushButton | Browse... |  |  |
| btnMonsterUI | QPushButton | Browse... |  |  |
| lblConditions | QLabel | Conditions File: |  |  |
| btnConditions | QPushButton | Browse... |  |  |
| chkCombatantDone | QCheckBox | Show a checkbox for whether a combatant has been active this round |  |  |
| chkHitPointsCoundDown | QCheckBox | Hit Points count downwards as damage is done |  |  |
| label_19 | QLabel | Health Bars |  |  |
| cmbHealthBar | QComboBox |  | Choose where token health bars are visible. |  |
| groupBox_4 | QGroupBox | Bestiary Token Search |  |  |
| label_13 | QLabel | Default Search String: |  |  |
| lblBestiary_2 | QLabel | Frame Image: |  |  |
| btnBrowseTokenFrame | QPushButton | Browse... |  |  |
| lblBestiary_3 | QLabel | Mask Image: |  |  |
| btnBrowseTokenMask | QPushButton | Browse... |  |  |
| btnPopulateTokens | QPushButton | Populate Bestiary Tokens... |  |  |

## overlayframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| chkVisible | QCheckBox |  | Combined DM/Player Visibility |  |
| btnPlay | QPushButton |  | Turn on/off audio for this layer |  |
| btnIncrease | QPushButton |  | Increase the scale |  |
| btnDecrease | QPushButton |  | Decrease the scale |  |
| spinOpacity | QSpinBox |  | Set the opacity of the layer |  |
| sliderScale | QSlider |  | Set the scale of the layer |  |
| lblScale | QLabel | Scale | The layer's scale |  |
| sliderOpacity | QSlider |  | Set the opacity of the layer |  |
| lblOpacity | QLabel | Opacity | The layer's opacity |  |
| btnSettings | QPushButton |  | Edit detailed layer settings |  |

## overlayseditdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| OverlaysEditDialog | QDialog | Overlays |  |  |
| btnNew | QPushButton |  | Add Layer... |  |
| btnDelete | QPushButton |  | Remove Layer... |  |
| btnUp | QPushButton |  | Move Layer upwards/backwards |  |
| btnDown | QPushButton |  | Move Layer downwards/forewards |  |
| btnClose | QPushButton |  | Close |  |

## partycharactergridframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| label_11 | QLabel | Initiative |  |  |
| label_10 | QLabel | Armor Class |  |  |
| label_53 | QLabel | Hit Points |  |  |
| label_15 | QLabel | Passive Perception |  |  |
| label_52 | QLabel | Speed (ft) |  |  |
| label_55 | QLabel | Str |  |  |
| label_12 | QLabel | Dex |  |  |
| label_13 | QLabel | Con |  |  |
| label_57 | QLabel | Int |  |  |
| label_14 | QLabel | Wis |  |  |
| label_19 | QLabel | Cha |  |  |

## partyframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| PartyFrame | QFrame | Frame |  |  |
| label | QLabel | Update All |  |  |
| label_3 | QLabel | Challenge Thresholds |  |  |
| label_7 | QLabel | Easy |  |  |
| lblEasy | QLabel | --- |  |  |
| label_9 | QLabel | Medium |  |  |
| lblMedium | QLabel | --- |  |  |
| label_4 | QLabel | Hard |  |  |
| lblHard | QLabel | --- |  |  |
| label_5 | QLabel | Deadly |  |  |
| lblDeadly | QLabel | --- |  |  |

## partyframecharacter.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| label_3 | QLabel | Name: |  |  |
| label_2 | QLabel | Race: |  |  |
| label_4 | QLabel | Class: |  |  |
| label_53 | QLabel | HP: |  |  |
| label_10 | QLabel | AC: |  |  |
| label_11 | QLabel | Init: |  |  |
| label_52 | QLabel | Speed (ft): |  |  |
| label_15 | QLabel | Passive Perception: |  |  |
| label_55 | QLabel | Str: |  |  |
| label_12 | QLabel | Dex: |  |  |
| label_13 | QLabel | Con: |  |  |
| label_57 | QLabel | Int: |  |  |
| label_14 | QLabel | Wis: |  |  |
| label_19 | QLabel | Cha: |  |  |

## presentupdatedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| label | QLabel | A New Version of DMHelper is available! |  |  |
| label_2 | QLabel | New Version: |  |  |
| lblNewVersion | QLabel | 1.x.x |  |  |
| label_4 | QLabel | Current Version: |  |  |
| lblCurrentVersion | QLabel | 1.x.x |  |  |
| label_5 | QLabel | You can get the latest version of the DMHelper from: |  |  |
| lblWebsiteLink | QLabel | <a href="https://dm-helper.itch.io/dm-helper">https://dm-helper.itch.io/dm-helper</a> |  |  |
| label_3 | QLabel | Release Notes: |  |  |

## publishbuttonframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| PublishButtonFrame | QFrame | Frame |  |  |
| btnPublish | QPushButton | Publish |  |  |

## publishbuttonribbon.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| PublishButtonRibbon | QFrame | Frame |  |  |
| btnLayerTool | QToolButton |  | Select the active layer |  |
| lblLayers | QLabel | Layers |  |  |
| btnPlayersWindow | QPushButton |  | Open the Player's Window |  |
| btnCW | QPushButton |  | Rotate the published image clockwise |  |
| btnColor | ColorPushButton |  | Set the background color for the Player's Window |  |
| btnCCW | QPushButton |  | Rotate the published image counter-clockwise |  |
| lblPlayersWindow | QLabel | Player's Window |  |  |
| btnPublish | QPushButton |  | Publish the current view to the Player's Window (Ctrl+P) |  |
| lblPublish | QLabel | Publish |  |  |

## quickrefdatawidget.ui  (QWidget)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| QuickRefDataWidget | QWidget | Form |  |  |
| lblTitle | QLabel | TextLabel |  |  |
| lblSubtitle | QLabel | TextLabel |  |  |

## quickrefframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| QuickRefFrame | QFrame | Frame |  |  |
| lblQuickRefSectionLimitation | QLabel | TextLabel |  |  |

## randommarketdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| RandomMarketDialog | QDialog | Create Random Market |  |  |
| label | QLabel | Location: |  |  |
| label_2 | QLabel | Shop: |  |  |
| btnRandomize | QPushButton | Randomize |  |  |

## selectcombatantdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SelectCombatantDialog | QDialog | Select Combatant |  |  |
| chkCentered | QCheckBox | Center Position |  |  |

## selectitemdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SelectItemDialog | QDialog | Select Item... |  |  |

## selectstringdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SelectStringDialog | QDialog | Select... |  |  |
| btnSelectAll | QPushButton | Select All |  |  |
| btnSelectNone | QPushButton | Select None |  |  |

## selectzoom.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SelectZoom | QDialog | Select Map Zoom |  |  |

## soundboardframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SoundboardFrame | QFrame | Soundboard |  |  |
| lblAddGroup | QLabel | New Group |  |  |
| lblAddSound | QLabel | Sound File |  |  |
| lblAddYoutube | QLabel | Youtube |  |  |
| lblAddSyrinscape | QLabel | Syrinscape |  |  |

## soundboardgroupframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SoundBoardGroupFrame | QFrame | Sound Effects |  |  |
| edtName | QLineEdit | Sound Effects |  |  |

## soundboardtrackframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SoundboardTrackFrame | QFrame | Track |  |  |
| lblProgress | QLabel | 00:00 / 00:00 |  |  |
| lblName | QLabel | Track |  |  |

## spellbooktemplatedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| SpellbookTemplateDialog | QDialog | DMHelper - Spellbook |  |  |
| btnLeft | QPushButton |  | Previous Spell | Left |
| btnRight | QPushButton |  | Next Spell | Right |
| btnNewSpell | QPushButton | New Spell | New Spell |  |
| btnDeleteSpell | QPushButton | Delete Spell | Delete Spell |  |
| label_40 | QLabel | Effect |  |  |
| lblTwoMinute | QLabel | * Token from <a href="http://www.2minutetabletop.com/">2-Minute Tabletop</a> |  |  |
| lblSize | QLabel | Size: |  |  |
| lblSizeX | QLabel | x |  |  |
| grpShape | QGroupBox | Effect Shape |  |  |
| label | QLabel | Opacity |  |  |
| btnEffectTokenBrowse | QPushButton | ... |  |  |

## texteditformatterframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| TextEditFormatterFrame | QFrame | Frame |  |  |
| label_6 | QLabel | Font: |  |  |
| label_8 | QLabel | Size: |  |  |
| chkBold | QCheckBox | Bold |  |  |
| chkItalics | QCheckBox | Italics |  |  |
| chkUnderline | QCheckBox | Underline |  |  |

## textpublishdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| TextPublishDialog | QDialog | DMHelper - Text Publish |  |  |
| lblPreview | QLabel | Preview |  |  |
| btnClear | QPushButton | Clear Text |  |  |
| btnPublish | QPushButton | Publish |  |  |

## texttranslatedialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| TextTranslateDialog | QDialog | DMHelper - Text Translator |  |  |
| label_3 | QLabel | Original Text |  |  |
| label_4 | QLabel | Translation |  |  |
| label | QLabel | Target DC |  |  |
| edtTarget | QLineEdit | 15 |  |  |
| label_2 | QLabel | Die Roll |  |  |
| edtRoll | QLineEdit | 0 |  |  |
| btnRolld20 | QPushButton | Roll d20 |  |  |
| grpOriginal | QGroupBox | Original Text Font |  |  |
| grpTranslated | QGroupBox | Translated Text Font |  |  |
| btnTranslate | QPushButton | Translate |  |  |

## timeanddateframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| TimeAndDateFrame | QFrame | Frame |  |  |
| edtDay | QLineEdit | 1 |  |  |
| edtYear | QLineEdit | 1 |  |  |
| btnNextDay | QPushButton | Next Day |  |  |

## tokeneditdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| TokenEditDialog | QDialog | Token Editor |  |  |
| btnBrowse | QPushButton | ... |  |  |
| groupBox | QGroupBox | Token Creation |  |  |
| chkFill | QCheckBox | Fill Background |  |  |
| chkTransparent | QCheckBox | Transparent Color |  |  |
| chkMask | QCheckBox | Apply Mask |  |  |
| btnBrowseMaskImage | QPushButton | ... |  |  |
| chkFrame | QCheckBox | Apply Frame |  |  |
| btnBrowseFrameImage | QPushButton | ... |  |  |

## welcomeframe.ui  (QFrame)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| WelcomeFrame | QFrame | Frame |  |  |
| label | QLabel | Welcome to DMHelper |  |  |
| label_3 | QLabel | A Dungeon Master's Helping Hand |  |  |
| label_8 | QLabel | Quick Links |  |  |
| lblWhatsNew | QLabel | What's New |  |  |
| lblUsersGuide | QLabel | User's Guide |  |  |
| lblGettingStartedGuide | QLabel | Getting Started Guide |  |  |
| lblOpenSampleCampaign | QLabel | Open the Sample Campaign |  |  |
| label_7 | QLabel | Recent Campaigns: |  |  |
| lblMRU1 | QLabel | Recent Campaign A |  |  |
| lblMRU2 | QLabel | Recent Campaign B |  |  |
| lblMRU3 | QLabel | Recent Campaign C |  |  |
| lblMRU4 | QLabel | Recent Campaign D |  |  |
| label_4 | QLabel | Contact us: |  |  |
| lblDiscord | QLabel | https://discord.gg/Uzum3mCeDG |  |  |

## whatsnewdialog.ui  (QDialog)

| Widget | Class | Label / title | Tooltip | Shortcut |
|---|---|---|---|---|
| WhatsNewDialog | QDialog | What's New |  |  |
