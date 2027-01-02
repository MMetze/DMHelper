#ifndef FRAMEHOST_H
#define FRAMEHOST_H

#include <QObject>
#include <QImage>
#include <QPointer>
#include <QUuid>
#include <QString>

class CampaignObjectBase;
class CampaignObjectFrame;
class CampaignObjectFrameStack;
class ControlHub;
class OptionsContainer;
class PublishWindow;
class EncounterTextEdit;
class BattleFrame;
class CharacterTemplateFrame;
class PartyFrame;
class AudioTrackEdit;
class BestiaryTemplateDialog;
class LayerMenuButton;
class QColor;
class QUrl;

// One complete set of editor frames (text, battle, character, party, audio, empty and blank pages) in a frame stack,
// with the connections each frame instance needs (options, player's window, navigation). The main window has two
// hosts: the central pane and staging (PLAY). Each host shows at most one campaign entry, and an entry is shown in at
// most one host at a time.
class FrameHost : public QObject
{
    Q_OBJECT

public:
    // Page key of the blank page (player's window background colour) shown in the central pane in PLAY when
    // nothing has been published yet
    static constexpr int BLANK_PAGE = -1;
    // Page key of the embedded bestiary (PLAY shows monsters in staging instead of the bestiary dialog)
    static constexpr int BESTIARY_PAGE = -2;

    // publishHost: this host's frames are bound to the publish controls (the central pane)
    FrameHost(CampaignObjectFrameStack* stack, ControlHub* controlHub, OptionsContainer* options, PublishWindow* publishWindow, bool publishHost, QObject* parent = nullptr);
    virtual ~FrameHost() override;

    CampaignObjectFrameStack* getStack() const;
    BattleFrame* getBattleFrame() const;
    CharacterTemplateFrame* getCharacterFrame() const;

    // The entry shown in this host, or nullptr
    CampaignObjectBase* getObject() const;
    // Whether the host shows something the DM opened: a campaign entry or the bestiary
    bool hasContent() const;
    // The monster shown on the bestiary page, or an empty string when the bestiary page isn't shown
    QString getMonster() const;
    // Shows the monster on the embedded bestiary page. Any entry shown before must have been deactivated first.
    void showMonster(const QString& monsterClass);
    // Publishes the monster shown on the bestiary page
    void publishMonster();
    // The ruleset's monster sheet; loaded the first time the bestiary page is shown
    void setMonsterUITemplate(const QString& uiFile);
    CampaignObjectFrame* getCurrentFrame() const;
    // The page shown: the entry's campaign type, or the page type given to showPage
    int getPageType() const;
    bool isPublishHost() const;
    // Binds or releases the publish controls for this host's current frame. Used by the publish swap, where the
    // panes change places while their entries stay open.
    void setPublishHost(bool publishHost);
    // Publishes the entry shown in this host to the player's window
    void publishCurrent();

    // The layer button of the pane this host is in (the central pane's corner button or the staging header button).
    // It lists the layers of this host's entry and acts on this host's frame only. The buttons stay with their panes,
    // so a publish swap exchanges them between the hosts.
    LayerMenuButton* getLayerButton() const;
    void setLayerButton(LayerMenuButton* layerButton);

    // Whether the editor controls (ribbon tabs) are bound to this host's frames
    bool isControlsActive() const;
    void setControlsActive(bool active);

    // Shows the entry in its frame. Any entry shown before must have been deactivated first.
    void activateObject(CampaignObjectBase* object);
    // Shows a page without an entry (welcome screen, empty page, BLANK_PAGE)
    void showPage(int pageType);
    void deactivateObject();

    void loadCharacterUITemplate(const QString& uiFile);

signals:
    void linkActivated(const QUrl& link);
    // rotation: how far image is already turned, so the Player's Window can turn its overlays to match
    void publishImage(QImage image, int rotation);
    void showPublishWindow();
    // This pane's entry asks to be published (text: Play pressed while not on the player's window)
    void publishRequested();
    void characterSelected(QUuid id);
    void encounterSelected(QUuid id);
    void monsterSelected(const QString& monsterClass);
    void mapCreated();
    void navigateBackwards();
    void navigateForwards();
    void initiativePanelCollapsedChanged(bool collapsed);
    void publishMonsterImage(QImage image, const QColor& color, int rotation);
    // The bestiary page was left or hidden: its edits should be saved
    void bestiaryClosed();

public slots:
    void cancelSelect();
    void handleCharacterChanged(QUuid id);

private slots:
    void handleLayerSelected(int selected);
    void handleEditLayers();

private:
    void createFrames();
    void activatePage(int pageType, CampaignObjectBase* object);
    // The layer button follows the layer state the frame announces, while the frame is the current page
    void connectLayerState(CampaignObjectFrame* frame);
    // Shows the current frame's layers in the layer button (none while the host has no entry or it has no layers)
    void updateLayerButton();

    CampaignObjectFrameStack* _stack;
    ControlHub* _controlHub;
    OptionsContainer* _options;
    PublishWindow* _publishWindow;
    bool _publishHost;
    bool _controlsActive;

    EncounterTextEdit* _textFrame;
    BattleFrame* _battleFrame;
    CharacterTemplateFrame* _characterFrame;
    PartyFrame* _partyFrame;
    AudioTrackEdit* _audioFrame;
    BestiaryTemplateDialog* _bestiaryPage;
    QString _monsterTemplateFile;
    bool _monsterTemplateLoaded;

    QPointer<CampaignObjectBase> _object;
    int _pageType;
    QPointer<LayerMenuButton> _layerButton;
};

#endif // FRAMEHOST_H
