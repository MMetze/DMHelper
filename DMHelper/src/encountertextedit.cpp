#include "encountertextedit.h"
#include "ui_encountertextedit.h"
#include "encountertext.h"
#include "encountertextlinked.h"
#include "publishgltextrenderer.h"
#include "dmconstants.h"
#include "campaign.h"
#include "texttranslatedialog.h"
#include "layerseditdialog.h"
#include "controlhub.h"
#include "ribbontabtext.h"
#include "undotextdocument.h"
#include "undosupport.h"
#include <QKeyEvent>
#include <QUndoStack>
#include <QTextDocument>
#include <QPointer>
#include <QTextCharFormat>
#include <QUrl>
#include <QPainter>
#include <QInputDialog>
#include <QFileDialog>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextFrame>
#include <QTextFormat>
#include <QImage>
#include <QPixmap>
#include <QSet>
#include <QDebug>
#include <memory>
#include "dmhmessagebox.h"

const int ENCOUNTERTEXTEDIT_STORE_INTERVAL = 3000;
const int ENCOUNTERTEXTEDIT_ANCHOR_UPDATE_INTERVAL = 500;
const int ENCOUNTERTEXTEDIT_PUBLISH_INTERVAL = 100;
const int ENCOUNTERTEXTEDIT_SCROLL_RESTORE_INTERVAL = 0;
// Entries whose documents (and undo histories) are kept after they are closed
static constexpr int ENTRY_DOCUMENT_LIMIT = 20;

EncounterTextEdit::EncounterTextEdit(QWidget *parent) :
    CampaignObjectFrame(parent),
    ui(new Ui::EncounterTextEdit),
    _keys(),
    _encounter(nullptr),
    _renderer(nullptr),
    _formatter(new TextEditFormatterFrame(this)),
    _backgroundImage(),
    _backgroundImageScaled(),
    _isDMPlayer(false),
    _isPublishing(false),
    _playWhenPublished(false),
    _isCodeView(false),
    _storingEncounter(false),
    _loadedText(),
    _rotation(0),
    _blankDocument(nullptr),
    _entryDocuments(),
    _entryDocumentOrder(),
    _scrollPositions(),
    _pendingScrollPos(0),
    _encounterChangedTimer(0),
    _updateAnchorTimer(0),
    _publishUpdateTimer(0),
    _restoreScrollTimer(0)
{
    ui->setupUi(this);

    ui->textBrowser->viewport()->setCursor(Qt::IBeamCursor);

    connect(ui->textBrowser, SIGNAL(textChanged()), this, SLOT(triggerEncounterChanged()));
    connect(ui->textBrowser, SIGNAL(anchorClicked(QUrl)), this, SIGNAL(anchorClicked(QUrl)));

    connect(_formatter, SIGNAL(fontFamilyChanged(const QString&)), this, SIGNAL(fontFamilyChanged(const QString&)));
    connect(_formatter, SIGNAL(fontSizeChanged(int)), this, SIGNAL(fontSizeChanged(int)));
    connect(_formatter, SIGNAL(fontBoldChanged(bool)), this, SIGNAL(fontBoldChanged(bool)));
    connect(_formatter, SIGNAL(fontItalicsChanged(bool)), this, SIGNAL(fontItalicsChanged(bool)));
    connect(_formatter, SIGNAL(fontUnderlineChanged(bool)), this, SIGNAL(fontUnderlineChanged(bool)));
    connect(_formatter, SIGNAL(alignmentChanged(Qt::Alignment)), this, SIGNAL(alignmentChanged(Qt::Alignment)));
    connect(_formatter, SIGNAL(colorChanged(const QColor&)), this, SIGNAL(colorChanged(const QColor&)));

    connect(_formatter, SIGNAL(fontFamilyChanged(const QString&)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(fontSizeChanged(int)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(fontBoldChanged(bool)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(fontItalicsChanged(bool)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(fontUnderlineChanged(bool)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(alignmentChanged(Qt::Alignment)), this, SLOT(onFormatterChanged()));
    connect(_formatter, SIGNAL(colorChanged(const QColor&)), this, SLOT(onFormatterChanged()));

    ui->textBrowser->installEventFilter(this);
    ui->textFormatter->hide();
    _formatter->setTextEdit(ui->textBrowser);

    // Each entry gets its own document (showEntryDocument). The browser's own one is kept for when no entry is open:
    // QTextEdit deletes only documents it owns when another one is set. The entry documents also belong to the
    // browser, so pictures in the text load through it as before.
    _blankDocument = ui->textBrowser->document();
    _blankDocument->setParent(ui->textBrowser);
}

EncounterTextEdit::~EncounterTextEdit()
{
    delete _renderer;
    _renderer = nullptr;

    // The browser and its documents go with the frame; the undo histories go first
    showBlankDocument();
    for(const EntryDocument& entry : std::as_const(_entryDocuments))
        delete entry.undoStack;
    _entryDocuments.clear();

    delete ui;
}

void EncounterTextEdit::activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer)
{
    EncounterText* encounter = dynamic_cast<EncounterText*>(object);
    if(!encounter)
        return;

    if(_encounter != nullptr)
    {
        qDebug() << "[EncounterTextEdit] ERROR: New text encounter object activated without deactivating the existing text encounter object first!";
        deactivateObject();
    }

    setEncounter(encounter);

    if((currentRenderer) && (currentRenderer->getObject() == object))
    {
        _renderer = dynamic_cast<PublishGLTextRenderer*>(currentRenderer);
        if(_renderer)
        {
            _renderer->setRotation(_rotation);
            connectRenderer();
        }
    }

    emit setPublishEnabled(true, true);
    emit setLayers(_encounter->getLayerScene().getLayers(), _encounter->getLayerScene().getSelectedLayerIndex());
}

void EncounterTextEdit::deactivateObject()
{
    if(!_encounter)
    {
        qDebug() << "[EncounterTextEdit] WARNING: Invalid (nullptr) text encounter object deactivated!";
        return;
    }

    cancelTimers();

    disconnectRenderer();
    _renderer = nullptr;
    _playWhenPublished = false;

    storeEncounter();
    unsetEncounter(_encounter);

    emit setLayers(QList<Layer*>(), 0);
}

void EncounterTextEdit::bindControls(ControlHub* hub)
{
    CampaignObjectFrame::bindControls(hub);
    if(!hub)
        return;

    RibbonTabText* textControls = hub->getTextControls();
    if(textControls)
    {
        addControlConnection(connect(textControls, SIGNAL(animationClicked(bool)), this, SLOT(setAnimated(bool))));
        addControlConnection(connect(textControls, SIGNAL(speedChanged(int)), this, SLOT(setScrollSpeed(int))));
        addControlConnection(connect(textControls, SIGNAL(widthChanged(int)), this, SLOT(setTextWidth(int))));
        addControlConnection(connect(textControls, SIGNAL(rewindClicked()), this, SLOT(rewind())));
        addControlConnection(connect(textControls, &RibbonTabText::playPauseClicked, this, &EncounterTextEdit::playPause));
        addControlConnection(connect(this, &EncounterTextEdit::playPauseChanged, textControls, &RibbonTabText::setPlaying));
        addControlConnection(connect(this, SIGNAL(animatedChanged(bool)), textControls, SLOT(setAnimation(bool))));
        addControlConnection(connect(this, SIGNAL(scrollSpeedChanged(int)), textControls, SLOT(setSpeed(int))));
        addControlConnection(connect(this, SIGNAL(textWidthChanged(int)), textControls, SLOT(setWidth(int))));
        addControlConnection(connect(textControls, SIGNAL(colorChanged(const QColor&)), this, SLOT(setColor(const QColor&))));
        addControlConnection(connect(textControls, SIGNAL(fontFamilyChanged(const QString&)), this, SLOT(setFont(const QString&))));
        addControlConnection(connect(textControls, SIGNAL(fontSizeChanged(int)), this, SLOT(setFontSize(int))));
        addControlConnection(connect(textControls, SIGNAL(fontBoldChanged(bool)), this, SLOT(setBold(bool))));
        addControlConnection(connect(textControls, SIGNAL(fontItalicsChanged(bool)), this, SLOT(setItalics(bool))));
        addControlConnection(connect(textControls, SIGNAL(fontUnderlineChanged(bool)), this, SLOT(setUnderline(bool))));
        addControlConnection(connect(textControls, SIGNAL(alignmentChanged(Qt::Alignment)), this, SLOT(setAlignment(Qt::Alignment))));
        addControlConnection(connect(textControls, SIGNAL(pasteRichChanged(bool)), this, SLOT(setPasteRich(bool))));
        addControlConnection(connect(textControls, SIGNAL(hyperlinkClicked()), this, SLOT(hyperlinkClicked())));
        addControlConnection(connect(textControls, SIGNAL(checkboxClicked()), this, SLOT(toggleCheckbox())));
        addControlConnection(connect(textControls, SIGNAL(translateTextClicked(bool)), this, SLOT(setTranslated(bool))));
        addControlConnection(connect(textControls, SIGNAL(codeViewClicked(bool)), this, SLOT(setCodeView(bool))));
        addControlConnection(connect(this, SIGNAL(colorChanged(const QColor&)), textControls, SLOT(setColor(const QColor&))));
        addControlConnection(connect(this, SIGNAL(fontFamilyChanged(const QString&)), textControls, SLOT(setFontFamily(const QString&))));
        addControlConnection(connect(this, SIGNAL(fontSizeChanged(int)), textControls, SLOT(setFontSize(int))));
        addControlConnection(connect(this, SIGNAL(fontBoldChanged(bool)), textControls, SLOT(setFontBold(bool))));
        addControlConnection(connect(this, SIGNAL(fontItalicsChanged(bool)), textControls, SLOT(setFontItalics(bool))));
        addControlConnection(connect(this, SIGNAL(fontUnderlineChanged(bool)), textControls, SLOT(setFontUnderline(bool))));
        addControlConnection(connect(this, SIGNAL(alignmentChanged(Qt::Alignment)), textControls, SLOT(setAlignment(Qt::Alignment))));
        addControlConnection(connect(this, SIGNAL(setHyperlinkActive(bool)), textControls, SLOT(setHyperlinkActive(bool))));
        addControlConnection(connect(this, SIGNAL(translatedChanged(bool)), textControls, SLOT(setTranslationActive(bool))));
        addControlConnection(connect(this, SIGNAL(codeViewChanged(bool)), textControls, SLOT(setCodeView(bool))));
        addControlConnection(connect(this, SIGNAL(codeViewVisible(bool)), textControls, SLOT(showCodeView(bool))));

        // The paste mode lives on the ribbon (and in the options); take it over when becoming the active editor
        setPasteRich(textControls->isPasteRich());
    }
}

void EncounterTextEdit::refreshControls()
{
    if(!_encounter)
        return;

    emit textWidthChanged(_encounter->getTextWidth());
    emit animatedChanged(_encounter->getAnimated());
    emit scrollSpeedChanged(_encounter->getScrollSpeed());
    emit translatedChanged(_encounter->getTranslated());
    emit codeViewVisible(isCodeViewAvailable());
    emit codeViewChanged(_isCodeView);
    if(_formatter)
        _formatter->loadCurrentFormat();
}

bool EncounterTextEdit::isCodeViewAvailable() const
{
    if((!_encounter) || (_encounter->getObjectType() != DMHelper::CampaignType_LinkedText))
        return false;

    EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
    return (linkedText) &&
           ((linkedText->getFileType() == DMHelper::FileType_HTML) || (linkedText->getFileType() == DMHelper::FileType_Markdown));
}

void EncounterTextEdit::setKeys(const QList<QString>& keys)
{
    _keys = keys;
}

QList<QString> EncounterTextEdit::keys()
{
    return _keys;
}

EncounterText* EncounterTextEdit::getEncounter() const
{
    return _encounter;
}

void EncounterTextEdit::setEncounter(EncounterText* encounter)
{
    if(_encounter == encounter)
        return;

    if(!encounter)
    {
        unsetEncounter(_encounter);
        return;
    }

    storeEncounter();

    _encounter = encounter;

    _encounter->initialize();

    readEncounter();
    connect(_encounter, SIGNAL(textWidthChanged(int)), this, SIGNAL(textWidthChanged(int)));
    connect(_encounter, &EncounterText::textChanged, this, &EncounterTextEdit::readEncounter);
    connect(_encounter, &EncounterText::textWidthChanged, ui->textBrowser, &TextBrowserMargins::setTextWidth);
    connect(_encounter, &EncounterText::scrollSpeedChanged, this, &EncounterTextEdit::scrollSpeedChanged);
    connect(_encounter, &EncounterText::animatedChanged, this, &EncounterTextEdit::animatedChanged);
    connect(_encounter, &EncounterText::translatedChanged, this, &EncounterTextEdit::translatedChanged);
    connect(&_encounter->getLayerScene(), &LayerScene::sceneChanged, this, &EncounterTextEdit::handleLayersChanged);
    connect(&_encounter->getLayerScene(), &LayerScene::layerAdded, this, &EncounterTextEdit::refreshImage);
    connect(&_encounter->getLayerScene(), &LayerScene::layerRemoved, this, &EncounterTextEdit::refreshImage);
    connect(&_encounter->getLayerScene(), &LayerScene::sceneChanged, this, &EncounterTextEdit::refreshImage);
    connect(&_encounter->getLayerScene(), &LayerScene::dirty, this, &EncounterTextEdit::refreshImage);

    if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
    {
        EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
        if(linkedText)
        {
            connect(_encounter, &EncounterText::textChanged, this, &EncounterTextEdit::updateEncounter);
            linkedText->setWatcher(true);
        }
    }
}

void EncounterTextEdit::unsetEncounter(EncounterText* encounter)
{
    if(encounter != _encounter)
        qDebug() << "[EncounterTextEdit] WARNING: unsetting text with a DIFFERENT encounter than currently set! Current: " << QString(_encounter ? _encounter->getID().toString() : "nullptr") << ", Unset: " << QString(encounter ? encounter->getID().toString() : "nullptr");

    cancelTimers();

    if(_encounter)
    {
        storeScrollPosition();
        rememberEntryDocument();

        if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
        {
            EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
            if(linkedText)
                linkedText->setWatcher(false);
        }

        _encounter->uninitialize();

        disconnect(&_encounter->getLayerScene(), &LayerScene::sceneChanged, this, &EncounterTextEdit::handleLayersChanged);
        disconnect(&_encounter->getLayerScene(), &LayerScene::layerAdded, this, &EncounterTextEdit::refreshImage);
        disconnect(&_encounter->getLayerScene(), &LayerScene::layerRemoved, this, &EncounterTextEdit::refreshImage);
        disconnect(&_encounter->getLayerScene(), &LayerScene::sceneChanged, this, &EncounterTextEdit::refreshImage);
        disconnect(&_encounter->getLayerScene(), &LayerScene::dirty, this, &EncounterTextEdit::refreshImage);
        disconnect(_encounter, nullptr, this, nullptr);
        _encounter = nullptr;
    }

    _backgroundImage = QImage();
    _backgroundImageScaled = QImage();
    showBlankDocument();
}

QString EncounterTextEdit::toHtml() const
{
    if(!_encounter)
        return QString();

    if(_encounter->getObjectType() == DMHelper::CampaignType_Text)
    {
        return ui->textBrowser->toHtml();
    }
    else if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
    {
        EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
        if(linkedText)
        {
            if((_isCodeView) || (linkedText->getFileType() == DMHelper::FileType_Text))
                return ui->textBrowser->toPlainText();
            else if(linkedText->getFileType() == DMHelper::FileType_HTML)
                return ui->textBrowser->toHtml();
            else if(linkedText->getFileType() == DMHelper::FileType_Markdown)
                return ui->textBrowser->toMarkdown();
        }
    }

    return QString();
}

QString EncounterTextEdit::toPlainText() const
{
    return ui->textBrowser->toPlainText();
}

bool EncounterTextEdit::eventFilter(QObject *watched, QEvent *event)
{
    if(watched != ui->textBrowser)
        return false;

    if(event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);
        if(!keyEvent)
            return false;

        if((keyEvent->key() == Qt::Key_BracketLeft) || (keyEvent->key() == Qt::Key_BracketRight))
        {
            triggerUpdateAnchor(); // Don't swallow the event, just trigger the update
        }
        else if((_formatter) && ((keyEvent->modifiers() & Qt::ControlModifier) == Qt::ControlModifier))
        {
            if(keyEvent->key() == Qt::Key_B)
            {
                _formatter->setBold(ui->textBrowser->fontWeight() == QFont::Normal);
                return true;
            }
            else if(keyEvent->key() == Qt::Key_I)
            {
                _formatter->setItalics(!ui->textBrowser->fontItalic());
                return true;
            }
            else if(keyEvent->key() == Qt::Key_U)
            {
                _formatter->setUnterline(!ui->textBrowser->fontUnderline());
                return true;
            }
        }
    }
    else if(event->type() == QEvent::Paint)
    {
        if(!_backgroundImageScaled.isNull())
        {
            QPainter paint(ui->textBrowser);
            paint.drawImage(0, 0, _backgroundImageScaled);
        }
    }

    return CampaignObjectFrame::eventFilter(watched, event);
}

void EncounterTextEdit::clear()
{
    _keys.clear();
    ui->textBrowser->setPlainText(QString(""));
}

void EncounterTextEdit::setHtml()
{
    if(!_encounter)
    {
        showBlankDocument();
        return;
    }

    QScrollBar* scrollBar = ui->textBrowser->verticalScrollBar();
    int previousScrollPos = scrollBar ? scrollBar->value() : 0;

    if(_encounter->getObjectType() == DMHelper::CampaignType_Text)
    {
        if(_encounter->getTranslated())
            ui->textBrowser->setHtml(_encounter->getTranslatedText());
        else
            ui->textBrowser->setHtml(_encounter->getText());
    }
    else if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
    {
        EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
        if(linkedText)
        {
            if((_isCodeView) || (linkedText->getFileType() == DMHelper::FileType_Text))
                ui->textBrowser->setPlainText(_encounter->getText());
            else if(linkedText->getFileType() == DMHelper::FileType_HTML)
                ui->textBrowser->setHtml(_encounter->getText());
            else if(linkedText->getFileType() == DMHelper::FileType_Markdown)
                ui->textBrowser->setMarkdown(_encounter->getText());
            else
                return;
        }
    }

    // Loading starts a new history: the entry links found in the loaded text are not an edit to undo
    QTextDocument* document = ui->textBrowser->document();
    document->setUndoRedoEnabled(false);
    updateAnchors();
    document->setUndoRedoEnabled(true);
    document->setModified(false);
    clearUndoHistory();

    if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
        _loadedText = toHtml();
    queueScrollRestore(previousScrollPos);
}

void EncounterTextEdit::setFont(const QString& fontFamily)
{
    _formatter->setFont(fontFamily);
}

void EncounterTextEdit::setFontSize(int fontSize)
{
    _formatter->setFontSize(fontSize);
}

void EncounterTextEdit::setBold(bool bold)
{
    _formatter->setBold(bold);
}

void EncounterTextEdit::setItalics(bool italics)
{
    _formatter->setItalics(italics);
}

void EncounterTextEdit::setUnderline(bool underline)
{
    _formatter->setUnterline(underline);
}

void EncounterTextEdit::setColor(const QColor& color)
{
    _formatter->setColor(color);
}

void EncounterTextEdit::setAlignment(Qt::Alignment alignment)
{
    _formatter->setAlignment(alignment);
}

void EncounterTextEdit::setPasteRich(bool pasteRich)
{
    ui->textBrowser->setAcceptRichText(pasteRich);
}

void EncounterTextEdit::hyperlinkClicked()
{
    QTextCharFormat format = ui->textBrowser->currentCharFormat();

    bool result = false;
    QString newHRef = QInputDialog::getText(nullptr,
                                            QString("Edit Hyperlink"),
                                            QString("Enter the Hyperlink for the selected text: "),
                                            QLineEdit::Normal,
                                            format.anchorHref(),
                                            &result);
    if(!result)
        return;

    if(!newHRef.isEmpty())
    {
        if(!(QUrl(newHRef).isValid()))
        {
            qDebug() << "[EncounterTextEdit] Invalid URL detected: " << newHRef;
            DMHMessageBox::critical(nullptr,
                                  QString("Hyperlink Error"),
                                  QString("The provided hyperlink is not valid: ") + newHRef);
            return;
        }
    }

    format.setAnchor(!newHRef.isEmpty());
    format.setAnchorHref(newHRef);
    format.setFontUnderline(!newHRef.isEmpty());
    ui->textBrowser->mergeCurrentCharFormat(format);
}

void EncounterTextEdit::setTextWidth(int textWidth)
{
    if(_encounter)
        _encounter->setTextWidth(textWidth);
}

void EncounterTextEdit::toggleCheckbox()
{
    _formatter->toggleCheckbox();
}

void EncounterTextEdit::setAnimated(bool animated)
{
    if(!_encounter)
        return;

    _encounter->setAnimated(animated);
    setPublishCheckable();

    if(_renderer)
    {
        _renderer->stop();
        _renderer->rewind();
    }
}

void EncounterTextEdit::setScrollSpeed(int scrollSpeed)
{
    if(_encounter)
        _encounter->setScrollSpeed(scrollSpeed);
}

void EncounterTextEdit::rewind()
{
    if(_renderer)
        _renderer->rewind();
}

void EncounterTextEdit::playPause(bool play)
{
    if((play) && ((!_isPublishing) || (!_renderer)))
    {
        // Not on the player's window yet: Play publishes the entry first. The button shows Play until the animation
        // really runs (this resets it through playPause(false), so the request is noted afterwards).
        emit playPauseChanged(false);
        _playWhenPublished = true;
        emit publishRequested();
        return;
    }

    _playWhenPublished = false;
    if(_renderer)
        _renderer->playPause(play);
}

void EncounterTextEdit::setTranslated(bool translated)
{
    if((!_encounter) || (_encounter->getTranslated() == translated))
        return;

    if(translated)
    {
        TextTranslateDialog dlg(_encounter->getText(), _encounter->getTranslatedText(), _backgroundImage);
        dlg.resize(width() / 2, height() / 2);
        if(dlg.exec() == QDialog::Accepted)
        {
            qDebug() << "[EncounterTextEdit] Translation result accepted: " << translated;
            _encounter->setTranslated(true);
            QString translatedText;
            dlg.getTranslatedText(translatedText);
            _encounter->setTranslatedText(translatedText);
        }
        else
        {
            qDebug() << "[EncounterTextEdit] Translation result rejected: " << translated;
            emit translatedChanged(false);
        }
    }
    else
    {
        qDebug() << "[EncounterTextEdit] Translation deactivated" ;
        _encounter->setTranslated(false);
    }

    setHtml();
}

void EncounterTextEdit::setCodeView(bool active)
{
    if(active == _isCodeView)
        return;

    // Switching reloads the browser from the entry, so keep any edit the store timer hasn't written yet
    storeEncounter();

    _isCodeView = active;
    setHtml();
    emit codeViewChanged(active);
}

void EncounterTextEdit::layerSelected(int selected)
{
    if(_encounter)
        _encounter->getLayerScene().setSelectedLayerIndex(selected);
}

void EncounterTextEdit::publishClicked(bool checked)
{
    if((!_encounter) || ((_isPublishing == checked) && (_renderer) && (_renderer->getObject() == _encounter)))
        return;

    _isPublishing = checked;

    if(_isPublishing)
    {
        if(!_renderer)
        {
            emit showPublishWindow();

            _renderer = new PublishGLTextRenderer(_encounter, createPublishDocument());

            _renderer->setRotation(_rotation);
            connectRenderer();
            emit registerRenderer(_renderer);
        }

        // Published because Play was pressed: start the animation
        if((_playWhenPublished) && (_renderer))
        {
            _playWhenPublished = false;
            _renderer->playPause(true);
        }
    }
    else
    {
        _playWhenPublished = false;
        disconnectRenderer();
        _renderer = nullptr;
        emit registerRenderer(nullptr);
    }
}

void EncounterTextEdit::connectRenderer()
{
    if(!_renderer)
        return;

    connect(_renderer, &PublishGLTextRenderer::playPauseChanged, this, &EncounterTextEdit::playPauseChanged, Qt::UniqueConnection);
    connect(_renderer, &PublishGLRenderer::deactivated, this, &EncounterTextEdit::handleRendererDeactivated, Qt::UniqueConnection);
}

void EncounterTextEdit::disconnectRenderer()
{
    if(!_renderer)
        return;

    disconnect(_renderer, &PublishGLTextRenderer::playPauseChanged, this, &EncounterTextEdit::playPauseChanged);
    disconnect(_renderer, &PublishGLRenderer::deactivated, this, &EncounterTextEdit::handleRendererDeactivated);
}

void EncounterTextEdit::handleRendererDeactivated()
{
    // Another entry took the player's window, possibly from the other editor pane while this entry stays open. The
    // renderer is deleted by the player's window, so it must not be used any more.
    if((!_renderer) || (sender() != _renderer))
        return;

    disconnectRenderer();
    _renderer = nullptr;
    _isPublishing = false;
    emit checkedChanged(false);
}

void EncounterTextEdit::setRotation(int rotation)
{
    if(_rotation == rotation)
        return;

    _rotation = rotation;

    // The renderer lays the text out again for the turned window
    if(_renderer)
        _renderer->setRotation(_rotation);
}

void EncounterTextEdit::setBackgroundColor(const QColor& color)
{
    if(_encounter)
        _encounter->setBackgroundColor(color);
}

void EncounterTextEdit::editLayers()
{
    if(!_encounter)
        return;

    LayersEditDialog dlg(_encounter->getLayerScene());
    // Layer changes are steps in the entry's own history, next to the text edits
    dlg.setUndoStack(getUndoStack());
    dlg.resize(width() * 9 / 10, height() * 9 / 10);
    dlg.exec();

    emit setLayers(_encounter->getLayerScene().getLayers(), _encounter->getLayerScene().getSelectedLayerIndex());
}

void EncounterTextEdit::updateAnchors()
{
    if (!_encounter)
        return;

    ui->textBrowser->blockSignals(true);

    QTextCursor originalCursor = ui->textBrowser->textCursor();
    int originalScrollPos = ui->textBrowser->verticalScrollBar()->value();

    QTextCursor cursor = originalCursor;
    QRegularExpression regex("\\[\\[([^\\[\\]]+)\\]\\]");
    cursor.movePosition(QTextCursor::Start);  // Move only this temporary cursor
    ui->textBrowser->setTextCursor(cursor);

    // All link changes are one undo step, and links that are already right are left alone (no empty undo steps)
    QTextCursor editBlock(ui->textBrowser->document());
    editBlock.beginEditBlock();

    while(ui->textBrowser->find(regex))
    {
        QTextCursor selectionCursor = ui->textBrowser->textCursor();
        int startPos = selectionCursor.selectionStart();
        int endPos = selectionCursor.selectionEnd();
        selectionCursor.setPosition(startPos + 2);
        selectionCursor.setPosition(endPos - 2, QTextCursor::KeepAnchor);

        if (!selectionCursor.selectedText().isEmpty())
        {
            Campaign* campaign = dynamic_cast<Campaign*>(_encounter->getParentByType(DMHelper::CampaignType_Campaign));
            if (campaign)
            {
                QTextCharFormat format = selectionCursor.charFormat();
                if (campaign->searchDirectChildrenByName(selectionCursor.selectedText()))
                {
                    const QString href = QString("DMHelper@") + selectionCursor.selectedText();
                    if((!format.isAnchor()) || (format.anchorHref() != href) || (!format.fontItalic()))
                    {
                        format.setAnchor(true);
                        format.setAnchorHref(href);
                        format.setFontItalic(true);
                        selectionCursor.mergeCharFormat(format);
                    }
                }
                else if (format.isAnchor())
                {
                    format.setAnchor(false);
                    format.setAnchorHref("");
                    format.setFontItalic(false);
                    selectionCursor.mergeCharFormat(format);
                }
            }
        }
    }

    editBlock.endEditBlock();

    // Restore cursor and scroll position
    ui->textBrowser->setTextCursor(originalCursor);
    ui->textBrowser->verticalScrollBar()->setValue(originalScrollPos);

    // Re-enable signals
    ui->textBrowser->blockSignals(false);
}

void EncounterTextEdit::storeEncounter()
{
    if((!_encounter) || (_storingEncounter))
        return;

    // Blocks the textChanged handlers from reloading (and scrolling) the browser while we write back to the object
    _storingEncounter = true;
    bool stored = true;

    storeScrollPosition();

    if(_encounter->getObjectType() == DMHelper::CampaignType_Text)
    {
        if(_encounter->getTranslated())
            _encounter->setTranslatedText(toHtml());
        else
            _encounter->setText(toHtml());
    }
    else if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
    {
        // Only a real edit may write the linked file: Qt writes HTML and Markdown back differently from how it read them,
        // and textChanged() also fires for reloads and for the margin changes made while publishing.
        // Never overwrite the linked file with an empty string unless the entry really is empty
        QString newText = toHtml();
        if(newText != _loadedText)
        {
            if((!newText.isEmpty()) || (ui->textBrowser->document()->isEmpty()))
            {
                _encounter->setText(newText);
                _loadedText = newText;
            }
            else
            {
                stored = false;
            }
        }
    }

    // The document matches the entry now (rememberEntryDocument)
    if(stored)
        ui->textBrowser->document()->setModified(false);

    _storingEncounter = false;
}

void EncounterTextEdit::readEncounter()
{
    if((!_encounter) || (_storingEncounter))
        return;

    disconnect(ui->textBrowser, SIGNAL(textChanged()), this, SLOT(triggerEncounterChanged()));

    emit textWidthChanged(_encounter->getTextWidth());
    emit animatedChanged(_encounter->getAnimated());
    emit scrollSpeedChanged(_encounter->getScrollSpeed());
    emit translatedChanged(_encounter->getTranslated());
    emit backgroundColorChanged(_encounter->getBackgroundColor());

    bool showCodeView = false;
    _isCodeView = false;
    if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
    {
        EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
        if((linkedText->getFileType() == DMHelper::FileType_HTML) || (linkedText->getFileType() == DMHelper::FileType_Markdown))
        {
            showCodeView = true;
            emit codeViewChanged(_isCodeView);
        }
    }
    emit codeViewVisible(showCodeView);

    ui->textBrowser->setTextWidth(_encounter->getTextWidth());
    loadImage();

    setAnimated(_encounter->getAnimated());
    setTranslated(_encounter->getTranslated());
    // The entry's own document, with its undo history, if it still holds the entry's text
    if(!showEntryDocument())
        setHtml();
    queueScrollRestore(_scrollPositions.value(_encounter->getID(), 0));

    connect(ui->textBrowser, SIGNAL(textChanged()), this, SLOT(triggerEncounterChanged()));
}

void EncounterTextEdit::updateEncounter()
{
    if((!_encounter) || (_storingEncounter))
        return;

    disconnect(ui->textBrowser, SIGNAL(textChanged()), this, SLOT(triggerEncounterChanged()));
        bool showCodeView = false;
        if(_encounter->getObjectType() == DMHelper::CampaignType_LinkedText)
        {
            EncounterTextLinked* linkedText = dynamic_cast<EncounterTextLinked*>(_encounter);
            if((linkedText->getFileType() == DMHelper::FileType_HTML) || (linkedText->getFileType() == DMHelper::FileType_Markdown))
                showCodeView = true;
        }
        emit codeViewVisible(showCodeView);
        setHtml();
    connect(ui->textBrowser, SIGNAL(textChanged()), this, SLOT(triggerEncounterChanged()));
}

void EncounterTextEdit::takeFocus()
{
    update();
    ui->textBrowser->update();
    ui->textBrowser->setFocus();
}

void EncounterTextEdit::loadImage()
{
    if(!_encounter)
        return;

    _backgroundImage = QImage();
    _backgroundImageScaled = QImage();

    _backgroundImage = _encounter->getLayerScene().mergedImage();

    scaleBackgroundImage();
    setPublishCheckable();
}

void EncounterTextEdit::handleLayersChanged()
{
    if(!_encounter)
        return;

    emit setLayers(_encounter->getLayerScene().getLayers(), _encounter->getLayerScene().getSelectedLayerIndex());
}

void EncounterTextEdit::refreshImage()
{
    loadImage();
    update();
}

void EncounterTextEdit::triggerEncounterChanged()
{
    if(_encounterChangedTimer)
        killTimer(_encounterChangedTimer);

    _encounterChangedTimer = startTimer(ENCOUNTERTEXTEDIT_STORE_INTERVAL);

    if(_isPublishing && _renderer)
    {
        if(_publishUpdateTimer)
            killTimer(_publishUpdateTimer);
        _publishUpdateTimer = startTimer(ENCOUNTERTEXTEDIT_PUBLISH_INTERVAL);
    }
}

void EncounterTextEdit::triggerUpdateAnchor()
{
    if(_updateAnchorTimer)
        killTimer(_updateAnchorTimer);

    _updateAnchorTimer = startTimer(ENCOUNTERTEXTEDIT_ANCHOR_UPDATE_INTERVAL);
}

void EncounterTextEdit::storeScrollPosition()
{
    QScrollBar* scrollBar = ui->textBrowser->verticalScrollBar();
    if((!_encounter) || (!scrollBar))
        return;

    int scrollPos = scrollBar->value();
    if(scrollPos > 0)
        _scrollPositions.insert(_encounter->getID(), scrollPos);
    else
        _scrollPositions.remove(_encounter->getID());
}

void EncounterTextEdit::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    scaleBackgroundImage();
}

void EncounterTextEdit::timerEvent(QTimerEvent *event)
{
    if((!event) || (event->timerId() == 0))
        return;

    if(event->timerId() == _encounterChangedTimer)
    {
        killTimer(_encounterChangedTimer);
        _encounterChangedTimer = 0;
        storeEncounter();
    }

    if(event->timerId() == _updateAnchorTimer)
    {
        killTimer(_updateAnchorTimer);
        _updateAnchorTimer = 0;
        updateAnchors();
    }

    if(event->timerId() == _publishUpdateTimer)
    {
        killTimer(_publishUpdateTimer);
        _publishUpdateTimer = 0;
        if(_isPublishing && _renderer)
            _renderer->setTextDocument(createPublishDocument());
    }

    if(event->timerId() == _restoreScrollTimer)
    {
        killTimer(_restoreScrollTimer);
        _restoreScrollTimer = 0;
        applyScrollPosition();
    }
}

void EncounterTextEdit::scaleBackgroundImage()
{
    if(!_backgroundImage.isNull())
        _backgroundImageScaled = _backgroundImage.scaledToWidth(ui->textBrowser->width(), Qt::FastTransformation);
}

void EncounterTextEdit::onFormatterChanged()
{
    if(!_isPublishing || !_renderer)
        return;

    if(_publishUpdateTimer)
        killTimer(_publishUpdateTimer);
    _publishUpdateTimer = startTimer(ENCOUNTERTEXTEDIT_PUBLISH_INTERVAL);
}

QTextDocument* EncounterTextEdit::createPublishDocument() const
{
    // A copy, so laying it out for the Player's Window never touches the edited document (or its undo history)
    QTextDocument* sourceDocument = ui->textBrowser->document();
    QTextDocument* document = sourceDocument->clone();
    document->setUndoRedoEnabled(false);

    // The Player's Window lays the copy out and draws it on a worker thread (PublishGLTextRenderer), where neither the
    // browser nor pixmaps may be used. So every picture the text uses is loaded here, through the edited document and
    // its browser as the DM view shows it, and put into the copy as an image.
    QSet<QString> imageNames;
    const QList<QTextFormat> formats = document->allFormats();
    for(const QTextFormat& format : formats)
    {
        if(format.isImageFormat())
            imageNames.insert(format.toImageFormat().name());
        if(format.hasProperty(QTextFormat::BackgroundImageUrl))
            imageNames.insert(format.stringProperty(QTextFormat::BackgroundImageUrl));
    }

    for(const QString& imageName : std::as_const(imageNames))
    {
        if(imageName.isEmpty())
            continue;

        // Named as Qt's text image handler looks them up
        const QUrl url(imageName.startsWith(QStringLiteral(":/")) ? QStringLiteral("qrc") + imageName : imageName);
        const QVariant resource = sourceDocument->resource(QTextDocument::ImageResource, url);

        QImage image;
        if(resource.userType() == QMetaType::QImage)
            image = resource.value<QImage>();
        else if(resource.userType() == QMetaType::QPixmap)
            image = resource.value<QPixmap>().toImage();
        else if(resource.userType() == QMetaType::QByteArray)
            image.loadFromData(resource.toByteArray());

        if(!image.isNull())
            document->addResource(QTextDocument::ImageResource, url, image);
    }

    return document;
}

void EncounterTextEdit::setPublishCheckable()
{
    emit checkableChanged(_encounter ? _encounter->getAnimated() : false);
}

bool EncounterTextEdit::showEntryDocument()
{
    if(!_encounter)
        return false;

    const QUuid id = _encounter->getID();
    if(!_entryDocuments.contains(id))
    {
        // Set up like the browser's own document
        EntryDocument entry;
        entry.document = new QTextDocument(ui->textBrowser);
        entry.document->setDefaultFont(_blankDocument->defaultFont());
        entry.document->setDefaultStyleSheet(_blankDocument->defaultStyleSheet());
        entry.document->setDefaultTextOption(_blankDocument->defaultTextOption());
        entry.document->setDocumentMargin(_blankDocument->documentMargin());
        entry.document->setIndentWidth(_blankDocument->indentWidth());
        entry.document->setUseDesignMetrics(_blankDocument->useDesignMetrics());
        entry.undoStack = UndoSupport::createStack(this);
        UndoTextDocument::track(entry.document, ui->textBrowser, entry.undoStack);

        // The pane's layer button shows the layers a layer step changed (text steps, one per edit, leave it alone)
        QUndoStack* undoStack = entry.undoStack;
        std::shared_ptr<int> lastIndex = std::make_shared<int>(undoStack->index());
        connect(undoStack, &QUndoStack::indexChanged, this, [this, undoStack, lastIndex](int index) {
            const int from = qMin(*lastIndex, index);
            const int to = qMax(*lastIndex, index);
            *lastIndex = index;

            bool layerStep = false;
            for(int i = from; (i < to) && (!layerStep); ++i)
                layerStep = (dynamic_cast<const UndoTextDocument*>(undoStack->command(i)) == nullptr);

            if((layerStep) && (_encounter) && (getUndoStack() == undoStack))
                emit setLayers(_encounter->getLayerScene().getLayers(), _encounter->getLayerScene().getSelectedLayerIndex());
        });
        _entryDocuments.insert(id, entry);

        // A deleted entry (or a closed campaign) takes its document along
        connect(_encounter, &QObject::destroyed, this, [this, id]() { removeEntryDocument(id); });
    }

    _entryDocumentOrder.removeAll(id);
    _entryDocumentOrder.append(id);

    // Only the most recently shown entries keep their documents
    for(int i = 0; (_entryDocumentOrder.count() > ENTRY_DOCUMENT_LIMIT) && (i < _entryDocumentOrder.count() - 1); )
    {
        if(_entryDocumentOrder.at(i) == id)
            ++i;
        else
            removeEntryDocument(_entryDocumentOrder.at(i));
    }

    EntryDocument& entry = _entryDocuments[id];
    const bool current = (entry.reusable) &&
                         (entry.translated == _encounter->getTranslated()) &&
                         (entry.storedText == currentEntryText());
    // While shown, the document follows the entry (setHtml); it may be reused again once the entry is closed
    entry.reusable = false;

    if(ui->textBrowser->document() != entry.document)
        ui->textBrowser->setDocument(entry.document);

    if(current)
    {
        _loadedText = entry.loadedText;

        const int lastPosition = qMax(0, entry.document->characterCount() - 1);
        QTextCursor cursor(entry.document);
        cursor.setPosition(qBound(0, entry.cursorAnchor, lastPosition));
        cursor.setPosition(qBound(0, entry.cursorPosition, lastPosition), QTextCursor::KeepAnchor);
        ui->textBrowser->setTextCursor(cursor);
    }

    ui->textBrowser->setUndoStack(entry.undoStack);
    setUndoStack(entry.undoStack);
    if(_formatter)
        _formatter->loadCurrentFormat();

    return current;
}

void EncounterTextEdit::rememberEntryDocument()
{
    if(!_encounter)
        return;

    auto it = _entryDocuments.find(_encounter->getID());
    if((it == _entryDocuments.end()) || (it->document != ui->textBrowser->document()))
        return;

    // Reused next time only if every edit was stored, and not in code view (which shows the source text)
    it->reusable = (!it->document->isModified()) && (!_isCodeView);
    it->storedText = currentEntryText();
    it->loadedText = _loadedText;
    it->translated = _encounter->getTranslated();

    const QTextCursor cursor = ui->textBrowser->textCursor();
    it->cursorPosition = cursor.position();
    it->cursorAnchor = cursor.anchor();
}

void EncounterTextEdit::showBlankDocument()
{
    ui->textBrowser->setUndoStack(nullptr);
    setUndoStack(nullptr);

    if((!_blankDocument) || (ui->textBrowser->document() == _blankDocument))
        return;

    // Switching documents changes the text: that is not an edit to store
    QSignalBlocker blocker(ui->textBrowser);
    ui->textBrowser->setDocument(_blankDocument);
    _blankDocument->clear();
}

void EncounterTextEdit::removeEntryDocument(const QUuid& id)
{
    _entryDocumentOrder.removeAll(id);

    auto it = _entryDocuments.find(id);
    if(it == _entryDocuments.end())
        return;

    const EntryDocument entry = it.value();
    _entryDocuments.erase(it);

    if(ui->textBrowser->document() == entry.document)
        showBlankDocument();

    delete entry.undoStack;
    delete entry.document;
}

void EncounterTextEdit::clearUndoHistory()
{
    if(!_encounter)
        return;

    auto it = _entryDocuments.constFind(_encounter->getID());
    if((it == _entryDocuments.constEnd()) || (!it->undoStack))
        return;

    // The text steps refer to the text before the reload. A history of text steps only starts afresh. Other steps
    // (Edit Layers: a removed layer lives only in its step) stay; the old text steps then become stale and are passed
    // over by Undo and Redo.
    QUndoStack* undoStack = it->undoStack;
    for(int i = 0; i < undoStack->count(); ++i)
    {
        if(!dynamic_cast<const UndoTextDocument*>(undoStack->command(i)))
        {
            UndoTextDocument::invalidateSteps(it->document);
            return;
        }
    }

    undoStack->clear();
}

QString EncounterTextEdit::currentEntryText() const
{
    if(!_encounter)
        return QString();

    return ((_encounter->getObjectType() == DMHelper::CampaignType_Text) && (_encounter->getTranslated())) ? _encounter->getTranslatedText() : _encounter->getText();
}

void EncounterTextEdit::queueScrollRestore(int scrollPos)
{
    _pendingScrollPos = scrollPos;
    if(_pendingScrollPos <= 0)
        return;

    // Applied twice: immediately, and again once the document has been laid out and the scroll bar range is final
    applyScrollPosition();

    if(_restoreScrollTimer)
        killTimer(_restoreScrollTimer);

    _restoreScrollTimer = startTimer(ENCOUNTERTEXTEDIT_SCROLL_RESTORE_INTERVAL);
}

void EncounterTextEdit::applyScrollPosition()
{
    QScrollBar* scrollBar = ui->textBrowser->verticalScrollBar();
    if((_pendingScrollPos <= 0) || (!scrollBar))
        return;

    scrollBar->setValue(qMin(_pendingScrollPos, scrollBar->maximum()));
}

void EncounterTextEdit::cancelTimers()
{
    if(_encounterChangedTimer)
    {
        killTimer(_encounterChangedTimer);
        _encounterChangedTimer = 0;
    }

    if(_updateAnchorTimer)
    {
        killTimer(_updateAnchorTimer);
        _updateAnchorTimer = 0;
    }

    if(_publishUpdateTimer)
    {
        killTimer(_publishUpdateTimer);
        _publishUpdateTimer = 0;
    }

    if(_restoreScrollTimer)
    {
        killTimer(_restoreScrollTimer);
        _restoreScrollTimer = 0;
    }

    _pendingScrollPos = 0;
}
