#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "campaignobjectbase.h"
#include "bestiarytemplatedialog.h"
#include "spellbooktemplatedialog.h"
#include "dmconstants.h"
#include "optionscontainer.h"
#include "campaigntreeactivestack.h"
#include "undocampaignobject.h"
#include <QMainWindow>
#include <QLabel>
#include <QList>
#include <QMultiMap>
#include <QPointer>
#include <QUuid>

class PublishWindow;
class Campaign;
class Characterv2;
class Adventure;
class Encounter;
class EncounterTextEdit;
class TimeAndDateFrame;
class GlobalSearchFrame;
class Map;
class Layer;
class MRUHandler;
class QStandardItem;
class CampaignTreeModel;
class QVBoxLayout;
class QItemSelection;
class AudioTrack;
class PublishFrame;
class QuickRefFrame;
class ControlHub;
class BattleDialogModel;
class BattleFrame;
class CharacterTemplateFrame;
class NetworkShareController;
class NetworkShareFrame;
class TableCampaignLink;
class ModeSwitch;
class FrameHost;
class StagingPanelFrame;
class PlayModeController;
#ifdef INCLUDE_NETWORK_SUPPORT
class NetworkController;
#endif

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow, public UndoTreeTarget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    static const int DEFAULT_MRU_FILE_COUNT = 10;

    // UndoTreeTarget: the campaign tree's undo steps (add, delete, move)
    virtual void releaseTreeObject(CampaignObjectBase* object) override;
    virtual void showTreeChange(const QUuid& selectId) override;

public slots:
    void newCampaign();
    bool saveCampaign();
    void saveCampaignAs();
    void openFileDialog();
    bool closeCampaign();

    void openDiceDialog();

    void openEncounter(QUuid id);
    void openCharacter(QUuid id);
    void openMonster(const QString& monsterClass);
    // PLAY: shows the monster in staging and adds it to the back/forward history
    void showMonsterInStaging(const QString& monsterClass);
    void openSpell(const QString& spellName);
    void openQuickref(const QString& quickRefSection);

    void newCharacter();
    void importCharacter();
    void importCharacter(const QString& importLinkName);
    void importItem();
    void newParty();
    void newTextEncounter();
    void newLinkedText();
    void newBattleEncounter();
    void newMap();
    void newMedia();
    void newAudioEntry();
    void newSyrinscapeEntry();
    void newSyrinscapeOnlineEntry();
    void newYoutubeEntry();
    void removeCurrentItem();
    void showNotes();
    void addNote();
    void showOverlays();
    void showPublishTransitions();
    void editCurrentItem();
    void setCurrentItemIcon();
    void clearCurrentItemIcon();
    void exportCurrentItem();
    void addNewObject(CampaignObjectBase* newObject);
    void addNewObjectToTarget(CampaignObjectBase* newObject, CampaignObjectBase* targetObject);

    void clearDirty();
    void setDirty();

    void checkForUpdates(bool silentUpdate = false);

    void showPublishWindow(bool visible = true);

    void setWorkspaceMode(int mode);
    int getWorkspaceMode() const;

    void linkActivated(const QUrl & link);

    void readSpellbook();
    void handleSpellbookRead(const QString& spellbookFileName);
    void readQuickRef();
    void updateDMScreen();

signals:
    void campaignLoaded(Campaign* campaign);
    // rotation: how far img is already turned, so the Player's Window can turn its overlays to match
    void dispatchPublishImage(QImage img, int rotation);
    void dispatchPublishImage(QImage img, const QColor& color, int rotation);

    void cancelSelect();

    void characterChanged(QUuid id);
    void audioTrackAdded(AudioTrack* track);

    void openGettingStarted();
    void openUsersGuide();

protected:
    // Undo/Redo keys in a field with nothing of its own to undo go to the window's Undo/Redo (the entry's history)
    virtual bool eventFilter(QObject* watched, QEvent* event) override;
    virtual void showEvent(QShowEvent * event);
    virtual void closeEvent(QCloseEvent * event);
    virtual void resizeEvent(QResizeEvent *event);

    virtual void mousePressEvent(QMouseEvent * event);
    virtual void mouseReleaseEvent(QMouseEvent * event);
    virtual void mouseMoveEvent(QMouseEvent * event);

    virtual void keyPressEvent(QKeyEvent *event);

    void dragEnterEvent(QDragEnterEvent *event);
    void dragLeaveEvent(QDragLeaveEvent *event);
    void dropEvent(QDropEvent *event);

    void setupRibbonBar();
    void setupUndoRedo();
    void updateUndoRedoToolTips();

    void showSidePanels(bool show);
    void storeSidePanelLayout();

    bool doSaveCampaign(QString defaultFile);
    void deleteCampaign();
    void enableCampaignMenu();

    bool selectIndex(const QModelIndex& index);
    bool selectItem(QUuid itemId);
    bool selectItem(int itemType, QUuid itemId);
    bool selectItem(int itemType, QUuid itemId, QUuid adventureId);

    void writeSpellbook();

    CampaignObjectBase* newEncounter(DMHelper::CampaignType encounterType, const QString& filename = QString(), CampaignObjectBase* targetObject = nullptr);
    void addNewAudioObject(const QString& audioFile);
    Layer* selectMapFile();

protected slots:
    void openCampaign(const QString& filename);
    void reloadCampaign();
    void handleCampaignLoaded(Campaign* campaign);
    void updateCampaignTree();
    void updateMapFiles();
    void updateClock();
    void handleCustomContextMenu(const QPoint& point);
    void handleTreeItemChanged(QStandardItem * item);
    void handleTreeObjectDropped(const QUuid& objectId, const QUuid& oldParentId, int oldRow);
    void handleFocusChanged(QWidget* oldWidget, QWidget* newWidget);
    void handleTreeItemSelected(const QModelIndex & current, const QModelIndex & previous);
    void handleTreeItemDoubleClicked(const QModelIndex & index);
    void handleTreeItemExpanded(const QModelIndex & index);
    void handleTreeItemCollapsed(const QModelIndex & index);
    void handleTreeStateChanged(const QModelIndex & index, bool expanded);
    void handleTreeDrop(const QModelIndex & index, const QString& filename);
    void handleEditSettings();

    void handleOpenDMScreen();
    void handleOpenTables();
    void handleOpenSoundboard();
    void handleOpenCalendar();
    void handleOpenCountdown();
    void handleOpenGlobalSearch();
    void handleShareNetworkClicked(bool checked, QWidget* anchor);

    void handleAutoSaveExpired();
    void handleAutoSaveChanged();
    void handleAnimationStarted();

    void previewCurrentTextEntry();
    bool selectItemFromStack(const QUuid& itemId);

    // Bestiary
    void openBestiary();
    void exportBestiary();
    void importBestiary();
    void writeBestiary();
    void handleBestiaryRead(const QString& bestiaryFileName, bool converted);

    // Spellbook
    void openSpellbook();
    void exportSpellbook();
    void importSpellbook();

    void openMapManager();
    void handleCreateMap(const QString& mapFile);
    void handleAddMapLayer(const QString& mapFile);
    void openAboutDialog();
    void openHelpDialog();
    void openBackupDirectory();
    void openLogsDirectory();
    void openRandomMarkets();
    void configureGridLock();

    QDialog* createDialog(QWidget* contents, const QSize& dlgSize = QSize());

    void updateInitiativeButtons();
    void updatePublishCornerButton();

private:
    Ui::MainWindow *ui;

    PublishWindow* _pubWindow;
    NetworkShareController* _networkShare;
    NetworkShareFrame* _networkShareFrame;
    TableCampaignLink* _tableCampaignLink;
    QPointer<QWidget> _shareAnchor; // the Share button last clicked, to place the share panel
    QDialog* _dmScreenDlg;
    QDialog* _tableDlg;
    QuickRefFrame* _quickRefFrame;
    QDialog* _quickRefDlg;
    QDialog* _soundDlg;
    TimeAndDateFrame* _timeAndDateFrame;
    QDialog* _calendarDlg;
    QDialog* _countdownDlg;
    GlobalSearchFrame* _globalSearchFrame;
    QDialog* _globalSearchDlg;

    FrameHost* _centralHost;   // the central pane's editor frames
    FrameHost* _stagingHost;   // the staging panel's editor frames (PLAY)
    StagingPanelFrame* _stagingPanel;
    PlayModeController* _playController;

    CampaignTreeModel* _treeModel;
    CampaignTreeActiveStack* _activeItems;
    QVBoxLayout* _characterLayout;
    Campaign* _campaign;
    QString _campaignFileName;
    QTimer* _autoSaveTimer;

    OptionsContainer* _options;

    BestiaryTemplateDialog _bestiaryDlg;
    SpellbookTemplateDialog _spellDlg;

#ifdef INCLUDE_NETWORK_SUPPORT
    NetworkController* _networkController;
#endif

    bool _mouseDown;
    QPoint _mouseDownPos;

    QAction* _undoAction;
    QAction* _redoAction;

    bool _recoveryMode;
    bool _treeRebuilding; // selection changes caused by rebuilding the campaign tree are ignored
    int _workspaceMode; // DMHelper::WorkspaceMode
    ModeSwitch* _modeSwitch;
    bool _sidePanelsShown;
    bool _initialized;
    bool _dirty;
    int _animationFrameCount;

    ControlHub* _controlHub; // the ribbon tabs and their binding to the active editor frame
};

#endif // MAINWINDOW_H
