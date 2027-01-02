#ifndef ENCOUNTERTEXTEDIT_H
#define ENCOUNTERTEXTEDIT_H

#include "campaignobjectframe.h"
#include "texteditformatterframe.h"
#include "videoplayer.h"
#include "layer.h"
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QUuid>

namespace Ui {
class EncounterTextEdit;
}

class EncounterText;
class PublishGLTextRenderer;
class PublishGLRenderer;
class QTextDocument;
class QUndoStack;

class EncounterTextEdit : public CampaignObjectFrame
{
    Q_OBJECT

public:
    explicit EncounterTextEdit(QWidget *parent = nullptr);
    virtual ~EncounterTextEdit() override;

    virtual void activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer) override;
    virtual void deactivateObject() override;

    virtual void bindControls(ControlHub* hub) override;
    virtual void refreshControls() override;

    void setKeys(const QList<QString>& keys);
    QList<QString> keys();

    EncounterText* getEncounter() const;
    void setEncounter(EncounterText* encounter);
    void unsetEncounter(EncounterText* encounter);

    QString toHtml() const;
    QString toPlainText() const;

    virtual bool eventFilter(QObject *watched, QEvent *event) override;

public slots:
    void clear();
    void setHtml();

    void setFont(const QString& fontFamily);
    void setFontSize(int fontSize);
    void setBold(bool bold);
    void setItalics(bool italics);
    void setUnderline(bool underline);
    void setColor(const QColor& color);
    void setAlignment(Qt::Alignment alignment);
    void setPasteRich(bool pasteRich);

    void hyperlinkClicked();
    void setTextWidth(int textWidth);

    void toggleCheckbox();

    void setAnimated(bool animated);
    void setScrollSpeed(int scrollSpeed);
    void rewind();
    void playPause(bool play);

    void setTranslated(bool translated);
    void setCodeView(bool active);

    virtual void layerSelected(int selected) override;

    // Publish slots from CampaignObjectFrame
    virtual void publishClicked(bool checked) override;
    virtual void setRotation(int rotation) override;
    virtual void setBackgroundColor(const QColor& color) override;
    virtual void editLayers() override;

signals:
    void anchorClicked(const QUrl &link);

    void imageFileChanged(const QString&);

    void fontFamilyChanged(const QString& fontFamily);
    void fontSizeChanged(int fontSize);
    void fontBoldChanged(bool fontBold);
    void fontItalicsChanged(bool fontItalics);
    void fontUnderlineChanged(bool fontItalics);
    void alignmentChanged(Qt::Alignment alignment);
    void colorChanged(const QColor& color);

    void playPauseChanged(bool playing);

    void setHyperlinkActive(bool active);
    void textWidthChanged(int textWidth);

    void animatedChanged(bool animated);
    void scrollSpeedChanged(int scrollSpeed);
    void translatedChanged(bool translated);
    void codeViewChanged(bool active);
    void codeViewVisible(bool visible);

    void registerRenderer(PublishGLRenderer* renderer);

    // rotation: how far image is already turned (FrameHost::publishImage)
    void publishImage(QImage image, int rotation);
    void showPublishWindow();
    // Play was pressed while the entry is not on the player's window: publish it (the animation starts once it is)
    void publishRequested();

protected slots:
    void updateAnchors();
    void storeEncounter();
    void readEncounter();
    void updateEncounter();

    void takeFocus();
    void loadImage();
    void handleLayersChanged();

    void refreshImage();

    void triggerEncounterChanged();
    void triggerUpdateAnchor();

    void storeScrollPosition();

private slots:
    void onFormatterChanged();
    // The player's window dropped this editor's renderer (another entry was published)
    void handleRendererDeactivated();

protected:
    virtual void resizeEvent(QResizeEvent *event) override;
    virtual void timerEvent(QTimerEvent *event) override;

    void scaleBackgroundImage();
    // A copy of the shown text for the Player's Window (PublishGLTextRenderer lays it out at its own size)
    QTextDocument* createPublishDocument() const;

    void setPublishCheckable();

    // Each recently shown entry keeps its own document, so its undo history survives switching entries
    struct EntryDocument
    {
        QTextDocument* document = nullptr;
        QUndoStack* undoStack = nullptr;
        bool reusable = false;      // all edits were stored when the entry was closed
        QString storedText;         // the entry's text then: the document is shown again only if it is unchanged
        QString loadedText;         // linked entries: _loadedText for this document
        bool translated = false;
        int cursorPosition = 0;
        int cursorAnchor = 0;
    };
    // Shows the current entry's document (made if needed). Returns true if it still holds the entry's text, so it
    // doesn't need to be loaded again (setHtml).
    bool showEntryDocument();
    // Notes the current entry's document state when the entry closes
    void rememberEntryDocument();
    void showBlankDocument();
    void removeEntryDocument(const QUuid& id);
    // The document was loaded again: its text history starts over (layer steps in the same history stay)
    void clearUndoHistory();
    QString currentEntryText() const;

    void queueScrollRestore(int scrollPos);
    void applyScrollPosition();

    void cancelTimers();
    bool isCodeViewAvailable() const;
    void connectRenderer();
    void disconnectRenderer();

    Ui::EncounterTextEdit *ui;

    QList<QString> _keys;
    EncounterText* _encounter;
    PublishGLTextRenderer* _renderer;
    TextEditFormatterFrame* _formatter;

    QImage _backgroundImage;
    QImage _backgroundImageScaled;

    bool _isDMPlayer;
    bool _isPublishing;
    bool _playWhenPublished;
    bool _isCodeView;
    bool _storingEncounter;
    QString _loadedText; // Linked entries: toHtml() as last loaded or stored, to tell real edits from Qt's reformatting

    int _rotation;

    // The browser's own document, shown while no entry is open
    QTextDocument* _blankDocument;
    QHash<QUuid, EntryDocument> _entryDocuments;
    QList<QUuid> _entryDocumentOrder; // least recently shown first

    QHash<QUuid, int> _scrollPositions;
    int _pendingScrollPos;

    int _encounterChangedTimer;
    int _updateAnchorTimer;
    int _publishUpdateTimer;
    int _restoreScrollTimer;
};

#endif // ENCOUNTERTEXTEDIT_H
