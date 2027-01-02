#ifndef PLAYMODECONTROLLER_H
#define PLAYMODECONTROLLER_H

#include <QObject>
#include <QPointer>
#include <QUuid>

class Campaign;
class CampaignObjectBase;
class FrameHost;
class PublishSwapOverlay;
class PublishWindow;
class StagingPanelFrame;
class WorkspaceFrame;

// Decides which editor pane shows an entry, depending on the workspace mode:
// - PREP: the central pane shows the selected entry for editing; there is no staging.
// - PLAY: the central pane shows the published entry, or the last published one if publishing was turned off (blank in
//   the player's window colour if nothing was published yet), and the selected entry opens in staging. Selecting the
//   published entry minimises staging. Publish in staging swaps the panes: the staged entry is published in the
//   central pane and the previously published entry moves to staging, which keeps its place and size.
// An entry is shown in at most one pane. In PLAY the editor controls (ribbon) follow the pane the DM last clicked,
// while the publish controls stay with the central pane.
class PlayModeController : public QObject
{
    Q_OBJECT

public:
    PlayModeController(FrameHost* centralHost, FrameHost* stagingHost, StagingPanelFrame* stagingPanel, WorkspaceFrame* workspace, PublishWindow* publishWindow, QObject* parent = nullptr);
    virtual ~PlayModeController() override;

    bool isPlay() const;
    FrameHost* getCentralHost() const;
    FrameHost* getStagingHost() const;
    // The pane bound to the editor controls
    FrameHost* getActiveHost() const;
    // The pane showing the entry, or nullptr
    FrameHost* findHost(const CampaignObjectBase* object) const;

    // Mode switches. campaign: the open campaign (nullptr = none). selectedObject: the entry selected in the tree.
    void enterPlay(Campaign* campaign);
    void enterPrep(CampaignObjectBase* selectedObject);

    // An entry was selected (campaign tree or navigation): shown in the central pane (PREP) or in staging (PLAY)
    void showObject(CampaignObjectBase* object);
    // PLAY: shows the monster on the bestiary page in staging
    void showMonster(const QString& monsterClass);
    // The selection was cleared: closes the entry of the pane that shows selections
    void clearSelection();
    // Closes the entry, or any entry below it, in whichever pane shows it. Called before the entry is deleted.
    void releaseObject(CampaignObjectBase* object);
    // The campaign is closing: closes the entries in both panes and hides staging
    void closeAll();

public slots:
    // PLAY: publishes the staged entry with a publish swap
    void publishStaged();
    // Whether the publish swap is animated (snapshots of the two panes change places first)
    void setSwapAnimationEnabled(bool enabled);

signals:
    void activeHostChanged();
    // An entry was published from staging
    void objectPublished(CampaignObjectBase* object);

protected:
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void setActiveHost(FrameHost* host);
    void showStaging(bool show);
    void updateStagingHeader();
    // Whether staging still shows the entry and it can be published; nullptr = a monster on the bestiary page
    bool isStagedPublishable(const CampaignObjectBase* expectedObject) const;
    // The publish swap itself, once any animation has reached its end. Does nothing if the staged entry changed.
    // expectedObject nullptr = the staged monster.
    void performPublishSwap(CampaignObjectBase* expectedObject);
    // Starts the swap animation; false if it cannot run (the swap is then done straight away)
    bool startSwapAnimation(CampaignObjectBase* stagedObject);
    void revealSwapOverlay();
    // Exchanges the two panes' places and roles without closing their entries
    void swapHosts();
    CampaignObjectBase* findPublishedObject(Campaign* campaign) const;
    static bool isSameOrBelow(const CampaignObjectBase* object, const CampaignObjectBase* ancestor);

    FrameHost* _centralHost;
    FrameHost* _stagingHost;
    StagingPanelFrame* _stagingPanel;
    WorkspaceFrame* _workspace;
    PublishWindow* _publishWindow;
    FrameHost* _activeHost;
    bool _play;
    bool _swapped;
    QUuid _lastPublishedId;
    bool _swapAnimationEnabled;
    QPointer<PublishSwapOverlay> _swapOverlay;
};

#endif // PLAYMODECONTROLLER_H
