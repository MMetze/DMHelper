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
#include <QDebug>

ControlHub::ControlHub(RibbonMain* ribbon, QWidget* tabParent, QObject* parent) :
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
    _activeFrame(),
    _publishFrame(),
    _publishConnections()
{
    // The File, Campaign and Tools tabs are always shown
    _fileControls = new RibbonTabFile(tabParent);
    _ribbon->enableTab(_fileControls);
    _campaignControls = new RibbonTabCampaign(tabParent);
    _ribbon->enableTab(_campaignControls);
    _toolsControls = new RibbonTabTools(tabParent);
    _ribbon->enableTab(_toolsControls);

    // The Legacy tab is always shown and always the last tab
    _legacyControls = new RibbonTabLegacy(tabParent);
    _ribbon->setTrailingTab(_legacyControls);

    // The editor tabs are shown for the entry types that use them (see showControlsForType)
    _battleMapControls = new RibbonTabBattleMap(tabParent);
    _battleMapControls->hide();
    _battleViewControls = new RibbonTabBattleView(tabParent);
    _battleViewControls->hide();
    _battleControls = new RibbonTabBattle(tabParent);
    _battleControls->hide();
    _textControls = new RibbonTabText(tabParent);
    _textControls->hide();
    _worldMapControls = new RibbonTabWorldMap(tabParent);
    _worldMapControls->hide();
    _audioControls = new RibbonTabAudio(tabParent);
    _audioControls->hide();

    // Maps are battles: the View tab always works in battle mode
    _battleViewControls->setIsBattle(true);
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

    switch(objectType)
    {
        case DMHelper::CampaignType_Battle:
        case DMHelper::CampaignType_BattleContent:
            _ribbon->enableTab(_battleViewControls);
            _ribbon->enableTab(_battleMapControls);
            _ribbon->enableTab(_battleControls);
            _ribbon->enableTab(_worldMapControls); // party icon and markers
            _ribbon->disableTab(_textControls);
            _ribbon->disableTab(_audioControls);
            break;
        case DMHelper::CampaignType_Campaign:
        case DMHelper::CampaignType_Text:
        case DMHelper::CampaignType_LinkedText:
            _ribbon->enableTab(_textControls);
            _ribbon->disableTab(_battleMapControls);
            _ribbon->disableTab(_battleViewControls);
            _ribbon->disableTab(_battleControls);
            _ribbon->disableTab(_worldMapControls);
            _ribbon->disableTab(_audioControls);
            break;
        case DMHelper::CampaignType_AudioTrack:
            _ribbon->enableTab(_audioControls);
            _ribbon->disableTab(_battleMapControls);
            _ribbon->disableTab(_battleViewControls);
            _ribbon->disableTab(_battleControls);
            _ribbon->disableTab(_worldMapControls);
            _ribbon->disableTab(_textControls);
            break;
        case DMHelper::CampaignType_Party:
        case DMHelper::CampaignType_Placeholder:
        case DMHelper::CampaignType_Base:
        case DMHelper::CampaignType_WelcomeScreen:
        case DMHelper::CampaignType_Combatant:
        default:
            _ribbon->disableTab(_battleMapControls);
            _ribbon->disableTab(_battleViewControls);
            _ribbon->disableTab(_battleControls);
            _ribbon->disableTab(_worldMapControls);
            _ribbon->disableTab(_textControls);
            _ribbon->disableTab(_audioControls);
            break;
    }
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

    _publishConnections.append(connect(publishControls, &PublishButtonProxy::layersClicked, _publishFrame, &CampaignObjectFrame::editLayers));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::clicked, _publishFrame, &CampaignObjectFrame::publishClicked));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::rotationChanged, _publishFrame, &CampaignObjectFrame::setRotation));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::colorChanged, _publishFrame, &CampaignObjectFrame::setBackgroundColor));
    _publishConnections.append(connect(publishControls, &PublishButtonProxy::layerSelected, _publishFrame, &CampaignObjectFrame::layerSelected));

    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::setPublishEnabled, publishControls, &PublishButtonProxy::setPublishEnabled));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::checkedChanged, publishControls, &PublishButtonProxy::setChecked));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::checkableChanged, publishControls, &PublishButtonProxy::setCheckable));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::rotationChanged, publishControls, &PublishButtonProxy::setRotation));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::backgroundColorChanged, publishControls, &PublishButtonProxy::setColor));
    _publishConnections.append(connect(_publishFrame, &CampaignObjectFrame::setLayers, publishControls, &PublishButtonProxy::setLayers));
}

void ControlHub::releasePublishControls()
{
    for(const QMetaObject::Connection& connection : std::as_const(_publishConnections))
        disconnect(connection);
    _publishConnections.clear();
}