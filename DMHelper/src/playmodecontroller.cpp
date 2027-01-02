#include "playmodecontroller.h"
#include "framehost.h"
#include "stagingpanelframe.h"
#include "workspaceframe.h"
#include "campaignobjectframe.h"
#include "campaignobjectframestack.h"
#include "campaign.h"
#include "publishwindow.h"
#include "publishswapoverlay.h"
#include "entryswitchprofiler.h"
#include "layermenubutton.h"
#include "dmconstants.h"
#include <QApplication>
#include <QMouseEvent>
#include <QDebug>
#include <utility>

PlayModeController::PlayModeController(FrameHost* centralHost, FrameHost* stagingHost, StagingPanelFrame* stagingPanel, WorkspaceFrame* workspace, PublishWindow* publishWindow, QObject* parent) :
    QObject(parent),
    _centralHost(centralHost),
    _stagingHost(stagingHost),
    _stagingPanel(stagingPanel),
    _workspace(workspace),
    _publishWindow(publishWindow),
    _activeHost(centralHost),
    _play(false),
    _swapped(false),
    _lastPublishedId(),
    _swapAnimationEnabled(true),
    _swapOverlay()
{
    if(_centralHost)
        _centralHost->setControlsActive(true);

    if(_stagingPanel)
    {
        _stagingPanel->hide();
        // A closed staging panel hands the ribbon back to the central pane
        connect(_stagingPanel, &StagingPanelFrame::minimized, this, [this]() { setActiveHost(_centralHost); });
        connect(_stagingPanel, &StagingPanelFrame::publishClicked, this, &PlayModeController::publishStaged);
    }
}

PlayModeController::~PlayModeController()
{
    if(_play)
        qApp->removeEventFilter(this);
}

bool PlayModeController::isPlay() const
{
    return _play;
}

FrameHost* PlayModeController::getCentralHost() const
{
    return _centralHost;
}

FrameHost* PlayModeController::getStagingHost() const
{
    return _stagingHost;
}

FrameHost* PlayModeController::getActiveHost() const
{
    return _activeHost;
}

FrameHost* PlayModeController::findHost(const CampaignObjectBase* object) const
{
    if(!object)
        return nullptr;

    if((_centralHost) && (_centralHost->getObject() == object))
        return _centralHost;

    if((_stagingHost) && (_stagingHost->getObject() == object))
        return _stagingHost;

    return nullptr;
}

void PlayModeController::enterPlay(Campaign* campaign)
{
    if((_play) || (!_centralHost) || (!_stagingHost))
        return;

    _play = true;
    qApp->installEventFilter(this);

    if(!campaign)
        return;

    // The central pane shows the published entry; the entry being edited moves to staging
    CampaignObjectBase* editedObject = _centralHost->getObject();
    CampaignObjectBase* publishedObject = findPublishedObject(campaign);
    if(editedObject != publishedObject)
    {
        _centralHost->deactivateObject();
        if(publishedObject)
            _centralHost->activateObject(publishedObject);
        else
            _centralHost->showPage(FrameHost::BLANK_PAGE);

        if(editedObject)
            _stagingHost->activateObject(editedObject);
    }

    updateStagingHeader();
    if(_stagingHost->getObject())
    {
        showStaging(true);
        _stagingPanel->openPanel();
        setActiveHost(_stagingHost);
    }
    else
    {
        showStaging(false);
        setActiveHost(_centralHost);
    }
}

void PlayModeController::enterPrep(CampaignObjectBase* selectedObject)
{
    if((!_play) || (!_centralHost) || (!_stagingHost))
        return;

    _play = false;
    qApp->removeEventFilter(this);
    revealSwapOverlay();

    // In PLAY the central pane always shows the published or the last published entry
    CampaignObjectBase* publishedObject = _centralHost->getObject();
    if(publishedObject)
        _lastPublishedId = publishedObject->getID();

    // No staging in PREP: the central pane shows the selected entry for editing again
    _stagingHost->deactivateObject();
    showStaging(false);
    setActiveHost(_centralHost);

    if(selectedObject)
    {
        if(_centralHost->getObject() != selectedObject)
        {
            _centralHost->deactivateObject();
            _centralHost->activateObject(selectedObject);
        }
    }
    else if(_centralHost->hasContent())
    {
        // An entry, or a published monster's bestiary page
        _centralHost->deactivateObject();
        _centralHost->showPage(DMHelper::CampaignType_Base);
    }
    else if(_centralHost->getPageType() == FrameHost::BLANK_PAGE)
    {
        _centralHost->showPage(DMHelper::CampaignType_Base);
    }
}

void PlayModeController::showObject(CampaignObjectBase* object)
{
    if((!object) || (!_centralHost) || (!_stagingHost))
        return;

    if(!_play)
    {
        if(_centralHost->getObject() != object)
        {
            _centralHost->deactivateObject();
            _centralHost->activateObject(object);
        }
        return;
    }

    // PLAY: the published entry is already in the central pane, so staging only gets out of the way
    if(_centralHost->getObject() == object)
    {
        if(_stagingPanel)
            _stagingPanel->minimizePanel();
        setActiveHost(_centralHost);
        return;
    }

    if(_stagingHost->getObject() != object)
    {
        _stagingHost->deactivateObject();
        _stagingHost->activateObject(object);
    }

    updateStagingHeader();
    showStaging(true);
    if(_stagingPanel)
        _stagingPanel->openPanel();
    setActiveHost(_stagingHost);
}

void PlayModeController::showMonster(const QString& monsterClass)
{
    if((!_play) || (!_stagingHost))
        return;

    if(_stagingHost->getObject())
        _stagingHost->deactivateObject();
    _stagingHost->showMonster(monsterClass);

    updateStagingHeader();
    showStaging(true);
    if(_stagingPanel)
        _stagingPanel->openPanel();
    setActiveHost(_stagingHost);
}

void PlayModeController::publishStaged()
{
    if((!_play) || (!_centralHost) || (!_stagingHost) || (!_stagingPanel))
        return;

    // One publish swap at a time: a second click during the animation is ignored
    if(_swapOverlay)
        return;

    // A monster is not a campaign entry, but its bestiary page swaps into the central pane like one (nullptr below)
    CampaignObjectBase* stagedObject = _stagingHost->getObject();
    if(!isStagedPublishable(stagedObject))
        return;

    if((!_swapAnimationEnabled) || (!startSwapAnimation(stagedObject)))
        performPublishSwap(stagedObject);
}

bool PlayModeController::isStagedPublishable(const CampaignObjectBase* expectedObject) const
{
    if(!_stagingHost)
        return false;

    if(!expectedObject)
        return (_stagingHost->getPageType() == FrameHost::BESTIARY_PAGE) && (!_stagingHost->getMonster().isEmpty());

    CampaignObjectFrame* stagedFrame = _stagingHost->getCurrentFrame();
    return (_stagingHost->getObject() == expectedObject) && (stagedFrame) && (stagedFrame->isPublishEnabled());
}

void PlayModeController::setSwapAnimationEnabled(bool enabled)
{
    _swapAnimationEnabled = enabled;
}

bool PlayModeController::startSwapAnimation(CampaignObjectBase* stagedObject)
{
    if((!_workspace) || (!_stagingPanel) || (!_stagingPanel->isVisible()) || (_stagingPanel->isMinimized()))
        return false;

    CampaignObjectFrameStack* stagingStack = _stagingHost->getStack();
    CampaignObjectFrameStack* liveStack = _centralHost->getStack();
    if((!stagingStack) || (!liveStack) || (!liveStack->isVisible()))
        return false;

    const QRect panelRect = _stagingPanel->geometry();
    const QRect stagedRect(stagingStack->mapTo(_workspace, QPoint(0, 0)), stagingStack->size());
    const QRect liveRect(liveStack->mapTo(_workspace, QPoint(0, 0)), liveStack->size());
    if((panelRect.isEmpty()) || (!stagedRect.intersects(panelRect)) || (liveRect.isEmpty()))
        return false;

    // Snapshots of the panes as they are now: the overlay starts as an exact copy of the screen
    QPixmap panelShot;
    QPixmap liveShot;
    {
        EntrySwitchProfiler::Scope profileScope("swap: grab panes");
        panelShot = _stagingPanel->grab();
        liveShot = liveStack->grab();
    }
    const bool liveMovesToStaging = _centralHost->hasContent();

    _swapOverlay = new PublishSwapOverlay(_workspace, panelShot, panelRect, stagedRect, liveShot, liveRect, liveMovesToStaging);
    // A staged monster has no entry; a staged entry that was deleted meanwhile must not be taken for one
    const bool stagedMonster = (stagedObject == nullptr);
    QPointer<CampaignObjectBase> expectedObject(stagedObject);
    connect(_swapOverlay, &PublishSwapOverlay::swapReached, this, [this, expectedObject, stagedMonster]() {
        if((stagedMonster) || (expectedObject))
            performPublishSwap(expectedObject.data());
        revealSwapOverlay();
    });
    _swapOverlay->start();
    return true;
}

void PlayModeController::revealSwapOverlay()
{
    if(_swapOverlay)
        _swapOverlay->reveal();
}

void PlayModeController::performPublishSwap(CampaignObjectBase* expectedObject)
{
    if((!_play) || (!_centralHost) || (!_stagingHost) || (!_stagingPanel))
        return;

    // The staging pane may have changed while the swap was animated
    if(!isStagedPublishable(expectedObject))
        return;

    EntrySwitchProfiler::Scope profileScope("swap: swap and publish");

    // The staged entry (or monster) becomes the central pane's and the previously published entry moves to staging,
    // both still open
    swapHosts();
    if(expectedObject)
    {
        qDebug() << "[PlayModeController] Publishing the staged entry " << expectedObject->getName();
        _centralHost->publishCurrent();
        _lastPublishedId = expectedObject->getID();
        emit objectPublished(expectedObject);
    }
    else
    {
        qDebug() << "[PlayModeController] Publishing the staged monster " << _centralHost->getMonster();
        _centralHost->publishMonster();
    }

    // Staging keeps its place and size: it now holds the previously published entry
    if(_stagingHost->hasContent())
    {
        showStaging(true);
    }
    else
    {
        // Nothing was published before: the blank page moved to staging, which has nothing to show
        _stagingHost->showPage(DMHelper::CampaignType_Base);
        showStaging(false);
    }

    updateStagingHeader();
    setActiveHost(_centralHost);
}

void PlayModeController::clearSelection()
{
    if((!_centralHost) || (!_stagingHost))
        return;

    if(_play)
    {
        _stagingHost->deactivateObject();
        showStaging(false);
    }
    else
    {
        _centralHost->deactivateObject();
    }
}

void PlayModeController::releaseObject(CampaignObjectBase* object)
{
    if((!object) || (!_centralHost) || (!_stagingHost))
        return;

    if(isSameOrBelow(_stagingHost->getObject(), object))
    {
        _stagingHost->deactivateObject();
        showStaging(false);
    }

    if(isSameOrBelow(_centralHost->getObject(), object))
    {
        _centralHost->deactivateObject();
        _centralHost->showPage(_play ? FrameHost::BLANK_PAGE : static_cast<int>(DMHelper::CampaignType_Base));
    }
}

void PlayModeController::closeAll()
{
    if((!_centralHost) || (!_stagingHost))
        return;

    revealSwapOverlay();
    _stagingHost->deactivateObject();
    showStaging(false);
    _centralHost->deactivateObject();

    // Back to the original places: the welcome page is only in the original central pane
    if(_swapped)
        swapHosts();

    _lastPublishedId = QUuid();
}

bool PlayModeController::eventFilter(QObject* watched, QEvent* event)
{
    // PLAY only: the editor controls follow the pane the DM clicks in. The click itself still goes through.
    if((_play) && (event) && (event->type() == QEvent::MouseButtonPress))
    {
        QWidget* clickedWidget = qobject_cast<QWidget*>(watched);
        if(clickedWidget)
        {
            if((_stagingPanel) && ((clickedWidget == _stagingPanel) || (_stagingPanel->isAncestorOf(clickedWidget))))
            {
                setActiveHost(_stagingHost);
            }
            else if((_centralHost) && (_centralHost->getStack()) &&
                    ((clickedWidget == _centralHost->getStack()) || (_centralHost->getStack()->isAncestorOf(clickedWidget))))
            {
                setActiveHost(_centralHost);
            }
        }
    }

    return QObject::eventFilter(watched, event);
}

void PlayModeController::setActiveHost(FrameHost* host)
{
    // Staging only takes the controls while it shows an entry
    if((!host) || ((host == _stagingHost) && ((!_stagingHost) || (!_stagingHost->hasContent()))))
        host = _centralHost;

    if((!host) || (host == _activeHost))
        return;

    if(_activeHost)
        _activeHost->setControlsActive(false);

    _activeHost = host;
    _activeHost->setControlsActive(true);

    if(_stagingPanel)
        _stagingPanel->setActiveHighlight(_activeHost == _stagingHost);

    emit activeHostChanged();
}

void PlayModeController::showStaging(bool show)
{
    if(!_stagingPanel)
        return;

    _stagingPanel->setVisible(show);
    if((!show) && (_activeHost == _stagingHost))
        setActiveHost(_centralHost);
}

void PlayModeController::updateStagingHeader()
{
    if((!_stagingPanel) || (!_stagingHost))
        return;

    if(_stagingHost->getPageType() == FrameHost::BESTIARY_PAGE)
    {
        _stagingPanel->setTitle(tr("Bestiary"));
        _stagingPanel->setPublishEnabled(true);
        return;
    }

    CampaignObjectBase* stagedObject = _stagingHost->getObject();
    CampaignObjectFrame* stagedFrame = _stagingHost->getCurrentFrame();
    _stagingPanel->setTitle(stagedObject ? stagedObject->getName() : tr("Staging"));
    _stagingPanel->setPublishEnabled((stagedObject) && (stagedFrame) && (stagedFrame->isPublishEnabled()));
}

void PlayModeController::swapHosts()
{
    if((!_centralHost) || (!_stagingHost) || (!_stagingPanel) || (!_workspace))
        return;

    CampaignObjectFrameStack* centralStack = _centralHost->getStack();
    CampaignObjectFrameStack* stagingStack = _stagingPanel->replaceStack(centralStack);
    if((!centralStack) || (!stagingStack) || (stagingStack == centralStack))
        return;

    // Moving the widgets keeps the editors open: camera, zoom, selection and tool state survive on both sides
    stagingStack->setParent(_workspace);
    stagingStack->show();
    _workspace->setCentralPane(stagingStack);

    // The publish controls go with the central pane: release them before the other pane takes them
    _centralHost->setPublishHost(false);
    _stagingHost->setPublishHost(true);

    // The layer buttons stay with their panes (central corner, staging header), so each host takes the other's
    LayerMenuButton* centralLayerButton = _centralHost->getLayerButton();
    LayerMenuButton* stagingLayerButton = _stagingHost->getLayerButton();
    _centralHost->setLayerButton(stagingLayerButton);
    _stagingHost->setLayerButton(centralLayerButton);

    std::swap(_centralHost, _stagingHost);
    _swapped = !_swapped;

    // The active pane did not change, but its place did
    _stagingPanel->setActiveHighlight(_activeHost == _stagingHost);
    emit activeHostChanged();
}

CampaignObjectBase* PlayModeController::findPublishedObject(Campaign* campaign) const
{
    if((!campaign) || (!_publishWindow))
        return nullptr;

    // With publishing turned off, the central pane shows the last published entry
    QUuid publishedId = _publishWindow->getObjectId();
    if(publishedId.isNull())
        publishedId = _lastPublishedId;

    return publishedId.isNull() ? nullptr : campaign->getObjectById(publishedId);
}

bool PlayModeController::isSameOrBelow(const CampaignObjectBase* object, const CampaignObjectBase* ancestor)
{
    if((!object) || (!ancestor))
        return false;

    const QObject* current = object;
    while(current)
    {
        if(current == ancestor)
            return true;
        current = current->parent();
    }

    return false;
}
