#include "controlhub.h"
#include "campaignobjectframe.h"
#include "dmconstants.h"
#include "publishbuttonproxy.h"
#include "ribbonmain.h"
#include "ribbontabfile.h"
#include "ribbontabcampaign.h"
#include "ribbontabtools.h"
#include "ribbontabbattlemap.h"
#include "ribbontabbattleview.h"
#include "ribbontabbattle.h"
#include "ribbontabtext.h"
#include "ribbontabworldmap.h"
#include "ribbontabaudio.h"
#include "ribbontablegacy.h"
#include "ribbontabmap.h"
#include "publishbuttonribbon.h"
#include "controlgroupmanager.h"
#include <QScopedValueRollback>
#include <QDebug>

// The Campaign tab comes right after the DMHelper tab
static constexpr int CAMPAIGN_TAB_POSITION = 1;

ControlHub::ControlHub(RibbonMain* ribbon, QWidget* tabParent, QBoxLayout* toolboxLayout, QObject* parent) :
    QObject(parent),
    _ribbon(ribbon),
    _fileControls(nullptr),
    _campaignControls(nullptr),
    _toolsControls(nullptr),
    _battleMapControls(nullptr),
    _battleViewControls(nullptr),
    _battleControls(nullptr),
    _textControls(nullptr),
    _worldMapControls(nullptr),
    _audioControls(nullptr),
    _legacyControls(nullptr),
    _mapTab(nullptr),
    _playersWindowControls(nullptr),
    _groupManager(nullptr),
    _editorTabSelected(false),
    _updatingTabs(false),
    _activeFrame(),
    _publishFrame(),
    _publishConnections()
{
    // The DMHelper (File) tab is always shown, the Campaign tab while a campaign is open (see setCampaignOpen)
    _fileControls = new RibbonTabFile(tabParent);
    _ribbon->enableTab(_fileControls);
    _campaignControls = new RibbonTabCampaign(tabParent);
    _campaignControls->hide();

    // Controllers whose controls are placed by the group manager (in the Map tab or the toolbox): never shown as tabs
    _toolsControls = new RibbonTabTools(tabParent);
    _toolsControls->hide();
    _battleMapControls = new RibbonTabBattleMap(tabParent);
    _battleMapControls->hide();
    _battleViewControls = new RibbonTabBattleView(tabParent);
    _battleViewControls->hide();
    _battleControls = new RibbonTabBattle(tabParent);
    _battleControls->hide();
    _worldMapControls = new RibbonTabWorldMap(tabParent);
    _worldMapControls->hide();
    _playersWindowControls = new PublishButtonRibbon(tabParent);
    _playersWindowControls->hide();
    _ribbon->setPublishButtons(_playersWindowControls);

    // The Legacy tab keeps its controls but is not shown (its Statistics button is with the combat controls)
    _legacyControls = new RibbonTabLegacy(tabParent);
    _legacyControls->hide();

    // The editor tabs are shown for the entry types that use them (see showControlsForType)
    _mapTab = new RibbonTabMap(tabParent);
    _mapTab->hide();
    _textControls = new RibbonTabText(tabParent);
    _textControls->hide();
    _audioControls = new RibbonTabAudio(tabParent);
    _audioControls->hide();

    // The map and battle controls: ALWAYS in the Map tab, PREP/PLAY in the Map tab in that mode and in the toolbox in
    // the other one, NEVER (and the Player's Window group) in the toolbox. Draw and Fog of War lead with their on/off
    // button, the other controls to its right.
    _groupManager = new ControlGroupManager(_mapTab, toolboxLayout, this);
    const int playersWindowGroup = _groupManager->addGroup(tr("Player's Window"), ControlGroupManager::Category_Global, _playersWindowControls->getPlayersWindowControls());
    _groupManager->addGroup(tr("View"), ControlGroupManager::Category_Always, _battleViewControls->getViewControls());
    const int gridGroup = _groupManager->addGroup(tr("Grid"), ControlGroupManager::Category_Prep, _battleMapControls->getGridControls());
    const int addGroup = _groupManager->addGroup(tr("Add"), ControlGroupManager::Category_Prep, _battleControls->getAddControls() << _worldMapControls->getAddMarkerButton());
    const int tableDisplayGroup = _groupManager->addGroup(tr("Table Display"), ControlGroupManager::Category_Prep, _toolsControls->getTableDisplayControls());
    const int cameraGroup = _groupManager->addGroup(tr("Camera"), ControlGroupManager::Category_Play, _battleViewControls->getCameraControls());
    const int fogGroup = _groupManager->addGroup(tr("Fog of War"), ControlGroupManager::Category_Play, _battleMapControls->getFoWControls(), 1);
    const int actionsGroup = _groupManager->addGroup(tr("Actions"), ControlGroupManager::Category_Play, _battleControls->getActionControls());
    const int partyGroup = _groupManager->addGroup(tr("Party"), ControlGroupManager::Category_Play, _worldMapControls->getPartyControls());
    const int measureGroup = _groupManager->addGroup(tr("Measure Distance"), ControlGroupManager::Category_Never, _battleViewControls->getMeasureControls());
    const int drawGroup = _groupManager->addGroup(tr("Draw"), ControlGroupManager::Category_Never, _battleViewControls->getDrawControls() + _battleViewControls->getDrawSettingsControls(), 1);
    const int displayGroup = _groupManager->addGroup(tr("Display"), ControlGroupManager::Category_Never, _battleControls->getDisplayControls() << _worldMapControls->getShowMarkersButton());
    const int combatGroup = _groupManager->addGroup(tr("Combat"), ControlGroupManager::Category_Never, _battleControls->getCombatControls() << _legacyControls->getStatisticsButton());

    // The toolbox order of each mode (user decision 2026-12-30; Table Display, not in the user's PLAY list, follows Grid)
    _groupManager->setToolboxOrder(false, {playersWindowGroup, measureGroup, cameraGroup, fogGroup, drawGroup, actionsGroup, partyGroup, displayGroup, combatGroup});
    _groupManager->setToolboxOrder(true, {playersWindowGroup, measureGroup, addGroup, drawGroup, gridGroup, tableDisplayGroup, displayGroup, combatGroup});
    _groupManager->setCompactFields(_battleMapControls->getCompactGridFields());
    _groupManager->initialize();

    connect(_ribbon, &QTabWidget::currentChanged, this, &ControlHub::handleRibbonTabChanged);
}

ControlHub::~ControlHub()
{
    for(const QMetaObject::Connection& connection : std::as_const(_publishConnections))
        disconnect(connection);
}

RibbonMain* ControlHub::getRibbon() const
{
    return _ribbon;
}

PublishButtonProxy* ControlHub::getPublishControls() const
{
    return _ribbon ? _ribbon->getPublishRibbon() : nullptr;
}

RibbonTabFile* ControlHub::getFileControls() const
{
    return _fileControls;
}

RibbonTabCampaign* ControlHub::getCampaignControls() const
{
    return _campaignControls;
}

RibbonTabTools* ControlHub::getToolsControls() const
{
    return _toolsControls;
}

RibbonTabBattleMap* ControlHub::getBattleMapControls() const
{
    return _battleMapControls;
}

RibbonTabBattleView* ControlHub::getBattleViewControls() const
{
    return _battleViewControls;
}

RibbonTabBattle* ControlHub::getBattleControls() const
{
    return _battleControls;
}

RibbonTabText* ControlHub::getTextControls() const
{
    return _textControls;
}

RibbonTabWorldMap* ControlHub::getWorldMapControls() const
{
    return _worldMapControls;
}

RibbonTabAudio* ControlHub::getAudioControls() const
{
    return _audioControls;
}

RibbonTabLegacy* ControlHub::getLegacyControls() const
{
    return _legacyControls;
}

RibbonTabMap* ControlHub::getMapTab() const
{
    return _mapTab;
}

PublishButtonRibbon* ControlHub::getPlayersWindowControls() const
{
    return _playersWindowControls;
}

CampaignObjectFrame* ControlHub::getActiveFrame() const
{
    return _activeFrame;
}

CampaignObjectFrame* ControlHub::getPublishFrame() const
{
    return _publishFrame;
}

void ControlHub::showControlsForType(int objectType)
{
    if(!_ribbon)
        return;

    // Removing the current tab makes Qt select another one: that is not the DM's choice, so it is not remembered
    QScopedValueRollback<bool> updatingGuard(_updatingTabs, true);

    bool mapControls = false;
    switch(objectType)
    {
        case DMHelper::CampaignType_Battle:
        case DMHelper::CampaignType_BattleContent:
            mapControls = true;
            _ribbon->enableTab(_mapTab);
            _ribbon->disableTab(_textControls);
            _ribbon->disableTab(_audioControls);
            break;
        case DMHelper::CampaignType_Campaign:
        case DMHelper::CampaignType_Text:
        case DMHelper::CampaignType_LinkedText:
            _ribbon->enableTab(_textControls);
            _ribbon->disableTab(_mapTab);
            _ribbon->disableTab(_audioControls);
            break;
        case DMHelper::CampaignType_AudioTrack:
            _ribbon->enableTab(_audioControls);
            _ribbon->disableTab(_mapTab);
            _ribbon->disableTab(_textControls);
            break;
        case DMHelper::CampaignType_Party:
        case DMHelper::CampaignType_Placeholder:
        case DMHelper::CampaignType_Base:
        case DMHelper::CampaignType_WelcomeScreen:
        case DMHelper::CampaignType_Combatant:
        default:
            _ribbon->disableTab(_mapTab);
            _ribbon->disableTab(_textControls);
            _ribbon->disableTab(_audioControls);
            break;
    }

    if(_groupManager)
        _groupManager->setMapControlsActive(mapControls);

    // The DM was working in an editor tab: keep them in the editor tab that is now shown
    if(_editorTabSelected)
    {
        const QList<QWidget*> editorTabs = {_mapTab, _textControls, _audioControls};
        for(QWidget* editorTab : editorTabs)
        {
            if((editorTab) && (_ribbon->indexOf(editorTab) != -1))
            {
                _ribbon->setCurrentWidget(editorTab);
                break;
            }
        }
    }
}

void ControlHub::setPlay(bool play)
{
    if(_groupManager)
        _groupManager->setPlay(play);
}

void ControlHub::setCampaignOpen(bool open)
{
    if(!_ribbon)
        return;

    if(_campaignControls)
    {
        _campaignControls->setCampaignEnabled(open);
        if(open)
            _ribbon->enableTab(_campaignControls, CAMPAIGN_TAB_POSITION);
        else
            _ribbon->disableTab(_campaignControls);
    }

    if(_legacyControls)
        _legacyControls->setCampaignEnabled(open);
}

void ControlHub::handleRibbonTabChanged(int index)
{
    if((_updatingTabs) || (!_ribbon) || (index < 0))
        return;

    _editorTabSelected = isEditorTab(_ribbon->widget(index));
}

bool ControlHub::isEditorTab(QWidget* page) const
{
    return (page) && ((page == _mapTab) || (page == _textControls) || (page == _audioControls));
}

void ControlHub::setActiveFrame(CampaignObjectFrame* frame)
{
    if(frame == _activeFrame)
        return;

    if(_activeFrame)
        _activeFrame->unbindControls();

    // Editors that support the legacy battle statistics enable them again in bindControls
    if(_legacyControls)
        _legacyControls->setStatisticsEnabled(false);

    _activeFrame = frame;

    if(_activeFrame)
        _activeFrame->bindControls(this);
}

void ControlHub::setPublishFrame(CampaignObjectFrame* frame)
{
    if((frame == _publishFrame) && ((!frame) || (!_publishConnections.isEmpty())))
        return;

    releasePublishControls();
    _publishFrame = frame;

    PublishButtonProxy* publishControls = getPublishControls();
    if((!_publishFrame) || (!publishControls))
        return;

    // Layers are not publish controls: each pane's layer button is bound to its own frame (FrameHost)
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::clicked, _publishFrame, &CampaignObjectFrame::publishClicked));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::rotationChanged, _publishFrame, &CampaignObjectFrame::setRotation));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::colorChanged, _publishFrame, &CampaignObjectFrame::setBackgroundColor));

    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::setPublishEnabled, publishControls, &PublishButtonProxy::setPublishEnabled));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::checkedChanged, publishControls, &PublishButtonProxy::setChecked));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::checkableChanged, publishControls, &PublishButtonProxy::setCheckable));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::rotationChanged, publishControls, &PublishButtonProxy::setRotation));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::backgroundColorChanged, publishControls, &PublishButtonProxy::setColor));}

void ControlHub::releasePublishControls()
{
    for(const QMetaObject::Connection& connection : std::as_const(_publishConnections))
        disconnect(connection);
    _publishConnections.clear();
}