#include "battleframe.h"
#include "ui_battleframe.h"
#include "entryswitchprofiler.h"
#include "combatanttemplateframe.h"
#include "initiativeeventwidget.h"
#include "battledialogmodelinitiativeevent.h"
#include "monsterclassv2.h"
#include "dmconstants.h"
#include "spellbook.h"
#include "spellv2.h"
#include "encounterbattle.h"
#include "battledialoglogger.h"
#include "battledialoglogview.h"
#include "map.h"
#include "campaign.h"
#include "bestiary.h"
#include "characterv2.h"
#include "combatantdialog.h"
#include "unselectedpixmap.h"
#include "battledialogmodel.h"
#include "battledialogmodelcharacter.h"
#include "battledialogmodelmonsterbase.h"
#include "battledialogmodelmonsterclass.h"
#include "battledialogmodeleffectobject.h"
#include "battledialogmodeleffectfactory.h"
#include "battledialogeffectsettingsbase.h"
#include "battledialoggraphicsscene.h"
#include "combatantgroupwidget.h"
#include "battledialogmodelcombatantgroup.h"
#include "itemselectdialog.h"
#include "camerarect.h"
#include "battleframemapdrawer.h"
#include "battleframestate.h"
#include "combatantrolloverframe.h"
#include "publishglbattleimagerenderer.h"
#include "publishglbattlevideorenderer.h"
#include "layerseditdialog.h"
#include "layertokens.h"
#include "layergrid.h"
#include "layerfow.h"
#include "layerimage.h"
#include "layervideo.h"
#include "layerdraw.h"
#include "layerdrawstate.h"
#include "layerdrawobject.h"
#include "layerreference.h"
#include "selectitemdialog.h"
#include "selectcombatantdialog.h"
#include "dicerolldialogcombatants.h"
#include "conditionseditdialog.h"
#include "ruleinitiative.h"
#include "ruleinitiativenone.h"
#include "rulehealth.h"
#include "gridsizer.h"
#include "layerdrawengine.h"
#include "conditions.h"
#include "movementmodehelper.h"
#include "party.h"
#include "undomarker.h"
#include "mapmarkergraphicsitem.h"
#include "pinggraphicsitem.h"
#include "mapmarkerdialog.h"
#include "controlhub.h"
#include "ribbonmain.h"
#include "ribbontabbattle.h"
#include "ribbontabbattlemap.h"
#include "ribbontabbattleview.h"
#include "ribbontabworldmap.h"
#include "ribbontablegacy.h"
#include "undosupport.h"
#include "undobattle.h"
#include "undolayer.h"
#include "undocampaignobject.h"
#include <QCoreApplication>
#include <QUndoStack>
#include <QDebug>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QDrag>
#include <QMimeData>
#include <QGraphicsPixmapItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsRectItem>
#include "layertokensdarkeneffect.h"
#include <QMessageBox>
#include <QtGlobal>
#include <QPen>
#include <QBrush>
#include <QTimer>
#include <QTime>
#include <QScrollBar>
#include <QInputDialog>
#include <QFileDialog>
#include <QtMath>
#include <QUuid>
#include <QPixmap>
#include <QScreen>
#include <QImageReader>
#include <QMimeDatabase>
#include <QMimeType>
#include <QSet>
#include <qforeach.h>
#include "dmhmessagebox.h"

//#define BATTLE_DIALOG_PROFILE_RENDER
//#define BATTLE_DIALOG_PROFILE_RENDER_TEXT
//#define BATTLE_DIALOG_PROFILE_PRESCALED_BACKGROUND
//#define BATTLE_DIALOG_LOG_MOVEMENT

//#define BATTLE_DIALOG_LOG_VIDEO

const qreal ACTIVE_PIXMAP_SIZE = 800.0;
const qreal COUNTDOWN_TIMER = 0.05;
static constexpr qreal GRID_SIZER_MAX_MAP_RATIO = 1.0; // The whole 5x5 sizer may span the map's shorter side
static constexpr qreal GRID_SIZER_CELL_COUNT = 5.0;

// Fallback combatant-row UI used when the active ruleset does not specify one
// via Ruleset::getCombatantUIFile() (i.e. the ruleset.xml has no
// "combatantui" attribute). The 5e layout is the historical default and
// matches the bundled ruleset.xml. This fallback intentionally lives here
// rather than in RuleFactory: RuleFactory's DEFAULT_*_UI constants are for
// constructing a complete RulesetTemplate when an unknown ruleset is
// requested, whereas this string is the last-resort default specifically
// for the in-battle combatant row that BattleFrame is responsible for
// rendering.
static const char* const DEFAULT_COMBATANT_UI_FILE = "./ui/combatant5e.ui";
static const char* const LAIR_ACTIONS_EVENT_NAME = "Lair Actions";
static const char* const PARTY_LAYER_NAME = "Party";
// The World Map ribbon's "Default Icon", used when Show Party is turned on before an icon is chosen
static const char* const DEFAULT_PARTY_ICON = ":/img/data/icon_contentparty.png";
static constexpr int MARKER_DEFAULT_ICON_SCALE = 100; // a new marker is one grid square, the size of a medium token
// In a narrow pane (staging) the initiative list takes at most this share of the battle's width, but never less than
// its header needs (wider rows scroll sideways); the map gets the rest. A wide pane is not affected: the list is narrower than this anyway.
static constexpr qreal INITIATIVE_MAX_WIDTH_FRACTION = 0.4;
// Monsters added together are named "<name>#1", "<name>#2"...
static const char* const MONSTER_NUMBER_SEPARATOR = "#";

// The highest number already used for monsters called baseName in the model: "<baseName>#<n>" counts as n, and a
// monster called just baseName counts as 1. 0 when there are none, so a new batch starts at 1.
static int highestMonsterNumber(const BattleDialogModel* model, const QString& baseName)
{
    if(!model)
        return 0;

    const QString numberedPrefix = baseName + QString(MONSTER_NUMBER_SEPARATOR);
    int highest = 0;
    const QList<BattleDialogModelCombatant*> combatants = model->getCombatantList();
    for(const BattleDialogModelCombatant* combatant : combatants)
    {
        if(!combatant)
            continue;

        const QString name = combatant->getName();
        if(name == baseName)
        {
            highest = qMax(highest, 1);
        }
        else if(name.startsWith(numberedPrefix))
        {
            bool isNumber = false;
            const int number = name.mid(numberedPrefix.length()).toInt(&isNumber);
            if((isNumber) && (number > 0))
                highest = qMax(highest, number);
        }
    }

    return highest;
}

static void applyCombatantVisualState(QGraphicsItem* item, BattleDialogModelCombatant* combatant)
{
    if((!item) || (!combatant))
        return;

    // Unknown tokens get a darken overlay; hidden tokens get reduced opacity.
    // The two effects are cumulative.
    if(!combatant->getKnown())
    {
        if(!dynamic_cast<LayerTokensDarkenEffect*>(item->graphicsEffect()))
            item->setGraphicsEffect(new LayerTokensDarkenEffect());
    }
    else
    {
        item->setGraphicsEffect(nullptr);
    }

    item->setOpacity(combatant->getShown() ? 1.0 : 0.5);
}

#ifdef BATTLE_DIALOG_PROFILE_RENDER
    QTime tProfile;
    int tBasicPrep = 0;
    int tVideoPrep = 0;
    int tVideoRender = 0;
    int tPrescaledPrep = 0;
    int tPrescaledRender = 0;
    int tContent = 0;
    int tAdditionalContent = 0;
#endif

BattleFrame::BattleFrame(QWidget *parent) :
    CampaignObjectFrame(parent),
    ui(new Ui::BattleFrame),
    _battle(nullptr),
    _model(nullptr),
    _combatantLayout(nullptr),
    _logger(nullptr),
    _drawEngine(nullptr),
    _combatantWidgets(),
    _stateMachine(),
    _selectedCombatant(nullptr),
    _contextMenuCombatant(nullptr),
    _mouseDown(false),
    _mouseDownPos(),
    _hoverFrame(nullptr),
    _hoverFrameOwner(nullptr),
    _dragInProgress(false),
    _dragLastTarget(nullptr),
    _publishMouseDown(false),
    _publishMouseDownPos(),
    _publishEffectItem(nullptr),
    _publishPartyItem(nullptr),
    _scene(nullptr),
    _activePixmap(nullptr),
    _selectedScale(1.0),
    _movementPixmap(nullptr),
    _cameraRect(nullptr),
    _publishRectValue(),
    _includeHeight(false),
    _pitchHeight(0.0),
    _countdownTimer(nullptr),
    _countdown(0.0),
    _isPublishing(false),
    _isVideo(false),
    _fowImage(),
    _bwFoWImage(),
    _combatantFrame(),
    _countdownFrame(),
    _targetSize(),
    _targetLabelSize(),
    _gridSizer(nullptr),
    _isRatioLocked(false),
    _isGridLocked(false),
    _clearDoneVisible(true),
    _gridLockScale(0.0),
    _mapDrawer(nullptr),
    _polygonPreview(nullptr),
    _polygonPendingLine(nullptr),
    _selectRectPreview(nullptr),
    _renderer(nullptr),
    _initiativeType(DMHelper::InitiativeType_ImageName),
    _initiativeScale(1.0),
    _initiativeViewOverride(false),
    _initiativeViewCollapsed(false),
    _combatantTokenType(DMHelper::CombatantTokenType_CharactersAndMonsters),
    _showCountdown(true),
    _countdownDuration(15),
    _countdownColor(0, 0, 0),
    _pointerFile(),
    _activeFile(),
    _rubberBandRect(),
    _scale(1.0),
    _fittingView(false),
    _fittedViewSize(),
    _activatedMarkerId(),
    _rotation(0),
    _copyList(),
    _moveRadius(0.0),
    _moveStart(),
    _modelControlConnections(),
    _gestureObjects(),
    _gestureMarkers(),
    _gestureDrawObjects(),
    _gestureActive(false),
    _pendingAddedObjects(),
    _pendingAddedModel(),
    _pendingAddedStack(),
    _undoIndexConnection(),
    _combatRest(),
    _combatRestModel(),
    _combatCheckPending(false),
    _combatActionText(),
    _combatActionDepth(0),
    _pendingEffectEdit()
{
    ui->setupUi(this);
    ui->splitter->setStretchFactor(0, 5);
    ui->splitter->setStretchFactor(1, 0);

    _scene = new BattleDialogGraphicsScene(this);
    ui->graphicsView->setScene(_scene);

    _combatantLayout = new QVBoxLayout;
    _combatantLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    _combatantLayout->setSpacing(1);
    ui->scrollAreaWidgetContents->setLayout(_combatantLayout);

    ui->scrollArea->setAcceptDrops(true);
    ui->scrollArea->installEventFilter(this);

    ui->graphicsView->setAcceptDrops(true);
    ui->graphicsView->installEventFilter(this);
    // The view's own resize: the frame's resize comes before its layout has resized the view, so only here does the
    // fit see the view's new size
    ui->graphicsView->viewport()->installEventFilter(this);

    _countdownTimer = new QTimer(this);
    _countdownTimer->setSingleShot(false);
    connect(_countdownTimer, SIGNAL(timeout()), this, SLOT(countdownTimerExpired()));

    _mapDrawer = new BattleFrameMapDrawer(this);
    connect(_mapDrawer, &BattleFrameMapDrawer::polygonChanged, this, &BattleFrame::handlePolygonChanged);
    connect(_mapDrawer, &BattleFrameMapDrawer::polygonCancelled, this, &BattleFrame::handlePolygonCancelled);
    connect(_mapDrawer, &BattleFrameMapDrawer::polygonPendingLineChanged, this, &BattleFrame::handlePolygonPendingLineChanged);
    connect(_mapDrawer, &BattleFrameMapDrawer::selectRectChanged, this, &BattleFrame::handleSelectRectChanged);
    connect(_mapDrawer, &BattleFrameMapDrawer::selectRectCancelled, this, &BattleFrame::handleSelectRectCancelled);
    connect(_mapDrawer, &BattleFrameMapDrawer::fowActionAdded, this, &BattleFrame::handleFowActionAdded);

    connect(ui->graphicsView, SIGNAL(rubberBandChanged(QRect, QPointF, QPointF)), this, SLOT(handleRubberBandChanged(QRect, QPointF, QPointF)));

    connect(ui->btnRoll, &QAbstractButton::clicked, this, &BattleFrame::roll);
    connect(ui->btnTop, &QAbstractButton::clicked, this, &BattleFrame::top);
    connect(ui->btnNext, &QAbstractButton::clicked, this, &BattleFrame::next);
    connect(ui->btnCollapseInitiative, &QAbstractButton::clicked, this, [this]() { setInitiativePanelCollapsed(true); });
    applyInitiativePanelState();

    connect(ui->graphicsView->horizontalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));
    connect(ui->graphicsView->verticalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));

    connect(_scene, SIGNAL(mapZoom(int)), this, SLOT(zoomDelta(int)));
    connect(_scene, &BattleDialogGraphicsScene::addEffectRadius, this, &BattleFrame::addEffectRadius);
    connect(_scene, &BattleDialogGraphicsScene::addEffectCone, this, &BattleFrame::addEffectCone);
    connect(_scene, &BattleDialogGraphicsScene::addEffectCube, this, &BattleFrame::addEffectCube);
    connect(_scene, &BattleDialogGraphicsScene::addEffectLine, this, &BattleFrame::addEffectLine);
    connect(_scene, &BattleDialogGraphicsScene::addEffectSmoke, this, &BattleFrame::addEffectSmoke);
    connect(_scene, &BattleDialogGraphicsScene::addEffectFire, this, &BattleFrame::addEffectFire);
    connect(_scene, &BattleDialogGraphicsScene::addEffectSparks, this, &BattleFrame::addEffectSparks);
    connect(_scene, &BattleDialogGraphicsScene::addEffectLight, this, &BattleFrame::addEffectLight);
    connect(_scene, &BattleDialogGraphicsScene::duplicateSelection, this, &BattleFrame::duplicateSelection);
    connect(_scene, &BattleDialogGraphicsScene::addPC, this, &BattleFrame::addCharacter);
    connect(_scene, &BattleDialogGraphicsScene::addMonsters, this, &BattleFrame::addMonsters);
    connect(_scene, &BattleDialogGraphicsScene::addNPC, this, &BattleFrame::addNPC);
    connect(_scene, &BattleDialogGraphicsScene::addEffectObject, this, &BattleFrame::addEffectObject);
    connect(_scene, &BattleDialogGraphicsScene::addEffectObjectVideo, this, &BattleFrame::addEffectObjectVideo);
    connect(_scene, &BattleDialogGraphicsScene::addEffectObjectFile, this, &BattleFrame::addEffectObjectFile);
    connect(_scene, &BattleDialogGraphicsScene::addMonsterImageFile, this, &BattleFrame::addMonsterImageFile);
    connect(_scene, &BattleDialogGraphicsScene::addLayerImageFile, this, &BattleFrame::addLayerImageFile);
    connect(_scene, &BattleDialogGraphicsScene::castSpell, this, &BattleFrame::castSpell);
    connect(this, &BattleFrame::gridConfigChanged, this, [this](const GridConfig& config) { emit partyScaleChanged(config.getGridScale()); });
    connect(_scene, &BattleDialogGraphicsScene::addMarker, this, &BattleFrame::addMarker);
    connect(_scene, &BattleDialogGraphicsScene::editMarker, this, &BattleFrame::editMapMarker);
    connect(_scene, &BattleDialogGraphicsScene::deleteMarker, this, &BattleFrame::deleteMapMarker);
    connect(_scene, &BattleDialogGraphicsScene::itemChangeLayer, this, &BattleFrame::handleItemChangeLayer);
    connect(_scene, SIGNAL(applyEffect(QGraphicsItem*)), this, SLOT(handleApplyEffect(QGraphicsItem*)));
    connect(_scene, SIGNAL(distanceChanged(const QString&)), this, SIGNAL(distanceChanged(const QString&)));
    connect(_scene, SIGNAL(combatantHover(BattleDialogModelCombatant*, bool)), this, SLOT(handleCombatantHover(BattleDialogModelCombatant*, bool)));
    connect(_scene, SIGNAL(combatantActivate(BattleDialogModelCombatant*)), this, SLOT(handleCombatantActivate(BattleDialogModelCombatant*)));
    connect(_scene, SIGNAL(combatantRemove(BattleDialogModelCombatant*)), this, SLOT(handleCombatantRemove(BattleDialogModelCombatant*)));
    connect(_scene, SIGNAL(combatantDamage(BattleDialogModelCombatant*)), this, SLOT(handleCombatantDamage(BattleDialogModelCombatant*)));
    connect(_scene, SIGNAL(combatantHeal(BattleDialogModelCombatant*)), this, SLOT(handleCombatantHeal(BattleDialogModelCombatant*)));
    connect(_scene, SIGNAL(combatantEditConditions(BattleDialogModelCombatant*)), this, SLOT(handleCombatantEditConditions(BattleDialogModelCombatant*)));
    connect(_scene, &BattleDialogGraphicsScene::combatantHideSelected, this, &BattleFrame::handleCombatantHideSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantUnhideSelected, this, &BattleFrame::handleCombatantUnhideSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantKnowSelected, this, &BattleFrame::handleCombatantKnowSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantUnknowSelected, this, &BattleFrame::handleCombatantUnknowSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantGroupSelected, this, &BattleFrame::handleCombatantGroupSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantUngroupSelected, this, &BattleFrame::handleCombatantUngroupSelected);
    connect(_scene, &BattleDialogGraphicsScene::combatantRemoveFromGroup, this, &BattleFrame::handleCombatantRemoveFromGroup);
    connect(_scene, &BattleDialogGraphicsScene::monsterChangeToken, this, &BattleFrame::handleChangeMonsterToken);
    connect(_scene, &BattleDialogGraphicsScene::monsterChangeTokenCustom, this, &BattleFrame::handleChangeMonsterTokenCustom);
    connect(_scene, &BattleDialogGraphicsScene::characterChangeToken, this, &BattleFrame::handleChangeCharacterToken);
    connect(_scene, &BattleDialogGraphicsScene::characterChangeTokenCustom, this, &BattleFrame::handleChangeCharacterTokenCustom);
    connect(_scene, SIGNAL(itemLink(BattleDialogModelObject*)), this, SLOT(handleItemLink(BattleDialogModelObject*)));
    connect(_scene, SIGNAL(itemUnlink(BattleDialogModelObject*)), this, SLOT(handleItemUnlink(BattleDialogModelObject*)));
    connect(_scene, SIGNAL(itemChanged(QGraphicsItem*)), this, SLOT(handleItemChanged(QGraphicsItem*)));
    connect(_scene, &BattleDialogGraphicsScene::mapMousePress, this, &BattleFrame::handleMapMousePress);
    connect(_scene, &BattleDialogGraphicsScene::mapMouseMove, this, &BattleFrame::handleMapMouseMove);
    connect(_scene, &BattleDialogGraphicsScene::mapMouseRelease, this, &BattleFrame::handleMapMouseRelease);
    connect(_scene, &BattleDialogGraphicsScene::mouseGestureStarted, this, &BattleFrame::handleGestureStarted);
    connect(_scene, &BattleDialogGraphicsScene::mouseGestureFinished, this, &BattleFrame::handleGestureFinished);
    connect(_scene, &BattleDialogGraphicsScene::effectsRemoveRequested, this, &BattleFrame::handleEffectsRemoveRequested);
    connect(_scene, &BattleDialogGraphicsScene::effectsAboutToBeEdited, this, &BattleFrame::handleEffectsAboutToBeEdited);
    connect(_scene, &BattleDialogGraphicsScene::effectsEdited, this, &BattleFrame::handleEffectsEdited);
    // NOTE: do NOT connect QGraphicsScene::changed here. Any connection to that signal puts the entire
    // scene into Qt compat-update mode: processDirtyItemsRecursive expands every item's dirty sub-rect
    // to its full bounding rect, defeating partial-repaint optimisation. Renderer updates are instead
    // driven by Layer::changed() connections in PublishGLBattleRenderer.

    setEditMode();

    // CombatantFrame side panel removed — conditions now editable inline via
    // CombatantTemplateFrame's right-click context menu.

    // State Machine
    connect(&_stateMachine, SIGNAL(enterState(BattleFrameState*)), this, SLOT(stateUpdated()));
    connect(&_stateMachine, &BattleFrameStateMachine::stateChanged, _scene, &BattleDialogGraphicsScene::setInputMode);
    prepareStateMachine();

    setBattle(nullptr);
    setMapCursor();

    qDebug() << "[Battle Frame] created";
}

BattleFrame::~BattleFrame()
{
    qDebug() << "[Battle Frame] being destroyed: " << _combatantLayout->count() << " layouts and " << _combatantWidgets.count() << " widgets";

    QLayoutItem *child;
    while ((child = _combatantLayout->takeAt(0)) != nullptr)
    {
        if(child->widget())
            child->widget()->deleteLater();
        delete child;
    }
    
    QMapIterator<BattleDialogModelCombatant*, QPointer<CombatantWidget>> i(_combatantWidgets);
    while(i.hasNext())
    {
        i.next();
        if(i.value())
            i.value()->deleteLater();
    }
    _combatantWidgets.clear();

    delete ui;

    qDebug() << "[Battle Frame] destroyed.";
}

void BattleFrame::activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer)
{
    EncounterBattle* battle = dynamic_cast<EncounterBattle*>(object);
    if(!battle)
        return;

    if(_battle != nullptr)
    {
        qDebug() << "[BattleFrame] ERROR: New battle object activated without deactivating the existing battle object first!";
        deactivateObject();
    }

    setBattle(battle);
    {
        EntrySwitchProfiler::Scope profileScope("battle: apply settings");
        applyInitiativePanelState();
        applyInitiativeType();
        applyDistanceSettings();
    }
    applyWorldMapSettings();
    rendererActivated(dynamic_cast<PublishGLBattleRenderer*>(currentRenderer));

    _isPublishing = (currentRenderer) && (_battle) && (currentRenderer->getObject() == _battle);
    if(_cameraRect)
        _cameraRect->setPublishing(_isPublishing);

    emit checkableChanged(true);
}

void BattleFrame::deactivateObject()
{
    if(!_battle)
    {
        qDebug() << "[BattleFrame] WARNING: Invalid (nullptr) battle object deactivated!";
        return;
    }

    rendererDeactivated();
    cancelSelect();
    _publishPartyItem = nullptr;

    setBattle(nullptr);
    applyInitiativePanelState(); // no battle: the main window hides the initiative edge tab
}

void BattleFrame::bindControls(ControlHub* hub)
{
    CampaignObjectFrame::bindControls(hub);
    if(!hub)
        return;

    // Battle tab: combat, tokens and effects
    RibbonTabBattle* battleControls = hub->getBattleControls();
    if(battleControls)
    {
        addControlConnection(connect(this, &BattleFrame::initiativeActiveChanged, battleControls, &RibbonTabBattle::setLairActionsVisible));
        addControlConnection(connect(this, &BattleFrame::lairActionsEnabledChanged, battleControls, &RibbonTabBattle::setLairActionsChecked));
        addControlConnection(connect(battleControls, SIGNAL(addCharacterClicked()), this, SLOT(addCharacter())));
        addControlConnection(connect(battleControls, SIGNAL(addMonsterClicked()), this, SLOT(addMonsters())));
        addControlConnection(connect(battleControls, SIGNAL(addNPCClicked()), this, SLOT(addNPC())));
        addControlConnection(connect(battleControls, SIGNAL(addObjectClicked()), this, SLOT(addEffectObject())));
        addControlConnection(connect(battleControls, SIGNAL(castSpellClicked()), this, SLOT(castSpell())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectRadiusClicked()), this, SLOT(addEffectRadius())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectConeClicked()), this, SLOT(addEffectCone())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectCubeClicked()), this, SLOT(addEffectCube())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectLineClicked()), this, SLOT(addEffectLine())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectSmokeClicked()), this, SLOT(addEffectSmoke())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectFireClicked()), this, SLOT(addEffectFire())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectSparksClicked()), this, SLOT(addEffectSparks())));
        addControlConnection(connect(battleControls, SIGNAL(addEffectLightClicked()), this, SLOT(addEffectLight())));
        addControlConnection(connect(battleControls, SIGNAL(duplicateClicked()), this, SLOT(duplicateSelection())));
        addControlConnection(connect(battleControls, &RibbonTabBattle::lairActionsClicked, this, &BattleFrame::setLairActionsEventEnabled));
        addControlConnection(connect(battleControls, &RibbonTabBattle::initiativeTypeSelected, this, &BattleFrame::setBattleInitiativeType));
        addControlConnection(connect(this, &BattleFrame::initiativeTypeChanged, battleControls, &RibbonTabBattle::setInitiativeType));
        addControlConnection(connect(battleControls, SIGNAL(addEventClicked()), this, SLOT(addInitiativeEvent())));
        addControlConnection(connect(battleControls, &RibbonTabBattle::sortClicked, this, &BattleFrame::sort));
        addControlConnection(connect(battleControls, &RibbonTabBattle::clearDoneClicked, this, &BattleFrame::clearDoneFlags));
    }

    // Legacy tab: battle statistics
    RibbonTabLegacy* legacyControls = hub->getLegacyControls();
    if(legacyControls)
    {
        addControlConnection(connect(legacyControls, SIGNAL(statisticsClicked()), this, SLOT(showStatistics())));
        legacyControls->setStatisticsEnabled(true);
    }

    // The battle tab's filter buttons drive the current battle model only
    addControlConnection(connect(this, &BattleFrame::modelChanged, this, &BattleFrame::bindModelControls));

    // Map tab: grid and fog of war
    RibbonTabBattleMap* battleMapControls = hub->getBattleMapControls();
    if(battleMapControls)
    {
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridTypeChanged, this, &BattleFrame::setGridType));
        addControlConnection(connect(battleMapControls, SIGNAL(gridScaleChanged(int)), this, SLOT(setGridScale(int))));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridResizeClicked, this, &BattleFrame::resizeGrid));
        addControlConnection(connect(this, &BattleFrame::gridConfigChanged, battleMapControls, &RibbonTabBattleMap::setGridConfig));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridScaleSetClicked, this, &BattleFrame::selectGridCount));
        addControlConnection(connect(battleMapControls, SIGNAL(gridAngleChanged(int)), this, SLOT(setGridAngle(int))));
        addControlConnection(connect(battleMapControls, SIGNAL(gridXOffsetChanged(int)), this, SLOT(setXOffset(int))));
        addControlConnection(connect(battleMapControls, SIGNAL(gridYOffsetChanged(int)), this, SLOT(setYOffset(int))));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridWidthChanged, this, &BattleFrame::setGridWidth));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridColorChanged, this, &BattleFrame::setGridColor));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::snapToGridClicked, this, &BattleFrame::setSnapToGrid));
        addControlConnection(connect(battleMapControls, &RibbonTabBattleMap::gridDistanceChanged, this, &BattleFrame::setGridDistance));

        addControlConnection(connect(battleMapControls, SIGNAL(editFoWClicked(bool)), this, SLOT(setFoWEdit(bool))));
        addControlConnection(connect(this, SIGNAL(foWEditToggled(bool)), battleMapControls, SLOT(setEditFoW(bool))));
        addControlConnection(connect(battleMapControls, SIGNAL(selectFoWClicked(bool)), this, SLOT(setFoWSelect(bool))));
        addControlConnection(connect(this, SIGNAL(foWSelectToggled(bool)), battleMapControls, SLOT(setSelectFoW(bool))));
        BattleFrameMapDrawer* mapDrawer = getMapDrawer();
        if(mapDrawer)
        {
            addControlConnection(connect(battleMapControls, SIGNAL(drawEraseClicked(bool)), mapDrawer, SLOT(setErase(bool))));
            addControlConnection(connect(battleMapControls, SIGNAL(smoothClicked(bool)), mapDrawer, SLOT(setSmooth(bool))));
            addControlConnection(connect(battleMapControls, SIGNAL(brushSizeChanged(int)), mapDrawer, SLOT(setSize(int))));
            addControlConnection(connect(battleMapControls, SIGNAL(fillFoWClicked()), mapDrawer, SLOT(fillFoW())));
            addControlConnection(connect(battleMapControls, SIGNAL(brushModeChanged(int)), mapDrawer, SLOT(setBrushMode(int))));
        }
    }

    // View tab: zoom, camera, pointer, drawing and distance
    RibbonTabBattleView* battleViewControls = hub->getBattleViewControls();
    if(battleViewControls)
    {
        addControlConnection(connect(battleViewControls, SIGNAL(zoomInClicked()), this, SLOT(zoomIn())));
        addControlConnection(connect(battleViewControls, SIGNAL(zoomOutClicked()), this, SLOT(zoomOut())));
        addControlConnection(connect(battleViewControls, SIGNAL(zoomFullClicked()), this, SLOT(zoomFit())));
        addControlConnection(connect(battleViewControls, SIGNAL(zoomSelectClicked(bool)), this, SLOT(zoomSelect(bool))));
        addControlConnection(connect(this, SIGNAL(zoomSelectToggled(bool)), battleViewControls, SLOT(setZoomSelect(bool))));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::cameraCoupleClicked, this, &BattleFrame::setCameraCouple));
        addControlConnection(connect(battleViewControls, SIGNAL(cameraZoomClicked()), this, SLOT(setCameraMap())));
        addControlConnection(connect(battleViewControls, SIGNAL(cameraSelectClicked(bool)), this, SLOT(setCameraSelect(bool))));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::cameraVisibleClicked, this, &BattleFrame::setCameraVisible));
        addControlConnection(connect(this, SIGNAL(cameraSelectToggled(bool)), battleViewControls, SLOT(setCameraSelect(bool))));
        addControlConnection(connect(battleViewControls, SIGNAL(cameraEditClicked(bool)), this, SLOT(setCameraEdit(bool))));
        addControlConnection(connect(this, SIGNAL(cameraEditToggled(bool)), battleViewControls, SLOT(setCameraEdit(bool))));
        addControlConnection(connect(battleViewControls, SIGNAL(pointerClicked(bool)), this, SLOT(setPointerOn(bool))));
        addControlConnection(connect(this, SIGNAL(pointerToggled(bool)), battleViewControls, SLOT(setPointerOn(bool))));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::drawClicked, this, &BattleFrame::setDrawOn));
        addControlConnection(connect(this, &BattleFrame::drawToggled, battleViewControls, &RibbonTabBattleView::setDrawOn));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::drawSettingsChanged, this, &BattleFrame::setDrawSettings));
        setDrawSettings(battleViewControls->getDrawSettings());
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::distanceClicked, this, &BattleFrame::setDistance));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::freeDistanceClicked, this, &BattleFrame::setFreeDistance));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::distanceLineColorChanged, this, &BattleFrame::setDistanceLineColor));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::distanceLineTypeChanged, this, &BattleFrame::setDistanceLineType));
        addControlConnection(connect(battleViewControls, &RibbonTabBattleView::distanceLineWidthChanged, this, &BattleFrame::setDistanceLineWidth));
        addControlConnection(connect(this, &BattleFrame::distanceToggled, battleViewControls, &RibbonTabBattleView::setDistanceOn));
        addControlConnection(connect(this, &BattleFrame::freeDistanceToggled, battleViewControls, &RibbonTabBattleView::setFreeDistanceOn));
        addControlConnection(connect(this, &BattleFrame::distanceLineColorChanged, battleViewControls, &RibbonTabBattleView::setDistanceLineColor));
        addControlConnection(connect(this, &BattleFrame::distanceLineTypeChanged, battleViewControls, &RibbonTabBattleView::setDistanceLineType));
        addControlConnection(connect(this, &BattleFrame::distanceLineWidthChanged, battleViewControls, &RibbonTabBattleView::setDistanceLineWidth));
    }

    // World Map tab: party icon and markers
    RibbonTabWorldMap* worldMapControls = hub->getWorldMapControls();
    if(worldMapControls)
    {
        addControlConnection(connect(worldMapControls, &RibbonTabWorldMap::partySelected, this, &BattleFrame::setParty));
        addControlConnection(connect(worldMapControls, &RibbonTabWorldMap::partyIconSelected, this, &BattleFrame::setPartyIcon));
        addControlConnection(connect(worldMapControls, &RibbonTabWorldMap::showPartyClicked, this, &BattleFrame::setShowParty));
        addControlConnection(connect(worldMapControls, &RibbonTabWorldMap::showMarkersClicked, this, &BattleFrame::setShowMarkers));
        addControlConnection(connect(worldMapControls, &RibbonTabWorldMap::addMarkerClicked, this, &BattleFrame::addNewMarker));
        addControlConnection(connect(this, &BattleFrame::partyChanged, worldMapControls, &RibbonTabWorldMap::setParty));
        addControlConnection(connect(this, &BattleFrame::partyIconChanged, worldMapControls, &RibbonTabWorldMap::setPartyIcon));
        addControlConnection(connect(this, &BattleFrame::showPartyChanged, worldMapControls, &RibbonTabWorldMap::setShowParty));
        addControlConnection(connect(this, &BattleFrame::showMarkersChanged, worldMapControls, &RibbonTabWorldMap::setShowMarkers));
    }


    // Switching ribbon tabs ends the current tool mode
    if(hub->getRibbon())
        addControlConnection(connect(hub->getRibbon(), &QTabWidget::currentChanged, this, &BattleFrame::ribbonTabChanged));
}

void BattleFrame::unbindControls()
{
    // A frame without the controls is always in the plain selection mode: end any tool (FoW, camera, distance,
    // pointer, ...) while the ribbon still listens, so the ribbon shows the tools as off
    if(_battle)
        cancelSelect();

    releaseModelControls();
    CampaignObjectFrame::unbindControls();
}

void BattleFrame::refreshControls()
{
    if(!_model)
        return;

    emit initiativeActiveChanged(isInitiativeRuleActive());
    emitLairActionsState();
    applyInitiativeType();
    applyDistanceSettings();
    applyWorldMapSettings();
    applyCombatControlState();
    bindModelControls(_model);
}

bool BattleFrame::isInitiativeRuleActive() const
{
    if(!_battle)
        return true;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return true;

    RuleInitiative* ruleInitiative = campaign->getRuleset().getRuleInitiative();
    return (!ruleInitiative) || (ruleInitiative->getInitiativeType() != RuleInitiativeNone::InitiativeType);
}

bool BattleFrame::isPublishing() const
{
    return (_isPublishing) && (_renderer != nullptr);
}

void BattleFrame::bindModelControls(BattleDialogModel* model)
{
    // The filter buttons must only drive the battle currently shown. Drop the connections to the previous model (if
    // any) before wiring the new one, so toggles never change, or dirty, battles visited earlier in the session.
    releaseModelControls();

    ControlHub* hub = getControlHub();
    if((!model) || (!hub))
        return;

    RibbonTabBattle* battleControls = hub->getBattleControls();
    if(battleControls)
    {
        battleControls->setShowDead(model->getShowDead());
        battleControls->setShowLiving(model->getShowAlive());
        battleControls->setShowEffects(model->getShowEffects());
        battleControls->setShowMovement(model->getShowMovement());
        // Each click is an undo step on the battle; the buttons follow the battle, so they show what an undo put back
        _modelControlConnections.append(connect(battleControls, &RibbonTabBattle::showLivingClicked, this, [this](bool show) { setDisplayFilter(DisplayFilter_Living, show); }));
        _modelControlConnections.append(connect(battleControls, &RibbonTabBattle::showDeadClicked, this, [this](bool show) { setDisplayFilter(DisplayFilter_Dead, show); }));
        _modelControlConnections.append(connect(battleControls, &RibbonTabBattle::showEffectsClicked, this, [this](bool show) { setDisplayFilter(DisplayFilter_Effects, show); }));
        _modelControlConnections.append(connect(battleControls, &RibbonTabBattle::showMovementClicked, this, [this](bool show) { setDisplayFilter(DisplayFilter_Movement, show); }));
        _modelControlConnections.append(connect(model, &BattleDialogModel::showAliveChanged, battleControls, &RibbonTabBattle::setShowLiving));
        _modelControlConnections.append(connect(model, &BattleDialogModel::showDeadChanged, battleControls, &RibbonTabBattle::setShowDead));
        _modelControlConnections.append(connect(model, &BattleDialogModel::showEffectsChanged, battleControls, &RibbonTabBattle::setShowEffects));
        _modelControlConnections.append(connect(model, &BattleDialogModel::showMovementChanged, battleControls, &RibbonTabBattle::setShowMovement));
    }

    RibbonTabBattleMap* battleMapControls = hub->getBattleMapControls();
    if(battleMapControls)
    {
        Layer* selectedLayer = model->getLayerScene().getSelectedLayer();
        LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(model->getLayerScene().getNearest(selectedLayer, DMHelper::LayerType_Grid));
        if(gridLayer)
            battleMapControls->setGridConfig(gridLayer->getConfig());
    }
}

void BattleFrame::applyCombatControlState()
{
    // Sort and Clear Done are with the combat controls: only the frame bound to the controls drives them
    if(!isControlsBound())
        return;

    ControlHub* hub = getControlHub();
    RibbonTabBattle* battleControls = hub ? hub->getBattleControls() : nullptr;
    if(!battleControls)
        return;

    battleControls->setSortEnabled(_model != nullptr);
    battleControls->setSortVisible(isInitiativeRuleActive());
    battleControls->setClearDoneVisible(_clearDoneVisible);
}

void BattleFrame::releaseModelControls()
{
    for(const QMetaObject::Connection& connection : std::as_const(_modelControlConnections))
        disconnect(connection);
    _modelControlConnections.clear();
}

void BattleFrame::setBattle(EncounterBattle* battle)
{
    if(_battle == battle)
        return;

    // Steps still waiting to be recorded belong to the battle that was shown
    flushAddedObjects();
    commitCombatChange();
    _gestureActive = false;

    _battle = battle;
    setModel(_battle == nullptr ? nullptr : _battle->getBattleDialogModel());

    // The battle's own undo history (it follows the battle between the panes)
    disconnect(_undoIndexConnection);
    QUndoStack* undoStack = UndoSupport::getEntryStack(_battle);
    if(undoStack)
        _undoIndexConnection = connect(undoStack, &QUndoStack::indexChanged, this, &BattleFrame::handleUndoIndexChanged);
    setUndoStack(undoStack);
    resetCombatRest();

    if(_battle)
    {
        Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
        if(campaign)
        {
            _clearDoneVisible = campaign->getRuleset().getCombatantDoneCheckbox();
            applyCombatControlState();
        }
    }
}

EncounterBattle* BattleFrame::getBattle()
{
    return _battle;
}

void BattleFrame::setBattleMap()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set battle map, no battle model set!";
        return;
    }

    disconnect(ui->graphicsView->horizontalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));
    disconnect(ui->graphicsView->verticalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));
    replaceBattleMap();
    connect(ui->graphicsView->horizontalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));
    connect(ui->graphicsView->verticalScrollBar(), SIGNAL(valueChanged(int)), this, SLOT(storeViewRect()));
}

void BattleFrame::addCombatant(BattleDialogModelCombatant* combatant, LayerTokens* targetLayer)
{
    qDebug() << "[Battle Frame] combatant added, type " << combatant->getCombatantType() << ", init " << combatant->getInitiative() << ", pos " << combatant->getPosition();

    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to add combatant, no battle model is set!";
        return;
    }

    _model->appendCombatant(combatant, targetLayer);
    recordAddedObject(combatant);
}

void BattleFrame::addCombatants(QList<BattleDialogModelCombatant*> combatants)
{
    for(int i = 0; i < combatants.count(); ++i)
    {
        addCombatant(combatants.at(i));
    }
}

QList<BattleDialogModelCombatant*> BattleFrame::getCombatants() const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get the combatant list, no battle model is set!";
        return QList<BattleDialogModelCombatant*>();
    }

    return _model->getCombatantList();
}

QList<BattleDialogModelCombatant*> BattleFrame::getLivingCombatants() const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get living combatant, no battle model is set!";
        return QList<BattleDialogModelCombatant*>();
    }

    QList<BattleDialogModelCombatant*> result;
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        if((_model->getCombatant(i)) && (!isCombatantDead(_model->getCombatant(i))))
        {
            result.append(_model->getCombatant(i));
        }
    }

    qDebug() << "[Battle Frame] " << result.count() << " living combatants found.";

    return result;
}

BattleDialogModelCombatant* BattleFrame::getFirstLivingCombatant() const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get the first living combatant, no battle model is set!";
        return nullptr;
    }

    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        if((_model->getCombatant(i)) && (!isCombatantDead(_model->getCombatant(i))))
        {
            qDebug() << "[Battle Frame] first living combatants found: " << _model->getCombatant(i)->getName();
            return _model->getCombatant(i);
        }
    }

    qDebug() << "[Battle Frame] No first living combatants found.";

    return nullptr;
}

QList<BattleDialogModelCombatant*> BattleFrame::getMonsters() const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get the monster list, no battle model is set!";
        return QList<BattleDialogModelCombatant*>();
    }

    QList<BattleDialogModelCombatant*> result;
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        if((_model->getCombatant(i)) && (_model->getCombatant(i)->getCombatantType() == DMHelper::CombatantType_Monster))
        {
            result.append(_model->getCombatant(i));
        }
    }

    qDebug() << "[Battle Frame] " << result.count() << " monster combatants found.";

    return result;
}

QList<BattleDialogModelCombatant*> BattleFrame::getLivingMonsters() const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get the list of living monsters, no battle model is set!";
        return QList<BattleDialogModelCombatant*>();
    }

    QList<BattleDialogModelCombatant*> result;
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        if((_model->getCombatant(i)) && (_model->getCombatant(i)->getCombatantType() == DMHelper::CombatantType_Monster) && (!isCombatantDead(_model->getCombatant(i))))
        {
            result.append(_model->getCombatant(i));
        }
    }

    qDebug() << "[Battle Frame] " << result.count() << " living monster combatants found.";

    return result;
}

void BattleFrame::recreateCombatantWidgets()
{
    qDebug() << "[Battle Frame] recreating combatant widgets";
    clearCombatantWidgets();
    buildCombatantWidgets();
    qDebug() << "[Battle Frame] combatant widgets recreated";
}

QRect BattleFrame::viewportRect()
{
    return ui->graphicsView->mapToScene(ui->graphicsView->viewport()->rect()).boundingRect().toAlignedRect();
}

QPoint BattleFrame::viewportCenter()
{
    QPoint combatantPos = viewportRect().topLeft();
    combatantPos += QPoint(viewportRect().width() / 2, viewportRect().height() / 2);
    return combatantPos;
}

BattleFrameMapDrawer* BattleFrame::getMapDrawer() const
{
    return _mapDrawer;
}

void BattleFrame::clear()
{
    setBattle(nullptr);
}

void BattleFrame::roll()
{
    if(!_battle)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to roll for initiative, no battle or battle model is set!";
        return;
    }

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return;

    RuleInitiative* ruleInitiative = campaign->getRuleset().getRuleInitiative();
    if(!ruleInitiative)
        return;

    CombatActionScope combatAction(this, tr("Roll Initiative"));
    QList<BattleDialogModelCombatant*> combatants = getLivingCombatants();
    if(ruleInitiative->rollInitiative(combatants))
        sort();

    clearDoneFlags();
}

void BattleFrame::sort()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to sort combatants, no battle model is set!";
        return;
    }

    // OPTIMIZE: can this be optimized?
    qDebug() << "[Battle Frame] sorting combatant widgets";
    CombatActionScope combatAction(this, tr("Sort Initiative"));
    _model->sortCombatants();
    reorderCombatantWidgets();
    setActiveCombatant(_model->getActiveCombatant());
    ui->scrollArea->setFocus();
    qDebug() << "[Battle Frame] combatant widgets sorted";
}

void BattleFrame::top()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to go to the first combatant, no battle model is set!";
        return;
    }

    CombatActionScope combatAction(this, tr("New Round"));
    newRound();

    BattleDialogModelCombatant* nextCombatant = getFirstLivingCombatant();
    setActiveCombatant(nextCombatant);
    qDebug() << "[Battle Frame] Activated first combatant: " << nextCombatant;
}

void BattleFrame::next()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to select the next combatant, no battle model is set!";
        return;
    }

    BattleDialogModelCombatant* activeCombatant = _model->getActiveCombatant();
    if(!activeCombatant)
        return;

    CombatActionScope combatAction(this, tr("Next Turn"));
    qDebug() << "[Battle Frame] Looking for next combatant (current combatant " << activeCombatant << ")...";
    BattleDialogModelCombatant* nextCombatant = getNextCombatant(activeCombatant);

    if(!nextCombatant)
    {
        qDebug() << "[Battle Frame] ... no next combatant found.";
        return;
    }

    if(_model->getCombatantIndex(nextCombatant) <= _model->getCombatantIndex(activeCombatant))
    {
        // A re-rolled, re-sorted round starts with whoever is now first.
        if(newRound())
            nextCombatant = getFirstLivingCombatant();

        if(!nextCombatant)
            return;
    }

    setActiveCombatant(nextCombatant);

    // If the new active combatant is an initiative event, announce it.
    if(BattleDialogModelInitiativeEvent* event = dynamic_cast<BattleDialogModelInitiativeEvent*>(nextCombatant))
    {
        const QString eventName = event->getName().isEmpty() ? QStringLiteral("Event") : event->getName();
        DMHMessageBox::information(this, eventName, QString("%1 triggers!").arg(eventName));
    }

    qDebug() << "[Battle Frame] ... next combatant found: " << nextCombatant;
}

void BattleFrame::setTargetSize(const QSize& targetSize)
{
    qDebug() << "[Battle Frame] Target size being set to: " << targetSize;

    if(targetSize == _targetSize)
        return;

    _targetSize = targetSize;
    updateCameraRect();
}

void BattleFrame::setTargetLabelSize(const QSize& targetSize)
{
    qDebug() << "[Battle Frame] Target label size being set to: " << targetSize;

    if(targetSize == _targetLabelSize)
        return;

    _targetLabelSize = targetSize;
}

void BattleFrame::publishWindowMouseDown(const QPointF& position)
{
    if((!_battle) || (!_isPublishing))
        return;

    QPointF newPosition;
    if(!convertPublishToScene(position, newPosition))
        return;

    QList<QGraphicsItem *> itemList = _scene->items(newPosition);
    for(QGraphicsItem* graphicsItem : std::as_const(itemList))
    {
        if((graphicsItem->flags() & QGraphicsItem::ItemIsSelectable) == QGraphicsItem::ItemIsSelectable)
        {
            BattleDialogModelCombatant* selectedCombatant = getCombatantFromItem(graphicsItem);
            if(selectedCombatant)
            {
                setUniqueSelection(selectedCombatant);
                _selectedCombatant = selectedCombatant;
                _publishMouseDown = true;
                _publishMouseDownPos = newPosition;
                startMovement(selectedCombatant, dynamic_cast<QGraphicsPixmapItem*>(graphicsItem), selectedCombatant->getSpeed());
                return;
            }

            if(!BattleDialogModelEffect::getEffectIdFromItem(graphicsItem).isNull())
            {
                cancelSelect();
                _publishEffectItem = graphicsItem;
                _publishMouseDown = true;
                _publishMouseDownPos = newPosition;
            }

            // The party icon can be dragged on the player window too
            LayerTokens* partyLayer = getPartyLayer(false);
            if((partyLayer) && (partyLayer->getPartyItem() == graphicsItem))
            {
                cancelSelect();
                _publishPartyItem = graphicsItem;
                _publishMouseDown = true;
                _publishMouseDownPos = newPosition;
                return;
            }
        }
    }
}

void BattleFrame::publishWindowMouseMove(const QPointF& position)
{
    if((!_battle) || (!_publishMouseDown))
        return;

    if(!_isPublishing)
    {
        publishWindowMouseRelease(position);
        return;
    }

    QPointF newPosition;
    if(!convertPublishToScene(position, newPosition))
        return;

    if(newPosition == _publishMouseDownPos)
        return;

    if(_selectedCombatant)
    {
        QGraphicsPixmapItem* pixmapItem = getItemFromCombatant(_selectedCombatant);
        if(pixmapItem)
        {
            pixmapItem->setPos(newPosition);
            updateMovement(_selectedCombatant, pixmapItem);
        }
    }
    else if(_publishEffectItem)
    {
        BattleDialogModelEffect* effect = BattleDialogModelEffect::getEffectFromItem(_publishEffectItem);
        if(effect)
        {
            _publishEffectItem->setPos(newPosition);
            effect->setPosition(_publishEffectItem->pos());
        }
    }
    else if(_publishPartyItem)
    {
        // Moving the item stores the new party position on its token layer
        _publishPartyItem->setPos(newPosition);
    }
}

void BattleFrame::publishWindowMouseRelease(const QPointF& position)
{
    Q_UNUSED(position);

    if(!_battle)
        return;

    endMovement();
    _selectedCombatant = nullptr;
    _publishEffectItem = nullptr;
    _publishPartyItem = nullptr;
    _publishMouseDown = false;
}

void BattleFrame::publishWindowPing(const QPointF& position, const QColor& colour, const QString& name)
{
    if((!_battle) || (!_isPublishing) || (!_scene) || (!_renderer))
        return;

    QPointF scenePos;
    if(!convertPublishToScene(position, scenePos))
        return;

    // A viewer has at most a few pings showing: the oldest of their colour goes first
    _pings.removeAll(nullptr);
    int sameColour = 0;
    for(const QPointer<PingGraphicsItem>& ping : std::as_const(_pings))
    {
        if(ping->colour() == colour)
            ++sameColour;
    }
    for(int i = 0; (i < _pings.count()) && (sameColour >= PingGraphicsItem::MAX_PER_COLOUR); )
    {
        if(_pings.at(i)->colour() == colour)
        {
            _pings.at(i)->finish();
            _pings.removeAt(i);
            --sameColour;
        }
        else
        {
            ++i;
        }
    }

    // Visual only: the DM's map and the player window show it, nothing is saved
    PingGraphicsItem* item = new PingGraphicsItem(scenePos, colour, name);
    _scene->addItem(item);
    _pings.append(item);
    _renderer->addPing(scenePos, colour, name);
}

void BattleFrame::setGridScale(int gridScale)
{
    setGridScale(gridScale, -1, -1);
}

void BattleFrame::setGridScale(int gridScale, int xOffset, int yOffset)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid scale, no battle model is set!";
        return;
    }

    _scene->setDistanceScale(gridScale);

    LayerGrid* gridLayer = getCurrentGridLayer();
    if(gridLayer)
    {
        const QVariantMap before = gridLayer->getSettingsState();
        gridLayer->setGridScaleAndOffset(gridScale, xOffset, yOffset);
        recordLayerSettings(gridLayer, before, tr("Change Grid Size"));
    }
    else
    {
        _model->getLayerScene().setScale(gridScale);
    }

    ui->graphicsView->update();
}

void BattleFrame::selectGridCount()
{
    if(!_model)
        return;

    bool ok = false;
    int gridCount = QInputDialog::getInt(this, QString("Get Grid Count"), QString("How many grid squares should the map have horizontally?"), DMHelper::DEFAULT_GRID_COUNT, 1, 100000, 1, &ok);
    if((ok) && (gridCount > 0))
    {
        int newGridScale = _model->getLayerScene().sceneSize().width() / gridCount;
        if(newGridScale > 0)
            setGridScale(newGridScale);
    }
}

void BattleFrame::resizeGrid()
{
    if((!_scene) || (!_model) || (_gridSizer))
        return;

    // Add a resizeable grid setter with a 5x5 grid to the battle frame
    qreal currentScale = DMHelper::STARTING_GRID_SCALE;
    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid));
    if(gridLayer)
        currentScale = gridLayer->getConfig().getGridScale();
    else
        currentScale = _model->getLayerScene().getScale();

    _gridSizer = new GridSizer(currentScale);
    const QRectF mapRect = _model->getLayerScene().boundingRect();
    const qreal maximumGridSize = qMin(mapRect.width() * GRID_SIZER_MAX_MAP_RATIO,
                                       mapRect.height() * GRID_SIZER_MAX_MAP_RATIO) / GRID_SIZER_CELL_COUNT;
    _gridSizer->setMaximumSize(maximumGridSize);
    _gridSizer->setBackgroundColor(QColor(255,255,255,204));
    _scene->addItem(_gridSizer);

    // Position the grid sizer as top-left as possible: at the grid origin if visible,
    // otherwise at the first grid-aligned intersection inside the visible viewport.
    QRectF visibleRect = ui->graphicsView->mapToScene(ui->graphicsView->viewport()->rect()).boundingRect();
    qreal xPixelOffset = 0.0;
    qreal yPixelOffset = 0.0;
    if(gridLayer)
    {
        xPixelOffset = currentScale * gridLayer->getConfig().getGridOffsetX() / 100.0;
        yPixelOffset = currentScale * gridLayer->getConfig().getGridOffsetY() / 100.0;
    }
    qreal xPos = qMax(xPixelOffset, xPixelOffset + qCeil((visibleRect.left() - xPixelOffset) / currentScale) * currentScale);
    qreal yPos = qMax(yPixelOffset, yPixelOffset + qCeil((visibleRect.top()  - yPixelOffset) / currentScale) * currentScale);
    _gridSizer->setPos(xPos, yPos);

    connect(_gridSizer, &GridSizer::accepted, this, &BattleFrame::gridSizerAccepted);
    connect(_gridSizer, &GridSizer::rejected, this, &BattleFrame::gridSizerRejected);

    const QList<Layer*> gridLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Grid);
    for(Layer* layer : gridLayers)
        layer->applyLayerVisibleDM(false);
}

void BattleFrame::setGridAngle(int gridAngle)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid angle, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridAngle(gridAngle);
    recordLayerSettings(layer, before, tr("Change Grid Angle"));
    ui->graphicsView->update();
}

void BattleFrame::setGridType(int gridType)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid type, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridType(gridType);
    recordLayerSettings(layer, before, tr("Change Grid Type"));
    ui->graphicsView->update();
}

void BattleFrame::setXOffset(int xOffset)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the X offset, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridOffsetX(xOffset);
    recordLayerSettings(layer, before, tr("Move Grid"));
    ui->graphicsView->update();
}

void BattleFrame::setYOffset(int yOffset)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the Y offset, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridOffsetY(yOffset);
    recordLayerSettings(layer, before, tr("Move Grid"));
    ui->graphicsView->update();
}

void BattleFrame::setGridWidth(int gridWidth)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid width, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridWidth(gridWidth);
    recordLayerSettings(layer, before, tr("Change Grid Line Width"));
    ui->graphicsView->update();
}

void BattleFrame::setGridColor(const QColor& gridColor)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid color, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setGridColor(gridColor);
    recordLayerSettings(layer, before, tr("Change Grid Colour"));
    ui->graphicsView->update();
}

void BattleFrame::setRatioLocked(bool ratioLocked)
{
    _isRatioLocked = ratioLocked;
    if(_cameraRect)
        _cameraRect->setRatioLocked(_isRatioLocked);
}

void BattleFrame::setGridLocked(bool gridLocked)
{
    _isGridLocked = gridLocked;
    if(_cameraRect)
        _cameraRect->setSizeLocked(_isGridLocked);
}

void BattleFrame::setGridLockScale(qreal gridLockScale)
{
    _gridLockScale = gridLockScale;
}

void BattleFrame::setSnapToGrid(bool snapToGrid)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid type, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setSnapToGrid(snapToGrid);
    recordLayerSettings(layer, before, tr("Change Snap to Grid"));
    ui->graphicsView->update();
}

void BattleFrame::setInitiativeType(int initiativeType)
{
    _initiativeType = initiativeType;
    applyInitiativeType();
}

void BattleFrame::setBattleInitiativeType(int initiativeType)
{
    if(!_model)
        return;

    _model->setInitiativeType(initiativeType);
    applyInitiativeType();
}

void BattleFrame::setInitiativePanelCollapsed(bool collapsed)
{
    // In a pane with a view-only state (staging) the battle's saved state stays untouched
    if(_initiativeViewOverride)
        _initiativeViewCollapsed = collapsed;
    else if(_model)
        _model->setInitiativePanelCollapsed(collapsed);

    applyInitiativePanelState();
}

void BattleFrame::setInitiativeViewOverride(bool override)
{
    // Turning it on always starts collapsed, so every battle shown in staging leaves the space to the map
    _initiativeViewOverride = override;
    if(_initiativeViewOverride)
        _initiativeViewCollapsed = true;

    applyInitiativePanelState();
}

void BattleFrame::moveInitiativeViewState(bool override)
{
    if(_initiativeViewOverride == override)
        return;

    // The battle changes panes in a publish swap: the initiative list stays as the DM sees it. Going to the centre,
    // the view-only state becomes the battle's saved state.
    const bool collapsed = isInitiativePanelCollapsed();
    if((!override) && (_model))
        _model->setInitiativePanelCollapsed(collapsed);

    _initiativeViewOverride = override;
    _initiativeViewCollapsed = collapsed;

    applyInitiativePanelState();
}

int BattleFrame::getEffectiveInitiativeType() const
{
    if((_model) && (_model->getInitiativeType() != BattleDialogModel::INITIATIVE_TYPE_DEFAULT))
        return _model->getInitiativeType();
    else
        return _initiativeType;
}

void BattleFrame::applyInitiativeType()
{
    const int effectiveType = getEffectiveInitiativeType();
    if(_renderer)
        _renderer->setInitiativeType(effectiveType);

    emit initiativeTypeChanged(effectiveType);
}

bool BattleFrame::isInitiativePanelCollapsed() const
{
    if(!_model)
        return false;

    return _initiativeViewOverride ? _initiativeViewCollapsed : _model->getInitiativePanelCollapsed();
}

QWidget* BattleFrame::getInitiativePanel() const
{
    return ui->layoutWidget;
}

void BattleFrame::applyInitiativePanelState()
{
    // The DM's initiative list collapses to a small tab in the workspace's edge column (owned by the main window);
    // this never changes what the players see
    const bool collapsed = isInitiativePanelCollapsed();
    ui->layoutWidget->setVisible(!collapsed);
    // A reopened list gets its width back from the splitter: keep it to its share once the layout has settled
    if(!collapsed)
        QTimer::singleShot(0, this, &BattleFrame::limitInitiativeWidth);
    emit initiativePanelCollapsedChanged(collapsed);
}

void BattleFrame::setInitiativeScale(qreal initiativeScale)
{
    _initiativeScale = initiativeScale;
    if(_renderer)
        _renderer->setInitiativeScale(_initiativeScale);
}

void BattleFrame::setCombatantTokenType(int combatantTokenType)
{
    _combatantTokenType = combatantTokenType;

    if(_model)
        _model->setCombatantTokenType(_combatantTokenType);

    if(_renderer)
        _renderer->combatantTokenTypeChanged();

    replaceBattleMap();
}

void BattleFrame::setShowCountdown(bool showCountdown)
{
    _showCountdown = showCountdown;

    ui->edtCountdown->setVisible(_showCountdown);

    if(_renderer)
        _renderer->setShowCountdown(_showCountdown);
}

void BattleFrame::setCountdownDuration(int countdownDuration)
{
    _countdownDuration = countdownDuration;
}

void BattleFrame::setPointerFile(const QString& filename)
{
    if(_pointerFile != filename)
    {
        _pointerFile = filename;
        emit pointerFileNameChanged(_pointerFile);

        QPixmap pointerPixmap = getPointerPixmap();
        _scene->setPointerPixmap(pointerPixmap);
        emit pointerChanged(createPointerCursor(pointerPixmap));
    }
}

void BattleFrame::setSelectedIcon(const QString& selectedIcon)
{
    _scene->setSelectedIcon(selectedIcon);

    if(_renderer)
        _renderer->setSelectionToken(selectedIcon);
}

void BattleFrame::setActiveIcon(const QString& activeIcon)
{
    if(_activeFile != activeIcon)
    {
        _activeFile = activeIcon;
        createActiveIcon();

        if(_renderer)
            _renderer->setActiveToken(activeIcon);
    }
}

void BattleFrame::createActiveIcon()
{
    if(!_model)
        return;

    if(_activePixmap)
    {
        QGraphicsPixmapItem* deletePixmap = _activePixmap;
        _activePixmap = nullptr;
        delete deletePixmap;
    }

    QPixmap activePmp;
    if((_activeFile.isEmpty()) || (!activePmp.load(_activeFile)))
        activePmp.load(QString(":/img/data/active.png"));

    _activePixmap = _scene->addPixmap(activePmp);
    _activePixmap->setShapeMode(QGraphicsPixmapItem::BoundingRectShape);
    _activePixmap->setTransformationMode(Qt::SmoothTransformation);
    _activePixmap->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
    _activePixmap->hide();
}

void BattleFrame::setCombatantFrame(const QString& combatantFrame)
{
    if(_combatantFile != combatantFrame)
    {
        _combatantFile = combatantFrame;
        if(_renderer)
            _renderer->setCombatantFrame(_combatantFile);
        createCombatantFrame();
    }
}

void BattleFrame::createCombatantFrame()
{
    if((_combatantFile.isEmpty()) || (!_combatantFrame.load(_combatantFile)))
        _combatantFrame.load(QString(":/img/data/combatant_frame.png"));
}

void BattleFrame::setCountdownFrame(const QString& countdownFrame)
{
    if(_countdownFile != countdownFrame)
    {
        _countdownFile = countdownFrame;
        if(_renderer)
            _renderer->setCountdownFrame(_countdownFile);
        createCountdownFrame();
    }
}

void BattleFrame::createCountdownFrame()
{
    if((_countdownFile.isEmpty()) || (!_countdownFrame.load(_countdownFile)))
        _countdownFrame.load(QString(":/img/data/countdown_frame.png"));
}

void BattleFrame::zoomIn()
{
    setScale(_scale * 1.1);
}

void BattleFrame::zoomOut()
{
    setScale(_scale * 0.9);
}

void BattleFrame::zoomFit()
{
    if((!ui->graphicsView->viewport()) || (!_scene))
        return;

    // Before the map image is loaded the scene is empty: dividing by its zero size gave an
    // infinite scale (a Qt assertion in Debug builds, a garbage zoom stored in the map rect in Release).
    // The fit after the image arrives does the real zoom.
    if((_scene->width() <= 0.0) || (_scene->height() <= 0.0) ||
       (ui->graphicsView->viewport()->width() <= 0) || (ui->graphicsView->viewport()->height() <= 0))
        return;

    qreal widthFactor = static_cast<qreal>(ui->graphicsView->viewport()->width()) / _scene->width();
    qreal heightFactor = static_cast<qreal>(ui->graphicsView->viewport()->height()) / _scene->height();
    // The whole map is what the DM wants to see, in whatever space the view gets later. Stored before the zoom, which
    // then keeps it.
    setMapRectFromView(_scene->sceneRect());
    setScale(qMin(widthFactor, heightFactor));
}

void BattleFrame::zoomSelect(bool enabled)
{
    Q_UNUSED(enabled);

    _stateMachine.toggleState(DMHelper::BattleFrameState_ZoomSelect);
}

void BattleFrame::zoomDelta(int delta)
{
    if(delta > 0)
        zoomIn();
    else if(delta < 0)
        zoomOut();
}

void BattleFrame::cancelSelect()
{
    gridSizerRejected();
    _stateMachine.deactivateState();
}

void BattleFrame::ribbonTabChanged()
{
    _stateMachine.deactivateState();
}

void BattleFrame::addMonsters()
{
    if(!validateTokenLayerExists())
        return;

    qDebug() << "[Battle Frame] Adding monsters ...";

    CombatantDialog* combatantDlg = new CombatantDialog(_model->getLayerScene(), QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(combatantDlg, SIGNAL(openMonster(QString)), this, SIGNAL(monsterSelected(QString)));
    connect(combatantDlg, &CombatantDialog::finished, this, [this, combatantDlg](int result) {this->addMonsterFinished(combatantDlg, result);});
    combatantDlg->open();
}

void BattleFrame::addCharacter()
{
    if((!_battle) || (!_model))
        return;

    if(!validateTokenLayerExists())
        return;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return;

    qDebug() << "[Battle Frame] Adding a character to the battle...";

    QList<Characterv2*> characterList;
    QList<Characterv2*> allCharacters = campaign->findChildren<Characterv2*>();
    for(Characterv2* character : std::as_const(allCharacters))
    {
        if((!_model->isCombatantInList(character)) &&
           (character->isInParty()))
            characterList.append(character);
    }

    if(characterList.isEmpty())
    {
        DMHMessageBox::information(this, QString("Add Character"), QString("No further characters could be found to add to the current battle."));
        qDebug() << "[Battle Dialog Manager] ...no characters found to add";
        return;
    }

    selectAddCharacter(characterList, QString("Select a Character"), QString("Select Character:"));
}

void BattleFrame::addNPC()
{
    if((!_battle) || (!_model))
        return;

    if(!validateTokenLayerExists())
        return;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return;

    qDebug() << "[Battle Frame] Adding an NPC to the battle...";

    QList<Characterv2*> characterList;
    QList<Characterv2*> allCharacters = campaign->findChildren<Characterv2*>();
    for(Characterv2* character : std::as_const(allCharacters))
    {
        if((!_model->isCombatantInList(character)) &&
           (!character->isInParty()))
            characterList.append(character);
    }

    if(characterList.isEmpty())
    {
        DMHMessageBox::information(this, QString("Add NPC"), QString("No further NPCs could be found to add to the current battle."));
        qDebug() << "[Battle Dialog Manager] ...no NPCs found to add";
        return;
    }

    selectAddCharacter(characterList, QString("Select an NPC"), QString("Select NPC:"));
}

void BattleFrame::addInitiativeEvent()
{
    if(!_model)
        return;

    bool nameOk = false;
    const QString name = QInputDialog::getText(this,
                                               QString("Add Initiative Event"),
                                               QString("Event name:"),
                                               QLineEdit::Normal,
                                               QString(),
                                               &nameOk);
    if((!nameOk) || (name.trimmed().isEmpty()))
        return;

    bool initOk = false;
    const int initiative = QInputDialog::getInt(this,
                                                QString("Add Initiative Event"),
                                                QString("Initiative:"),
                                                20,
                                                -99,
                                                99,
                                                1,
                                                &initOk);
    if(!initOk)
        return;

    BattleDialogModelInitiativeEvent* event = new BattleDialogModelInitiativeEvent(name.trimmed(), initiative, _model);
    _model->appendInitiativeEvent(event);
    recordAddedInitiativeEvent(event);
    _model->sortCombatants();
    recreateCombatantWidgets();
}

void BattleFrame::recordAddedInitiativeEvent(BattleDialogModelInitiativeEvent* event)
{
    if((!event) || (!_model) || (UndoSupport::Guard::isActive()))
        return;

    // Added tokens still waiting for their step go first, so the steps stay in order
    flushAddedObjects();
    UndoSupport::push(getBattleUndoStack(), new UndoBattleObjects(_model, {event}, UndoBattleObjects::Mode_Add));
}

void BattleFrame::addLairActionsEvent()
{
    setLairActionsEventEnabled(true);
}

void BattleFrame::setLairActionsEventEnabled(bool enabled)
{
    if(!_model)
        return;

    bool changed = false;
    QList<BattleDialogModelInitiativeEvent*> initiativeEvents = _model->getInitiativeEvents();
    if(enabled)
    {
        if(!hasLairActionsEvent())
        {
            BattleDialogModelInitiativeEvent* event = new BattleDialogModelInitiativeEvent(QString::fromLatin1(LAIR_ACTIONS_EVENT_NAME), 20, _model);
            _model->appendInitiativeEvent(event);
            recordAddedInitiativeEvent(event);
            changed = true;
        }
    }
    else
    {
        for(BattleDialogModelInitiativeEvent* event : std::as_const(initiativeEvents))
        {
            if((event) && (event->getName() == QString::fromLatin1(LAIR_ACTIONS_EVENT_NAME)))
            {
                removeSingleCombatant(event, false);
                changed = true;
            }
        }
    }

    if(changed)
    {
        _model->sortCombatants();
        recreateCombatantWidgets();
        emitLairActionsState();
    }
}

void BattleFrame::addEffectObject()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, QString("Select object image file..."));
    if((filename.isEmpty()) || (!QImageReader(filename).canRead()))
    {
        qDebug() << "[BattleFrame] addEffectObject: " << filename << " is not a valid image file.";
        return;
    }

    addEffectObjectFile(filename);
}

void BattleFrame::addEffectObjectFile(const QString& filename)
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Object, 20, 20, QColor(), filename));
}

void BattleFrame::addMonsterImageFile(const QString& filename, const QPointF& position)
{
    if((filename.isEmpty()) || (!_model))
        return;

    if(!QImageReader(filename).canRead())
    {
        qDebug() << "[BattleFrame] addMonsterImageFile: " << filename << " is not a valid image file.";
        return;
    }

    if(!validateTokenLayerExists())
        return;

    bool nameOk = false;
    QString monsterName = QInputDialog::getText(this,
                                                QString("Add Monster"),
                                                QString("Monster name:"),
                                                QLineEdit::Normal,
                                                QFileInfo(filename).baseName(),
                                                &nameOk).trimmed();

    if((!nameOk) || (monsterName.isEmpty()))
        return;

    Bestiary* bestiary = Bestiary::Instance();
    if(!bestiary)
        return;

    if(bestiary->exists(monsterName))
    {
        DMHMessageBox::warning(this,
                               QString("Monster Already Exists"),
                               QString("A monster named \"") + monsterName + QString("\" already exists in the bestiary."));
        return;
    }

    MonsterClassv2* monsterClass = new MonsterClassv2(monsterName);
    if(!bestiary->insertMonsterClass(monsterClass))
    {
        delete monsterClass;
        DMHMessageBox::warning(this,
                               QString("Add Monster Failed"),
                               QString("Unable to create the monster in the bestiary."));
        return;
    }

    BattleDialogModelMonsterClass* monster = new BattleDialogModelMonsterClass(monsterClass);
    monster->setMonsterName(monsterName);
    monster->setInitiative(Dice::d20());
    monster->setPosition(position);
    monster->setIconFile(filename);

    addCombatant(monster, nullptr);
    recreateCombatantWidgets();
}

void BattleFrame::addEffectObjectVideo()
{
    QString filename = QFileDialog::getOpenFileName(nullptr, QString("Select object video file..."));
    if(filename.isEmpty())
        return;

    QMimeDatabase db;
    QMimeType mimeType = db.mimeTypeForFile(filename);
    if((!mimeType.isValid()) || (!mimeType.name().startsWith("video/")))
    {
        qDebug() << "[BattleFrame] addEffectObjectVideo: " << filename << " is not a valid video file. Mime type: " << mimeType.name() << " - " << mimeType.comment();
        return;
    }

    addEffectObjectVideoFile(filename);
}

void BattleFrame::addEffectObjectVideoFile(const QString& filename)
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_ObjectVideo, 20, 20, QColor(), filename));
}

void BattleFrame::addLayerImageFile(const QString& filename)
{
    if((filename.isEmpty()) || (!_model))
        return;

    if(!QImageReader(filename).canRead())
    {
        qDebug() << "[BattleFrame] addLayerImageFile: " << filename << " is not a valid image file.";
        return;
    }

    LayerImage* imageLayer = new LayerImage(QString("Image: ") + QFileInfo(filename).fileName(), filename);
    _model->getLayerScene().appendLayer(imageLayer);
    recordAddedLayer(imageLayer);
}

void BattleFrame::recordAddedLayer(Layer* layer)
{
    if((!layer) || (!_model))
        return;

    // Added objects still waiting for their step go first, so the steps stay in order
    flushAddedObjects();
    UndoSupport::push(getBattleUndoStack(), new UndoLayerAttach(&_model->getLayerScene(), layer, UndoLayerAttach::Mode_Add));
}

void BattleFrame::recordLayerSettings(Layer* layer, const QVariantMap& before, const QString& text)
{
    // What an undo step changes is that step's; showing a value on the ribbon changes nothing
    if((!layer) || (!_model) || (UndoSupport::Guard::isActive()))
        return;

    const QVariantMap after = layer->getSettingsState();
    if(after != before)
        UndoSupport::push(getBattleUndoStack(), new UndoLayerSettings(layer, before, after, text, true));
}

LayerGrid* BattleFrame::getCurrentGridLayer() const
{
    if(!_model)
        return nullptr;

    return dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid));
}

void BattleFrame::castSpell()
{
    if(!_model)
        return;

    if(!validateTokenLayerExists())
        return;

    bool ok = false;
    QString selectedSpell = QInputDialog::getItem(nullptr,
                                                  QString("Select Spell"),
                                                  QString("Select the spell to cast:"),
                                                  Spellbook::Instance()->getSpellList(),
                                                  0,
                                                  false,
                                                  &ok);
    if(!ok)
    {
        qDebug() << "[BattleFrame] Spell cast aborted: spell selection dialog cancelled.";
        return;
    }

    qDebug() << "[BattleFrame] Casting spell: " << selectedSpell;

    Spellv2* spell = Spellbook::Instance()->getSpell(selectedSpell);
    if(!spell)
    {
        qDebug() << "[BattleFrame] Spell cast aborted: not able to find selected spell in the Spellbook.";
        return;
    }

    BattleDialogModelEffect* effect = createEffect(spell->getEffectType(),
                                                   spell->getEffectSize().height(),
                                                   spell->getEffectSize().width(),
                                                   spell->getEffectColor(),
                                                   spell->getEffectTokenPath());

    if(!effect)
    {
        qDebug() << "[BattleFrame] Spell cast aborted: unable to create the effect object.";
        return;
    }

    QString tipText = spell->getName();
    Layer* targetLayer = _model->getLayerScene().getPriority(DMHelper::LayerType_Tokens);
    if(targetLayer)
        tipText.append(QString(" (") + targetLayer->getName() + QString(")"));

    if((spell->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Object) || (spell->getEffectToken().isEmpty()))
    {
        // Either an Object or a basic shape without a token
        effect->setName(spell->getName());
        effect->setTip(tipText);
        _model->appendEffect(effect);
        recordAddedObject(effect);
    }
    else
    {
        // A basic shape with a token image as well
        int tokenHeight = spell->getEffectSize().height();
        int tokenWidth = spell->getEffectSize().height();
        if(spell->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Radius)
        {
            tokenHeight *= 2;
            tokenWidth *= 2;
        }
        else if(spell->getEffectType() == BattleDialogModelEffect::BattleDialogModelEffect_Line)
        {
            tokenWidth = spell->getEffectSize().width();
        }

        BattleDialogModelEffectObject* tokenEffect =  dynamic_cast<BattleDialogModelEffectObject*>(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Object,
                                                                                                                tokenHeight,
                                                                                                                tokenWidth,
                                                                                                                Qt::black,
                                                                                                                spell->getEffectTokenPath()));

        if(!tokenEffect)
        {
            qDebug() << "[BattleFrame] Spell cast aborted: unable to create the effect's token object!";
            delete effect;
            return;
        }

        tokenEffect->setName(spell->getName());
        tokenEffect->setTip(tipText);
        tokenEffect->setEffectActive(true);
        tokenEffect->setImageRotation(spell->getEffectTokenRotation());

        effect->addObject(tokenEffect);
        _model->appendEffect(effect);
        recordAddedObject(effect);
    }
}

void BattleFrame::addEffectRadius()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Radius, 20, 0, BattleDialogModelEffect::getDefaultColor(), QString()));
}

void BattleFrame::addEffectCone()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Cone, 20, 0, BattleDialogModelEffect::getDefaultColor(), QString()));
}

void BattleFrame::addEffectCube()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Cube, 20, 0, BattleDialogModelEffect::getDefaultColor(), QString()));
}

void BattleFrame::addEffectLine()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Line, 20, 5, BattleDialogModelEffect::getDefaultColor(), QString()));
}

void BattleFrame::addEffectSmoke()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Smoke, 10, 0, QColor(210, 210, 210, 220), QString()));
}

void BattleFrame::addEffectFire()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Fire, 5, 0, QColor(255, 140, 20, 255), QString()));
}

void BattleFrame::addEffectSparks()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Sparks, 12, 0, QColor(255, 220, 120, 255), QString()));
}

void BattleFrame::addEffectLight()
{
    if(!validateTokenLayerExists())
        return;

    registerEffect(createEffect(BattleDialogModelEffect::BattleDialogModelEffect_Light, 10, 0, QColor(255, 220, 100, 128), QString()));
}

void BattleFrame::registerEffect(BattleDialogModelEffect* effect)
{
    if(!effect)
        return;

    if(!_model)
    {
        delete effect;
        return;
    }

    BattleDialogEffectSettingsBase* settings = effect->getEffectEditor();
    if(!settings)
    {
        delete effect;
        return;
    }

    _model->appendEffect(effect);
    recordAddedObject(effect);

    settings->exec();
    if(settings->result() == QDialog::Accepted)
        settings->copyValuesFromSettings(*effect);

    settings->deleteLater();
}

void BattleFrame::duplicateSelection()
{
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    bool combatantDuplicated = false;

    foreach(QGraphicsItem* item, selected)
        combatantDuplicated = duplicateItem(item) || combatantDuplicated;

    if(combatantDuplicated)
        recreateCombatantWidgets();
}

bool BattleFrame::duplicateItem(QGraphicsItem* item)
{
    if(!item)
        return false;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);

    QGraphicsPixmapItem* pixmapItem = dynamic_cast<QGraphicsPixmapItem*>(item);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            if(pixmapItem)
            {
                BattleDialogModelCombatant* combatant = tokenLayer->getCombatantFromItem(pixmapItem);
                if(combatant)
                    return duplicateCombatant(tokenLayer, combatant);
            }

            BattleDialogModelEffect* effect = tokenLayer->getEffectFromItem(item);
            if(effect)
            {
                duplicateEffect(tokenLayer, effect);
                return false;
            }
        }
    }

    return false;
}

bool BattleFrame::duplicateCombatant(LayerTokens* tokenLayer, BattleDialogModelCombatant* combatant)
{
    if((!tokenLayer) || (!combatant) || (combatant->getCombatantType() != DMHelper::CombatantType_Monster))
        return false;

    BattleDialogModelCombatant* newCombatant = combatant->clone();
    newCombatant->setPosition(combatant->getPosition());
    tokenLayer->addCombatant(newCombatant);
    recordAddedObject(newCombatant);

    return true;
}

bool BattleFrame::duplicateEffect(LayerTokens* tokenLayer, BattleDialogModelEffect* effect)
{
    if((!tokenLayer) || (!effect))
        return false;

    BattleDialogModelEffect* newEffect = effect->clone();
    if(!newEffect)
        return false;

    BattleDialogModelEffect* parentEffect = qobject_cast<BattleDialogModelEffect*>(effect->parent());
    if(parentEffect)
    {
        BattleDialogModelEffect* newParentEffect = parentEffect->clone();
        if(!newParentEffect)
            return false;

        newParentEffect->setPosition(parentEffect->getPosition());
        newParentEffect->addObject(newEffect);
        tokenLayer->addEffect(newParentEffect);
        recordAddedObject(newParentEffect);
    }
    else
    {
        newEffect->setPosition(effect->getPosition());
        tokenLayer->addEffect(newEffect);
        recordAddedObject(newEffect);
    }

    return true;
}

void BattleFrame::setCameraCouple()
{
    setCameraToView();
}

void BattleFrame::setCameraMap()
{
    if(!_cameraRect)
        return;

    QRectF newCameraRect;
    if(_isGridLocked)
    {
        QRectF currentRect = _cameraRect->getCameraRect();
        QPointF newCenter = _scene->sceneRect().center();
        currentRect.moveTo(newCenter.x() - (currentRect.width() / 2.0), newCenter.y() - (currentRect.height() / 2.0));
        newCameraRect = currentRect;
    }
    else
    {
        newCameraRect = _scene->sceneRect();
    }

    _cameraRect->setCameraRect(newCameraRect);
    emit cameraRectChanged(newCameraRect);
}

void BattleFrame::setCameraVisible()
{
    if((!_cameraRect) || (!_model))
        return;

    QRectF visibleRect = _model->getLayerScene().boundingRect();

    QList<Layer*> fowLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Fow);
    foreach(Layer* layer, fowLayers)
    {
        LayerFow* fowLayer = dynamic_cast<LayerFow*>(layer->getFinalLayer());
        if((fowLayer) && (fowLayer->getLayerVisiblePlayer()))
        {
            QRectF newRect = fowLayer->getFoWVisibleRect();
            visibleRect = visibleRect.intersected(newRect);
        }
    }

    if(visibleRect.isEmpty())
        return;

    if(_isGridLocked)
    {
        QRectF currentRect = _cameraRect->getCameraRect();
        QPointF newCenter = visibleRect.center();
        currentRect.moveTo(newCenter.x() - (currentRect.width() / 2.0), newCenter.y() - (currentRect.height() / 2.0));
        visibleRect = currentRect;
    }
    _cameraRect->setCameraRect(visibleRect);
    emit cameraRectChanged(visibleRect);
}

void BattleFrame::setCameraSelect(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_CameraSelect);
}

void BattleFrame::setCameraEdit(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_CameraEdit);
}

void BattleFrame::setDistance(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_Distance);
}

void BattleFrame::setFreeDistance(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_FreeDistance);
}

void BattleFrame::setGridDistance(int distancePerSquare)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the grid distance, no battle model is set!";
        return;
    }

    LayerGrid* layer = getCurrentGridLayer();
    if(!layer)
        return;

    const QVariantMap before = layer->getSettingsState();
    layer->getConfig().setDistancePerSquare(distancePerSquare);
    recordLayerSettings(layer, before, tr("Change Distance per Square"));
    _scene->applyDistanceScale();
}

void BattleFrame::setDistanceLineColor(const QColor& color)
{
    if(_model)
        _model->setDistanceLineColor(color);

    _scene->setDistanceLineColor(color);
}

void BattleFrame::setDistanceLineType(int lineType)
{
    if(_model)
        _model->setDistanceLineType(lineType);

    _scene->setDistanceLineType(lineType);
}

void BattleFrame::setDistanceLineWidth(int lineWidth)
{
    if(_model)
        _model->setDistanceLineWidth(lineWidth);

    _scene->setDistanceLineWidth(lineWidth);
}

void BattleFrame::applyDistanceSettings()
{
    if(!_model)
        return;

    _scene->setDistanceLineColor(_model->getDistanceLineColor());
    _scene->setDistanceLineType(_model->getDistanceLineType());
    _scene->setDistanceLineWidth(_model->getDistanceLineWidth());
    _scene->applyDistanceScale();

    emit distanceLineColorChanged(_model->getDistanceLineColor());
    emit distanceLineTypeChanged(_model->getDistanceLineType());
    emit distanceLineWidthChanged(_model->getDistanceLineWidth());
}

// The party setters are driven by the World Map ribbon and must not echo partyChanged/partyIconChanged back to
// it: the ribbon re-selects the party action, which emits partySelected again and recurses until the stack
// overflows. The ribbon is only told the battle's party state in applyWorldMapSettings().
void BattleFrame::setParty(Party* party)
{
    LayerTokens* partyLayer = getPartyLayer(party != nullptr);
    if(!partyLayer)
        return;

    const QVariantMap before = partyLayer->getSettingsState();
    partyLayer->setParty(party);
    recordLayerSettings(partyLayer, before, tr("Change Party Icon"));

    // Choosing a party shows it. Safe to tell the ribbon: Show Party only echoes back to setShowParty, which emits nothing.
    emit showPartyChanged(partyLayer->getShowParty());
}

void BattleFrame::setPartyIcon(const QString& partyIcon)
{
    LayerTokens* partyLayer = getPartyLayer(!partyIcon.isEmpty());
    if(!partyLayer)
        return;

    const QVariantMap before = partyLayer->getSettingsState();
    partyLayer->setPartyIcon(partyIcon);
    recordLayerSettings(partyLayer, before, tr("Change Party Icon"));
    emit showPartyChanged(partyLayer->getShowParty());
}

void BattleFrame::setShowParty(bool showParty)
{
    // Turning Show Party on where there is no party icon yet adds the default party icon
    LayerTokens* partyLayer = getPartyLayer(showParty);
    if(!partyLayer)
        return;

    const QVariantMap before = partyLayer->getSettingsState();
    if((showParty) && (!partyLayer->hasPartyIcon()))
        partyLayer->setPartyIcon(QString(DEFAULT_PARTY_ICON));

    partyLayer->setShowParty(showParty);
    recordLayerSettings(partyLayer, before, showParty ? tr("Show Party") : tr("Hide Party"));
}

void BattleFrame::setPartyScale(int scale)
{
    // The party icon is a token, so its scale is the grid scale. Only a real change touches the grid, so that
    // showing the current value on the ribbon does not change the battle.
    if((_model) && (scale != getCurrentGridScale()))
        setGridScale(scale);
}

int BattleFrame::getCurrentGridScale() const
{
    if(!_model)
        return DMHelper::STARTING_GRID_SCALE;

    // The same grid that setGridScale changes: the one nearest to the selected layer
    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid));
    return gridLayer ? gridLayer->getConfig().getGridScale() : _model->getLayerScene().getScale();
}

void BattleFrame::setShowMarkers(bool showMarkers)
{
    if(!_model)
        return;

    _model->setShowMarkers(showMarkers);
    applyMarkerVisibility();
    emit showMarkersChanged(showMarkers);
}

void BattleFrame::addNewMarker()
{
    QRect viewportRect = ui->graphicsView->mapToScene(ui->graphicsView->viewport()->rect()).boundingRect().toAlignedRect();
    addMarker(viewportRect.center());
}

void BattleFrame::addMarker(const QPointF& markerPosition)
{
    if((!_scene) || (!_model) || (!_battle))
        return;

    MapMarker newMarker;
    newMarker.setIconScale(MARKER_DEFAULT_ICON_SCALE);
    MapMarkerDialog dlg(newMarker, *_battle, this);
    dlg.resize(width() / 2, height() / 2);
    dlg.move(ui->graphicsView->mapFromScene(markerPosition) + mapToGlobal(ui->graphicsView->pos()));
    if(dlg.exec() != QDialog::Accepted)
        return;

    MapMarker marker = dlg.getMarker();
    marker.setPosition(markerPosition.toPoint());
    UndoMarker* undoMarker = new UndoMarker(marker);
    undoMarker->createMarkerItem(_scene, getMarkerFullSize());
    _model->addMarker(undoMarker);
    _model->markerChanged();
    setShowMarkers(true);
    UndoSupport::push(getBattleUndoStack(), new UndoBattleMarker(_model, undoMarker, UndoBattleMarker::Mode_Add));
}

void BattleFrame::editMapMarker(UndoMarker* marker)
{
    if((!_model) || (!_battle) || (!marker))
        return;

    MapMarkerDialog dlg(marker->getMarker(), *_battle, this);
    dlg.resize(width() / 2, height() / 2);
    dlg.move(ui->graphicsView->mapFromScene(marker->getMarker().getPosition()) + mapToGlobal(ui->graphicsView->pos()));
    int result = dlg.exec();
    if(result == QDialog::Accepted)
    {
        const MapMarker oldMarker = marker->getMarker();
        marker->setMarker(dlg.getMarker());
        _model->markerChanged();
        UndoSupport::push(getBattleUndoStack(), new UndoBattleMarkerEdit(_model, marker, oldMarker, marker->getMarker()));
    }
    else if(result == MapMarkerDialog::MAPMARKERDIALOG_DELETE)
    {
        deleteMapMarker(marker);
    }
}

void BattleFrame::deleteMapMarker(UndoMarker* marker)
{
    if((!_model) || (!marker))
        return;

    QMessageBox::StandardButton deleteConfirm = DMHMessageBox::question(this,
                                                                      QString("Delete Marker"),
                                                                      QString("Are you sure that you want to delete this marker?"));
    if(deleteConfirm != QMessageBox::Yes)
        return;

    // Kept by the step, so undo can bring it back
    UndoSupport::push(getBattleUndoStack(), new UndoBattleMarker(_model, marker, UndoBattleMarker::Mode_Remove));
}

LayerTokens* BattleFrame::getPartyLayer(bool create)
{
    if(!_model)
        return nullptr;

    // The party icon lives on the first token layer that already carries it
    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    for(Layer* layer : std::as_const(tokenLayers))
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if((tokenLayer) && (tokenLayer->hasPartyIcon()))
            return tokenLayer;
    }

    if(!create)
        return nullptr;

    // Otherwise it goes onto the selected token layer, the first token layer, or a new token layer on top
    LayerTokens* selectedLayer = dynamic_cast<LayerTokens*>(_model->getLayerScene().getSelectedLayer());
    if(selectedLayer)
        return selectedLayer;

    for(Layer* layer : std::as_const(tokenLayers))
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
            return tokenLayer;
    }

    LayerTokens* partyLayer = new LayerTokens(_model, PARTY_LAYER_NAME);
    _model->getLayerScene().appendLayer(partyLayer);
    recordAddedLayer(partyLayer);
    emit setLayers(_model->getLayerScene().getLayers(), _model->getLayerScene().getSelectedLayerIndex());
    return partyLayer;
}

void BattleFrame::applyWorldMapSettings()
{
    EntrySwitchProfiler::Scope profileScope("battle: world map");
    if(!_model)
        return;

    LayerTokens* partyLayer = getPartyLayer(false);
    Party* party = partyLayer ? partyLayer->getParty() : nullptr;
    if(party)
        emit partyChanged(party);
    else
        emit partyIconChanged(partyLayer ? partyLayer->getPartyAltIcon() : QString());

    // No party icon on this map or battle: Show Party starts off
    emit showPartyChanged(partyLayer ? partyLayer->getShowParty() : false);
    emit partyScaleChanged(getCurrentGridScale());
    emit showMarkersChanged(_model->getShowMarkers());
}

void BattleFrame::initializeMarkers()
{
    if((!_model) || (!_scene))
        return;

    const QList<UndoMarker*> markers = _model->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if(marker)
            marker->createMarkerItem(_scene, getMarkerFullSize());
    }

    applyMarkerVisibility();
}

qreal BattleFrame::getMarkerFullSize() const
{
    // A marker at icon scale 100 is one grid square, using the grid nearest the selected layer like the party icon.
    // The layer scene's own scale is 0 for a battle that has not been saved and reloaded yet, which would make the
    // marker invisible, so fall back to the default grid size.
    int gridScale = getCurrentGridScale();
    if(gridScale <= 0)
        gridScale = DMHelper::STARTING_GRID_SCALE;

    return static_cast<qreal>(gridScale);
}

void BattleFrame::cleanupMarkers()
{
    if(!_model)
        return;

    const QList<UndoMarker*> markers = _model->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if(marker)
            marker->cleanupMarkerItem();
    }
}

void BattleFrame::applyMarkerVisibility()
{
    if(!_model)
        return;

    const QList<UndoMarker*> markers = _model->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if((marker) && (marker->getMarkerItem()))
            marker->getMarkerItem()->setVisible(_model->getShowMarkers());
    }
}

void BattleFrame::handleMapMarkerMoved(UndoMarker* marker)
{
    if((!_model) || (!marker) || (!marker->getMarkerItem()))
        return;

    // Placing the item when it is created also reports a move: only a real move changes the battle
    QPoint itemPosition = marker->getMarkerItem()->pos().toPoint();
    if(marker->getMarker().getPosition() == itemPosition)
        return;

    marker->getMarker().setPosition(itemPosition);
    _model->markerChanged();
}

void BattleFrame::handleMapMarkerActivated(UndoMarker* marker)
{
    if((!marker) || (marker->getMarker().getEncounter().isNull()))
        return;

    // Opening the linked entry deactivates this battle, so wait until the marker's click handling is finished
    _activatedMarkerId = marker->getMarker().getEncounter();
    QTimer::singleShot(0, this, &BattleFrame::handleActivateMapMarker);
}

void BattleFrame::handleActivateMapMarker()
{
    if(_activatedMarkerId.isNull())
        return;

    QUuid activatedId = _activatedMarkerId;
    _activatedMarkerId = QUuid();
    emit encounterSelected(activatedId);
}

void BattleFrame::setShowHeight(bool showHeight)
{
    _includeHeight = showHeight;
}

void BattleFrame::setHeight(qreal height)
{
    _pitchHeight = height;
}

void BattleFrame::setFoWEdit(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_FoWEdit);
}

void BattleFrame::setFoWSelect(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_FoWSelect);
}

void BattleFrame::setPointerOn(bool enabled)
{
    Q_UNUSED(enabled);
    _stateMachine.toggleState(DMHelper::BattleFrameState_Pointer);
}

void BattleFrame::setDrawOn(bool enabled)
{
    Q_UNUSED(enabled);

    // Drawing needs a drawing layer: offer to add one, and leave Draw off if the DM says no
    if((_stateMachine.getCurrentStateId() != DMHelper::BattleFrameState_Draw) && (!validateDrawLayerExists()))
    {
        emit drawToggled(false);
        return;
    }

    _stateMachine.toggleState(DMHelper::BattleFrameState_Draw);
}

void BattleFrame::keyPressEvent(QKeyEvent * event)
{
    if(!event)
        return;

    if(event->key() == Qt::Key_Escape)
    {
        cancelSelect();
        return;
    }

    if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_FoWEdit)
    {
        if((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
        {
            if(_mapDrawer)
                _mapDrawer->applyPolygon();
            return;
        }
    }

    if((_drawEngine) && (_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_Draw))
    {
        if(_drawEngine->handleKeyPress(event))
            return;
    }

    gridSizerAccepted();

    if(event->key() == Qt::Key_A)
    {
        _stateMachine.toggleState(DMHelper::BattleFrameState_Pointer);
        return;
    }
    else if((event->key() == Qt::Key_C) && (event->modifiers() == Qt::ControlModifier))
    {
        copyMonsters();
    }
    else if((event->key() == Qt::Key_V) && (event->modifiers() == Qt::ControlModifier))
    {
        pasteMonsters();
    }

    QFrame::keyPressEvent(event);
}

bool BattleFrame::eventFilter(QObject *obj, QEvent *event)
{
    if(!event)
        return false;

    // Show the same part of the map in the view's new size, e.g. after a move between the central pane and staging
    // The viewport is filtered only for this: its mouse events are the view's own, not clicks outside the map
    if(obj == ui->graphicsView->viewport())
    {
        // Only a new size of the view itself: a scroll bar the last fit showed or hid resizes just the viewport
        if((event->type() == QEvent::Resize) && (ui->graphicsView->size() != _fittedViewSize))
            fitViewToMapRect();
        return CampaignObjectFrame::eventFilter(obj, event);
    }

    if(event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        if((keyEvent) && (keyEvent->modifiers() == Qt::AltModifier))
        {
            if(keyEvent->key() == Qt::Key_Left)
                emit navigateBackwards();
            else if(keyEvent->key() == Qt::Key_Right)
                emit navigateForwards();
            return true;
        }
    }

    if(_model)
    {
        // Resolve child widgets (QLabel, QLineEdit, etc.) up to the parent CombatantWidget
        CombatantWidget* widget = dynamic_cast<CombatantWidget*>(obj);
        if(!widget)
        {
            QWidget* w = qobject_cast<QWidget*>(obj);
            while(w && !widget)
            {
                w = w->parentWidget();
                widget = dynamic_cast<CombatantWidget*>(w);
            }
        }

        if(widget)
        {
            if(event->type() == QEvent::MouseButtonPress)
            {
                QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
                _mouseDownPos = mouseEvent->globalPosition().toPoint();
                _mouseDown = true;
            }
            else if(event->type() == QEvent::MouseMove)
            {
                if(_mouseDown)
                {
                    // Mouse moved with button down on a combatant widget --> drag the widget order
                    QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
                    if((mouseEvent->globalPosition().toPoint() - _mouseDownPos).manhattanLength() > QApplication::startDragDistance())
                    {
                        BattleDialogModelCombatant* combatant = widget->getCombatant();
                        if(combatant)
                        {
                            int index = _model->getCombatantList().indexOf(combatant);
                            if(index >= 0)
                            {
                                if(_hoverFrame)
                                    removeRollover();

                                QDrag *drag = new QDrag(this);
                                QMimeData *mimeData = new QMimeData;

                                QPixmap px(widget->size());
                                widget->render(&px);

                                QByteArray encodedData;
                                QDataStream stream(&encodedData, QIODevice::WriteOnly);
                                stream << index;
                                mimeData->setData(QString("application/vnd.dmhelper.combatant"), encodedData);
                                drag->setMimeData(mimeData);
                                drag->setPixmap(px);
                                _dragInProgress = true;
                                drag->exec(Qt::CopyAction | Qt::MoveAction);
                                _dragInProgress = false;
                                _mouseDown = false;
                            }
                        }
                    }
                }
            }
            else if(event->type() == QEvent::MouseButtonRelease)
            {
                QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
                if((mouseEvent->button() == Qt::LeftButton) && (_mouseDown))
                {
                    // The BattleFrame filter is installed on the row widget and
                    // its children, so one physical click can surface here more
                    // than once during bubbling. Only the first release paired
                    // with an active press should trigger row-click behaviour.
                    _mouseDown = false;

                    BattleDialogModelCombatant* selected = widget->getCombatant();
                    if(mouseEvent->modifiers().testFlag(Qt::ShiftModifier) ||
                       mouseEvent->modifiers().testFlag(Qt::ControlModifier) ||
                       mouseEvent->modifiers().testFlag(Qt::AltModifier))
                        setSelectedCombatant(selected);
                    else
                        setUniqueSelection(selected);

                    // Toggle rollover on single-click (only when not finishing a drag)
                    if((!_dragInProgress) && (_combatantLayout) && (widget->getCombatant()))
                    {
                        if(_hoverFrame)
                            removeRollover();

                        if((!_hoverFrame) || (_hoverFrameOwner != widget))
                        {
                            CombatantRolloverFrame* newFrame = new CombatantRolloverFrame(widget, this);
                            if(newFrame->isEmpty())
                            {
                                delete newFrame;
                            }
                            else
                            {
                                _hoverFrame = newFrame;
                                _hoverFrameOwner = widget;
                                connect(_hoverFrame, SIGNAL(hoverEnded()), this, SLOT(removeRollover()));
                                QPoint framePos(ui->splitter->widget(1)->x() + _combatantLayout->contentsMargins().left() + 6 - _hoverFrame->width(),
                                                ui->scrollArea->y() + widget->y() - ui->scrollArea->verticalScrollBar()->value());
                                _hoverFrame->move(framePos);
                                _hoverFrame->show();
                            }
                        }
                    }
                }
            }
        }
        else
        {
            if(event->type() == QEvent::MouseButtonPress)
            {
                QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
                _mouseDownPos = mouseEvent->pos();
                _mouseDown = true;
                if(_hoverFrame)
                    removeRollover();
            }
            else if(event->type() == QEvent::MouseButtonRelease)
            {
                if(obj != ui->graphicsView)
                    setSelectedCombatant(nullptr);
                _mouseDown = false;
            }
            else if(obj == ui->scrollArea)
            {
                if(event->type() == QEvent::DragEnter)
                {
                    QDragEnterEvent* dragEnterEvent = dynamic_cast<QDragEnterEvent*>(event);
                    if(dragEnterEvent)
                    {
                        const QMimeData* mimeData = dragEnterEvent->mimeData();
                        if((mimeData) && (mimeData->hasFormat(QString("application/vnd.dmhelper.combatant"))))
                        {
                            dragEnterEvent->accept();
                            _dragLastTarget = nullptr;
                            return true;
                        }
                        else
                        {
                            dragEnterEvent->ignore();
                        }
                    }
                }
                else if(event->type() == QEvent::DragMove)
                {
                    QDragMoveEvent* dragMoveEvent = dynamic_cast<QDragMoveEvent*>(event);
                    if(dragMoveEvent)
                    {
                        const QMimeData* mimeData = dragMoveEvent->mimeData();
                        if((mimeData) && (mimeData->hasFormat(QString("application/vnd.dmhelper.combatant"))))
                        {
                            // Convert position from scrollArea coords to scrollAreaWidgetContents coords
                            const QPoint posInScrollArea = dragMoveEvent->position().toPoint();
                            const QPoint globalPos = ui->scrollArea->mapToGlobal(posInScrollArea);
                            const QPoint posInContents = ui->scrollAreaWidgetContents->mapFromGlobal(globalPos);

                            QWidget* targetWidget = findCombatantWidgetFromPosition(posInContents);

                            // Skip work when the cursor is still over the same target as last time
                            if(targetWidget == _dragLastTarget)
                            {
                                dragMoveEvent->accept();
                                return true;
                            }
                            _dragLastTarget = targetWidget;

                            QByteArray encodedData = mimeData->data(QString("application/vnd.dmhelper.combatant"));
                            QDataStream stream(&encodedData, QIODevice::ReadOnly);
                            int index;
                            stream >> index;

                            QWidget* draggedWidget = _combatantWidgets.value(_model->getCombatant(index));
                            int currentIndex = _combatantLayout->indexOf(draggedWidget);

                            // Only reorder widgets that are directly in the main layout (not inside groups)
                            if((currentIndex >= 0)&&(draggedWidget)&&(targetWidget)&&(draggedWidget != targetWidget))
                            {
                                int targetIndex = _combatantLayout->indexOf(targetWidget);
                                if(targetIndex >= 0)
                                {
                                    QLayoutItem* item = _combatantLayout->takeAt(currentIndex);
                                    _combatantLayout->insertItem(targetIndex, item);
                                }
                            }
                        }
                    }
                }
                else if(event->type() == QEvent::DragLeave)
                {
                    _dragLastTarget = nullptr;
                    reorderCombatantWidgets();
                }
                else if(event->type() == QEvent::Drop)
                {
                    QDropEvent* dropEvent = dynamic_cast<QDropEvent*>(event);
                    if(dropEvent)
                    {
                        const QMimeData* mimeData = dropEvent->mimeData();
                        if((mimeData) && (mimeData->hasFormat(QString("application/vnd.dmhelper.combatant"))))
                        {
                            QByteArray encodedData = mimeData->data(QString("application/vnd.dmhelper.combatant"));
                            QDataStream stream(&encodedData, QIODevice::ReadOnly);
                            int index;
                            stream >> index;

                            BattleDialogModelCombatant* draggedCombatant = _model->getCombatant(index);
                            if(draggedCombatant)
                            {
                                const QPoint posInScrollArea = dropEvent->position().toPoint();
                                const QPoint globalPos = ui->scrollArea->mapToGlobal(posInScrollArea);
                                const QPoint posInContents = ui->scrollAreaWidgetContents->mapFromGlobal(globalPos);

                                QWidget* targetWidget = findCombatantWidgetFromPosition(posInContents);
                                CombatantGroupWidget* targetGroupWidget = dynamic_cast<CombatantGroupWidget*>(targetWidget);

                                const QUuid sourceGroupId = draggedCombatant->getGroupId();

                                if(targetGroupWidget)
                                {
                                    const QUuid targetGroupId = targetGroupWidget->getGroupId();
                                    if((!targetGroupId.isNull()) && (targetGroupId != sourceGroupId))
                                    {
                                        if(!sourceGroupId.isNull())
                                            _model->removeCombatantFromGroup(draggedCombatant);

                                        draggedCombatant->setGroupId(targetGroupId);
                                        _model->sortCombatantsBySortValue();
                                        recreateCombatantWidgets();
                                    }
                                    else
                                    {
                                        reorderCombatantWidgets();
                                    }
                                }
                                else
                                {
                                    bool membershipChanged = false;
                                    if(!sourceGroupId.isNull())
                                    {
                                        _model->removeCombatantFromGroup(draggedCombatant);
                                        membershipChanged = true;
                                    }

                                    int fromModelIndex = _model->getCombatantIndex(draggedCombatant);
                                    int toModelIndex = -1;

                                    CombatantWidget* targetCombatantWidget = dynamic_cast<CombatantWidget*>(targetWidget);
                                    if((targetCombatantWidget) && (targetCombatantWidget->getCombatant()))
                                        toModelIndex = _model->getCombatantIndex(targetCombatantWidget->getCombatant());

                                    if((fromModelIndex >= 0) && (toModelIndex >= 0) && (fromModelIndex != toModelIndex))
                                        _model->moveCombatant(fromModelIndex, toModelIndex);
                                    else
                                    {
                                        QWidget* draggedWidget = _combatantWidgets.value(draggedCombatant);
                                        int currentIndex = _combatantLayout->indexOf(draggedWidget);
                                        if((currentIndex >= 0) && (currentIndex != index))
                                            _model->moveCombatant(index, currentIndex);
                                    }

                                    if(membershipChanged)
                                        recreateCombatantWidgets();
                                    else
                                        reorderCombatantWidgets();
                                }
                            }
                        }
                        dropEvent->accept();
                        _dragLastTarget = nullptr;
                        return true;
                    }
                }
            }
        }
    }

    return CampaignObjectFrame::eventFilter(obj, event);
}

void BattleFrame::resizeEvent(QResizeEvent *event)
{
    limitInitiativeWidth();
    fitViewToMapRect();
    QFrame::resizeEvent(event);
}

void BattleFrame::limitInitiativeWidth()
{
    if((ui->layoutWidget->isHidden()) || (ui->splitter->count() < 2))
        return;

    const int totalWidth = ui->splitter->width() - ui->splitter->handleWidth();
    if(totalWidth <= 0)
        return;

    // Rows wider than the list scroll sideways, so only the header row limits how narrow it can be
    const int minimumWidth = ui->layoutWidget->minimumSizeHint().width();
    const int maximumWidth = qMax(minimumWidth, qRound(INITIATIVE_MAX_WIDTH_FRACTION * static_cast<qreal>(totalWidth)));

    QList<int> sizes = ui->splitter->sizes();
    if(sizes.at(1) <= maximumWidth)
        return;

    sizes[1] = maximumWidth;
    sizes[0] = qMax(0, totalWidth - maximumWidth);
    ui->splitter->setSizes(sizes);
}

void BattleFrame::showEvent(QShowEvent *event)
{
    Q_UNUSED(event);
    qDebug() << "[Battle Frame] shown (" << isVisible() << ")";
    limitInitiativeWidth();
    fitViewToMapRect();

    QScreen* primary = QGuiApplication::primaryScreen();
    if(!primary)
        return;

    if(_targetSize.isEmpty())
        _targetSize = (QSizeF(primary->availableSize()) * primary->devicePixelRatio()).toSize();

    if(_targetLabelSize.isEmpty())
        _targetLabelSize = (QSizeF(primary->availableSize()) * primary->devicePixelRatio()).toSize();
}

void BattleFrame::updateCombatantVisibility()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to update combatant visibility, no battle model is set!";
        return;
    }

    setCombatantVisibility(_model->getShowAlive(), _model->getShowDead());
}

void BattleFrame::updateMap()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to update the map, no battle model is set!";
        return;
    }

    _isVideo = false;

    _model->getLayerScene().initializeLayers();

    qDebug() << "[Battle Frame] Initializing battle map image";
    _model->getLayerScene().dmInitialize(_scene);
    // Update all effect highlights
    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        if(tokenLayer)
            tokenLayer->refreshEffects();
    }

    _mapDrawer->setScene(&_model->getLayerScene());

    initializeMarkers();
}

void BattleFrame::handleContextMenu(BattleDialogModelCombatant* combatant, const QPoint& position)
{
    if(!combatant)
        return;

    qDebug() << "[Battle Frame] context menu opened for " << combatant->getName() << " at " << position.x() << "x" << position.y();

    _contextMenuCombatant = combatant;

    QMenu* contextMenu = new QMenu(ui->scrollArea);

    QAction* activateItem = new QAction(QString("Activate"), contextMenu);
    connect(activateItem, SIGNAL(triggered()), this, SLOT(activateCombatant()));
    contextMenu->addAction(activateItem);

    QAction* removeItem = new QAction(QString("Remove"), contextMenu);
    connect(removeItem, SIGNAL(triggered()), this, SLOT(removeCombatant()));
    contextMenu->addAction(removeItem);

    if(_contextMenuCombatant->getLinkedObject() == nullptr)
    {
        QAction* linkItem = new QAction(QString("Link Item..."), contextMenu);
        connect(linkItem, SIGNAL(triggered()), this, SLOT(itemLink()));
        contextMenu->addAction(linkItem);
    }
    else
    {
        QAction* unlinkItem = new QAction(QString("Unlink Item"), contextMenu);
        connect(unlinkItem, SIGNAL(triggered()), this, SLOT(itemUnlink()));
        contextMenu->addAction(unlinkItem);
    }

    if((_model) && (_model->getLayerScene().layerCount(DMHelper::LayerType_Tokens) > 1))
    {
        QAction* shiftItem = new QAction(QString("Change Layer..."), contextMenu);
        connect(shiftItem, SIGNAL(triggered()), this, SLOT(changeCombatantLayer()));
        contextMenu->addAction(shiftItem);
    }

    contextMenu->addSeparator();

    QAction* damageItem = new QAction(QString("Damage..."), contextMenu);
    connect(damageItem, SIGNAL(triggered()), this, SLOT(damageCombatant()));
    contextMenu->addAction(damageItem);

    QAction* healItem = new QAction(QString("Heal..."), contextMenu);
    connect(healItem, SIGNAL(triggered()), this, SLOT(healCombatant()));
    contextMenu->addAction(healItem);

    QAction* editConditionsItem = new QAction(QString("Edit Conditions..."), contextMenu);
    connect(editConditionsItem, SIGNAL(triggered()), this, SLOT(editSelectedCombatantConditions()));
    contextMenu->addAction(editConditionsItem);

    Campaign* campaign = _battle ? dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign)) : nullptr;
    if((campaign) && (campaign->getRuleset().getMovementType() == DMHelper::MovementType_Distance))
    {
        const QList<BattleDialogModelCombatant*> movementTargets = getContextMenuCombatants(_contextMenuCombatant);
        const QList<MovementModeHelper::MovementModeValue> commonModes = MovementModeHelper::intersectMovementModes(movementTargets);
        if(!movementTargets.isEmpty())
        {
            QMenu* movementMenu = contextMenu->addMenu(QStringLiteral("Movement Mode"));

            QActionGroup* movementGroup = new QActionGroup(movementMenu);
            movementGroup->setExclusive(true);

            bool sameMode = true;
            QString checkedMode;
            for(int i = 0; i < movementTargets.count(); ++i)
            {
                BattleDialogModelCombatant* target = movementTargets.at(i);
                const QString effectiveMode = MovementModeHelper::effectiveMovementModeKey(target, MovementModeHelper::getMovementModes(target));
                if(i == 0)
                    checkedMode = effectiveMode;
                else if(effectiveMode != checkedMode)
                    sameMode = false;
            }

            for(const MovementModeHelper::MovementModeValue& mode : commonModes)
            {
                QAction* modeAction = new QAction(QStringLiteral("%1 (%2 ft.)").arg(mode.label).arg(mode.speedFt), movementMenu);
                modeAction->setCheckable(true);
                modeAction->setChecked(sameMode && (checkedMode == mode.key));
                movementGroup->addAction(modeAction);
                connect(modeAction, &QAction::triggered, this, [movementTargets, selectedKey = mode.key]() {
                    for(BattleDialogModelCombatant* target : movementTargets)
                    {
                        if(!target)
                            continue;

                        const QList<MovementModeHelper::MovementModeValue> targetModes = MovementModeHelper::getMovementModes(target);
                        if(MovementModeHelper::hasMovementMode(targetModes, selectedKey))
                        {
                            target->setSelectedMovementMode(selectedKey);
                            target->clearCustomMovementSpeedFt();
                        }
                    }
                });
                movementMenu->addAction(modeAction);
            }

            if(!commonModes.isEmpty())
                movementMenu->addSeparator();

            QAction* customAction = new QAction(QStringLiteral("Custom..."), movementMenu);
            connect(customAction, &QAction::triggered, this, [this, movementTargets]() {
                if(movementTargets.isEmpty())
                    return;

                int initialValue = movementTargets.first()->getCustomMovementSpeedFt();
                if(initialValue <= 0)
                    initialValue = qMax(MovementModeHelper::CustomMovementMinSpeed, MovementModeHelper::effectiveMovementSpeedFt(movementTargets.first()));

                bool ok = false;
                const int customSpeed = QInputDialog::getInt(this,
                                                             QStringLiteral("Custom Movement Speed"),
                                                             QStringLiteral("Movement speed (ft.):"),
                                                             initialValue,
                                                             MovementModeHelper::CustomMovementMinSpeed,
                                                             MovementModeHelper::CustomMovementMaxSpeed,
                                                             1,
                                                             &ok);
                if(!ok)
                    return;

                for(BattleDialogModelCombatant* target : movementTargets)
                {
                    if(!target)
                        continue;

                    target->setCustomMovementSpeedFt(customSpeed);
                    target->setSelectedMovementMode(QStringLiteral("custom"));
                }
            });
            movementMenu->addAction(customAction);
        }
    }

    {
        QList<BattleDialogModelCombatant*> sizeTargets;
        for(BattleDialogModelCombatant* target : getContextMenuCombatants(_contextMenuCombatant))
        {
            if((target) && (target->getCombatantType() != DMHelper::CombatantType_InitiativeEvent))
                sizeTargets.append(target);
        }

        if(!sizeTargets.isEmpty())
        {
            QMenu* sizeMenu = contextMenu->addMenu(QStringLiteral("Size"));
            QActionGroup* sizeGroup = new QActionGroup(sizeMenu);
            sizeGroup->setExclusive(true);

            const int currentSize = sizeTargets.first()->getSizeCategory();
            bool sameSize = true;
            for(BattleDialogModelCombatant* target : sizeTargets)
            {
                if(target->getSizeCategory() != currentSize)
                    sameSize = false;
            }

            for(int sizeCategory = DMHelper::CombatantSize_Tiny; sizeCategory <= DMHelper::CombatantSize_Colossal; ++sizeCategory)
            {
                QAction* sizeAction = new QAction(MonsterClassv2::convertCategoryToSize(sizeCategory), sizeMenu);
                sizeAction->setCheckable(true);
                sizeAction->setChecked(sameSize && (currentSize == sizeCategory));
                sizeGroup->addAction(sizeAction);
                connect(sizeAction, &QAction::triggered, this, [sizeTargets, sizeCategory]() {
                    for(BattleDialogModelCombatant* target : sizeTargets)
                        target->setSizeCategoryOverride(sizeCategory);
                });
                sizeMenu->addAction(sizeAction);
            }
        }
    }

    contextMenu->addSeparator();

    // Determine visibility/known state of relevant combatants for conditional menu items
    {
        bool anyVisible = false;
        bool anyHidden = false;
        bool anyKnown = false;
        bool anyUnknown = false;

        QList<QGraphicsItem*> selected = _scene->selectedItems();
        QGraphicsItem* currentItem = getItemFromCombatant(_contextMenuCombatant);
        if((selected.count() > 0) && (currentItem) && (selected.contains(currentItem)))
        {
            foreach(QGraphicsItem* graphicsItem, selected)
            {
                BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
                if(c)
                {
                    if(c->getShown()) anyVisible = true; else anyHidden = true;
                    if(c->getKnown()) anyKnown = true; else anyUnknown = true;
                }
            }
        }
        else
        {
            if(_contextMenuCombatant->getShown()) anyVisible = true; else anyHidden = true;
            if(_contextMenuCombatant->getKnown()) anyKnown = true; else anyUnknown = true;
        }

        if(anyVisible)
        {
            QAction* hideSelectedItem = new QAction(QString("Mark Invisible"), contextMenu);
            connect(hideSelectedItem, SIGNAL(triggered()), this, SLOT(hideSelectedCombatant()));
            contextMenu->addAction(hideSelectedItem);
        }

        if(anyHidden)
        {
            QAction* unhideSelectedItem = new QAction(QString("Mark Visible"), contextMenu);
            connect(unhideSelectedItem, SIGNAL(triggered()), this, SLOT(unhideSelectedCombatant()));
            contextMenu->addAction(unhideSelectedItem);
        }

        if(anyKnown)
        {
            QAction* unknowSelectedItem = new QAction(QString("Mark Unknown"), contextMenu);
            connect(unknowSelectedItem, SIGNAL(triggered()), this, SLOT(unknowSelectedCombatant()));
            contextMenu->addAction(unknowSelectedItem);
        }

        if(anyUnknown)
        {
            QAction* knowSelectedItem = new QAction(QString("Mark Known"), contextMenu);
            connect(knowSelectedItem, SIGNAL(triggered()), this, SLOT(knowSelectedCombatant()));
            contextMenu->addAction(knowSelectedItem);
        }
    }

    // Rename and token actions
    {
        BattleDialogModelMonsterBase* monsterBase = dynamic_cast<BattleDialogModelMonsterBase*>(_contextMenuCombatant);
        BattleDialogModelMonsterClass* monster = dynamic_cast<BattleDialogModelMonsterClass*>(_contextMenuCombatant);
        BattleDialogModelCharacter* characterCombatant = dynamic_cast<BattleDialogModelCharacter*>(_contextMenuCombatant);

        if((monsterBase) || (monster) || (characterCombatant))
            contextMenu->addSeparator();

        if(monsterBase)
        {
            QAction* renameItem = new QAction(QString("Rename..."), contextMenu);
            connect(renameItem, &QAction::triggered, this, [this, monsterBase]() {
                bool ok = false;
                QString newName = QInputDialog::getText(this, tr("Rename Combatant"), tr("Combatant name:"), QLineEdit::Normal, monsterBase->getName(), &ok);
                if((ok) && (!newName.isEmpty()))
                    monsterBase->setMonsterName(newName);
            });
            contextMenu->addAction(renameItem);
        }

        if((monster) && (monster->getMonsterClass()))
        {
            // Parented to the menu - QMenu::addMenu(QMenu*) does not take ownership
            QMenu* tokenMenu = new QMenu(QString("Select Token..."), contextMenu);

            QStringList iconList = monster->getMonsterClass()->getIconList();
            for(int i = 0; i < iconList.count(); ++i)
            {
                QAction* tokenAction = new QAction(iconList.at(i), tokenMenu);
                connect(tokenAction, &QAction::triggered, this, [this, i, monster](){handleChangeMonsterToken(monster, i);});
                tokenMenu->addAction(tokenAction);
            }

            QAction* customAction = new QAction(QString("Custom..."), tokenMenu);
            connect(customAction, &QAction::triggered, this, [this, monster](){handleChangeMonsterTokenCustom(monster);});
            tokenMenu->addAction(customAction);

            contextMenu->addMenu(tokenMenu);
        }

        if((characterCombatant) && (characterCombatant->getCharacter()))
        {
            QMenu* tokenMenu = new QMenu(QString("Select Token..."), contextMenu);

            QStringList iconList = characterCombatant->getCharacter()->getIconList();
            for(int i = 0; i < iconList.count(); ++i)
            {
                QAction* tokenAction = new QAction(QFileInfo(iconList.at(i)).fileName(), tokenMenu);
                connect(tokenAction, &QAction::triggered, this, [this, i, characterCombatant](){handleChangeCharacterToken(characterCombatant, i);});
                tokenMenu->addAction(tokenAction);
            }

            QAction* customAction = new QAction(QString("Custom..."), tokenMenu);
            connect(customAction, &QAction::triggered, this, [this, characterCombatant](){handleChangeCharacterTokenCustom(characterCombatant);});
            tokenMenu->addAction(customAction);

            contextMenu->addMenu(tokenMenu);
        }
    }

    // Group/Ungroup actions
    contextMenu->addSeparator();

    {
        QList<QGraphicsItem*> selected = _scene->selectedItems();

        // Count selected combatants for "Group Selected" option
        int selectedCombatantCount = 0;
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
            if(c)
                ++selectedCombatantCount;
        }

        if((selectedCombatantCount >= 1) || (_contextMenuCombatant != nullptr))
        {
            QAction* groupItem = new QAction(QString("Group Selected..."), contextMenu);
            connect(groupItem, SIGNAL(triggered()), this, SLOT(groupSelectedCombatants()));
            contextMenu->addAction(groupItem);
        }

        // If combatant is in a group, offer to remove from group
        if(!_contextMenuCombatant->getGroupId().isNull())
        {
            QAction* removeFromGroupItem = new QAction(QString("Remove from Group"), contextMenu);
            connect(removeFromGroupItem, SIGNAL(triggered()), this, SLOT(removeFromGroup()));
            contextMenu->addAction(removeFromGroupItem);

            QAction* ungroupItem = new QAction(QString("Ungroup All"), contextMenu);
            connect(ungroupItem, SIGNAL(triggered()), this, SLOT(ungroupSelectedCombatants()));
            contextMenu->addAction(ungroupItem);
        }
    }

    contextMenu->exec(position);
    delete contextMenu;

    _contextMenuCombatant = nullptr;
}

void BattleFrame::handleGroupContextMenu(BattleDialogModelCombatantGroup* group, const QPoint& position)
{
    if(!group || !_model)
        return;

    QMenu* contextMenu = new QMenu(ui->scrollArea);

    QAction* renameItem = new QAction(QString("Rename Group..."), contextMenu);
    connect(renameItem, &QAction::triggered, this, [this, group]() {
        bool ok;
        QString newName = QInputDialog::getText(this, tr("Rename Group"), tr("Group name:"), QLineEdit::Normal, group->getName(), &ok);
        if(ok && !newName.isEmpty())
            group->setName(newName);
    });
    contextMenu->addAction(renameItem);

    QAction* ungroupItem = new QAction(QString("Ungroup"), contextMenu);
    connect(ungroupItem, &QAction::triggered, this, [this, group]() {
        _model->ungroupCombatants(group->getId());
        recreateCombatantWidgets();
    });
    contextMenu->addAction(ungroupItem);

    contextMenu->exec(position);
    delete contextMenu;
}

void BattleFrame::handleGroupClicked(CombatantGroupWidget* groupWidget)
{
    if(!groupWidget || !_model)
        return;

    // Clear existing selection, then select all group members
    setUniqueSelection(nullptr);

    QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
    for(CombatantWidget* member : members)
    {
        BattleDialogModelCombatant* combatant = member ? member->getCombatant() : nullptr;
        if(combatant)
            setSelectedCombatant(combatant);
    }
}

void BattleFrame::showStatistics()
{
    if((_model) && (_logger))
    {
        BattleDialogLogView logView(*_model, *_logger);
        logView.exec();
    }
}

void BattleFrame::layerSelected(int selected)
{
    if(_model)
        _model->getLayerScene().setSelectedLayerIndex(selected);
}

void BattleFrame::publishClicked(bool checked)
{
    if((!_model) || ((_isPublishing == checked) && (_renderer) && (_renderer->getObject() == _battle)))
        return;

    // Drop an old renderer first. It is detached before the player's window lets it go, so its deactivation is not
    // taken as another entry taking over the player's window.
    if((checked) && (_renderer))
    {
        rendererDeactivated();
        emit registerRenderer(nullptr);
    }

    _isPublishing = checked;
    if(_cameraRect)
        _cameraRect->setPublishing(_isPublishing);

    if(_isPublishing)
    {
        PublishGLBattleRenderer* newRenderer;
        if(_isVideo)
            newRenderer = new PublishGLBattleVideoRenderer(_model);
        else
            newRenderer = new PublishGLBattleImageRenderer(_model);

        rendererActivated(newRenderer);
        emit registerRenderer(newRenderer);
        emit showPublishWindow();
    }
    else
    {
        emit registerRenderer(nullptr);
    }
}

void BattleFrame::setRotation(int rotation)
{
    if(_rotation == rotation)
        return;

    _rotation = rotation;

    if(_renderer)
        _renderer->setRotation(_rotation);
}

void BattleFrame::setBackgroundColor(const QColor& color)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set the background color, no battle model is set!";
        return;
    }

    _model->setBackgroundColor(color);
}

void BattleFrame::editLayers()
{
    if(!_model)
        return;

    LayersEditDialog dlg(_model->getLayerScene(), _model);
    dlg.setUndoStack(getBattleUndoStack());
    dlg.resize(width() * 9 / 10, height() * 9 / 10);
    dlg.exec();

    emit setLayers(_model->getLayerScene().getLayers(), _model->getLayerScene().getSelectedLayerIndex());
}

/*
void BattleFrame::handleEffectChanged(QGraphicsItem* effectItem)
{
    Q_UNUSED(effectItem);
}
*/

/*
void BattleFrame::handleCombatantMoved(BattleDialogModelObject* object)
{
    Q_UNUSED(object);
    return;
}
*/

void BattleFrame::handleCombatantSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QGraphicsPixmapItem* item = getItemFromCombatant(combatant);
    if(!item)
        return;
    
    CombatantWidget* widget = _combatantWidgets.value(combatant, nullptr);
    if(!widget)
        return;

    item->setSelected(combatant->getSelected());
    widget->setSelected(combatant->getSelected());
}

void BattleFrame::handleCombatantHover(BattleDialogModelCombatant* combatant, bool hover)
{
    if(!combatant)
        return;
    
    CombatantWidget* widget = _combatantWidgets.value(combatant, nullptr);
    if(!widget)
        return;

    widget->setHover(hover);
}

void BattleFrame::handleCombatantActivate(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    qDebug() << "[Battle Frame] activating combatant " << combatant->getName();
    setActiveCombatant(combatant);
}

void BattleFrame::handleCombatantRemove(BattleDialogModelCombatant* combatant)
{
    if((!_model) || (!combatant))
        return;

    removeRollover();

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    QList<BattleDialogModelCombatant*> combatantsToRemove;
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        combatantsToRemove.append(combatant);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* selectedCombatant = getCombatantFromItem(graphicsItem);
            if((selectedCombatant) && (!combatantsToRemove.contains(selectedCombatant)))
                combatantsToRemove.append(selectedCombatant);
        }
    }

    if(combatantsToRemove.isEmpty())
        return;

    const bool isBatchRemoval = combatantsToRemove.count() > 1;
    BattleDialogModelCombatant* activeCombatant = _model->getActiveCombatant();
    if((isBatchRemoval) && (activeCombatant) && (combatantsToRemove.contains(activeCombatant)))
    {
        BattleDialogModelCombatant* nextActiveCombatant = nullptr;
        if(_model->getCombatantCount() > combatantsToRemove.count())
        {
            nextActiveCombatant = getNextCombatant(activeCombatant);
            int remainingAttempts = _model->getCombatantCount();
            while((nextActiveCombatant) &&
                  (combatantsToRemove.contains(nextActiveCombatant)) &&
                  (--remainingAttempts > 0))
            {
                nextActiveCombatant = getNextCombatant(nextActiveCombatant);
            }
        }

        if((!nextActiveCombatant) || (combatantsToRemove.contains(nextActiveCombatant)))
            _model->setActiveCombatant(nullptr);
        else
            setActiveCombatant(nextActiveCombatant);
    }

    // Tokens and initiative events are removed as one undo step and kept by it
    QList<BattleDialogModelObject*> undoableRemovals;
    for(BattleDialogModelCombatant* selectedCombatant : std::as_const(combatantsToRemove))
    {
        // The single removal of the active token hands the turn on, like removeSingleCombatant
        if((!isBatchRemoval) && (selectedCombatant == _model->getActiveCombatant()))
        {
            if(_model->getCombatantCount() <= 1)
                _model->setActiveCombatant(nullptr);
            else
                next();
        }

        detachAndDeleteCombatantWidget(selectedCombatant);
        undoableRemovals.append(selectedCombatant);
    }

    removeObjectsUndoable(undoableRemovals);

    // Rebuild the tracker after every removal, not just initiative events:
    // removing a grouped combatant can leave the group widget referencing a
    // stale/empty group, and the model list index used elsewhere for lookups
    // shifts after any removal.
    recreateCombatantWidgets();

    emitLairActionsState();
}

void BattleFrame::handleCombatantAdded(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    connect(combatant, &BattleDialogModelCombatant::combatantSelected, this, &BattleFrame::handleCombatantSelected);
    connect(combatant, &BattleDialogModelCombatant::visibilityChanged, this, [this, combatant](){ this->handleCombatantVisibilityChanged(combatant); });
    seedLoggedHitPoints(combatant);
    connectCombatWatch(combatant);
}

void BattleFrame::handleCombatantRemoved(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // Combatants can also be removed by the model (e.g. with their token layer), so drop the widget here too.
    // Harmless for the frame's own removal path, which has already detached it.
    detachAndDeleteCombatantWidget(combatant);
    combatant->disconnect(this);
    _loggedHitPoints.remove(combatant->getID());
}

void BattleFrame::handleCombatantVisibilityChanged(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QGraphicsItem* item = getItemFromCombatant(combatant);
    applyCombatantVisualState(item, combatant);
    updateCombatantWidget(combatant);
}

void BattleFrame::handleCombatantDamage(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    CombatActionScope combatAction(this, tr("Damage"));
    int damage = QInputDialog::getInt(this, QString("Damage Combatant(s)"), QString("Please enter the amount of damage to be done: "));

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        applyCombatantHPChange(combatant, -damage);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            applyCombatantHPChange(getCombatantFromItem(graphicsItem), -damage);
        }
    }
}

void BattleFrame::handleCombatantHeal(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    CombatActionScope combatAction(this, tr("Heal"));
    int heal = QInputDialog::getInt(this, QString("Heal Combatant(s)"), QString("Please enter the amount of healing to be applied: "));

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        applyCombatantHPChange(combatant, heal);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            applyCombatantHPChange(getCombatantFromItem(graphicsItem), heal);
        }
    }
}

void BattleFrame::handleCombatantEditConditions(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    editCombatantConditions(getContextMenuCombatants(combatant));
}

void BattleFrame::handleCombatantHideSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        combatant->setShown(false);
        applyCombatantVisualState(currentItem, combatant);
        updateCombatantWidget(combatant);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
            if(c)
            {
                c->setShown(false);
                applyCombatantVisualState(graphicsItem, c);
                updateCombatantWidget(c);
            }
        }
    }
}

void BattleFrame::handleCombatantUnhideSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        combatant->setShown(true);
        applyCombatantVisualState(currentItem, combatant);
        updateCombatantWidget(combatant);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
            if(c)
            {
                c->setShown(true);
                applyCombatantVisualState(graphicsItem, c);
                updateCombatantWidget(c);
            }
        }
    }
}

void BattleFrame::handleCombatantKnowSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        combatant->setKnown(true);
        applyCombatantVisualState(currentItem, combatant);
        updateCombatantWidget(combatant);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
            if(c)
            {
                c->setKnown(true);
                applyCombatantVisualState(graphicsItem, c);
                updateCombatantWidget(c);
            }
        }
    }
}

void BattleFrame::handleCombatantUnknowSelected(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        combatant->setKnown(false);
        applyCombatantVisualState(currentItem, combatant);
        updateCombatantWidget(combatant);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
            if(c)
            {
                c->setKnown(false);
                applyCombatantVisualState(graphicsItem, c);
                updateCombatantWidget(c);
            }
        }
    }
}

void BattleFrame::handleChangeMonsterToken(BattleDialogModelMonsterClass* monster, int iconIndex)
{
    if(!monster)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(monster);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        monster->setIconIndex(iconIndex);
    }
    else
    {
        MonsterClassv2* selectedClass = monster->getMonsterClass();
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelMonsterClass* itemMonster = dynamic_cast<BattleDialogModelMonsterClass*>(getCombatantFromItem(graphicsItem));
            if((itemMonster) && (itemMonster->getMonsterClass() == selectedClass))
                itemMonster->setIconIndex(iconIndex);
        }
    }
}

void BattleFrame::handleChangeMonsterTokenCustom(BattleDialogModelMonsterClass* monster)
{
    if(!monster)
        return;

    QString filename = QFileDialog::getOpenFileName(nullptr, QString("Select monster token..."));
    if(filename.isEmpty())
        return;

    if(!QImageReader(filename).canRead())
    {
        qDebug() << "[BattleFrame] handleChangeMonsterTokenCustom: " << filename << " is not a valid image file.";
        return;
    }

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(monster);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        monster->setIconFile(filename);
    }
    else
    {
        MonsterClassv2* selectedClass = monster->getMonsterClass();
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelMonsterClass* itemMonster = dynamic_cast<BattleDialogModelMonsterClass*>(getCombatantFromItem(graphicsItem));
            if((itemMonster) && (itemMonster->getMonsterClass() == selectedClass))
                itemMonster->setIconFile(filename);
        }
    }
}

void BattleFrame::handleChangeCharacterToken(BattleDialogModelCharacter* character, int iconIndex)
{
    if(!character)
        return;

    character->setIconIndex(iconIndex);
}

void BattleFrame::handleChangeCharacterTokenCustom(BattleDialogModelCharacter* character)
{
    if(!character)
        return;

    QString filename = QFileDialog::getOpenFileName(nullptr, QString("Select character token..."));
    if(filename.isEmpty())
        return;

    if(!QImageReader(filename).canRead())
    {
        qDebug() << "[BattleFrame] handleChangeCharacterTokenCustom: " << filename << " is not a valid image file.";
        return;
    }

    character->setIconFile(filename);
}

void BattleFrame::handleApplyEffect(QGraphicsItem* effect)
{
    if((!effect) || (!_model))
        return;

    QList<BattleDialogModelCombatant*> affectedCombatantList;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                QGraphicsPixmapItem* item = dynamic_cast<QGraphicsPixmapItem*>(tokenLayer->getCombatantItem(combatant));
                if((item) && (isItemInEffect(item, effect)))
                    affectedCombatantList.append(combatant);
            }
        }
    }

    if(affectedCombatantList.isEmpty())
    {
        DMHMessageBox::information(this, QString("Apply Effect"), QString("No target combatants were found for the selected effect."));
        return;
    }

    BattleDialogModelEffect* finalEffect = BattleDialogModelEffect::getFinalEffect(BattleDialogModelEffect::getEffectFromItem(effect));

    DiceRollDialogCombatants* dlg = new DiceRollDialogCombatants(Dice(1, 20, 0), affectedCombatantList, 15, this);
    connect(dlg, SIGNAL(selectCombatant(BattleDialogModelCombatant*)), this, SLOT(setSelectedCombatant(BattleDialogModelCombatant*)));
    connect(dlg, SIGNAL(combatantChanged(BattleDialogModelCombatant*)), this, SLOT(updateCombatantWidget(BattleDialogModelCombatant*)));
    connect(dlg, SIGNAL(hitPointsChanged(BattleDialogModelCombatant*, int)), this, SLOT(updateCombatantVisibility()));
    connect(dlg, SIGNAL(hitPointsChanged(BattleDialogModelCombatant*, int)), this, SLOT(registerCombatantDamage(BattleDialogModelCombatant*, int)));
    QPointer<BattleDialogModelEffect> effectToRemove(finalEffect);
    connect(dlg, &DiceRollDialogCombatants::removeEffect, this, [this, effectToRemove]()
    {
        if(effectToRemove)
            this->removeObjectsUndoable({effectToRemove.data()});
    });

    if((finalEffect) && (Spellbook::Instance()) && (Spellbook::Instance()->exists(finalEffect->objectName())))
    {
        Spellv2* spell = Spellbook::Instance()->getSpell(finalEffect->objectName());
        if(spell)
        {
            dlg->setConditions(spell->getEffectConditionList());
        }
    }

    dlg->resize(width() * 3 / 4, height() * 3 / 4);
    dlg->fireAndForget();
}

void BattleFrame::handleItemLink(BattleDialogModelObject* item)
{
    if((!_model) || (!_scene))
        return;

    SelectCombatantDialog dlg(*_model, item);
    dlg.resize(width() / 2, height() / 2);

    QGraphicsItem* currentItem = _model->getObjectItem(item);
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    if((selected.count() >= 0) && (selected.contains(currentItem)))
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            dlg.addObject(getObjectFromItem(graphicsItem));
        }
    }

    int result = dlg.exec();
    if(result != QDialog::Accepted)
        return;

    BattleDialogModelObject* selectedObject = dlg.getSelectedObject();
    if(!selectedObject)
        return;

    QGraphicsItem* selectedItem = _model->getObjectItem(selectedObject);

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        if((dlg.isCentered()) && (currentItem) && (selectedItem))
            currentItem->setPos(selectedItem->scenePos());

        item->setLinkedObject(selectedObject);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelObject* itemObject = _scene->getFinalObjectFromItem(graphicsItem);
            if((graphicsItem) && (itemObject))
            {
                if((dlg.isCentered()) && (graphicsItem) && (selectedItem))
                    graphicsItem->setPos(selectedItem->scenePos());

                itemObject->setLinkedObject(selectedObject);
            }
        }
    }

}

void BattleFrame::handleItemChangeLayer(BattleDialogModelObject* battleObject)
{
    if((!battleObject) || (!_model))
        return;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    if(tokenLayers.count() <= 1)
        return;

    int currentLayerIndex = 0;
    QGraphicsItem* currentItem = nullptr;
    QStringList tokenLayerNames;
    for(int i = 0; i < tokenLayers.count(); ++i)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(i));
        tokenLayerNames << (tokenLayer ? tokenLayer->getName() : QString(""));
        if((tokenLayer) && (tokenLayer->containsObject(battleObject)))
        {
            currentLayerIndex = i;
            currentItem = tokenLayer->getObjectItem(battleObject);
        }
    }

    SelectItemDialog dlg(tokenLayerNames);
    dlg.setSelectedItem(currentLayerIndex);
    if(dlg.exec() != QDialog::Accepted)
        return;

    LayerTokens* newLayer = dynamic_cast<LayerTokens*>(tokenLayers.at(dlg.getSelectedItem()));
    if(!newLayer)
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<BattleDialogModelObject*> movedObjects;
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        BattleDialogModelCombatant* combatant = dynamic_cast<BattleDialogModelCombatant*>(battleObject);
        if(combatant)
            movedObjects.append(combatant);
        else if(BattleDialogModelEffect* effect = dynamic_cast<BattleDialogModelEffect*>(battleObject))
            movedObjects.append(effect);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelCombatant* combatant = getCombatantFromItem(graphicsItem);
            if(combatant)
                movedObjects.append(combatant);
            else if(BattleDialogModelEffect* effect = BattleDialogModelEffect::getFinalEffect(BattleDialogModelEffect::getEffectFromItem(graphicsItem)))
                movedObjects.append(effect);
        }
    }

    // One step, which moves them (so it records their links first)
    flushAddedObjects();
    UndoBattleChangeLayer* change = new UndoBattleChangeLayer(_model, movedObjects, newLayer);
    if(change->isEmpty())
    {
        delete change;
        return;
    }

    UndoSupport::push(getBattleUndoStack(), change);

    updateHighlights();
    for(BattleDialogModelObject* object : std::as_const(movedObjects))
    {
        BattleDialogModelCombatant* combatant = qobject_cast<BattleDialogModelCombatant*>(object);
        if(!combatant)
            continue;

        if(QGraphicsPixmapItem* newItem = dynamic_cast<QGraphicsPixmapItem*>(newLayer->getCombatantItem(combatant)))
            newItem->setSelected(combatant->getSelected());
        setSingleCombatantVisibility(combatant, _model->getShowAlive(), _model->getShowDead());
    }
}

void BattleFrame::handleItemUnlink(BattleDialogModelObject* item)
{
    if((!_model) || (!item))
        return;

    // if there is no selection or the mouse click was on a different icon than the selection, ignore the selection
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = _model->getObjectItem(item);
    if((selected.count() == 0) || ((currentItem) && (!selected.contains(currentItem))))
    {
        item->setLinkedObject(nullptr);
    }
    else
    {
        foreach(QGraphicsItem* graphicsItem, selected)
        {
            BattleDialogModelObject* itemObject = getObjectFromItem(graphicsItem);
            if(itemObject)
                itemObject->setLinkedObject(nullptr);
        }
    }
}

void BattleFrame::handleItemMouseDown(QGraphicsPixmapItem* item, bool showMovement)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to handle item mouse down, no battle model is set!";
        return;
    }

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        if(layer)
        {
            LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
            if(tokenLayer)
            {
                BattleDialogModelCombatant* combatant = tokenLayer->getCombatantFromItem(item);
                if(combatant)
                {
                    if(showMovement)
                        startMovement(combatant, item, combatant->getSpeed());

                    _selectedCombatant = combatant;

                    CombatantWidget* widget = _combatantWidgets.value(combatant, nullptr);
                    if(widget)
                        ui->scrollArea->ensureWidgetVisible(widget);
                }
            }
        }
    }
}

void BattleFrame::handleItemMoved(QGraphicsPixmapItem* item, bool* result)
{
    Q_UNUSED(result);

    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible handle the item movement, no battle model is set!";
        return;
    }

    updateMovement(_selectedCombatant, item);
}

void BattleFrame::handleItemMouseUp(QGraphicsPixmapItem* item)
{
    Q_UNUSED(item);

    endMovement();
    _selectedCombatant = nullptr;
}

void BattleFrame::handleItemChanged(QGraphicsItem* item)
{
    if((_cameraRect) && (_cameraRect == item))
        updateCameraRect();
}

void BattleFrame::handleItemMouseDoubleClick(QGraphicsPixmapItem* item)
{
    if(!item)
        return;

    BattleDialogModelCombatant* combatant = getCombatantFromItem(item);
    if(!combatant)
        return;
    
    CombatantWidget* widget = _combatantWidgets.value(combatant, nullptr);
    if(!widget)
        return;

    widget->selectCombatant();
}

void BattleFrame::handleMapMousePress(const QPointF& pos)
{
    _mouseDown = true;
    _mouseDownPos = ui->graphicsView->mapFromScene(pos);
    emit mapMoveToggled();
}

void BattleFrame::handleMapMouseMove(const QPointF& pos)
{
    if(!_mouseDown)
        return;

    QPoint viewPos = ui->graphicsView->mapFromScene(pos);
    QPoint delta = _mouseDownPos - viewPos;

    _mouseDown = false;
    if(ui->graphicsView->horizontalScrollBar())
        ui->graphicsView->horizontalScrollBar()->setValue(ui->graphicsView->horizontalScrollBar()->value() + delta.x());
    if(ui->graphicsView->verticalScrollBar())
        ui->graphicsView->verticalScrollBar()->setValue(ui->graphicsView->verticalScrollBar()->value() + delta.y());
    _mouseDown = true;

    _mouseDownPos = viewPos;
}

void BattleFrame::handleMapMouseRelease(const QPointF& pos)
{
    Q_UNUSED(pos);
    _mouseDown = false;
    emit mapMoveToggled();
}

void BattleFrame::handleSceneChanged(const QList<QRectF> &region)
{
    Q_UNUSED(region);

    if((_isPublishing) && (_renderer))
        _renderer->updateRender();
}

void BattleFrame::handleLayersChanged()
{
    if(!_model)
        return;

    // If the map update was delayed due to loading, fix the map rect
    if(_model->getMapRect().isEmpty())
        zoomFit();

    if(_model->getCameraRect().isEmpty())
        setCameraMap();

    emit setLayers(_model->getLayerScene().getLayers(), _model->getLayerScene().getSelectedLayerIndex());
}

void BattleFrame::handleLayerSelected(Layer* layer)
{
    if((!layer) || (!_model))
        return;

    LayerGrid* newGrid = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(layer, DMHelper::LayerType_Grid));
    if(newGrid)
    {
        _scene->setDistanceScale(newGrid->getConfig().getGridScale());
        emit gridConfigChanged(newGrid->getConfig());
    }

    if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_FoWEdit)
    {
        LayerFow* activeLayer = dynamic_cast<LayerFow*>(_model->getLayerScene().getNearest(layer, DMHelper::LayerType_Fow));
        if(activeLayer)
        {
            QList<Layer*> allFows = _model->getLayerScene().getLayers(DMHelper::LayerType_Fow);
            foreach(Layer* l, allFows)
            {
                LayerFow* fowLayer = dynamic_cast<LayerFow*>(l ? l->getFinalLayer() : nullptr);
                if(fowLayer)
                {
                    if(fowLayer == activeLayer)
                        fowLayer->raiseOpacity();
                    else
                        fowLayer->dipOpacity();
                }
            }
        }
    }
}

void BattleFrame::handleDrawToggled(bool enabled)
{
    if(enabled)
    {
        createDrawEngine();

        disconnect(_scene, &BattleDialogGraphicsScene::itemMouseDown, this, &BattleFrame::handleItemMouseDown);
        disconnect(_scene, &BattleDialogGraphicsScene::itemMouseUp, this, &BattleFrame::handleItemMouseUp);
        disconnect(_scene, &BattleDialogGraphicsScene::itemMouseDoubleClick, this, &BattleFrame::handleItemMouseDoubleClick);
        disconnect(_scene, &BattleDialogGraphicsScene::itemMoved, this, &BattleFrame::handleItemMoved);

        connect(_scene, &BattleDialogGraphicsScene::battleMousePress, _drawEngine, &LayerDrawEngine::handleMouseDown);
        connect(_scene, &BattleDialogGraphicsScene::battleMouseMove, _drawEngine, &LayerDrawEngine::handleMouseMoved);
        connect(_scene, &BattleDialogGraphicsScene::battleMouseRelease, _drawEngine, &LayerDrawEngine::handleMouseUp);

        if((_drawEngine) && (_model))
        {
            // Without a drawing layer the engine must not keep the layer of the previous entry
            LayerDraw* drawLayer = dynamic_cast<LayerDraw*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Draw));
            _drawEngine->setDrawLayer(drawLayer);

            _drawEngine->setActive(true);
        }
    }
    else
    {
        disconnect(_scene, &BattleDialogGraphicsScene::battleMousePress, _drawEngine, &LayerDrawEngine::handleMouseDown);
        disconnect(_scene, &BattleDialogGraphicsScene::battleMouseMove, _drawEngine, &LayerDrawEngine::handleMouseMoved);
        disconnect(_scene, &BattleDialogGraphicsScene::battleMouseRelease, _drawEngine, &LayerDrawEngine::handleMouseUp);

        connect(_scene, &BattleDialogGraphicsScene::itemMouseDown, this, &BattleFrame::handleItemMouseDown);
        connect(_scene, &BattleDialogGraphicsScene::itemMouseUp, this, &BattleFrame::handleItemMouseUp);
        connect(_scene, &BattleDialogGraphicsScene::itemMouseDoubleClick, this, &BattleFrame::handleItemMouseDoubleClick);
        connect(_scene, &BattleDialogGraphicsScene::itemMoved, this, &BattleFrame::handleItemMoved);

        if(_drawEngine)
            _drawEngine->setActive(false);
    }
}

void BattleFrame::setDrawSettings(const LayerDrawToolSettings& settings)
{
    createDrawEngine();
    _drawEngine->setToolSettings(settings);
}

void BattleFrame::createDrawEngine()
{
    if(_drawEngine)
        return;

    _drawEngine = new LayerDrawEngine(this);
    _drawEngine->setView(ui->graphicsView);
    connect(_drawEngine, &LayerDrawEngine::cursorChanged, this, [this](const QCursor& cursor) {
        BattleFrameState* currentState = _stateMachine.getCurrentState();
        if(currentState)
            currentState->setCursor(cursor);
    });
    connect(_drawEngine, &LayerDrawEngine::objectAdded, this, &BattleFrame::handleDrawObjectAdded);
    connect(_drawEngine, &LayerDrawEngine::objectsRemoveRequested, this, &BattleFrame::handleDrawObjectsRemoveRequested);
}

void BattleFrame::itemLink()
{
    handleItemLink(_contextMenuCombatant);
}

void BattleFrame::itemUnlink()
{
    handleItemUnlink(_contextMenuCombatant);
}

void BattleFrame::removeCombatant()
{
    handleCombatantRemove(_contextMenuCombatant);
}

void BattleFrame::activateCombatant()
{
    handleCombatantActivate(_contextMenuCombatant);
}

void BattleFrame::changeCombatantLayer()
{
    handleItemChangeLayer(_contextMenuCombatant);
}

void BattleFrame::damageCombatant()
{
    handleCombatantDamage(_contextMenuCombatant);
}

void BattleFrame::healCombatant()
{
    handleCombatantHeal(_contextMenuCombatant);
}

void BattleFrame::editSelectedCombatantConditions()
{
    handleCombatantEditConditions(_contextMenuCombatant);
}

void BattleFrame::hideSelectedCombatant()
{
    handleCombatantHideSelected(_contextMenuCombatant);
}

void BattleFrame::unhideSelectedCombatant()
{
    handleCombatantUnhideSelected(_contextMenuCombatant);
}

void BattleFrame::knowSelectedCombatant()
{
    handleCombatantKnowSelected(_contextMenuCombatant);
}

void BattleFrame::unknowSelectedCombatant()
{
    handleCombatantUnknowSelected(_contextMenuCombatant);
}

void BattleFrame::handleCombatantGroupSelected()
{
    groupSelectedCombatants();
}

void BattleFrame::handleCombatantUngroupSelected(BattleDialogModelCombatant* combatant)
{
    if(!_model || !combatant)
        return;

    QUuid groupId = combatant->getGroupId();
    if(groupId.isNull())
        return;

    _model->ungroupCombatants(groupId);
    recreateCombatantWidgets();
}

void BattleFrame::handleCombatantRemoveFromGroup(BattleDialogModelCombatant* combatant)
{
    if(!_model || !combatant)
        return;

    _model->removeCombatantFromGroup(combatant);
    recreateCombatantWidgets();
}

void BattleFrame::groupSelectedCombatants()
{
    if(!_model || !_scene)
        return;

    QList<BattleDialogModelCombatant*> selectedCombatants;
    QList<QGraphicsItem*> selected = _scene->selectedItems();
    foreach(QGraphicsItem* graphicsItem, selected)
    {
        BattleDialogModelCombatant* c = getCombatantFromItem(graphicsItem);
        if(c)
            selectedCombatants.append(c);
    }

    if((selectedCombatants.isEmpty()) && (_contextMenuCombatant))
        selectedCombatants.append(_contextMenuCombatant);

    if(selectedCombatants.isEmpty())
        return;

    bool ok;
    QString groupName = QInputDialog::getText(this, tr("Group Combatants"), tr("Group name:"), QLineEdit::Normal, QString(), &ok);
    if(!ok || groupName.isEmpty())
        return;

    _model->createGroup(groupName, selectedCombatants);
    _scene->clearSelection();
    recreateCombatantWidgets();
}

void BattleFrame::ungroupSelectedCombatants()
{
    if(!_model || !_contextMenuCombatant)
        return;

    QUuid groupId = _contextMenuCombatant->getGroupId();
    if(groupId.isNull())
        return;

    _model->ungroupCombatants(groupId);
    recreateCombatantWidgets();
}

void BattleFrame::removeFromGroup()
{
    if(!_model || !_contextMenuCombatant)
        return;

    _model->removeCombatantFromGroup(_contextMenuCombatant);
    recreateCombatantWidgets();
}

QList<BattleDialogModelCombatant*> BattleFrame::getContextMenuCombatants(BattleDialogModelCombatant* combatant) const
{
    QList<BattleDialogModelCombatant*> combatants;
    if((!_scene) || (!combatant))
        return combatants;

    QList<QGraphicsItem*> selected = _scene->selectedItems();
    QGraphicsItem* currentItem = getItemFromCombatant(combatant);
    if((selected.count() == 0) || (!currentItem) || (!selected.contains(currentItem)))
    {
        combatants.append(combatant);
        return combatants;
    }

    foreach(QGraphicsItem* graphicsItem, selected)
    {
        BattleDialogModelCombatant* selectedCombatant = getCombatantFromItem(graphicsItem);
        if((selectedCombatant) && (!combatants.contains(selectedCombatant)))
            combatants.append(selectedCombatant);
    }

    if(combatants.isEmpty())
        combatants.append(combatant);

    return combatants;
}

void BattleFrame::editCombatantConditions(const QList<BattleDialogModelCombatant*>& combatants)
{
    if(combatants.isEmpty())
        return;

    CombatActionScope combatAction(this, tr("Edit Conditions"));
    ConditionsEditDialog dlg(this);
    dlg.setConditionList(combatants.first()->getConditionList());
    if(dlg.exec() != QDialog::Accepted)
        return;

    const QStringList conditionList = dlg.getConditionList();
    foreach(BattleDialogModelCombatant* combatant, combatants)
    {
        if(!combatant)
            continue;

        combatant->setConditionList(conditionList);
        updateCombatantIcon(combatant);
        updateCombatantWidget(combatant);
    }
}

void BattleFrame::applyCombatantHPChange(BattleDialogModelCombatant* combatant, int hpChange)
{
    if(!combatant)
        return;

    // hpChange is signed in the legacy convention: positive = healing, negative = damage.
    // RuleHealth::applyDamage uses the opposite convention: positive = damage. Invert.
    if(RuleHealth* health = currentRuleHealth())
        health->applyDamage(combatant, -hpChange);
    else
        combatant->setHitPoints(combatant->getHitPoints() + hpChange);

    updateCombatantWidget(combatant);
    updateCombatantVisibility();

    registerCombatantDamage(combatant, hpChange);
}

void BattleFrame::setSelectedCombatant(BattleDialogModelCombatant* selected)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to select combatant, no battle model is set!";
        return;
    }

    if(!selected)
    {
        setUniqueSelection(nullptr);
        return;
    }
    
    CombatantWidget* combatantWidget = nullptr;
    QGraphicsPixmapItem* selectedItem = nullptr;
    if(selected)
    {
        bool isSelected = selected->getSelected();
        combatantWidget = getWidgetFromCombatant(selected);
        selectedItem = getItemFromCombatant(selected);

        if(combatantWidget)
            combatantWidget->setSelected(!isSelected);

        if(selectedItem)
            selectedItem->setSelected(!isSelected);
    }
}

void BattleFrame::setUniqueSelection(BattleDialogModelCombatant* selected)
{
    if(!_model)
        return;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
            foreach(BattleDialogModelCombatant* combatant, combatants)
            {
                if(combatant)
                    combatant->setSelected(combatant == selected);
            }
        }
    }
}

void BattleFrame::updateCombatantWidget(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;
    
    CombatantWidget* widget = _combatantWidgets.value(combatant);
    if(!widget)
        return;

    widget->updateData();
}

void BattleFrame::updateCombatantIcon(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    QGraphicsPixmapItem* item = getItemFromCombatant(combatant);
    if(!item)
        return;

    QPixmap pix = combatant->getIconPixmap(DMHelper::PixmapSize_Battle);
    if(combatant->hasConditionId(QStringLiteral("unconscious")))
    {
        QImage originalImage = pix.toImage();
        QImage grayscaleImage = originalImage.convertToFormat(QImage::Format_Grayscale8);
        pix = QPixmap::fromImage(grayscaleImage);
    }

    if(Conditions::activeConditions())
        Conditions::activeConditions()->drawConditions(&pix, combatant->getConditionList());
    item->setPixmap(pix);
    item->setOffset(-static_cast<qreal>(pix.width())/2.0, -static_cast<qreal>(pix.height())/2.0);

    QString itemTooltip = QString("<b>") + combatant->getName() + QString("</b>");
    QStringList conditionString = Conditions::getConditionStrings(combatant->getConditionList());
    if(conditionString.count() > 0)
        itemTooltip += QString("<p>") + conditionString.join(QString("<br/>"));
    item->setToolTip(itemTooltip);
}

void BattleFrame::registerCombatantDamage(BattleDialogModelCombatant* combatant, int damage)
{
    // The reported amount is ignored for logging: callers use different sign
    // conventions and several may report the same change. The applied change
    // is measured from the combatant's hit points instead (see below).
    Q_UNUSED(damage);

    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to register combatant damage, no battle model is set!";
        return;
    }

    if(!combatant)
        return;

    // Measure the actually applied change since this combatant was last seen,
    // and always record the new value (even when nothing can be logged), so a
    // change is never counted twice or folded into a later one.
    // appliedDamage > 0 means damage taken. Healing is not logged at all, so it
    // never reduces the healer's "dealt" total.
    const int currentHitPoints = combatant->getHitPoints();
    const int previousHitPoints = _loggedHitPoints.value(combatant->getID(), currentHitPoints);
    _loggedHitPoints.insert(combatant->getID(), currentHitPoints);

    RuleHealth* health = currentRuleHealth();
    const int appliedDamage = ((health) && (health->healthCountsUp())) ? currentHitPoints - previousHitPoints
                                                                         : previousHitPoints - currentHitPoints;

    if(!_model->getActiveCombatant())
        return;

    const bool incapacitated = isCombatantDead(combatant);
    const bool wasUnconscious = combatant->hasConditionId(QStringLiteral("unconscious"));
    if((incapacitated) && (!wasUnconscious))
    {
        combatant->addConditionId(QStringLiteral("unconscious"));
        updateCombatantIcon(combatant);
    }
    else if((!incapacitated) && (wasUnconscious))
    {
        combatant->removeConditionId(QStringLiteral("unconscious"));
        updateCombatantIcon(combatant);
    }

    // The log stores damage as a negative HP change (the long-standing
    // convention BattleDialogLogView and older saved battles use).
    if((_logger) && (appliedDamage > 0))
        _logger->damageDone(_model->getActiveCombatant()->getID(), combatant->getID(), -appliedDamage);
}

void BattleFrame::seedLoggedHitPoints(const BattleDialogModelCombatant* combatant)
{
    if(combatant)
        _loggedHitPoints.insert(combatant->getID(), combatant->getHitPoints());
}

void BattleFrame::addMonsterFinished(CombatantDialog* combatantDlg, int result)
{
    if((_battle) && (_model) && (result == QDialog::Accepted))
    {
        MonsterClassv2* monsterClass = combatantDlg->getMonsterClass();
        if(monsterClass == nullptr)
        {
            qDebug() << "[Battle Frame] ... invalid/unknown monster class found - not able to add monster combatant";
        }
        else
        {
            QString baseName = combatantDlg->getName();
            int monsterCount = combatantDlg->getCount();
            int localInitiative = combatantDlg->getInitiative().toInt();

            qreal sizeFactor = 0.0;
            bool conversionResult = false;
            sizeFactor = combatantDlg->getSizeFactor().toDouble(&conversionResult);
            if(!conversionResult)
                sizeFactor = 0.0;

            qreal multipleShift = _model->getLayerScene().getScale() / 10.0;
            QPointF multiplePos(multipleShift, multipleShift);
            qDebug() << "[Battle Dialog Manager] ... adding " << monsterCount << " monsters of name " << baseName;
            QPointF combatantPos = viewportCenter();

            // Numbering carries on from monsters of the same name already in the battle, so a second batch of giant
            // rats doesn't repeat "Giant Rat#1". A single monster keeps the plain name when it's the first of its name.
            const int firstNumber = highestMonsterNumber(_model, baseName) + 1;
            const bool numbered = (monsterCount > 1) || (firstNumber > 1);

            for(int i = 0; i < monsterCount; ++i)
            {
                BattleDialogModelMonsterClass* monster = new BattleDialogModelMonsterClass(monsterClass);
                monster->setMonsterName(numbered ? (baseName + QString(MONSTER_NUMBER_SEPARATOR) + QString::number(firstNumber + i)) : baseName);
                int hitPoints = combatantDlg->getCombatantHitPoints();
                monster->setHitPoints(hitPoints);
                monster->setMonsterMaxHP(hitPoints);
                if(combatantDlg->isRandomInitiative())
                {
                    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
                    RuleInitiative* ruleInitiative = (campaign) ? campaign->getRuleset().getRuleInitiative() : nullptr;
                    monster->setInitiative((ruleInitiative) ? ruleInitiative->rollInitiativeFor(monster) : Dice::d20());
                }
                else
                {
                    monster->setInitiative(localInitiative);
                }
                monster->setKnown(combatantDlg->isKnown());
                monster->setShown(combatantDlg->isShown());
                monster->setSizeFactor(sizeFactor);
                monster->setPosition(combatantPos + (multiplePos * i));

                if(!combatantDlg->getIconFile().isEmpty())
                    monster->setIconFile(combatantDlg->getIconFile());
                else
                    monster->setIconIndex(combatantDlg->getIconIndex());

                addCombatant(monster, combatantDlg->getLayer());
            }

            if(combatantDlg->isSortInitiative())
                _model->sortCombatants();

            recreateCombatantWidgets();
        }
    }

    combatantDlg->deleteLater();
}

void BattleFrame::copyMonsters()
{
    _copyList.clear();
    QList<QGraphicsItem*> selected = _scene->selectedItems();

    for(int i = 0; i < selected.count(); ++i)
    {
        QGraphicsPixmapItem* item = dynamic_cast<QGraphicsPixmapItem*>(selected.at(i));
        if(item)
        {
            BattleDialogModelCombatant* combatant = getCombatantFromItem(item);
            if((combatant) && (combatant->getCombatantType() == DMHelper::CombatantType_Monster))
                _copyList.append(combatant);
        }
    }
}

void BattleFrame::clearCopy()
{
    _copyList.clear();
}

void BattleFrame::pasteMonsters()
{
    if(_copyList.count() == 0)
        return;

    // Need this because changing the combatant list clears the copy list to avoid issues
    QList<BattleDialogModelCombatant*> copyListBackup = _copyList;

    // Go through the copied monsters and find their rectangle
    QRectF monsterRect(_copyList.at(0)->getPosition(), QSizeF(0, 0));
    for(int i = 1; i < _copyList.count(); ++i)
    {
        monsterRect.setTop(qMin(monsterRect.top(), _copyList.at(i)->getPosition().y()));
        monsterRect.setLeft(qMin(monsterRect.left(), _copyList.at(i)->getPosition().x()));
        monsterRect.setBottom(qMax(monsterRect.bottom(), _copyList.at(i)->getPosition().y()));
        monsterRect.setRight(qMax(monsterRect.right(), _copyList.at(i)->getPosition().x()));
    }
    QPointF combatantPos = viewportCenter();

    QList<BattleDialogModelCombatant*> newCombatants;
    for(int i = 0; i < _copyList.count(); ++i)
    {
        BattleDialogModelCombatant* newCombatant = _copyList.at(i)->clone();
        newCombatant->setPosition(combatantPos + _copyList.at(i)->getPosition() - monsterRect.center());
        newCombatants.append(newCombatant);
    }
    addCombatants(newCombatants);
    recreateCombatantWidgets();

    _copyList = copyListBackup;
}

void BattleFrame::updateHighlights()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to update highlights, no battle model is set!";
        return;
    }

    if(_activePixmap)
    {
        BattleDialogModelCombatant* active = _model->getActiveCombatant();
        if(QGraphicsPixmapItem* item = getItemFromCombatant(active))
        {
            if(active)
            {
                qreal combatantScale = static_cast<qreal>(active->getLayer() ? active->getLayer()->getScale() : DMHelper::STARTING_GRID_SCALE);
                _activePixmap->setScale(combatantScale * active->getSizeFactor() / ACTIVE_PIXMAP_SIZE);
            }

            moveRectToPixmap(_activePixmap, item);
            _activePixmap->setVisible(item->isVisible());
        }
        else
        {
            _activePixmap->hide();
        }
    }
}

void BattleFrame::countdownTimerExpired()
{
    if(_countdown > 0.0)
    {
        _countdown -= (static_cast<qreal>(_countdownFrame.height() - 10) / static_cast<qreal>(_countdownDuration)) * COUNTDOWN_TIMER;
        if(_countdown <= 0.0)
        {
            _countdown = 0.0;
            _countdownTimer->stop();
        }
    }

    updateCountdownText();

    if((_renderer) && (_countdownFrame.height() > 10))
        _renderer->setCountdownValues(_countdown / static_cast<qreal>(_countdownFrame.height() - 10), _countdownColor);
}

void BattleFrame::updateCountdownText()
{
    int countdownInt = static_cast<int>(_countdown);
    ui->edtCountdown->setText(QString::number(countdownInt));

    int halfMaxVal = (_countdownFrame.height() - 10) / 2;
    if(halfMaxVal <= 0)
        return;

    if(countdownInt > halfMaxVal)
    {
        _countdownColor.setRed(196 - (196 * (countdownInt - halfMaxVal) / halfMaxVal));
        _countdownColor.setGreen(196);
    }
    else
    {
        _countdownColor.setRed(196);
        _countdownColor.setGreen(196 * countdownInt / halfMaxVal);
    }

    QString style = "color: " + _countdownColor.name() + ";";
    ui->edtCountdown->setStyleSheet(style);
}

void BattleFrame::handleRubberBandChanged(QRect rubberBandRect, QPointF fromScenePoint, QPointF toScenePoint)
{
    Q_UNUSED(fromScenePoint);
    Q_UNUSED(toScenePoint);

    if((_stateMachine.getCurrentStateId() != DMHelper::BattleFrameState_ZoomSelect) &&
       (_stateMachine.getCurrentStateId() != DMHelper::BattleFrameState_CameraSelect) &&
       (_stateMachine.getCurrentStateId() != DMHelper::BattleFrameState_FoWSelect))
        return;

    if(rubberBandRect.isNull())
    {
        if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_ZoomSelect)
        {
            const QRectF zoomRect = ui->graphicsView->mapToScene(_rubberBandRect).boundingRect();
            ui->graphicsView->fitInView(zoomRect, Qt::KeepAspectRatio);
            _scale = ui->graphicsView->transform().m11();
            setMapRectFromView(zoomRect);
        }
        else if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_CameraSelect)
        {
            if(_cameraRect)
            {
                QRectF cameraRect = ui->graphicsView->mapToScene(_rubberBandRect).boundingRect();

                if((_isRatioLocked) && (!_targetSize.isEmpty()))
                    cameraRect.setHeight(cameraRect.width() * static_cast<qreal>(_targetSize.height()) / static_cast<qreal>(_targetSize.width()));

                _cameraRect->setCameraRect(cameraRect);
            }
        }
        else if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_FoWSelect)
        {
            if(_mapDrawer)
                _mapDrawer->drawRect(ui->graphicsView->mapToScene(_rubberBandRect).boundingRect().toRect());
        }

        _scene->clearSelection();

        cancelSelect();
    }
    else
    {
        _rubberBandRect = rubberBandRect;
    }
}

void BattleFrame::setCombatantVisibility(bool aliveVisible, bool deadVisible)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set combatant visibility, no battle model is set!";
        return;
    }

    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        setSingleCombatantVisibility(_model->getCombatant(i), aliveVisible, deadVisible);
    }

    // Hide group widgets if all members are hidden
    QMapIterator<QUuid, QPointer<CombatantGroupWidget>> git(_groupWidgets);
    while(git.hasNext())
    {
        git.next();
        CombatantGroupWidget* groupWidget = git.value();
        if(!groupWidget)
            continue;

        bool anyMemberVisible = false;
        QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
        for(CombatantWidget* member : members)
        {
            if(member && shouldShowCombatant(member->getCombatant(), aliveVisible, deadVisible))
            {
                anyMemberVisible = true;
                break;
            }
        }
        groupWidget->setVisible(anyMemberVisible);
        qDebug() << "[Battle Frame] group widget " << git.key() << " members: " << members.count() << " anyMemberVisible: " << anyMemberVisible;
    }
}

void BattleFrame::setSingleCombatantVisibility(BattleDialogModelCombatant* combatant, bool aliveVisible, bool deadVisible)
{
    if((!_model) || (!combatant))
        return;

    const bool visible = shouldShowCombatant(combatant, aliveVisible, deadVisible);

    QWidget* widget = _combatantWidgets.value(combatant);
    if(widget)
        widget->setVisible(visible);

    // Set the visibility of the active rect
    if((_activePixmap) && (combatant == _model->getActiveCombatant()))
        _activePixmap->setVisible(visible);
}

void BattleFrame::setMapCursor()
{    
    if((!_mapDrawer) || (!_model))
        return;

    LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getPriority(DMHelper::LayerType_Fow), DMHelper::LayerType_Grid));
    _mapDrawer->setScale(gridLayer ? gridLayer->getConfig().getGridScale() : _model->getGridScale(), _scale);
}

void BattleFrame::setCameraSelectable(bool selectable)
{
    if(_cameraRect)
        _cameraRect->setCameraSelectable(selectable);
}

void BattleFrame::setScale(qreal s)
{
    if((!qIsFinite(s)) || (s <= 0.0))
    {
        qDebug() << "[Battle Frame] ERROR: Ignoring invalid zoom scale" << s;
        return;
    }

    _scale = s;
    ui->graphicsView->setTransform(QTransform::fromScale(_scale, _scale));
    setMapCursor();
    storeViewRect();

    _scene->scaleBattleContents();
}

void BattleFrame::storeViewRect()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to store view rect, no battle model is set!";
        return;
    }

    if(_fittingView)
        return;

    // A changed view size means the view was resized, not scrolled or zoomed: show the same part of the map again
    if(ui->graphicsView->size() != _fittedViewSize)
    {
        fitViewToMapRect();
        return;
    }

    // The map rect is the part of the map the DM wants to see, and only the DM's scrolling and zooming change it. The
    // visible area is not stored as it is: in a view much narrower than the map rect (staging) it would replace the
    // map rect with its own tall shape, and a wider view would then zoom far out to fit that shape. Instead the map
    // rect keeps its shape, follows the view's centre and is scaled by the zoom since it was last fitted.
    const QSize viewportSize = ui->graphicsView->viewport()->size();
    // A view with no size (collapsed or not laid out yet) shows nothing: storing that would lose the map rect
    if(viewportSize.isEmpty())
        return;

    const QRectF visibleRect = ui->graphicsView->mapToScene(ui->graphicsView->viewport()->rect()).boundingRect();
    const QRectF mapRect = _model->getMapRect();
    const qreal currentScale = ui->graphicsView->transform().m11();
    if((!mapRect.isValid()) || (currentScale <= 0.0))
    {
        _model->setMapRect(visibleRect.toRect());
        return;
    }

    const qreal fittedScale = qMin(static_cast<qreal>(viewportSize.width()) / mapRect.width(),
                                   static_cast<qreal>(viewportSize.height()) / mapRect.height());
    const qreal sizeFactor = fittedScale / currentScale;
    QRectF newMapRect(QPointF(), mapRect.size() * sizeFactor);
    newMapRect.moveCenter(visibleRect.center());

    // Rounded, not aligned outwards: aligning would grow the rect by a pixel on every scroll step
    const QRect storedRect = newMapRect.toRect();
    if((storedRect.isValid()) && (storedRect != _model->getMapRect()))
        _model->setMapRect(storedRect);
}

void BattleFrame::setMapRectFromView(const QRectF& mapRect)
{
    if((!_model) || (!mapRect.isValid()))
        return;

    _model->setMapRect(mapRect.toRect());
    _fittedViewSize = ui->graphicsView->size();
}

void BattleFrame::fitViewToMapRect()
{
    if((!_model) || (_fittingView))
        return;

    _fittedViewSize = ui->graphicsView->size();

    if(!_model->getMapRect().isValid())
    {
        qDebug() << "[Battle Frame] ERROR: An invalid map rect was detected when fitting the view - zooming the map to fit all content";
        zoomFit();
    }

    _fittingView = true;
    ui->graphicsView->fitInView(_model->getMapRect(), Qt::KeepAspectRatio);
    _fittingView = false;

    // Zooming in and out continues from the fitted scale, not from the one before the fit
    const qreal fittedScale = ui->graphicsView->transform().m11();
    if((qIsFinite(fittedScale)) && (fittedScale > 0.0) && (!qFuzzyCompare(fittedScale, _scale)))
    {
        _scale = fittedScale;
        setMapCursor();
    }
}

void BattleFrame::gridSizerAccepted()
{
    if(!_gridSizer)
        return;

    int intSize = _gridSizer->getSize();
    int xOffset = static_cast<int>(_gridSizer->x()) % intSize;
    int yOffset = static_cast<int>(_gridSizer->y()) % intSize;

    if(!_model)
    {
        gridSizerRejected();
        return;
    }

    setGridScale(intSize, (100 * xOffset) / intSize, (100 * yOffset) / intSize);
    gridSizerRejected();
}

void BattleFrame::gridSizerRejected()
{
    if(!_gridSizer)
        return;

    if(_model)
    {
        const QList<Layer*> gridLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Grid);
        for(Layer* layer : gridLayers)
            layer->applyLayerVisibleDM(layer->getLayerVisibleDM());
    }

    if(_scene)
        _scene->removeItem(_gridSizer);

    _gridSizer->deleteLater();
    _gridSizer = nullptr;
}

void BattleFrame::setModel(BattleDialogModel* model)
{
    qDebug() << "[Battle Frame] Setting battle model to: " << model;

    if(_model)
    {
        disconnect(_model, SIGNAL(showAliveChanged(bool)), this, SLOT(updateCombatantVisibility()));
        disconnect(_model, SIGNAL(showDeadChanged(bool)), this, SLOT(updateCombatantVisibility()));
        disconnect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::clearCopy);
        disconnect(_model, &BattleDialogModel::combatantAdded, this, &BattleFrame::handleCombatantAdded);
        disconnect(_model, &BattleDialogModel::combatantRemoved, this, &BattleFrame::handleCombatantRemoved);
        disconnect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::emitLairActionsState);
        disconnect(_model, &BattleDialogModel::gridScaleChanged, this, &BattleFrame::gridConfigChanged);
        disconnect(_model, &BattleDialogModel::mapMarkerMoved, this, &BattleFrame::handleMapMarkerMoved);
        disconnect(_model, &BattleDialogModel::mapMarkerEdited, this, &BattleFrame::editMapMarker);
        disconnect(_model, &BattleDialogModel::mapMarkerActivated, this, &BattleFrame::handleMapMarkerActivated);
        disconnect(_model, &BattleDialogModel::markersChanged, this, &BattleFrame::syncMarkerItems);
        disconnect(_model, &BattleDialogModel::dirty, this, &BattleFrame::scheduleCombatCheck);
        disconnect(_model, &BattleDialogModel::activeCombatantChanged, this, &BattleFrame::scheduleCombatCheck);
        disconnect(_model, &BattleDialogModel::initiativeOrderChanged, this, &BattleFrame::scheduleCombatCheck);
        disconnect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::scheduleCombatCheck);
        disconnect(_model, &BattleDialogModel::groupChanged, this, &BattleFrame::scheduleCombatCheck);
        disconnect(&_model->getLayerScene(), &LayerScene::sceneChanged, this, &BattleFrame::handleLayersChanged);
        disconnect(&_model->getLayerScene(), &LayerScene::layerSelected, this, &BattleFrame::handleLayerSelected);
        disconnect(&_model->getLayerScene(), &LayerScene::layerVisibilityChanged, this, &BattleFrame::updateCombatantVisibility);
        disconnect(_mapDrawer, &BattleFrameMapDrawer::dirty, _model, &BattleDialogModel::dirty);

        clearBattleFrame();
        cleanupBattleMap();
        clearCombatantWidgets();

        QList<BattleDialogModelCombatant*> combatants = _model->getCombatantList();
        foreach(BattleDialogModelCombatant* combatant, combatants)
        {
            if(combatant)
                combatant->disconnect(this);
        }

        emit setLayers(QList<Layer*>(), 0);
    }

    _model = model;

    {
        EntrySwitchProfiler::Scope profileScope("battle: scene model");
        _scene->setModel(model);
    }

    ui->btnTop->setEnabled(_model != nullptr);
    ui->btnNext->setEnabled(_model != nullptr);
    ui->edtCountdown->setEnabled(_model != nullptr);
    updatePublishEnable();
    ui->graphicsView->setEnabled(_model != nullptr);

    const bool initiativeActive = isInitiativeRuleActive();

    ui->btnRoll->setVisible(initiativeActive);
    applyCombatControlState();
    {
        EntrySwitchProfiler::Scope profileScope("battle: signals out");
        emit initiativeActiveChanged(initiativeActive);
    }

    if(_model)
    {
        {
            EntrySwitchProfiler::Scope profileScope("battle: signals out");
            emit backgroundColorChanged(_model->getBackgroundColor());
        }

        connect(_model, SIGNAL(showAliveChanged(bool)), this, SLOT(updateCombatantVisibility()));
        connect(_model, SIGNAL(showDeadChanged(bool)), this, SLOT(updateCombatantVisibility()));
        connect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::clearCopy);
        connect(_model, &BattleDialogModel::combatantAdded, this, &BattleFrame::handleCombatantAdded);
        connect(_model, &BattleDialogModel::combatantRemoved, this, &BattleFrame::handleCombatantRemoved);
        connect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::emitLairActionsState);
        connect(_model, &BattleDialogModel::gridScaleChanged, this, &BattleFrame::gridConfigChanged);
        connect(_model, &BattleDialogModel::mapMarkerMoved, this, &BattleFrame::handleMapMarkerMoved);
        connect(_model, &BattleDialogModel::mapMarkerEdited, this, &BattleFrame::editMapMarker);
        connect(_model, &BattleDialogModel::mapMarkerActivated, this, &BattleFrame::handleMapMarkerActivated);
        connect(_model, &BattleDialogModel::markersChanged, this, &BattleFrame::syncMarkerItems);
        connect(_model, &BattleDialogModel::dirty, this, &BattleFrame::scheduleCombatCheck);
        connect(_model, &BattleDialogModel::activeCombatantChanged, this, &BattleFrame::scheduleCombatCheck);
        connect(_model, &BattleDialogModel::initiativeOrderChanged, this, &BattleFrame::scheduleCombatCheck);
        connect(_model, &BattleDialogModel::combatantListChanged, this, &BattleFrame::scheduleCombatCheck);
        connect(_model, &BattleDialogModel::groupChanged, this, &BattleFrame::scheduleCombatCheck);
        connect(&_model->getLayerScene(), &LayerScene::sceneChanged, this, &BattleFrame::handleLayersChanged);
        connect(&_model->getLayerScene(), &LayerScene::layerSelected, this, &BattleFrame::handleLayerSelected);
        connect(&_model->getLayerScene(), &LayerScene::layerVisibilityChanged, this, &BattleFrame::updateCombatantVisibility);
        connect(_mapDrawer, &BattleFrameMapDrawer::dirty, _model, &BattleDialogModel::dirty);

        _model->setCombatantTokenType(_combatantTokenType);
        setBattleMap();
        recreateCombatantWidgets();

        // Check for unrecognized conditions in any combatant
        Conditions* activeConditions = Conditions::activeConditions();
        if(activeConditions)
        {
            EntrySwitchProfiler::Scope profileScope("battle: conditions check");
            QStringList orphanedIds;
            QList<BattleDialogModelCombatant*> allCombatants = _model->getCombatantList();
            for(BattleDialogModelCombatant* modelCombatant : allCombatants)
            {
                if(!modelCombatant)
                    continue;
                const QStringList conditionIds = modelCombatant->getConditionList();
                for(const QString& conditionId : conditionIds)
                {
                    if((!conditionId.isEmpty()) && (!activeConditions->hasConditionDef(conditionId)) && (!orphanedIds.contains(conditionId) && (conditionId != QStringLiteral("0"))))
                        orphanedIds.append(conditionId);
                }
            }
            if(!orphanedIds.isEmpty())
            {
                DMHMessageBox::information(this,
                                         QString("Unrecognized Conditions"),
                                         QString("The following conditions assigned to combatants in this battle are not recognized in the current conditions file and will be ignored:") + QChar::LineFeed + QChar::LineFeed + orphanedIds.join(QString(", ")));
            }
        }

        QList<BattleDialogModelCombatant*> combatants = _model->getCombatantList();
        foreach(BattleDialogModelCombatant* combatant, combatants)
        {
            if(combatant)
            {
                connect(combatant, &BattleDialogModelCombatant::combatantSelected, this, &BattleFrame::handleCombatantSelected);
                connect(combatant, &BattleDialogModelCombatant::visibilityChanged, this, [this, combatant](){ this->handleCombatantVisibilityChanged(combatant); });
                seedLoggedHitPoints(combatant);
                connectCombatWatch(combatant);
            }
        }

        {
            EntrySwitchProfiler::Scope profileScope("battle: signals out");
            emitLairActionsState();
        }

        {
            EntrySwitchProfiler::Scope profileScope("battle: layer list");
            emit setLayers(_model->getLayerScene().getLayers(), _model->getLayerScene().getSelectedLayerIndex());
        }

        // Use the model-owned logger so live statistics are the saved statistics.
        if(_logger)
            disconnect(_logger, nullptr, this, nullptr);
        _logger = &_model->getLogger();
    }

    EntrySwitchProfiler::Scope profileScope("battle: model changed");
    emitLairActionsState();
    emit modelChanged(_model);
}

void BattleFrame::selectAddCharacter(QList<Characterv2*> characters, const QString& title, const QString& label)
{
    if(characters.isEmpty())
        return;

    ItemSelectDialog characterSelectDlg(this);
    characterSelectDlg.setWindowTitle(title);
    characterSelectDlg.setLabel(label);

    QList<Characterv2*>::iterator i;
    for(i = characters.begin(); i != characters.end(); ++i)
    {
        Characterv2* character = *i;
        if(character != nullptr)
            characterSelectDlg.addItem(character->getName(), QVariant::fromValue(character));
    }

    if(characterSelectDlg.getItemCount() > 0)
    {
        if(characterSelectDlg.exec() == QDialog::Accepted)
        {
            Characterv2* selectedCharacter = characterSelectDlg.getSelectedData().value<Characterv2*>();
            if(selectedCharacter)
            {
                BattleDialogModelCharacter* newCharacter = new BattleDialogModelCharacter(selectedCharacter);
                newCharacter->setPosition(viewportCenter());
                addCombatant(newCharacter);
                recreateCombatantWidgets();
                qDebug() << "[Battle Frame] ...character " << selectedCharacter->getName() << " added.";
            }
        }
        else
        {
            qDebug() << "[Battle Frame] ...add character dialog cancelled";
        }
    }
}

void BattleFrame::setEditMode()
{
    qDebug() << "[Battle Frame] FoW Edit Mode set. Mode: " << _stateMachine.getCurrentStateId();

    if(_stateMachine.getCurrentStateId() == DMHelper::BattleFrameState_FoWEdit)
    {
        disconnect(_scene, SIGNAL(itemMouseDown(QGraphicsPixmapItem*, bool)), this, SLOT(handleItemMouseDown(QGraphicsPixmapItem*, bool)));
        disconnect(_scene, SIGNAL(itemMouseUp(QGraphicsPixmapItem*)), this, SLOT(handleItemMouseUp(QGraphicsPixmapItem*)));
        disconnect(_scene, SIGNAL(itemMouseDoubleClick(QGraphicsPixmapItem*)), this, SLOT(handleItemMouseDoubleClick(QGraphicsPixmapItem*)));
        disconnect(_scene, SIGNAL(itemMoved(QGraphicsPixmapItem*, bool*)), this, SLOT(handleItemMoved(QGraphicsPixmapItem*, bool*)));

        connect(_scene, &BattleDialogGraphicsScene::battleMousePress, _mapDrawer, &BattleFrameMapDrawer::handleMouseDown);
        connect(_scene, &BattleDialogGraphicsScene::battleMouseMove, _mapDrawer, &BattleFrameMapDrawer::handleMouseMoved);
        connect(_scene, &BattleDialogGraphicsScene::battleMouseRelease, _mapDrawer, &BattleFrameMapDrawer::handleMouseUp);
        connect(_scene, &BattleDialogGraphicsScene::battleMouseDoubleClick, _mapDrawer, &BattleFrameMapDrawer::applyPolygon);

        if((_mapDrawer) && (_model))
        {
            LayerFow* activeLayer = dynamic_cast<LayerFow*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Fow));
            if(activeLayer)
            {
                QList<Layer*> allFows = _model->getLayerScene().getLayers(DMHelper::LayerType_Fow);
                foreach(Layer* l, allFows)
                {
                    LayerFow* fowLayer = dynamic_cast<LayerFow*>(l ? l->getFinalLayer() : nullptr);
                    if(fowLayer)
                    {
                        if(fowLayer == activeLayer)
                            fowLayer->raiseOpacity();
                        else
                            fowLayer->dipOpacity();
                    }
                }
            }

            LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Fow), DMHelper::LayerType_Grid));
            _mapDrawer->setScale(gridLayer ? gridLayer->getConfig().getGridScale() : _model->getGridScale(), _scale);
        }
    }
    else
    {
        disconnect(_scene, &BattleDialogGraphicsScene::battleMousePress, _mapDrawer, &BattleFrameMapDrawer::handleMouseDown);
        disconnect(_scene, &BattleDialogGraphicsScene::battleMouseMove, _mapDrawer, &BattleFrameMapDrawer::handleMouseMoved);
        disconnect(_scene, &BattleDialogGraphicsScene::battleMouseRelease, _mapDrawer, &BattleFrameMapDrawer::handleMouseUp);
        disconnect(_scene, &BattleDialogGraphicsScene::battleMouseDoubleClick, _mapDrawer, &BattleFrameMapDrawer::applyPolygon);

        if(_mapDrawer)
            _mapDrawer->cancelPolygon();
        handlePolygonCancelled();
        if(_mapDrawer)
            _mapDrawer->cancelSelect();
        handleSelectRectCancelled();

        connect(_scene, SIGNAL(itemMouseDown(QGraphicsPixmapItem*, bool)), this, SLOT(handleItemMouseDown(QGraphicsPixmapItem*, bool)));
        connect(_scene, SIGNAL(itemMouseUp(QGraphicsPixmapItem*)), this, SLOT(handleItemMouseUp(QGraphicsPixmapItem*)));
        connect(_scene, SIGNAL(itemMouseDoubleClick(QGraphicsPixmapItem*)), this, SLOT(handleItemMouseDoubleClick(QGraphicsPixmapItem*)));
        connect(_scene, SIGNAL(itemMoved(QGraphicsPixmapItem*, bool*)), this, SLOT(handleItemMoved(QGraphicsPixmapItem*, bool*)));

        if(_model)
        {
            QList<Layer*> allFows = _model->getLayerScene().getLayers(DMHelper::LayerType_Fow);
            foreach(Layer* l, allFows)
            {
                LayerFow* fowLayer = dynamic_cast<LayerFow*>(l ? l->getFinalLayer() : nullptr);
                if(fowLayer)
                    fowLayer->resetOpacity();
            }
        }
    }
}

/*
void BattleFrame::updateFowImage(const QPixmap& fow)
{
    Q_UNUSED(fow);
}
*/

void BattleFrame::handlePolygonChanged(const QPolygonF& polygon)
{
    if(!_scene)
        return;

    if(!_polygonPreview)
    {
        _polygonPreview = new QGraphicsPolygonItem();
        QPen pen(Qt::white, 2.0, Qt::DashLine);
        pen.setCosmetic(true);
        _polygonPreview->setPen(pen);
        _polygonPreview->setBrush(QBrush(QColor(255, 255, 255, 64)));
        _polygonPreview->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
        _scene->addItem(_polygonPreview);
    }

    _polygonPreview->setPolygon(polygon);
}

void BattleFrame::handlePolygonCancelled()
{
    if(_polygonPreview)
    {
        if(_polygonPreview->scene())
            _polygonPreview->scene()->removeItem(_polygonPreview);
        delete _polygonPreview;
        _polygonPreview = nullptr;
    }

    if(_polygonPendingLine)
    {
        if(_polygonPendingLine->scene())
            _polygonPendingLine->scene()->removeItem(_polygonPendingLine);
        delete _polygonPendingLine;
        _polygonPendingLine = nullptr;
    }
}

void BattleFrame::handlePolygonPendingLineChanged(const QLineF& line)
{
    if(!_scene)
        return;

    if(!_polygonPendingLine)
    {
        _polygonPendingLine = new QGraphicsLineItem();
        QPen pen(Qt::white, 1, Qt::DotLine);
        pen.setCosmetic(true);
        _polygonPendingLine->setPen(pen);
        _polygonPendingLine->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
        _scene->addItem(_polygonPendingLine);
    }

    _polygonPendingLine->setLine(line);
}

void BattleFrame::handleSelectRectChanged(const QRectF& rect)
{
    if(!_scene)
        return;

    if(!_selectRectPreview)
    {
        _selectRectPreview = new QGraphicsRectItem();
        QPen pen(Qt::white, 2.0, Qt::DashLine);
        pen.setCosmetic(true);
        _selectRectPreview->setPen(pen);
        _selectRectPreview->setBrush(QBrush(QColor(255, 255, 255, 64)));
        _selectRectPreview->setZValue(DMHelper::BattleDialog_Z_FrontHighlight);
        _scene->addItem(_selectRectPreview);
    }

    _selectRectPreview->setRect(rect);
}

void BattleFrame::handleSelectRectCancelled()
{
    if(_selectRectPreview)
    {
        if(_selectRectPreview->scene())
            _selectRectPreview->scene()->removeItem(_selectRectPreview);
        delete _selectRectPreview;
        _selectRectPreview = nullptr;
    }
}

void BattleFrame::setItemsInert(bool inert)
{
    qDebug() << "[Battle Frame] Setting inert value for all items. Mode: " << _stateMachine.getCurrentStateId() << ", inert = " << inert;

    bool enabled = !inert;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QList<QGraphicsPixmapItem*> combatantItems = tokenLayer->getCombatantItems();
            foreach(QGraphicsPixmapItem* combatantItem, combatantItems)
            {
                if(combatantItem)
                {
                    combatantItem->setFlag(QGraphicsItem::ItemIsSelectable, enabled);
                    combatantItem->setFlag(QGraphicsItem::ItemIsMovable, enabled);
                }
            }

            QList<QGraphicsItem*> effectItems = tokenLayer->getEffectItems();
            foreach(QGraphicsItem* effectItem, effectItems)
            {
                if(effectItem)
                {
                    effectItem->setFlag(QGraphicsItem::ItemIsSelectable, enabled);
                    effectItem->setFlag(QGraphicsItem::ItemIsMovable, enabled);
                }
            }
        }
    }
}

void BattleFrame::removeRollover()
{
    if(!_hoverFrame)
        return;

    _hoverFrame->cancelClose();
    _hoverFrame->deleteLater();
    _hoverFrame = nullptr;
    _hoverFrameOwner = nullptr;
}

void BattleFrame::clearDoneFlags()
{
    if(!_model)
        return;

    // Clean up the Done flags on the combatants
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        BattleDialogModelCombatant* combatant = _model->getCombatant(i);
        if(combatant)
            combatant->setDone(false);
    }
}

void BattleFrame::rendererActivated(PublishGLBattleRenderer* renderer)
{
    EntrySwitchProfiler::Scope profileScope("battle: renderer");
    if((!renderer) || (!_battle) || (renderer->getObject() != _battle))
        return;

    connect(_scene, &BattleDialogGraphicsScene::pointerMove, renderer, &PublishGLRenderer::setPointerPosition);
    connect(_scene, &BattleDialogGraphicsScene::distanceChanged, renderer, &PublishGLBattleRenderer::distanceChanged);
    connect(_scene, &BattleDialogGraphicsScene::distanceItemChanged, renderer, &PublishGLBattleRenderer::distanceItemChanged);
    connect(this, &BattleFrame::cameraRectChanged, renderer, &PublishGLBattleRenderer::setCameraRect);
    connect(this, &BattleFrame::pointerToggled, renderer, &PublishGLRenderer::pointerToggled);
    connect(this, &BattleFrame::pointerFileNameChanged, renderer, &PublishGLRenderer::setPointerFileName);
    connect(this, &BattleFrame::movementChanged, renderer, &PublishGLBattleRenderer::movementChanged);
    connect(_mapDrawer, &BattleFrameMapDrawer::fowPointAdded, renderer, &PublishGLRenderer::updateRender);
    connect(renderer, &PublishGLRenderer::deactivated, this, &BattleFrame::handleRendererDeactivated);

    renderer->setPointerFileName(_pointerFile);
    renderer->setActiveToken(_activeFile);
    renderer->setSelectionToken(_scene->getSelectedIconFile());
    renderer->setRotation(_rotation);
    renderer->setInitiativeType(getEffectiveInitiativeType());
    renderer->setInitiativeScale(_initiativeScale);
    renderer->distanceItemChanged(_scene->getDistanceLine(), _scene->getDistanceText());
    renderer->setCombatantFrame(_combatantFile);
    renderer->setCountdownFrame(_countdownFile);
    renderer->setShowCountdown(_showCountdown);
    if(_countdownFrame.height() > 10)
        renderer->setCountdownValues(_countdown / static_cast<qreal>(_countdownFrame.height() - 10), _countdownColor);
    renderer->setCountdownValues(_countdown, _countdownColor);

    if(_cameraRect)
        renderer->setCameraRect(_cameraRect->getCameraRect());

    _renderer = renderer;
}

void BattleFrame::rendererDeactivated()
{
    if(!_renderer)
        return;

    disconnect(_scene, &BattleDialogGraphicsScene::pointerMove, _renderer, &PublishGLRenderer::setPointerPosition);
    disconnect(_scene, &BattleDialogGraphicsScene::distanceChanged, _renderer, &PublishGLBattleRenderer::distanceChanged);
    disconnect(_scene, &BattleDialogGraphicsScene::distanceItemChanged, _renderer, &PublishGLBattleRenderer::distanceItemChanged);
    disconnect(this, &BattleFrame::cameraRectChanged, _renderer, &PublishGLBattleRenderer::setCameraRect);
    disconnect(this, &BattleFrame::pointerToggled, _renderer, &PublishGLRenderer::pointerToggled);
    disconnect(this, &BattleFrame::pointerFileNameChanged, _renderer, &PublishGLRenderer::setPointerFileName);
    disconnect(this, &BattleFrame::movementChanged, _renderer, &PublishGLBattleRenderer::movementChanged);
    disconnect(_mapDrawer, &BattleFrameMapDrawer::fowPointAdded, _renderer, &PublishGLRenderer::updateRender);
    disconnect(_renderer, &PublishGLRenderer::deactivated, this, &BattleFrame::handleRendererDeactivated);

    _renderer = nullptr;
}

void BattleFrame::handleRendererDeactivated()
{
    // The player's window dropped this battle's renderer: another entry was published, possibly from the other editor
    // pane while this battle stays open. This battle no longer publishes and must ignore the player's window input.
    if((!_renderer) || (sender() != _renderer))
        return;

    rendererDeactivated();
    _isPublishing = false;
    if(_cameraRect)
        _cameraRect->setPublishing(false);
    emit checkedChanged(false);
}
void BattleFrame::stateUpdated()
{
    BattleFrameState* currentState = _stateMachine.getCurrentState();

    if((currentState == nullptr) || (currentState->getType() == BattleFrameState::BattleFrameStateType_Base))
        ui->graphicsView->viewport()->unsetCursor();
    else
        ui->graphicsView->viewport()->setCursor(currentState->getCursor());
}

CombatantWidget* BattleFrame::createCombatantWidget(BattleDialogModelCombatant* combatant)
{
    if((!_model) || (!_battle))
        return nullptr;
    
    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));

    CombatantWidget* newWidget = nullptr;

    if(_combatantWidgets.contains(combatant))
    {
        newWidget = _combatantWidgets.value(combatant);
        newWidget->setShowDone((campaign) && (campaign->getRuleset().getCombatantDoneCheckbox()));
        qDebug() << "[Battle Frame] found widget for combatant " << combatant->getName() << ": " << reinterpret_cast<quint64>(newWidget);
        return newWidget;
    }

    switch(combatant->getCombatantType())
    {
        case DMHelper::CombatantType_Character:
        case DMHelper::CombatantType_Monster:
        {
            const bool doneCheckbox = (campaign) && (campaign->getRuleset().getCombatantDoneCheckbox());
            QString uiFile = (campaign) ? campaign->getRuleset().getCombatantUIFile() : QString();
            if(uiFile.isEmpty())
                uiFile = QString::fromLatin1(DEFAULT_COMBATANT_UI_FILE);

            CombatantTemplateFrame* templateFrame = new CombatantTemplateFrame(combatant, doneCheckbox, uiFile, ui->scrollAreaWidgetContents);
            newWidget = templateFrame;

            connect(templateFrame, &CombatantTemplateFrame::clicked,           this, &BattleFrame::monsterSelected);
            connect(templateFrame, &CombatantTemplateFrame::clickedCharacter,  this, &BattleFrame::characterSelected);
            connect(templateFrame, &CombatantTemplateFrame::contextMenu,       this, &BattleFrame::handleContextMenu);
            connect(templateFrame, &CombatantTemplateFrame::hitPointsChanged,  this, [this](BattleDialogModelCombatant*, int){ this->updateCombatantVisibility(); });
            connect(templateFrame, &CombatantTemplateFrame::hitPointsChanged,  this, &BattleFrame::registerCombatantDamage);
            connect(templateFrame, &CombatantTemplateFrame::imageChanged,      this, &BattleFrame::updateCombatantIcon);
            break;
        }
        case DMHelper::CombatantType_InitiativeEvent:
        {
            BattleDialogModelInitiativeEvent* event = dynamic_cast<BattleDialogModelInitiativeEvent*>(combatant);
            if(event)
            {
                newWidget = new InitiativeEventWidget(event, ui->scrollAreaWidgetContents);
                connect(newWidget, &InitiativeEventWidget::contextMenu, this, &BattleFrame::handleContextMenu);
            }
            break;
        }
        default:
            qDebug() << "[Battle Frame] Unknown combatant type found in battle! Type: " << combatant->getCombatantType() << " Name: " << combatant->getName();
            break;
    }

    if(newWidget)
    {
        newWidget->installEventFilterRecursive(this);
        _combatantWidgets.insert(combatant, newWidget);
    }

    return newWidget;
}

void BattleFrame::clearCombatantWidgets()
{
    EntrySwitchProfiler::Scope profileScope("battle: clear widgets");
    qDebug() << "[Battle Frame] Deleting combatant widgets";

    if(!_combatantLayout)
    {
        qDebug() << "[Battle Frame]     No combatant widgets found.";
        return;
    }

    // Remove member widgets from group widgets before clearing
    // (so they aren't double-deleted via the group's layout)
    QMapIterator<QUuid, QPointer<CombatantGroupWidget>> git(_groupWidgets);
    while(git.hasNext())
    {
        git.next();
        CombatantGroupWidget* groupWidget = git.value();
        if(groupWidget)
        {
            QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
            for(CombatantWidget* member : members)
            {
                groupWidget->removeMemberWidget(member);
                member->setParent(ui->scrollAreaWidgetContents);
            }
        }
    }
    qDeleteAll(_groupWidgets);
    _groupWidgets.clear();

    qDebug() << "[Battle Frame]     " << _combatantLayout->count() << " widgets to be deleted.";
    QLayoutItem *child;
    while ((child = _combatantLayout->takeAt(0)) != nullptr)
        delete child;
}

void BattleFrame::buildCombatantWidgets()
{
    EntrySwitchProfiler::Scope profileScope("battle: build widgets");
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set combatant widgets, no battle model is set!";
        return;
    }

    qDebug() << "[Battle Frame] building combatant widgets. count: " << _model->getCombatantCount();

    if(_model->getCombatantCount() == 0)
        return;

    // Create all combatant widgets first
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        createCombatantWidget(_model->getCombatant(i));
    }

    // Create group widgets
    QList<BattleDialogModelCombatantGroup*> groups = _model->getGroups();
    qDebug() << "[Battle Frame] building group widgets. group count: " << groups.count();
    for(BattleDialogModelCombatantGroup* group : groups)
    {
        if(!group)
            continue;

        qDebug() << "[Battle Frame]   creating group widget for: " << group->getName() << " id: " << group->getId();
        CombatantGroupWidget* groupWidget = new CombatantGroupWidget(group, ui->scrollAreaWidgetContents);
        groupWidget->setInitiativeVisible(isInitiativeRuleActive());
        connect(groupWidget, &CombatantGroupWidget::contextMenu, this, &BattleFrame::handleGroupContextMenu);
        connect(groupWidget, &CombatantGroupWidget::clicked, this, &BattleFrame::handleGroupClicked);
        _groupWidgets.insert(group->getId(), groupWidget);
    }

    // Track which groups have been added to the layout
    QSet<QUuid> groupsAdded;

    // Iterate the sorted combatant list and build the layout
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        BattleDialogModelCombatant* combatant = _model->getCombatant(i);
        if(!combatant)
            continue;

        CombatantWidget* widget = _combatantWidgets.value(combatant);
        if(!widget)
            continue;

        QUuid groupId = combatant->getGroupId();
        if(!groupId.isNull())
        {
            qDebug() << "[Battle Frame]   combatant " << combatant->getName() << " has groupId: " << groupId;
            CombatantGroupWidget* groupWidget = _groupWidgets.value(groupId);
            if(groupWidget)
            {
                qDebug() << "[Battle Frame]     adding to group widget";
                groupWidget->addMemberWidget(widget);
                widget->setActive(false);

                // Add the group widget to the main layout when we encounter its first member
                if(!groupsAdded.contains(groupId))
                {
                    qDebug() << "[Battle Frame]     adding group widget to layout, visible: " << groupWidget->isVisible() << " size: " << groupWidget->sizeHint();
                    _combatantLayout->addWidget(groupWidget);
                    groupsAdded.insert(groupId);
                }
            }
            else
            {
                // Group not found — treat as ungrouped
                _combatantLayout->addWidget(widget);
                widget->setActive(false);
            }
        }
        else
        {
            _combatantLayout->addWidget(widget);
            widget->setActive(false);
        }
    }

    // Update master checkboxes for all group widgets
    // and ensure member widgets are visible (reparenting during addMemberWidget hides them)
    for(CombatantGroupWidget* groupWidget : _groupWidgets)
    {
        if(groupWidget)
        {
            groupWidget->show();
            QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
            for(CombatantWidget* member : members)
                member->show();
            groupWidget->updateMasterCheckboxes();
        }
    }

    setCombatantVisibility(_model->getShowAlive(), _model->getShowDead());
    if(_model->getActiveCombatant())
        setActiveCombatant(_model->getActiveCombatant(), false);
    else
        setActiveCombatant(getFirstLivingCombatant(), false);
}

void BattleFrame::reorderCombatantWidgets()
{
    qDebug() << "[Battle Frame] resetting combatant widget order";

    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to reset combatant widgets, no battle model is set!";
        return;
    }

    // Take all items from the layout without deleting them
    QLayoutItem *child;
    while ((child = _combatantLayout->takeAt(0)) != nullptr)
    {
        child->widget(); // keep the widget alive
        delete child;
    }

    // Remove member widgets from group widgets
    QMapIterator<QUuid, QPointer<CombatantGroupWidget>> git(_groupWidgets);
    while(git.hasNext())
    {
        git.next();
        CombatantGroupWidget* groupWidget = git.value();
        if(groupWidget)
        {
            QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
            for(CombatantWidget* member : members)
                groupWidget->removeMemberWidget(member);
        }
    }

    // Re-add in model order, respecting groups
    QSet<QUuid> groupsAdded;
    for(int i = 0; i < _model->getCombatantCount(); ++i)
    {
        BattleDialogModelCombatant* combatant = _model->getCombatant(i);
        if(!combatant)
            continue;

        CombatantWidget* widget = _combatantWidgets.value(combatant);
        if(!widget)
            continue;

        QUuid groupId = combatant->getGroupId();
        if(!groupId.isNull())
        {
            CombatantGroupWidget* groupWidget = _groupWidgets.value(groupId);
            if(groupWidget)
            {
                groupWidget->addMemberWidget(widget);
                if(!groupsAdded.contains(groupId))
                {
                    _combatantLayout->addWidget(groupWidget);
                    groupsAdded.insert(groupId);
                }
                continue;
            }
        }

        _combatantLayout->addWidget(widget);
    }

    // Ensure member widgets are visible after reparenting into groups
    QMapIterator<QUuid, QPointer<CombatantGroupWidget>> groupIt(_groupWidgets);
    while(groupIt.hasNext())
    {
        groupIt.next();
        CombatantGroupWidget* groupWidget = groupIt.value();
        if(groupWidget)
        {
            groupWidget->show();
            QList<CombatantWidget*> members = groupWidget->getMemberWidgets();
            for(CombatantWidget* member : members)
                member->show();
        }
    }
}

void BattleFrame::setActiveCombatant(BattleDialogModelCombatant* active, bool expandActiveGroup)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to set active combatant, no battle model is set!";
        return;
    }

    BattleDialogModelCombatant* previousActive = _model->getActiveCombatant();
    if(previousActive)
    {
        disconnect(previousActive, SIGNAL(objectMoved(BattleDialogModelObject*)), this, SLOT(updateHighlights()));
        
        CombatantWidget* previousWidget = getWidgetFromCombatant(_model->getActiveCombatant());
        if(previousWidget)
        {
            qDebug() << "[Battle Frame] removing active flag from widget " << reinterpret_cast<quint64>(previousWidget);
            previousWidget->setActive(false);
        }

        if(!previousActive->getGroupId().isNull())
        {
            CombatantGroupWidget* prevGroupWidget = _groupWidgets.value(previousActive->getGroupId());
            if(prevGroupWidget)
                prevGroupWidget->setActive(false);
        }
    }
    
    CombatantWidget* combatantWidget = getWidgetFromCombatant(active);
    if(combatantWidget)
    {
        qDebug() << "[Battle Frame] adding active flag to widget " << reinterpret_cast<quint64>(combatantWidget);
        combatantWidget->setActive(true);

        // Auto-expand collapsed group if active combatant is inside
        if(expandActiveGroup && active && !active->getGroupId().isNull())
        {
            CombatantGroupWidget* groupWidget = _groupWidgets.value(active->getGroupId());
            if(groupWidget)
            {
                if(groupWidget->isCollapsed())
                    groupWidget->setCollapsed(false);
                groupWidget->setActive(true);
            }
        }

        ui->scrollArea->ensureWidgetVisible(combatantWidget);
    }

    if(active)
    {
        active->resetMoved();
    }

    if((_countdownTimer) && (_showCountdown))
    {
        _countdownTimer->start(static_cast<int>(COUNTDOWN_TIMER * 1000));
        _countdown = static_cast<qreal>(_countdownFrame.height() - 10);
        updateCountdownText();
    }

    if(active)
    {
        _model->setActiveCombatant(active);
        active->setDone(true);
        connect(active, SIGNAL(objectMoved(BattleDialogModelObject*)), this, SLOT(updateHighlights()), static_cast<Qt::ConnectionType>(Qt::AutoConnection | Qt::UniqueConnection));
    }

    updateHighlights();
}

/*
void BattleFrame::createCombatantIcon(BattleDialogModelCombatant* combatant)
{
    Q_UNUSED(combatant);
}
*/

void BattleFrame::relocateCombatantIcon(QGraphicsPixmapItem* icon)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to relocate the combatant icon, no battle model is set!";
        return;
    }

    if(!icon)
        return;

    QPoint mapPos = icon->pos().toPoint() + _model->getPreviousMapRect().topLeft();
    if(_model->getMapRect().contains(mapPos))
        icon->setPos(mapPos - _model->getMapRect().topLeft());
    else
        icon->setPos(_model->getMapRect().center());
}

bool BattleFrame::newRound()
{
    if(_logger)
        _logger->newRound();

    clearDoneFlags();

    if((!_battle) || (!_model))
        return false;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return false;

    RuleInitiative* ruleInitiative = campaign->getRuleset().getRuleInitiative();
    if(!ruleInitiative)
        return false;

    QList<BattleDialogModelCombatant*> combatants = getLivingCombatants();
    QList<int> initiativesBefore;
    for(const BattleDialogModelCombatant* combatant : std::as_const(combatants))
        initiativesBefore.append(combatant ? combatant->getInitiative() : 0);

    ruleInitiative->newRound(combatants);

    // Only re-sort when the ruleset actually changed initiative values this
    // round, so manual drag ordering is kept for systems that don't re-roll.
    bool initiativeChanged = false;
    for(int i = 0; (i < combatants.count()) && (!initiativeChanged); ++i)
    {
        if((combatants.at(i)) && (combatants.at(i)->getInitiative() != initiativesBefore.at(i)))
            initiativeChanged = true;
    }

    if(!initiativeChanged)
        return false;

    _model->sortCombatants();
    reorderCombatantWidgets();
    return true;
}

QWidget* BattleFrame::findCombatantWidgetFromPosition(const QPoint& position) const
{
    QWidget* widget = ui->scrollAreaWidgetContents->childAt(position);
    if(!widget)
        return nullptr;

    while((widget->parentWidget() != ui->scrollAreaWidgetContents) && (widget->parentWidget() != nullptr))
        widget = widget->parentWidget();

    if(widget->parentWidget() == nullptr)
        return nullptr;

    return widget;
}

QGraphicsPixmapItem* BattleFrame::getItemFromCombatant(BattleDialogModelCombatant* combatant) const
{
    if((!_model) || (!combatant))
        return nullptr;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            QGraphicsItem* item = tokenLayer->getCombatantItem(combatant);
            if(item)
                return dynamic_cast<QGraphicsPixmapItem*>(item);
        }
    }

    return nullptr;
}

BattleDialogModelObject* BattleFrame::getObjectFromItem(QGraphicsItem* item) const
{
    if((!_model) || (!item))
        return nullptr;

    BattleDialogModelObject* result = nullptr;
    QGraphicsPixmapItem* pixmapItem = dynamic_cast<QGraphicsPixmapItem*>(item);

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            if(pixmapItem)
                result = tokenLayer->getCombatantFromItem(pixmapItem);
            else
                result = tokenLayer->getEffectFromItem(item);

            if(result)
                return result;
        }
    }

    return nullptr;
}

BattleDialogModelCombatant* BattleFrame::getCombatantFromItem(QGraphicsItem* item) const
{
    return getCombatantFromItem(dynamic_cast<QGraphicsPixmapItem*>(item));
}

BattleDialogModelCombatant* BattleFrame::getCombatantFromItem(QGraphicsPixmapItem* item) const
{
    if((!_model) || (!item))
        return nullptr;

    QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    foreach(Layer* layer, tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(tokenLayer)
        {
            BattleDialogModelCombatant* combatant = tokenLayer->getCombatantFromItem(item);
            if(combatant)
                return combatant;
        }
    }

    return nullptr;
}

CombatantWidget* BattleFrame::getWidgetFromCombatant(BattleDialogModelCombatant* combatant) const
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get widget from combatant, no battle model is set!";
        return nullptr;
    }

    if(!combatant)
        return nullptr;

    // Look up directly via the combatant -> widget map. Indexing
    // `_combatantLayout` by the combatant's position in
    // `_model->getCombatantList()` doesn't work: those two index spaces
    // don't line up when groups are present, since `_combatantLayout` only
    // holds the top-level rows (ungrouped combatants + one
    // CombatantGroupWidget per group) while the combatant list contains
    // every group member as a separate entry.
    return _combatantWidgets.value(combatant, nullptr);
}

void BattleFrame::moveRectToPixmap(QGraphicsItem* rectItem, QGraphicsPixmapItem* pixmapItem)
{
    if((!rectItem) || (!pixmapItem))
        return;

    QRect itemRect = rectItem->boundingRect().toRect();
    rectItem->setPos(pixmapItem->x() + (((pixmapItem->pixmap().width() / 2) + pixmapItem->offset().x()) * pixmapItem->scale()) - (itemRect.width() * rectItem->scale() / 2),
                     pixmapItem->y() + (((pixmapItem->pixmap().height() / 2) + pixmapItem->offset().y()) * pixmapItem->scale()) - (itemRect.height() * rectItem->scale() / 2));
}

BattleDialogModelCombatant* BattleFrame::getNextCombatant(BattleDialogModelCombatant* combatant)
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get the next combatant, no battle model is set!";
        return nullptr;
    }

    if(!combatant)
        return nullptr;

    int nextCombatantIndex = _model->getCombatantList().indexOf(combatant);

    // Guard on the flat combatant count, not _combatantLayout->count(): the
    // layout is group-compressed (one row per group, not per member), so an
    // all-grouped encounter would otherwise report <= 1 top-level row and
    // "next" would never advance even with several combatants present.
    if(_model->getCombatantCount() <= 1)
        return nullptr;

    BattleDialogModelCombatant* nextCombatant = nullptr;
    do
    {
        if(++nextCombatantIndex >= _model->getCombatantCount())
            nextCombatantIndex = 0;

        nextCombatant = _model->getCombatant(nextCombatantIndex);
        if((!nextCombatant) || (nextCombatant == _model->getActiveCombatant()))
            return nextCombatant;
    } while((isCombatantDead(nextCombatant)) ||  // skip dead combatants
            (!nextCombatant->getKnown()) ||         // skip unknown combatants
             ((nextCombatant->getLayer()) && (!nextCombatant->getLayer()->getLayerVisibleDM()))); // skip hidden combatants

    return nextCombatant;
}

void BattleFrame::detachAndDeleteCombatantWidget(BattleDialogModelCombatant* combatant)
{
    CombatantWidget* widget = _combatantWidgets.take(combatant);
    if(!widget)
        return;

    const QUuid groupId = combatant ? combatant->getGroupId() : QUuid();
    CombatantGroupWidget* groupWidget = groupId.isNull() ? nullptr : _groupWidgets.value(groupId, nullptr);
    if(groupWidget)
    {
        groupWidget->removeMemberWidget(widget);
    }
    else if(_combatantLayout)
    {
        const int widgetIndex = _combatantLayout->indexOf(widget);
        if(widgetIndex >= 0)
            delete _combatantLayout->takeAt(widgetIndex);
    }

    qDebug() << "[Battle Frame] deleting combatant widget: " << reinterpret_cast<quint64>(widget);
    widget->deleteLater();
}

void BattleFrame::removeSingleCombatant(BattleDialogModelCombatant* combatant, bool updateActiveCombatant)
{
    if((!_model) || (!combatant))
        return;

    qDebug() << "[Battle Frame] removing combatant " << combatant->getName();

    // Check the active combatant highlight
    if((updateActiveCombatant) && (combatant == _model->getActiveCombatant()))
    {
        if(_model->getCombatantCount() <= 1)
            _model->setActiveCombatant(nullptr);
        else
            next();
    }

    // An initiative event is kept by an undo step so it can come back
    if(dynamic_cast<BattleDialogModelInitiativeEvent*>(combatant))
    {
        detachAndDeleteCombatantWidget(combatant);
        removeObjectsUndoable({combatant});
        return;
    }

    detachAndDeleteCombatantWidget(combatant);
    _model->removeCombatantFromGroup(combatant);
    _model->removeCombatant(combatant);
}

bool BattleFrame::hasLairActionsEvent() const
{
    if(!_model)
        return false;

    QList<BattleDialogModelInitiativeEvent*> initiativeEvents = _model->getInitiativeEvents();
    for(BattleDialogModelInitiativeEvent* event : std::as_const(initiativeEvents))
    {
        if((event) && (event->getName() == QString::fromLatin1(LAIR_ACTIONS_EVENT_NAME)))
            return true;
    }

    return false;
}

void BattleFrame::emitLairActionsState()
{
    emit lairActionsEnabledChanged(hasLairActionsEvent());
}

bool BattleFrame::validateTokenLayerExists()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to validate the token layer, no battle model is set!";
        return false;
    }

    if(_model->getLayerScene().layerCount(DMHelper::LayerType_Tokens) > 0)
        return true;

    if(DMHMessageBox::question(this, tr("No Token Layer"), tr("No token layer has been created for this battle. Would you like to create a token layer to be able to add tokens?")) != QMessageBox::Yes)
        return false;

    // Above the map picture but below the fog of war, so that hidden tokens stay hidden from the players
    LayerScene& layerScene = _model->getLayerScene();
    LayerTokens* tokenLayer = new LayerTokens(_model, tr("Token Layer"));
    for(int i = 0; i < layerScene.layerCount(); ++i)
    {
        Layer* layer = layerScene.layerAt(i);
        if((layer) && (layer->getFinalType() == DMHelper::LayerType_Fow))
        {
            layerScene.insertLayer(i, tokenLayer);
            recordAddedLayer(tokenLayer);
            return true;
        }
    }

    layerScene.appendLayer(tokenLayer);
    recordAddedLayer(tokenLayer);
    return true;
}

bool BattleFrame::validateDrawLayerExists()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to validate the drawing layer, no battle model is set!";
        return false;
    }

    if(_model->getLayerScene().layerCount(DMHelper::LayerType_Draw) > 0)
        return true;

    if(DMHMessageBox::question(this, tr("No Drawing Layer"), tr("This entry has no drawing layer. Would you like to add one at the top of the layers to be able to draw?")) != QMessageBox::Yes)
        return false;

    // At the top, so that the drawing shows over the map, the tokens and the fog of war; appending also selects it
    LayerDraw* drawLayer = new LayerDraw(tr("Draw Layer"));
    _model->getLayerScene().appendLayer(drawLayer);
    recordAddedLayer(drawLayer);
    return true;
}

void BattleFrame::updatePublishEnable()
{
    emit setPublishEnabled(_model != nullptr, true);
}

void BattleFrame::clearBattleFrame()
{
    EntrySwitchProfiler::Scope profileScope("battle: clear frame");
    qDebug() << "[Battle Frame] Clearing Battle Frame";

    // The logger belongs to the battle model; only detach from it here.
    if(_logger)
        disconnect(_logger, nullptr, this, nullptr);
    _logger = nullptr;
    _loggedHitPoints.clear();

    removeRollover();

    // Clean up the list of combatant widgets
    QMapIterator<BattleDialogModelCombatant*, QPointer<CombatantWidget>> i(_combatantWidgets);
    while(i.hasNext())
    {
        i.next();
        CombatantWidget* widget = i.value();
        if(widget)
        {
            widget->disconnectInternals();
            // Hide immediately so the pending deletion doesn't keep the old row in layout and paint
            widget->hide();
            widget->deleteLater();
        }
    }
    _combatantWidgets.clear();

    _contextMenuCombatant = nullptr;
    _mouseDown = false;
    _mouseDownPos = QPoint();

    _selectedScale = 1.0;

    if(_countdownTimer)
        _countdownTimer->stop();

    _countdownColor = QColor(0, 0, 0);

    // Viewer pings belong to the battle on show
    for(const QPointer<PingGraphicsItem>& ping : std::as_const(_pings))
    {
        if(ping)
            ping->finish();
    }
    _pings.clear();

    setMapCursor();
}

void BattleFrame::cleanupBattleMap()
{
    EntrySwitchProfiler::Scope profileScope("battle: clear map");
    // Unload the map
    if(_mapDrawer)
    {
#if defined(Q_OS_WIN32) && !defined(Q_OS_WIN64)
        if(_mapDrawer->getMap())
            _mapDrawer->getMap()->uninitialize();
#endif

        _mapDrawer->setScene(nullptr);
    }

    // Clean up the old map
    cleanupMarkers();
    _scene->clearBattleContents();
    delete _activePixmap; _activePixmap = nullptr;
    delete _cameraRect; _cameraRect = nullptr;
    delete _movementPixmap; _movementPixmap = nullptr;

    if(_model)
        _model->getLayerScene().dmUninitialize();
}

void BattleFrame::replaceBattleMap()
{
    EntrySwitchProfiler::Scope profileScope("battle: build map");
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to replace battle map, no battle model is set!";
        return;
    }

    qDebug() << "[Battle Frame] New map detected";

    cleanupBattleMap();

    updatePublishEnable();

    _model->setBackgroundImage(QImage());

    updateMap();

    createSceneContents();
}

bool BattleFrame::doSceneContentsExist()
{
    return ((_activePixmap != nullptr) || (_movementPixmap != nullptr));
}

void BattleFrame::createSceneContents()
{
    EntrySwitchProfiler::Scope profileScope("battle: scene contents");
    qDebug() << "[Battle Frame] Creating Battle Scene contents.";

    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to create scene contents, no battle model is set!";
        return;
    }

    _scene->setSceneRect(_scene->itemsBoundingRect());
    if(!_model->getMapRect().isValid())
    {
        qDebug() << "[Battle Frame] ERROR: An invalid map rect was detected in createSceneContents - zooming the map to fit all content";
        zoomFit();
    }
    ui->graphicsView->fitInView(_model->getMapRect(), Qt::KeepAspectRatio);
    _scale = ui->graphicsView->transform().m11();
    setMapCursor();

    _scene->createBattleContents();

    createActiveIcon();
    createCombatantFrame();
    createCountdownFrame();

    QPen movementPen(QColor(23, 23, 23, 200), 3, Qt::DashDotLine, Qt::RoundCap, Qt::RoundJoin);
    QBrush movementBrush(QColor(255, 255, 255, 25));
    _movementPixmap = _scene->addEllipse(0, 0, 100, 100, movementPen, movementBrush);
    _movementPixmap->setZValue(DMHelper::BattleDialog_Z_BackHighlight);
    _movementPixmap->setVisible(false);

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if((campaign) && (campaign->getRuleset().getMovementType() == DMHelper::MovementType_Range))
    {
        QList<int> movementRanges = campaign->getRuleset().getMovementRanges();
        for(int i = 1; i < movementRanges.count(); ++i)
        {
            QGraphicsEllipseItem* rangeItem = new QGraphicsEllipseItem(0, 0, 100, 100);
            rangeItem->setPen(movementPen);
            rangeItem->setBrush(movementBrush);
            rangeItem->setZValue(DMHelper::BattleDialog_Z_BackHighlight);
            rangeItem->setParentItem(_movementPixmap);
        }
    }

    if(_model->getCameraRect().isValid())
    {
        _cameraRect = new CameraRect(_model->getCameraRect().width(), _model->getCameraRect().height(), *_scene, ui->graphicsView->viewport(), _isGridLocked);
        _cameraRect->setPos(_model->getCameraRect().x(), _model->getCameraRect().y());
    }
    else
    {
        _cameraRect = new CameraRect(_scene->width(), _scene->height(), *_scene, ui->graphicsView->viewport(), _isRatioLocked);
        _cameraRect->setPos(0, 0);
    }
    _cameraRect->setRatioLocked(_isRatioLocked);
    _cameraRect->setSizeLocked(_isGridLocked);
    updateCameraRect();

    if(_cameraRect->getCameraRect().isValid())
    {
        QList<Layer*> videoLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Video);
        foreach(Layer* layer, videoLayers)
        {
            LayerVideo* videoLayer = dynamic_cast<LayerVideo*>(layer->getFinalLayer());
            connect(videoLayer, &LayerVideo::screenshotAvailable, this, &BattleFrame::zoomFit);
        }
    }

    updateHighlights();
}

void BattleFrame::resizeBattleMap()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to resize battle map, no battle model is set!";
        return;
    }

    if(!_model->getMap())
        return;

    qDebug() << "[Battle Frame] Update of same map detected";

    updatePublishEnable();

    updateMap();

    _scene->setSceneRect(_scene->itemsBoundingRect());
    ui->graphicsView->fitInView(_model->getMapRect(), Qt::KeepAspectRatio);
}

// Returns the maximum background image width fitting into the given frame width
int BattleFrame::widthFrameToBackground(int frameWidth)
{
    return frameWidth - getFrameWidth();
}

// Returns the width of a frame fitting to the given background width
int BattleFrame::widthBackgroundToFrame(int backgroundWidth)
{
    return backgroundWidth + getFrameWidth();
}

// Returns the maximum size of background fitting into the given frame size
QSize BattleFrame::sizeFrameToBackground(const QSize& frameSize)
{
    return QSize(frameSize.width() - getFrameWidth(),
                 frameSize.height());
}

// Returns the size of frame required to fit the given background size
QSize BattleFrame::sizeBackgroundToFrame(const QSize& backgroundSize)
{
    return QSize(backgroundSize.width() + getFrameWidth(),
                 qMax(backgroundSize.height(), getFrameHeight()));
}

// Returns the required frame width based on the current settings
int BattleFrame::getFrameWidth()
{
    return ((getEffectiveInitiativeType() != DMHelper::InitiativeType_None) ? _combatantFrame.width() : 0) +
           (_showCountdown ? _countdownFrame.width() : 0);
}

// Returns the required frame height based on the current settings
int BattleFrame::getFrameHeight()
{
    if(!_model)
    {
        qDebug() << "[Battle Frame] ERROR: Not possible to get frame height, no battle model is set!";
        return 0;
    }

    if(_model->getActiveCombatant())
    {
        if(getEffectiveInitiativeType() != DMHelper::InitiativeType_None)
            return 2 * _combatantFrame.height();
        else if(_showCountdown)
            return _countdownFrame.height();
    }

    return 0;
}

// Returns the maximum size for the given background size to fit in the given frame, retaining its aspect ratio
QSize BattleFrame::getTargetBackgroundSize(const QSize& originalBackgroundSize, const QSize& targetSize)
{
    QSize maximumResult = sizeFrameToBackground(targetSize);
    return originalBackgroundSize.scaled(maximumResult, Qt::KeepAspectRatio);
}

// Returns the maximum size for the given background size to fit in the current target size, retaining its aspect ratio and considering the current rotation
QSize BattleFrame::getRotatedTargetBackgroundSize(const QSize& originalBackgroundSize)
{
    return getTargetBackgroundSize(originalBackgroundSize, (_rotation % 180 == 0) ? _targetSize : _targetSize.transposed());
}

QSize BattleFrame::getRotatedTargetFrameSize(const QSize& originalBackgroundSize)
{
    if((_rotation == 0) || (_rotation == 180))
        return sizeBackgroundToFrame(originalBackgroundSize);
    else
        return sizeBackgroundToFrame(originalBackgroundSize.transposed()).transposed();
}

bool BattleFrame::convertPublishToScene(const QPointF& publishPosition, QPointF& scenePosition)
{
    qreal publishWidth = 0.0;
    qreal publishX = 0.0;
    qreal publishY = 0.0;

    if(_rotation == 0)
    {
        publishWidth = _targetLabelSize.width();
        publishX = publishPosition.x();
        publishY = publishPosition.y();
    }
    else if(_rotation == 90)
    {
        publishWidth = _targetLabelSize.height();
        publishX = publishPosition.y();
        publishY = 1.0 - publishPosition.x();
    }
    else if(_rotation == 180)
    {
        publishWidth = _targetLabelSize.width();
        publishX = 1.0 - publishPosition.x();
        publishY = 1.0 - publishPosition.y();
    }
    else if(_rotation == 270)
    {
        publishWidth = _targetLabelSize.height();
        publishX = 1.0 - publishPosition.y();
        publishY = publishPosition.x();
    }

    if(publishWidth <= 0)
        return false;

    scenePosition = QPointF((publishX * _publishRectValue.width()) + _publishRectValue.x(),
                            (publishY * _publishRectValue.height()) + _publishRectValue.y());

    return true;
}

void BattleFrame::updateCameraRect()
{
    if(_cameraRect)
    {
        //if(_isGridLocked)
        //    setGridScale(_gridLockScale * _cameraRect->getCameraRect().width() / static_cast<qreal>(_targetSize.width()));
        // A zero lock scale yields infinite sizes, which never compare equal and recurse via handleItemChanged
        if((_isGridLocked) && (_model) && (_gridLockScale > 0.0))
        {
            // Set the camera rect so that when published the grids on the target window will have the size of the lock scale
            LayerGrid* gridLayer = dynamic_cast<LayerGrid*>(_model->getLayerScene().getNearest(_model->getLayerScene().getSelectedLayer(), DMHelper::LayerType_Grid));
            qreal gridScale = gridLayer ? gridLayer->getConfig().getGridScale() : _model->getLayerScene().getScale();
            QRectF newCameraRect = _cameraRect->getCameraRect();
            newCameraRect.setWidth((static_cast<qreal>(_targetSize.width()) / _gridLockScale) * gridScale);
            newCameraRect.setHeight((static_cast<qreal>(_targetSize.height()) / _gridLockScale) * gridScale);
            if((newCameraRect.isValid()) && (newCameraRect != _cameraRect->getCameraRect()))
                _cameraRect->setCameraRect(newCameraRect);
        }

        _publishRectValue = _cameraRect->rect();
        _publishRectValue.moveTo(_cameraRect->pos());
        emit cameraRectChanged(_cameraRect->getCameraRect());
    }
    else
    {
        _publishRectValue = QRectF();
    }

    if(_model)
        _model->setCameraRect(_publishRectValue);
}

QRectF BattleFrame::getCameraRect()
{
    return _publishRectValue;
}

void BattleFrame::setCameraToView()
{
    if(!_cameraRect)
        return;

    QRectF viewRect = ui->graphicsView->mapToScene(ui->graphicsView->viewport()->rect()).boundingRect();

    if(_isGridLocked)
    {
        QRectF currentRect = _cameraRect->getCameraRect();
        QPointF newCenter = viewRect.center();
        currentRect.moveTo(newCenter.x() - (currentRect.width() / 2.0), newCenter.y() - (currentRect.height() / 2.0));
        viewRect = currentRect;
    }
    else
    {
        viewRect.adjust(1.0, 1.0, -1.0, -1.0);
    }

    _cameraRect->setCameraRect(viewRect);
    emit cameraRectChanged(viewRect);
}

BattleDialogModelEffect* BattleFrame::createEffect(int type, int size, int width, const QColor& color, const QString& filename)
{
    if(!_scene)
        return nullptr;

    BattleDialogModelEffect* result = nullptr;
    qreal scaledHalfSize;
    QPointF effectPosition = _scene->getCommandPosition() != DMHelper::INVALID_POINT ? _scene->getCommandPosition() : _scene->getViewportCenter();

    switch(type)
    {
        case BattleDialogModelEffect::BattleDialogModelEffect_Radius:
            result = BattleDialogModelEffectFactory::createEffectRadius(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Cone:
            result = BattleDialogModelEffectFactory::createEffectCone(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Cube:
            {
                LayerTokens* targetLayer = dynamic_cast<LayerTokens*>(_model->getLayerScene().getPriority(DMHelper::LayerType_Tokens));
                if(targetLayer)
                {
                    scaledHalfSize = static_cast<qreal>(size) * targetLayer->getScale() / (5.0 * 2.0);
                    effectPosition -= QPointF(scaledHalfSize, scaledHalfSize);
                    result = BattleDialogModelEffectFactory::createEffectCube(effectPosition, size, color);
                }
            }
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Line:
            result = BattleDialogModelEffectFactory::createEffectLine(effectPosition, size, width, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Object:
            result = BattleDialogModelEffectFactory::createEffectObject(effectPosition, QSize(width, size), color, filename);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_ObjectVideo:
            result = BattleDialogModelEffectFactory::createEffectObjectVideo(effectPosition, QSize(width, size), color, filename);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Smoke:
            result = BattleDialogModelEffectFactory::createEffectSmoke(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Fire:
            result = BattleDialogModelEffectFactory::createEffectFire(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Sparks:
            result = BattleDialogModelEffectFactory::createEffectSparks(effectPosition, size, color);
            break;
        case BattleDialogModelEffect::BattleDialogModelEffect_Light:
            result = BattleDialogModelEffectFactory::createEffectLight(effectPosition, size, color);
            break;
        default:
            break;
    }

    return result;
}

bool BattleFrame::isItemInEffect(QGraphicsPixmapItem* item, QGraphicsItem* effect)
{
    if((!item) || (!effect))
        return false;

    QGraphicsItem* collisionEffect = effect;
    for(QGraphicsItem* childEffect : effect->childItems())
    {
        if(childEffect->data(BATTLE_DIALOG_MODEL_EFFECT_ROLE).toInt() == BattleDialogModelEffect::BattleDialogModelEffectRole_Area)
            collisionEffect = childEffect;
    }

    if(item->childItems().count() > 0)
    {
        for(QGraphicsItem* childItem : item->childItems())
        {
            if((childItem) && (childItem->data(BATTLE_CONTENT_CHILD_INDEX).toInt() == BattleDialogItemChild_Area))
                return childItem->collidesWithItem(collisionEffect);
        }
    }

    return item->collidesWithItem(collisionEffect);
}

void BattleFrame::applyPersonalEffectToItem(QGraphicsPixmapItem* item)
{
    if(!item)
        return;

    // TODO: Add personal effects
}

void BattleFrame::startMovement(BattleDialogModelCombatant* combatant, QGraphicsPixmapItem* item, int speed)
{
    Q_UNUSED(speed);

    if((!combatant) || (!item) || (!_model))
        return;

    if((!_movementPixmap) || (!_model->getShowMovement()))
        return;

    LayerTokens* tokenLayer = combatant->getLayer();
    if(!tokenLayer)
        return;

    _moveStart = item->scenePos();
    _movementPixmap->setPos(_moveStart);

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if((campaign) && (campaign->getRuleset().getMovementType() == DMHelper::MovementType_Range))
    {
        QList<int> movementRanges = campaign->getRuleset().getMovementRanges();
        if(movementRanges.count() > 0)
        {
            int rangeSquares = 2 * (movementRanges.at(0) / 5) + 1;
            _moveRadius = tokenLayer->getScale() * rangeSquares;
            _movementPixmap->setRect(-_moveRadius/2.0, -_moveRadius/2.0, _moveRadius, _moveRadius);

            QList<QGraphicsItem *> childItems = _movementPixmap->childItems();
            if(childItems.count() == movementRanges.count() - 1)
            {
                for(int i = 1; i < movementRanges.count(); ++i)
                {
                    QGraphicsEllipseItem* rangeItem = dynamic_cast<QGraphicsEllipseItem*>(childItems.at(i - 1));
                    if(rangeItem)
                    {
                        rangeSquares = 2 * (movementRanges.at(i) / 5) + 1;
                        qreal rangeRadius = tokenLayer->getScale() * rangeSquares;
                        rangeItem->setRect(-rangeRadius/2.0, -rangeRadius/2.0, rangeRadius, rangeRadius);
                    }
                }
            }
        }
    }
    else
    {
        const QList<MovementModeHelper::MovementModeValue> modes = MovementModeHelper::getMovementModes(combatant);
        const QString selectedMode = combatant->getSelectedMovementMode().trimmed().toLower();
        const QString effectiveMode = MovementModeHelper::effectiveMovementModeKey(combatant, modes);
        if(selectedMode != effectiveMode)
            combatant->setSelectedMovementMode(effectiveMode);
        if(effectiveMode != QStringLiteral("custom"))
            combatant->clearCustomMovementSpeedFt();

        const int effectiveSpeed = MovementModeHelper::effectiveMovementSpeedFt(combatant);
        int speedSquares = 2 * (effectiveSpeed / 5) + 1;
        _moveRadius = tokenLayer->getScale() * speedSquares;
        if(_moveRadius <= tokenLayer->getScale())
            return;

        _movementPixmap->setRect(-_moveRadius/2.0, -_moveRadius/2.0, _moveRadius, _moveRadius);
    }

    _movementPixmap->setVisible(true);

    emit movementChanged(true, combatant, _moveRadius);
}

void BattleFrame::updateMovement(BattleDialogModelCombatant* combatant, QGraphicsPixmapItem* item)
{
    if((!combatant) || (!item) || (!_model))
        return;

    LayerTokens* tokenLayer = combatant->getLayer();
    if(!tokenLayer)
        return;

    QPointF combatantPos = item->scenePos();
    QPointF diff = _moveStart - combatantPos;
    _moveStart = combatantPos;
    qreal delta = qSqrt((diff.x() * diff.x()) + (diff.y() * diff.y()));

    if(tokenLayer->getScale() > 0)
        combatant->incrementMoved(5.0 * delta / static_cast<qreal>(tokenLayer->getScale()));

    if(!_movementPixmap)
        return;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if((campaign) && (campaign->getRuleset().getMovementType() == DMHelper::MovementType_Range))
        return;

    if(_model->getShowMovement())
    {
        if(_moveRadius > tokenLayer->getScale())
            _moveRadius -= 2 * delta;

        if(_moveRadius <= tokenLayer->getScale())
        {
            _moveRadius = tokenLayer->getScale();
            _movementPixmap->setVisible(false);
        }
    }

    if(_moveRadius <= tokenLayer->getScale())
    {
        _moveRadius = tokenLayer->getScale();
        _movementPixmap->setVisible(false);
    }
    else
    {
        _moveStart = combatantPos;
    }

    _movementPixmap->setPos(combatantPos);
    _movementPixmap->setRect(-_moveRadius/2.0, -_moveRadius/2.0, _moveRadius, _moveRadius);

    emit movementChanged(_movementPixmap->isVisible(), combatant, _moveRadius);
}

void BattleFrame::endMovement()
{
    if(!_movementPixmap)
        return;

//    _movementPixmap->setRotation(0.0);
    _movementPixmap->setVisible(false);
    emit movementChanged(false, nullptr, 0.0);
}

QPixmap BattleFrame::getPointerPixmap()
{
    if(!_pointerFile.isEmpty())
    {
        QPixmap result;
        if(result.load(_pointerFile))
            return result;
    }

    return QPixmap(":/img/data/arrow.png");
}

QCursor BattleFrame::createPointerCursor(const QPixmap& pointerPixmap)
{
    const QPixmap scaledPixmap = pointerPixmap.scaled(DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const QPoint hotspot = PublishGLRenderer::pointerHotspot(scaledPixmap.toImage());
    return QCursor(scaledPixmap, hotspot.x(), hotspot.y());
}

void BattleFrame::prepareStateMachine()
{
    /* BUG:
     * so this is the actual 3.
1 - select a player view area
2- turn edit mode on.
3 - click the FoW area clear button
4 - realize you still have edit mode on
5 - turn edit mode off.
    => in the top ribbon the only icon lighted up now is FoW Area
6 - try to clear fog of war inside player view
instead move the player view
*/

    _stateMachine.addState(new BattleFrameState(DMHelper::BattleFrameState_CombatantEdit, BattleFrameState::BattleFrameStateType_Base));

    BattleFrameState* zoomSelectState = new BattleFrameState(DMHelper::BattleFrameState_ZoomSelect, BattleFrameState::BattleFrameStateType_Transient, QPixmap(":/img/data/icon_zoomselectcursor.png"), 32, 32);
    connect(zoomSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::zoomSelectToggled);
    connect(zoomSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::setItemsInert);
    _stateMachine.addState(zoomSelectState);

    BattleFrameState* cameraSelectState = new BattleFrameState(DMHelper::BattleFrameState_CameraSelect, BattleFrameState::BattleFrameStateType_Transient, QPixmap(":/img/data/icon_cameraselectcursor.png"), 32, 32);
    connect(cameraSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::cameraSelectToggled);
    connect(cameraSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::setItemsInert);
    _stateMachine.addState(cameraSelectState);

    BattleFrameState* cameraEditState = new BattleFrameState(DMHelper::BattleFrameState_CameraEdit, BattleFrameState::BattleFrameStateType_Persistent);
    connect(cameraEditState, &BattleFrameState::stateChanged, this, &BattleFrame::cameraEditToggled);
    connect(cameraEditState, &BattleFrameState::stateChanged, this, &BattleFrame::setCameraSelectable);
    _stateMachine.addState(cameraEditState);

    BattleFrameState* distanceState = new BattleFrameState(DMHelper::BattleFrameState_Distance, BattleFrameState::BattleFrameStateType_Persistent, QPixmap(":/img/data/icon_distancecursor.png"), 32, 32);
    connect(distanceState, &BattleFrameState::stateChanged, this, &BattleFrame::distanceToggled);
    _stateMachine.addState(distanceState);

    BattleFrameState* freeDistanceState = new BattleFrameState(DMHelper::BattleFrameState_FreeDistance, BattleFrameState::BattleFrameStateType_Persistent, QPixmap(":/img/data/icon_distancecursor.png"), 32, 32);
    connect(freeDistanceState, &BattleFrameState::stateChanged, this, &BattleFrame::freeDistanceToggled);
    _stateMachine.addState(freeDistanceState);

    BattleFrameState* drawState = new BattleFrameState(DMHelper::BattleFrameState_Draw, BattleFrameState::BattleFrameStateType_Persistent, QPixmap(":/img/data/icon_edit.png"), 58,350);
    {
        // Scale draw cursor to half the standard size
        QPixmap drawPixmap(":/img/data/icon_edit.png");
        int drawCursorSize = DMHelper::CURSOR_SIZE / 2;
        QPixmap scaled = drawPixmap.scaled(drawCursorSize, drawCursorSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        drawState->setCursor(QCursor(scaled,
                                     58 * drawCursorSize / drawPixmap.width(),
                                     350 * drawCursorSize / drawPixmap.height()));
    }
    connect(drawState, &BattleFrameState::stateChanged, this, &BattleFrame::handleDrawToggled);
    connect(drawState, &BattleFrameState::stateChanged, this, &BattleFrame::drawToggled);
    connect(drawState, SIGNAL(cursorChanged(const QCursor&)), this, SLOT(stateUpdated()));
    _stateMachine.addState(drawState);

    BattleFrameState* pointerState = new BattleFrameState(DMHelper::BattleFrameState_Pointer, BattleFrameState::BattleFrameStateType_Persistent);
    pointerState->setCursor(createPointerCursor(getPointerPixmap()));
    connect(pointerState, &BattleFrameState::stateChanged, this, &BattleFrame::pointerToggled);
    connect(this, SIGNAL(pointerChanged(const QCursor&)), pointerState, SLOT(setCursor(const QCursor&)));
    connect(pointerState, SIGNAL(cursorChanged(const QCursor&)), this, SLOT(stateUpdated()));
    _stateMachine.addState(pointerState);

    BattleFrameState* fowSelectState = new BattleFrameState(DMHelper::BattleFrameState_FoWSelect, BattleFrameState::BattleFrameStateType_Transient, QPixmap(":/img/data/icon_selectcursor.png"), 32, 32);
    connect(fowSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::foWSelectToggled);
    connect(fowSelectState, &BattleFrameState::stateChanged, this, &BattleFrame::setItemsInert);
    _stateMachine.addState(fowSelectState);

    BattleFrameState* fowEditState = new BattleFrameState(DMHelper::BattleFrameState_FoWEdit, BattleFrameState::BattleFrameStateType_Persistent);
    connect(fowEditState, &BattleFrameState::stateChanged, this, &BattleFrame::foWEditToggled);
    connect(fowEditState, SIGNAL(stateChanged(bool)), this, SLOT(setEditMode()));
    connect(_mapDrawer, SIGNAL(cursorChanged(const QCursor&)), fowEditState, SLOT(setCursor(const QCursor&)));
    connect(fowEditState, SIGNAL(cursorChanged(const QCursor&)), this, SLOT(stateUpdated()));
    _stateMachine.addState(fowEditState);

    BattleFrameState* mapMoveState = new BattleFrameState(DMHelper::BattleFrameState_MapMove, BattleFrameState::BattleFrameStateType_Transient, QPixmap(":/img/data/icon_selectcursor.png"), 32, 32);
    mapMoveState->setCursor(QCursor(Qt::OpenHandCursor));
    connect(_scene, &BattleDialogGraphicsScene::mapMoveToggled, this, [=]() {_stateMachine.toggleState(DMHelper::BattleFrameState_MapMove);});
    connect(this, &BattleFrame::mapMoveToggled, this, [this, mapMoveState]() {mapMoveState->setCursor(this->_mouseDown ? QCursor(Qt::ClosedHandCursor) : QCursor(Qt::OpenHandCursor));});
    connect(mapMoveState, SIGNAL(cursorChanged(const QCursor&)), this, SLOT(stateUpdated()));
    _stateMachine.addState(mapMoveState);

    _stateMachine.reset();
}

RuleHealth* BattleFrame::currentRuleHealth() const
{
    if(!_battle)
        return nullptr;

    Campaign* campaign = dynamic_cast<Campaign*>(_battle->getParentByType(DMHelper::CampaignType_Campaign));
    if(!campaign)
        return nullptr;

    return campaign->getRuleset().getRuleHealth();
}

bool BattleFrame::isCombatantDead(const BattleDialogModelCombatant* combatant) const
{
    if(!combatant)
        return false;

    if(RuleHealth* health = currentRuleHealth())
        return health->isDead(combatant);

    // Pre-RuleHealth fallback: behaviour matches the original 5e-only check.
    return combatant->getHitPoints() <= 0;
}

bool BattleFrame::shouldShowCombatant(const BattleDialogModelCombatant* combatant, bool aliveVisible, bool deadVisible) const
{
    if(!combatant)
        return false;

    bool visible = ((!isCombatantDead(combatant)) ||
                    (combatant->getCombatantType() == DMHelper::CombatantType_Character)) ? aliveVisible : deadVisible;

    LayerTokens* tokensLayer = combatant->getLayer();
    if((tokensLayer) && (!tokensLayer->getLayerVisibleDM()) && (!tokensLayer->getLayerVisiblePlayer()))
        visible = false;

    return visible;
}

QUndoStack* BattleFrame::getBattleUndoStack() const
{
    return UndoSupport::getEntryStack(_battle);
}

void BattleFrame::setDisplayFilter(DisplayFilter filter, bool show)
{
    if(!_model)
        return;

    bool oldValue = false;
    QString text;
    UndoObjectValue::Setter setter;
    switch(filter)
    {
        case DisplayFilter_Living:
            oldValue = _model->getShowAlive();
            text = show ? tr("Show Living Combatants") : tr("Hide Living Combatants");
            setter = [](CampaignObjectBase* object, const QVariant& value) {
                if(BattleDialogModel* model = dynamic_cast<BattleDialogModel*>(object))
                    model->setShowAlive(value.toBool());
            };
            break;
        case DisplayFilter_Dead:
            oldValue = _model->getShowDead();
            text = show ? tr("Show Dead Combatants") : tr("Hide Dead Combatants");
            setter = [](CampaignObjectBase* object, const QVariant& value) {
                if(BattleDialogModel* model = dynamic_cast<BattleDialogModel*>(object))
                    model->setShowDead(value.toBool());
            };
            break;
        case DisplayFilter_Effects:
            oldValue = _model->getShowEffects();
            text = show ? tr("Show Effects") : tr("Hide Effects");
            setter = [](CampaignObjectBase* object, const QVariant& value) {
                if(BattleDialogModel* model = dynamic_cast<BattleDialogModel*>(object))
                    model->setShowEffects(value.toBool());
            };
            break;
        case DisplayFilter_Movement:
            oldValue = _model->getShowMovement();
            text = show ? tr("Show Movement") : tr("Hide Movement");
            setter = [](CampaignObjectBase* object, const QVariant& value) {
                if(BattleDialogModel* model = dynamic_cast<BattleDialogModel*>(object))
                    model->setShowMovement(value.toBool());
            };
            break;
        default:
            return;
    }

    if(oldValue == show)
        return;

    // The step sets the value when pushed (and without a history it only does that)
    UndoSupport::push(getBattleUndoStack(), new UndoObjectValue(_model, _model->getID(), text, setter, oldValue, show));
}

void BattleFrame::handleGestureStarted()
{
    _gestureObjects.clear();
    _gestureMarkers.clear();
    _gestureDrawObjects.clear();
    _gesturePartyIcons.clear();
    _gestureActive = false;

    if(!_model)
        return;

    // Where every token, effect and marker is now: whatever differs at the release was moved by this gesture
    const QList<Layer*> tokenLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Tokens);
    for(Layer* layer : tokenLayers)
    {
        LayerTokens* tokenLayer = dynamic_cast<LayerTokens*>(layer);
        if(!tokenLayer)
            continue;

        if(tokenLayer->hasPartyIcon())
            _gesturePartyIcons.append({tokenLayer, tokenLayer->getPartyPosition()});

        const QList<BattleDialogModelCombatant*> combatants = tokenLayer->getCombatants();
        for(BattleDialogModelCombatant* combatant : combatants)
        {
            if(combatant)
                _gestureObjects.append({combatant, combatant->getPosition(), combatant->getRotation()});
        }

        const QList<BattleDialogModelEffect*> effects = tokenLayer->getEffects();
        for(BattleDialogModelEffect* effect : effects)
        {
            if(effect)
                _gestureObjects.append({effect, effect->getPosition(), effect->getRotation()});
        }
    }

    const QList<UndoMarker*> markers = _model->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if(marker)
            _gestureMarkers.append({marker, marker->getMarker().getPosition()});
    }

    const QList<Layer*> drawLayers = _model->getLayerScene().getLayers(DMHelper::LayerType_Draw);
    for(Layer* layer : drawLayers)
    {
        LayerDraw* drawLayer = dynamic_cast<LayerDraw*>(layer);
        if(!drawLayer)
            continue;

        const QList<LayerDrawObject*> drawObjects = drawLayer->getDrawState().getObjects();
        for(LayerDrawObject* drawObject : drawObjects)
        {
            if(drawObject)
                _gestureDrawObjects.append({drawLayer, drawObject, drawObject->getPosition()});
        }
    }

    _gestureActive = true;
}

void BattleFrame::handleGestureFinished()
{
    if(!_gestureActive)
        return;

    _gestureActive = false;
    QList<ObjectPlacement> gestureObjects;
    QList<MarkerPlacement> gestureMarkers;
    QList<DrawPlacement> gestureDrawObjects;
    QList<PartyPlacement> gesturePartyIcons;
    gestureObjects.swap(_gestureObjects);
    gestureMarkers.swap(_gestureMarkers);
    gestureDrawObjects.swap(_gestureDrawObjects);
    gesturePartyIcons.swap(_gesturePartyIcons);

    if(!_model)
        return;

    UndoBattleMove* move = new UndoBattleMove(_model);
    for(const ObjectPlacement& placement : std::as_const(gestureObjects))
    {
        BattleDialogModelObject* object = placement.object;
        if((!object) || (!object->getLayer()))
            continue;

        if((object->getPosition() != placement.position) || (object->getRotation() != placement.rotation))
            move->addObject(object, placement.position, placement.rotation, object->getPosition(), object->getRotation());
    }

    const QList<UndoMarker*> currentMarkers = _model->getMarkers();
    for(const MarkerPlacement& placement : std::as_const(gestureMarkers))
    {
        UndoMarker* marker = placement.marker;
        if((!marker) || (!currentMarkers.contains(marker)))
            continue;

        if(marker->getMarker().getPosition() != placement.position)
            move->addMarker(marker, placement.position, marker->getMarker().getPosition());
    }

    for(const DrawPlacement& placement : std::as_const(gestureDrawObjects))
    {
        if((!placement.layer) || (!placement.object) || (placement.layer->getDrawState().indexOf(placement.object.data()) < 0))
            continue;

        if(placement.object->getPosition() != placement.position)
            move->addDrawObject(placement.layer, placement.object, placement.position, placement.object->getPosition());
    }

    for(const PartyPlacement& placement : std::as_const(gesturePartyIcons))
    {
        if((placement.layer) && (placement.layer->getPartyPosition() != placement.position))
            move->addPartyIcon(placement.layer, placement.position, placement.layer->getPartyPosition());
    }

    if(move->isEmpty())
    {
        delete move;
        return;
    }

    move->updateText();
    UndoSupport::push(getBattleUndoStack(), move);
}

void BattleFrame::handleEffectsRemoveRequested(const QList<BattleDialogModelEffect*>& effects)
{
    QList<BattleDialogModelObject*> objects;
    for(BattleDialogModelEffect* effect : effects)
    {
        if(effect)
            objects.append(effect);
    }

    removeObjectsUndoable(objects);
}

void BattleFrame::handleEffectsAboutToBeEdited(const QList<BattleDialogModelEffect*>& effects)
{
    _pendingEffectEdit.reset();
    if((!_model) || (effects.isEmpty()) || (UndoSupport::Guard::isActive()))
        return;

    _pendingEffectEdit = std::make_unique<UndoBattleEffectEdit>();
    _pendingEffectEdit->captureBefore(effects);
}

void BattleFrame::handleEffectsEdited(const QList<BattleDialogModelEffect*>& effects)
{
    Q_UNUSED(effects);

    if(!_pendingEffectEdit)
        return;

    std::unique_ptr<UndoBattleEffectEdit> edit = std::move(_pendingEffectEdit);
    if(edit->captureAfter())
        UndoSupport::push(getBattleUndoStack(), edit.release());
}

void BattleFrame::handleFowActionAdded(LayerFow* layer, int actionType)
{
    if(!layer)
        return;

    const char* text = nullptr;
    switch(actionType)
    {
        case BattleFrameMapDrawer::FowActionType_Cover: text = "Cover Fog"; break;
        case BattleFrameMapDrawer::FowActionType_Clear: text = "Clear Fog"; break;
        case BattleFrameMapDrawer::FowActionType_Fill: text = "Fill Fog"; break;
        case BattleFrameMapDrawer::FowActionType_Reveal:
        default: text = "Reveal Fog"; break;
    }

    UndoSupport::push(getBattleUndoStack(), new UndoBattleFow(layer, QCoreApplication::translate("UndoBattle", text)));
}

void BattleFrame::handleDrawObjectAdded(LayerDraw* layer, LayerDrawObject* object)
{
    if((layer) && (object))
        UndoSupport::push(getBattleUndoStack(), new UndoBattleDraw(layer, {object}, UndoBattleDraw::Mode_Add));
}

void BattleFrame::handleDrawObjectsRemoveRequested(LayerDraw* layer, const QList<LayerDrawObject*>& objects)
{
    if((!layer) || (objects.isEmpty()))
        return;

    // The step removes them (its first redo) and keeps them so they can come back
    UndoSupport::push(getBattleUndoStack(), new UndoBattleDraw(layer, objects, UndoBattleDraw::Mode_Remove));
}

void BattleFrame::removeObjectsUndoable(const QList<BattleDialogModelObject*>& objects)
{
    if((!_model) || (objects.isEmpty()))
        return;

    // Added objects still waiting for their step go first, so the steps stay in order
    flushAddedObjects();
    UndoSupport::push(getBattleUndoStack(), new UndoBattleObjects(_model, objects, UndoBattleObjects::Mode_Remove));
}

void BattleFrame::recordAddedObject(BattleDialogModelObject* object)
{
    // Objects put back by an undo step are not new
    if((!object) || (!_model) || (UndoSupport::Guard::isActive()))
        return;

    QUndoStack* undoStack = getBattleUndoStack();
    if(!undoStack)
        return;

    if((!_pendingAddedObjects.isEmpty()) && ((_pendingAddedModel != _model) || (_pendingAddedStack != undoStack)))
        flushAddedObjects();

    if(_pendingAddedObjects.isEmpty())
    {
        _pendingAddedModel = _model;
        _pendingAddedStack = undoStack;
        QTimer::singleShot(0, this, &BattleFrame::flushAddedObjects);
    }

    _pendingAddedObjects.append(object);
}

void BattleFrame::flushAddedObjects()
{
    QList<BattleDialogModelObject*> objects;
    for(const QPointer<BattleDialogModelObject>& object : std::as_const(_pendingAddedObjects))
    {
        if((object) && (object->getLayer()) && (!objects.contains(object.data())))
            objects.append(object.data());
    }

    BattleDialogModel* model = _pendingAddedModel;
    QUndoStack* undoStack = _pendingAddedStack;
    _pendingAddedObjects.clear();
    _pendingAddedModel = nullptr;
    _pendingAddedStack = nullptr;

    if((objects.isEmpty()) || (!model) || (!undoStack))
        return;

    UndoSupport::push(undoStack, new UndoBattleObjects(model, objects, UndoBattleObjects::Mode_Add));
}

void BattleFrame::handleUndoIndexChanged()
{
    if(!_model)
        return;

    // The initiative list follows tokens an undo step put back or took away
    const QList<BattleDialogModelCombatant*> combatants = _model->getCombatantList();
    bool widgetsMatch = (combatants.count() == _combatantWidgets.count());
    for(int i = 0; (widgetsMatch) && (i < combatants.count()); ++i)
    {
        if(!_combatantWidgets.value(combatants.at(i)))
            widgetsMatch = false;
    }

    if(!widgetsMatch)
        recreateCombatantWidgets();

    // After an undo or redo (not a new step) the list shows the combat state it put back, and that state is the one to
    // compare the next change with
    if(!UndoSupport::isPushing())
    {
        syncCombatWidgets();

        // The pane's layer button shows the layers a step added, removed, moved or renamed
        emit setLayers(_model->getLayerScene().getLayers(), _model->getLayerScene().getSelectedLayerIndex());

        // The ribbon shows the grid and party icon a step put back; measuring uses that grid
        if(LayerGrid* gridLayer = getCurrentGridLayer())
        {
            _scene->setDistanceScale(gridLayer->getConfig().getGridScale());
            emit gridConfigChanged(gridLayer->getConfig());
        }
        _scene->applyDistanceScale();
        applyWorldMapSettings();
    }

    updateHighlights();
    emitLairActionsState();
    syncMarkerItems();

    // A new step: tokens it added are compared from now on. A combat change still waiting is recorded first (it takes
    // the state again itself); combatants that came or went meanwhile don't count in it.
    if((!UndoSupport::isPushing()) || ((!_combatCheckPending) && (_combatActionDepth == 0)))
        resetCombatRest();
}

void BattleFrame::scheduleCombatCheck()
{
    // What an undo step changes is that step's (the rest state is taken again after it)
    if((!_model) || (_combatCheckPending) || (UndoSupport::Guard::isActive()))
        return;

    _combatCheckPending = true;
    QMetaObject::invokeMethod(this, &BattleFrame::commitCombatChange, Qt::QueuedConnection);
}

void BattleFrame::commitCombatChange()
{
    _combatCheckPending = false;

    // An action still running (in one of its dialogs) is recorded when it ends
    if(_combatActionDepth > 0)
        return;

    const QString actionText = _combatActionText;
    _combatActionText.clear();

    if((!_model) || (_combatRestModel != _model))
    {
        resetCombatRest();
        return;
    }

    if(UndoSupport::Guard::isActive())
        return;

    BattleCombatState before = _combatRest;
    BattleCombatState after = BattleCombatState::capture(_model);
    _combatRest = after;
    BattleCombatState::reduce(before, after);
    if((before.isEmpty()) && (after.isEmpty()))
        return;

    QUndoStack* undoStack = getBattleUndoStack();
    if(!undoStack)
        return;

    QString text = actionText;
    if(text.isEmpty())
    {
        BattleDialogModelCombatant* combatant = after.singleCombatant();
        const int fields = BattleCombatState::changedFields(before, after);
        const bool onlyCombatant = (!after.hasOrder()) && (!after.hasActive()) && (!after.hasGroups());
        if((combatant) && (onlyCombatant) && (fields == BattleCombatState::Field_HitPoints))
            text = tr("Change Hit Points of %1").arg(combatant->getName());
        else if((combatant) && (onlyCombatant) && (fields == BattleCombatState::Field_Conditions))
            text = tr("Change Conditions of %1").arg(combatant->getName());
        else if((combatant) && (onlyCombatant) && (fields == BattleCombatState::Field_Initiative))
            text = tr("Change Initiative of %1").arg(combatant->getName());
        else if((combatant) && (onlyCombatant))
            text = tr("Change %1").arg(combatant->getName());
        else if((after.changedCombatantCount() == 0) && (!after.hasOrder()) && (!after.hasGroups()) && (after.hasActive()))
            text = tr("Change Active Combatant");
        else if((after.changedCombatantCount() == 0) && (!after.hasGroups()) && (after.hasOrder()))
            text = tr("Reorder Initiative");
        else if((after.changedCombatantCount() == 0) && (after.hasGroups()))
            text = tr("Change Group");
        else
            text = tr("Change Combat");
    }

    UndoSupport::push(undoStack, new UndoBattleCombat(_model, before, after, text, !actionText.isEmpty()));
}

BattleFrame::CombatActionScope::CombatActionScope(BattleFrame* frame, const QString& text) :
    _frame(frame)
{
    if(_frame)
        _frame->beginCombatAction(text);
}

BattleFrame::CombatActionScope::~CombatActionScope()
{
    if(_frame)
        _frame->endCombatAction();
}

void BattleFrame::beginCombatAction(const QString& text)
{
    // An action inside another (Roll sorts) is part of the outer one's step
    if(_combatActionDepth > 0)
    {
        ++_combatActionDepth;
        return;
    }

    // Earlier changes not yet recorded keep their own name
    if(_combatCheckPending)
        commitCombatChange();

    _combatActionDepth = 1;
    _combatActionText = text;
}

void BattleFrame::endCombatAction()
{
    if((_combatActionDepth <= 0) || (--_combatActionDepth > 0))
        return;

    // The check records the action's changes under its name, or just forgets the name if nothing changed
    scheduleCombatCheck();
    if(!_combatCheckPending)
        _combatActionText.clear();
}

void BattleFrame::resetCombatRest()
{
    _combatRestModel = _model;
    _combatRest = BattleCombatState::capture(_model);
}

void BattleFrame::connectCombatWatch(BattleDialogModelCombatant* combatant)
{
    if(!combatant)
        return;

    // Changes that don't (always) mark the battle as changed
    connect(combatant, &BattleDialogModelCombatant::conditionsChanged, this, &BattleFrame::scheduleCombatCheck, Qt::UniqueConnection);
    if(BattleDialogModelMonsterBase* monster = qobject_cast<BattleDialogModelMonsterBase*>(combatant))
    {
        connect(monster, &BattleDialogModelMonsterBase::dataChanged, this, &BattleFrame::scheduleCombatCheck, Qt::UniqueConnection);
        connect(monster, &BattleDialogModelMonsterBase::resourceCountChanged, this, &BattleFrame::scheduleCombatCheck, Qt::UniqueConnection);
    }
}

void BattleFrame::syncCombatWidgets()
{
    if(!_model)
        return;

    reorderCombatantWidgets();

    BattleDialogModelCombatant* active = _model->getActiveCombatant();
    const QList<BattleDialogModelCombatant*> combatants = _model->getCombatantList();
    for(BattleDialogModelCombatant* combatant : combatants)
    {
        if(!combatant)
            continue;

        CombatantWidget* widget = _combatantWidgets.value(combatant);
        if(widget)
            widget->setActive(combatant == active);
        updateCombatantWidget(combatant);
        updateCombatantIcon(combatant);
    }

    QMapIterator<QUuid, QPointer<CombatantGroupWidget>> groupIt(_groupWidgets);
    while(groupIt.hasNext())
    {
        groupIt.next();
        if(groupIt.value())
            groupIt.value()->setActive((active) && (active->getGroupId() == groupIt.key()));
    }

    // The highlight follows the active token, as setActiveCombatant arranges it
    if(active)
        connect(active, SIGNAL(objectMoved(BattleDialogModelObject*)), this, SLOT(updateHighlights()), static_cast<Qt::ConnectionType>(Qt::AutoConnection | Qt::UniqueConnection));
}

void BattleFrame::syncMarkerItems()
{
    if((!_model) || (!_scene))
        return;

    // A marker brought back by undo needs its graphics item again
    const QList<UndoMarker*> markers = _model->getMarkers();
    for(UndoMarker* marker : markers)
    {
        if((marker) && (!marker->getMarkerItem()))
            marker->createMarkerItem(_scene, getMarkerFullSize());
    }

    applyMarkerVisibility();
}
