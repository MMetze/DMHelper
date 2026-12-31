#include "framehost.h"
#include "campaignobjectbase.h"
#include "campaignobjectframestack.h"
#include "controlhub.h"
#include "publishbuttonproxy.h"
#include "optionscontainer.h"
#include "publishwindow.h"
#include "dmconstants.h"
#include "emptycampaignframe.h"
#include "encountertextedit.h"
#include "battleframe.h"
#include "charactertemplateframe.h"
#include "partyframe.h"
#include "audiotrackedit.h"
#include "entryswitchprofiler.h"
#include "bestiary.h"
#include "bestiarytemplatedialog.h"
#include "monsterclassv2.h"
#include "layermenubutton.h"
#include <QVBoxLayout>
#include <QShortcut>
#include <QPainter>
#include <QPaintEvent>
#include <QDebug>

namespace
{
// The central pane's page in PLAY while nothing has been published: an empty area in the player's window background
// colour
class BlankPlayerFrame : public CampaignObjectFrame
{
public:
    explicit BlankPlayerFrame(QWidget* parent = nullptr) :
        CampaignObjectFrame(parent),
        _color(Qt::black)
    {
    }

    void setColor(const QColor& color)
    {
        _color = color;
        update();
    }

protected:
    virtual void paintEvent(QPaintEvent* event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.fillRect(rect(), _color);
    }

private:
    QColor _color;
};

// The bestiary as a page of the frame stack: the bestiary dialog, embedded as a plain widget
class BestiaryPageFrame : public CampaignObjectFrame
{
public:
    explicit BestiaryPageFrame(BestiaryTemplateDialog* bestiary, QWidget* parent = nullptr) :
        CampaignObjectFrame(parent)
    {
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        bestiary->setParent(this);
        bestiary->setWindowFlags(Qt::Widget);
        layout->addWidget(bestiary);

        // Embedded in the main window, the dialog's shortcuts (Ctrl+P) would clash with the main window's: they only
        // apply while the focus is in the bestiary
        const QList<QShortcut*> shortcuts = bestiary->findChildren<QShortcut*>();
        for(QShortcut* shortcut : shortcuts)
            shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    }
};
}

FrameHost::FrameHost(CampaignObjectFrameStack* stack, ControlHub* controlHub, OptionsContainer* options, PublishWindow* publishWindow, bool publishHost, QObject* parent) :
    QObject(parent),
    _stack(stack),
    _controlHub(controlHub),
    _options(options),
    _publishWindow(publishWindow),
    _publishHost(publishHost),
    _controlsActive(false),
    _textFrame(nullptr),
    _battleFrame(nullptr),
    _characterFrame(nullptr),
    _partyFrame(nullptr),
    _audioFrame(nullptr),
    _bestiaryPage(nullptr),
    _monsterTemplateFile(),
    _monsterTemplateLoaded(false),
    _object(),
    _pageType(DMHelper::CampaignType_Base),
    _layerButton()
{
    createFrames();
}

FrameHost::~FrameHost()
{
}

CampaignObjectFrameStack* FrameHost::getStack() const
{
    return _stack;
}

BattleFrame* FrameHost::getBattleFrame() const
{
    return _battleFrame;
}

CharacterTemplateFrame* FrameHost::getCharacterFrame() const
{
    return _characterFrame;
}

CampaignObjectBase* FrameHost::getObject() const
{
    return _object;
}

bool FrameHost::hasContent() const
{
    return (_object != nullptr) || (_pageType == BESTIARY_PAGE);
}

QString FrameHost::getMonster() const
{
    if((_pageType != BESTIARY_PAGE) || (!_bestiaryPage) || (!_bestiaryPage->getMonster()))
        return QString();

    return _bestiaryPage->getMonster()->getStringValue("name");
}

void FrameHost::showMonster(const QString& monsterClass)
{
    if(!_bestiaryPage)
        return;

    if((!_monsterTemplateLoaded) && (!_monsterTemplateFile.isEmpty()))
    {
        _bestiaryPage->loadMonsterUITemplate(_monsterTemplateFile);
        _monsterTemplateLoaded = true;
    }

    if(_pageType != BESTIARY_PAGE)
        activatePage(BESTIARY_PAGE, nullptr);

    if(!monsterClass.isEmpty())
        _bestiaryPage->setMonster(monsterClass);
}

void FrameHost::publishMonster()
{
    if((_pageType == BESTIARY_PAGE) && (_bestiaryPage))
        _bestiaryPage->publishCurrentMonster();
}

void FrameHost::setMonsterUITemplate(const QString& uiFile)
{
    if(_monsterTemplateFile == uiFile)
        return;

    _monsterTemplateFile = uiFile;
    _monsterTemplateLoaded = false;
    if(_bestiaryPage)
        _bestiaryPage->setMonster(static_cast<MonsterClassv2*>(nullptr));
}

CampaignObjectFrame* FrameHost::getCurrentFrame() const
{
    return _stack ? dynamic_cast<CampaignObjectFrame*>(_stack->currentWidget()) : nullptr;
}

int FrameHost::getPageType() const
{
    return _pageType;
}

bool FrameHost::isPublishHost() const
{
    return _publishHost;
}

void FrameHost::setPublishHost(bool publishHost)
{
    if(_publishHost == publishHost)
        return;

    _publishHost = publishHost;

    // The initiative list moves with the battle: shown or hidden as it was in the other pane
    if((_battleFrame) && (getCurrentFrame() == _battleFrame) && (_object))
        _battleFrame->moveInitiativeViewState(!_publishHost);
    else if(_battleFrame)
        _battleFrame->setInitiativeViewOverride(!_publishHost);

    if(!_controlHub)
        return;

    CampaignObjectFrame* frame = getCurrentFrame();
    if(!_publishHost)
    {
        if(_controlHub->getPublishFrame() == frame)
            _controlHub->setPublishFrame(nullptr);
        return;
    }

    _controlHub->setPublishFrame(frame);
    PublishButtonProxy* publishControls = _controlHub->getPublishControls();
    if(!publishControls)
        return;

    // The frame announced its publish state while it was in the other pane, so the publish controls missed it
    if((frame) && (_object))
    {
        frame->emitPublishState();
        frame->setRotation(publishControls->getRotation());
    }
    else
    {
        publishControls->setPublishEnabled(false, false);
    }
    publishControls->setChecked((_object) && (_publishWindow) && (_object->getID() == _publishWindow->getObjectId()));
}

void FrameHost::publishCurrent()
{
    CampaignObjectFrame* frame = getCurrentFrame();
    if((!frame) || (!_object) || (!frame->isPublishEnabled()))
        return;

    frame->publishClicked(true);

    PublishButtonProxy* publishControls = _controlHub ? _controlHub->getPublishControls() : nullptr;
    if((_publishHost) && (publishControls))
        publishControls->setChecked(true);
}

LayerMenuButton* FrameHost::getLayerButton() const
{
    return _layerButton;
}

void FrameHost::setLayerButton(LayerMenuButton* layerButton)
{
    if(_layerButton == layerButton)
        return;

    // Only this host's connections: in a publish swap the other host may already use this button
    if(_layerButton)
        disconnect(_layerButton, nullptr, this, nullptr);

    _layerButton = layerButton;

    if(_layerButton)
    {
        connect(_layerButton, &LayerMenuButton::layerSelected, this, &FrameHost::handleLayerSelected);
        connect(_layerButton, &LayerMenuButton::editLayersClicked, this, &FrameHost::handleEditLayers);
    }

    updateLayerButton();
}

void FrameHost::handleLayerSelected(int selected)
{
    CampaignObjectFrame* frame = getCurrentFrame();
    if((frame) && (_object))
        frame->selectLayer(selected);
}

void FrameHost::handleEditLayers()
{
    CampaignObjectFrame* frame = getCurrentFrame();
    if((frame) && (_object) && (frame->isPublishLayered()))
        frame->editLayers();
}

bool FrameHost::isControlsActive() const
{
    return _controlsActive;
}

void FrameHost::setControlsActive(bool active)
{
    if((!_controlHub) || (_controlsActive == active))
        return;

    _controlsActive = active;
    CampaignObjectFrame* frame = getCurrentFrame();

    if(_controlsActive)
    {
        _controlHub->showControlsForType(frame ? _pageType : static_cast<int>(DMHelper::CampaignType_Base));
        _controlHub->setActiveFrame(frame);
        if(frame)
            frame->refreshControls();
    }
    else if(_controlHub->getActiveFrame() == frame)
    {
        _controlHub->setActiveFrame(nullptr);
    }
}

void FrameHost::activateObject(CampaignObjectBase* object)
{
    if(!object)
        return;

    qDebug() << "[FrameHost] Activating frame for type " << object->getObjectType() << (_publishHost ? " in the central pane" : " in staging");
    activatePage(object->getObjectType(), object);
}

void FrameHost::showPage(int pageType)
{
    activatePage(pageType, nullptr);
}

void FrameHost::deactivateObject()
{
    CampaignObjectFrame* frame = getCurrentFrame();
    if(frame)
    {
        // Publish controls first, so the publish state the frame emits while closing does not reach them. The editor
        // controls stay bound until the frame is deactivated, so they show the state it ends in.
        if((_publishHost) && (_controlHub) && (_controlHub->getPublishFrame() == frame))
            _controlHub->releasePublishControls();

        EntrySwitchProfiler::Scope deactivateScope("frame: deactivate");
        frame->deactivateObject();
    }

    if((_controlsActive) && (_controlHub))
    {
        EntrySwitchProfiler::Scope unbindScope("host: ribbon");
        _controlHub->setActiveFrame(nullptr);
    }

    _object = nullptr;

    // The bestiary page has no entry to deactivate; leaving it is what closes it (hiding it saves the bestiary)
    if((_pageType == BESTIARY_PAGE) && (_stack))
    {
        _stack->setCurrentFrame(DMHelper::CampaignType_Base);
        _pageType = DMHelper::CampaignType_Base;
    }

    updateLayerButton();
}

void FrameHost::loadCharacterUITemplate(const QString& uiFile)
{
    if(_characterFrame)
        _characterFrame->loadCharacterUITemplate(uiFile);
}

void FrameHost::cancelSelect()
{
    if(_battleFrame)
        _battleFrame->cancelSelect();
}

void FrameHost::handleCharacterChanged(QUuid id)
{
    if(_partyFrame)
        _partyFrame->handleCharacterChanged(id);
}

void FrameHost::createFrames()
{
    if(!_stack)
        return;

    // Empty page
    _stack->addFrame(DMHelper::CampaignType_Base, new EmptyCampaignFrame);

    // Blank page in the player's window background colour
    BlankPlayerFrame* blankFrame = new BlankPlayerFrame;
    if(_publishWindow)
    {
        blankFrame->setColor(_publishWindow->getBackgroundColor());
        connect(_publishWindow, &PublishWindow::backgroundColorChanged, blankFrame, [blankFrame](const QColor& color) { blankFrame->setColor(color); });
    }
    _stack->addFrame(BLANK_PAGE, blankFrame);

    // Text
    _textFrame = new EncounterTextEdit;
    connect(_textFrame, &EncounterTextEdit::anchorClicked, this, &FrameHost::linkActivated);
    connect(_textFrame, &EncounterTextEdit::publishImage, this, &FrameHost::publishImage);
    connect(_textFrame, &EncounterTextEdit::showPublishWindow, this, &FrameHost::showPublishWindow);
    connect(_textFrame, &EncounterTextEdit::publishRequested, this, &FrameHost::publishRequested);
    if(_publishWindow)
        connect(_textFrame, &EncounterTextEdit::registerRenderer, _publishWindow, &PublishWindow::setRenderer);
    connectLayerState(_textFrame);
    _stack->addFrames(QList<int>({DMHelper::CampaignType_Campaign,
                                  DMHelper::CampaignType_Text,
                                  DMHelper::CampaignType_LinkedText,
                                  DMHelper::CampaignType_Placeholder}), _textFrame);

    // Battle (maps are battles)
    _battleFrame = new BattleFrame;
    if(_options)
    {
        _battleFrame->setInitiativeType(_options->getInitiativeType());
        _battleFrame->setInitiativeScale(_options->getInitiativeScale());
        _battleFrame->setCombatantTokenType(_options->getCombatantTokenType());
        _battleFrame->setShowCountdown(_options->getShowCountdown());
        _battleFrame->setCountdownDuration(_options->getCountdownDuration());
        _battleFrame->setPointerFile(_options->getPointerFile());
        _battleFrame->setSelectedIcon(_options->getSelectedIcon());
        _battleFrame->setActiveIcon(_options->getActiveIcon());
        _battleFrame->setCombatantFrame(_options->getCombatantFrame());
        _battleFrame->setCountdownFrame(_options->getCountdownFrame());
        _battleFrame->setRatioLocked(_options->getRatioLocked());
        _battleFrame->setGridLocked(_options->getGridLocked());
        _battleFrame->setGridLockScale(_options->getGridLockScale());
        connect(_options, SIGNAL(initiativeTypeChanged(int)), _battleFrame, SLOT(setInitiativeType(int)));
        connect(_options, SIGNAL(initiativeScaleChanged(qreal)), _battleFrame, SLOT(setInitiativeScale(qreal)));
        connect(_options, SIGNAL(combatantTokenTypeChanged(int)), _battleFrame, SLOT(setCombatantTokenType(int)));
        connect(_options, SIGNAL(showCountdownChanged(bool)), _battleFrame, SLOT(setShowCountdown(bool)));
        connect(_options, SIGNAL(countdownDurationChanged(int)), _battleFrame, SLOT(setCountdownDuration(int)));
        connect(_options, SIGNAL(pointerFileNameChanged(const QString&)), _battleFrame, SLOT(setPointerFile(const QString&)));
        connect(_options, SIGNAL(selectedIconChanged(const QString&)), _battleFrame, SLOT(setSelectedIcon(const QString&)));
        connect(_options, SIGNAL(activeIconChanged(const QString&)), _battleFrame, SLOT(setActiveIcon(const QString&)));
        connect(_options, SIGNAL(combatantFrameChanged(const QString&)), _battleFrame, SLOT(setCombatantFrame(const QString&)));
        connect(_options, SIGNAL(countdownFrameChanged(const QString&)), _battleFrame, SLOT(setCountdownFrame(const QString&)));
        connect(_options, SIGNAL(ratioLockedChanged(bool)), _battleFrame, SLOT(setRatioLocked(bool)));
        connect(_options, SIGNAL(gridLockedChanged(bool)), _battleFrame, SLOT(setGridLocked(bool)));
        connect(_options, SIGNAL(gridLockScaleChanged(qreal)), _battleFrame, SLOT(setGridLockScale(qreal)));
    }
    if(_publishWindow)
    {
        // Both hosts receive the player's window input; a battle only reacts to it while its renderer is published
        connect(_publishWindow, SIGNAL(frameResized(QSize)), _battleFrame, SLOT(setTargetSize(QSize)));
        connect(_publishWindow, SIGNAL(labelResized(QSize)), _battleFrame, SLOT(setTargetLabelSize(QSize)));
        connect(_publishWindow, SIGNAL(publishMouseDown(const QPointF&)), _battleFrame, SLOT(publishWindowMouseDown(const QPointF&)));
        connect(_publishWindow, SIGNAL(publishMouseMove(const QPointF&)), _battleFrame, SLOT(publishWindowMouseMove(const QPointF&)));
        connect(_publishWindow, SIGNAL(publishMouseRelease(const QPointF&)), _battleFrame, SLOT(publishWindowMouseRelease(const QPointF&)));
        connect(_publishWindow, &PublishWindow::publishPing, _battleFrame, &BattleFrame::publishWindowPing);
        connect(_battleFrame, SIGNAL(registerRenderer(PublishGLRenderer*)), _publishWindow, SLOT(setRenderer(PublishGLRenderer*)));
    }
    connect(_battleFrame, &BattleFrame::characterSelected, this, &FrameHost::characterSelected);
    connect(_battleFrame, &BattleFrame::encounterSelected, this, &FrameHost::encounterSelected);
    connect(_battleFrame, &BattleFrame::monsterSelected, this, &FrameHost::monsterSelected);
    connect(_battleFrame, &BattleFrame::showPublishWindow, this, &FrameHost::showPublishWindow);
    connect(_battleFrame, &BattleFrame::mapCreated, this, &FrameHost::mapCreated);
    connect(_battleFrame, &BattleFrame::navigateBackwards, this, &FrameHost::navigateBackwards);
    connect(_battleFrame, &BattleFrame::navigateForwards, this, &FrameHost::navigateForwards);
    connect(_battleFrame, &BattleFrame::initiativePanelCollapsedChanged, this, &FrameHost::initiativePanelCollapsedChanged);
    connectLayerState(_battleFrame);
    _stack->addFrames(QList<int>({DMHelper::CampaignType_Battle,
                                  DMHelper::CampaignType_BattleContent}), _battleFrame);

    // Character
    _characterFrame = new CharacterTemplateFrame(_options);
    if(_options)
    {
        _characterFrame->setHeroForgeToken(_options->getHeroForgeToken());
        connect(_options, &OptionsContainer::heroForgeTokenChanged, _characterFrame, &CharacterTemplateFrame::setHeroForgeToken);
        connect(_characterFrame, &CharacterTemplateFrame::heroForgeTokenChanged, _options, &OptionsContainer::setHeroForgeToken);
    }
    connect(_characterFrame, &CharacterTemplateFrame::publishCharacterImage, this, &FrameHost::publishImage);
    connectLayerState(_characterFrame);
    _stack->addFrame(DMHelper::CampaignType_Combatant, _characterFrame);

    // Party
    _partyFrame = new PartyFrame;
    connect(_partyFrame, &PartyFrame::publishPartyImage, this, &FrameHost::publishImage);
    connect(_partyFrame, &PartyFrame::characterSelected, this, &FrameHost::characterSelected);
    connectLayerState(_partyFrame);
    _stack->addFrame(DMHelper::CampaignType_Party, _partyFrame);

    // Audio track
    _audioFrame = new AudioTrackEdit;
    connectLayerState(_audioFrame);
    _stack->addFrame(DMHelper::CampaignType_AudioTrack, _audioFrame);

    // Bestiary (PLAY); the publish controls are its own, since a monster image is not a campaign entry
    _bestiaryPage = new BestiaryTemplateDialog;
    _bestiaryPage->setOptions(_options);
    if(Bestiary::Instance())
        connect(Bestiary::Instance(), &Bestiary::changed, _bestiaryPage, &BestiaryTemplateDialog::dataChanged);
    connect(_bestiaryPage, &BestiaryTemplateDialog::publishMonsterImage, this, &FrameHost::publishMonsterImage);
    connect(_bestiaryPage, &BestiaryTemplateDialog::dialogClosed, this, &FrameHost::bestiaryClosed);
    _stack->addFrame(BESTIARY_PAGE, new BestiaryPageFrame(_bestiaryPage));
}

void FrameHost::activatePage(int pageType, CampaignObjectBase* object)
{
    if(!_stack)
        return;

    CampaignObjectFrame* frame = nullptr;
    {
        EntrySwitchProfiler::Scope stackScope("host: show page");
        frame = _stack->setCurrentFrame(pageType);
    }
    _object = object;
    _pageType = pageType;
    if(!frame)
        return;

    if((_controlsActive) && (_controlHub))
    {
        EntrySwitchProfiler::Scope controlsScope("host: ribbon");
        _controlHub->showControlsForType(pageType);
        _controlHub->setActiveFrame(frame);
    }

    if((_publishHost) && (_controlHub))
        _controlHub->setPublishFrame(frame);

    // Staging leaves the space to the map: its battles start with the initiative list collapsed (view only)
    if((_battleFrame) && (frame == _battleFrame))
        _battleFrame->setInitiativeViewOverride(!_publishHost);

    {
        EntrySwitchProfiler::Scope activateScope("frame: activate");
        frame->activateObject(object, _publishWindow ? _publishWindow->getRenderer() : nullptr);
    }

    PublishButtonProxy* publishControls = _controlHub ? _controlHub->getPublishControls() : nullptr;
    if(publishControls)
    {
        frame->setRotation(publishControls->getRotation());
        if(_publishHost)
            publishControls->setChecked((object) && (_publishWindow) && (object->getID() == _publishWindow->getObjectId()));
    }

    // Pages without layers announce nothing, so the button is updated for every page
    updateLayerButton();
}

void FrameHost::connectLayerState(CampaignObjectFrame* frame)
{
    if(!frame)
        return;

    // The frame stores the state it announces in its own (earlier) connections, so it is up to date here
    connect(frame, &CampaignObjectFrame::setPublishEnabled, this, [this, frame]() {
        if(getCurrentFrame() == frame)
            updateLayerButton();
    });
    connect(frame, &CampaignObjectFrame::setLayers, this, [this, frame]() {
        if(getCurrentFrame() == frame)
            updateLayerButton();
    });
}

void FrameHost::updateLayerButton()
{
    if(!_layerButton)
        return;

    CampaignObjectFrame* frame = getCurrentFrame();
    if((frame) && (_object) && (frame->isPublishEnabled()) && (frame->isPublishLayered()))
        _layerButton->setLayers(frame->getPublishLayers(), frame->getPublishSelectedLayer());
    else
        _layerButton->setLayers(QList<Layer*>(), 0);
}
