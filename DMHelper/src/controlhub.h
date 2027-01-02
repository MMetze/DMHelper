#ifndef CONTROLHUB_H
#define CONTROLHUB_H

#include <QObject>
#include <QList>
#include <QPointer>

class QWidget;
class QBoxLayout;
class QUndoGroup;
class QUndoStack;
class ControlGroupManager;
class PublishButtonRibbon;
class RibbonTabMap;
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
    // Creates the ribbon tabs. tabParent owns the tabs that are not currently shown in the ribbon. toolboxLayout is
    // the layout of the toolbox (right side panel) that takes the control groups not shown in the ribbon.
    ControlHub(RibbonMain* ribbon, QWidget* tabParent, QBoxLayout* toolboxLayout, QObject* parent = nullptr);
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
    // The Map tab: the map and battle controls of the current mode (see ControlGroupManager)
    RibbonTabMap* getMapTab() const;
    // The Player's Window controls (in the toolbox)
    PublishButtonRibbon* getPlayersWindowControls() const;

    CampaignObjectFrame* getActiveFrame() const;
    CampaignObjectFrame* getPublishFrame() const;

    // Undo and Redo: the active stack is the active frame's undo history (CampaignObjectFrame::getUndoStack), or the
    // campaign's history while the campaign tree has the focus
    QUndoGroup* getUndoGroup() const;
    // The campaign's history: the campaign tree's steps (add, delete, move, rename). Cleared when the campaign closes.
    QUndoStack* getCampaignUndoStack() const;

public slots:
    // Shows the control tabs that an entry of the given campaign type uses and hides the others
    void showControlsForType(int objectType);

    // PLAY or PREP: moves the map control groups between the Map tab and the toolbox
    void setPlay(bool play);

    // The Campaign tab is only shown while a campaign is open (its controls are disabled otherwise)
    void setCampaignOpen(bool open);

    // The editor controls (ribbon tabs): unbinds the previously active frame (if any) and binds the given one
    // (nullptr = no active frame)
    void setActiveFrame(CampaignObjectFrame* frame);

    // The publish controls (publish button, rotation, colour, layers). Usually the same frame as the active one, but
    // in PLAY they stay with the central pane while the editor controls follow the pane the DM works in.
    void setPublishFrame(CampaignObjectFrame* frame);

    // Drops only the publish control connections. Called before the publish frame is deactivated, so the publish
    // state it emits while closing does not reach the publish controls.
    void releasePublishControls();

    // Undo and Redo act on the campaign's history (true, while the campaign tree has the focus) or on the active
    // frame's history (false)
    void setCampaignUndoActive(bool active);

private slots:
    void handleRibbonTabChanged(int index);
    void setActiveUndoStack(QUndoStack* undoStack);

private:
    bool isEditorTab(QWidget* page) const;
    void updateActiveUndoStack();
    // A step was kept in this history (UndoSupport::setPushObserver): Undo acts on it now
    void handleStepPushed(QUndoStack* stack);

    RibbonMain* _ribbon;
    RibbonTabFile* _fileControls;
    RibbonTabCampaign* _campaignControls;
    RibbonTabTools* _toolsControls;
    RibbonTabBattleMap* _battleMapControls;
    RibbonTabBattleView* _battleViewControls;
    RibbonTabBattle* _battleControls;
    RibbonTabText* _textControls;
    RibbonTabMap* _textTab;
    RibbonTabWorldMap* _worldMapControls;
    RibbonTabAudio* _audioControls;
    RibbonTabLegacy* _legacyControls;
    RibbonTabMap* _mapTab;
    PublishButtonRibbon* _playersWindowControls;
    ControlGroupManager* _groupManager;

    // Whether the DM last chose an editor tab (Map, Text or Audio). The editor tabs are removed and added again as the
    // entry or the pane changes (for example on a PREP / PLAY switch), so the shown editor tab is selected again.
    bool _editorTabSelected;
    bool _updatingTabs;

    QPointer<CampaignObjectFrame> _activeFrame;
    QPointer<CampaignObjectFrame> _publishFrame;
    QList<QMetaObject::Connection> _publishConnections;

    QUndoGroup* _undoGroup;
    QMetaObject::Connection _undoStackConnection;
    QUndoStack* _campaignUndoStack;
    QPointer<QUndoStack> _frameUndoStack;
    bool _campaignUndoActive;
};

#endif // CONTROLHUB_H
