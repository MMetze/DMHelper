#ifndef CONTROLHUB_H
#define CONTROLHUB_H

#include <QObject>
#include <QList>
#include <QPointer>

class QWidget;
class CampaignObjectFrame;
class PublishButtonProxy;
class RibbonMain;
class RibbonTabFile;
class RibbonTabCampaign;
class RibbonTabTools;
class RibbonTabBattleMap;
class RibbonTabBattleView;
class RibbonTabBattle;
class RibbonTabText;
class RibbonTabWorldMap;
class RibbonTabAudio;
class RibbonTabLegacy;

// Owns the editor controls (the ribbon tabs and the publish controls) and connects them to whichever editor frame is
// active. Editors wire themselves in CampaignObjectFrame::bindControls() and drop the wiring in unbindControls(), so
// the controls can switch between editors (for example between the central pane and staging) without any wiring
// code outside the editors.
class ControlHub : public QObject
{
    Q_OBJECT

public:
    // Creates the ribbon tabs. tabParent owns the tabs that are not currently shown in the ribbon.
    ControlHub(RibbonMain* ribbon, QWidget* tabParent, QObject* parent = nullptr);
    virtual ~ControlHub() override;

    RibbonMain* getRibbon() const;
    PublishButtonProxy* getPublishControls() const;

    RibbonTabFile* getFileControls() const;
    RibbonTabCampaign* getCampaignControls() const;
    RibbonTabTools* getToolsControls() const;
    RibbonTabBattleMap* getBattleMapControls() const;
    RibbonTabBattleView* getBattleViewControls() const;
    RibbonTabBattle* getBattleControls() const;
    RibbonTabText* getTextControls() const;
    RibbonTabWorldMap* getWorldMapControls() const;
    RibbonTabAudio* getAudioControls() const;
    RibbonTabLegacy* getLegacyControls() const;

    CampaignObjectFrame* getActiveFrame() const;
    CampaignObjectFrame* getPublishFrame() const;

public slots:
    // Shows the control tabs that an entry of the given campaign type uses and hides the others
    void showControlsForType(int objectType);

    // The editor controls (ribbon tabs): unbinds the previously active frame (if any) and binds the given one
    // (nullptr = no active frame)
    void setActiveFrame(CampaignObjectFrame* frame);

    // The publish controls (publish button, rotation, colour, layers). Usually the same frame as the active one, but
    // in PLAY they stay with the central pane while the editor controls follow the pane the DM works in.
    void setPublishFrame(CampaignObjectFrame* frame);

    // Drops only the publish control connections. Called before the publish frame is deactivated, so the publish
    // state it emits while closing does not reach the publish controls.
    void releasePublishControls();

private:
    RibbonMain* _ribbon;
    RibbonTabFile* _fileControls;
    RibbonTabCampaign* _campaignControls;
    RibbonTabTools* _toolsControls;
    RibbonTabBattleMap* _battleMapControls;
    RibbonTabBattleView* _battleViewControls;
    RibbonTabBattle* _battleControls;
    RibbonTabText* _textControls;
    RibbonTabWorldMap* _worldMapControls;
    RibbonTabAudio* _audioControls;
    RibbonTabLegacy* _legacyControls;

    QPointer<CampaignObjectFrame> _activeFrame;
    QPointer<CampaignObjectFrame> _publishFrame;
    QList<QMetaObject::Connection> _publishConnections;
};

#endif // CONTROLHUB_H
