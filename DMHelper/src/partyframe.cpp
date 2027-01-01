#include "partyframe.h"
#include "ui_partyframe.h"
#include "party.h"
#include "characterv2.h"
#include "partycharactergridframe.h"
#include "characterimporter.h"
#include "undosupport.h"
#include "undocampaignobject.h"
#include <QUndoStack>
#include <QFileDialog>
#include <QMouseEvent>
#include <QDebug>

const int PARTY_FRAME_SPACING = 20;

PartyFrame::PartyFrame(QWidget *parent) :
    CampaignObjectFrame(parent),
    ui(new Ui::PartyFrame),
    _characterGrid(nullptr),
    _characterFrames(),
    _party(nullptr),
    _mouseDown(false),
    _rotation(0),
    _layoutColumns(-1),
    _undoIndexConnection()
{
    ui->setupUi(this);
    connect(ui->btnUpdateAll, &QAbstractButton::clicked, this, &PartyFrame::updateAll);
}

PartyFrame::~PartyFrame()
{
    qDebug() << "[PartyFrame] being destroyed: " << (_characterGrid ? _characterGrid->count() : 0) << " widgets";

    clearList();

    delete ui;
}

void PartyFrame::activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer)
{
    Q_UNUSED(currentRenderer);

    Party* party = dynamic_cast<Party*>(object);
    if(!party)
        return;

    if(_party != nullptr)
    {
        qDebug() << "[PartyFrame] ERROR: New party object activated without deactivating the existing party object first!";
        deactivateObject();
    }

    setParty(party);

    emit checkableChanged(false);
    emit setPublishEnabled(true, false);
}

void PartyFrame::deactivateObject()
{
    if(!_party)
    {
        qDebug() << "[PArtyFrame] WARNING: Invalid (nullptr) party object deactivated!";
        return;
    }

    setParty(nullptr);
}

void PartyFrame::setParty(Party* party)
{
    if(_party == party)
        return;

    _party = party;

    // The party's own undo history (its picture; members are tree entries, see dev/architecture/undo.md)
    disconnect(_undoIndexConnection);
    QUndoStack* undoStack = UndoSupport::getEntryStack(_party);
    if(undoStack)
        _undoIndexConnection = connect(undoStack, &QUndoStack::indexChanged, this, &PartyFrame::loadPartyImage);
    setUndoStack(undoStack);

    readPartyData();
    emit partyChanged();
}

void PartyFrame::publishClicked(bool checked)
{
    Q_UNUSED(checked);
    handlePublishClicked();
}

void PartyFrame::setRotation(int rotation)
{
    if(_rotation != rotation)
    {
        _rotation = rotation;
        emit rotationChanged(rotation);
    }
}

void PartyFrame::handleCharacterChanged(QUuid id)
{
    if(!_party)
        return;

    Characterv2* character = dynamic_cast<Characterv2*>(_party->searchChildrenById(id));
    if(!character)
        return;

    for(PartyCharacterGridFrame* frame : _characterFrames)
    {
        if((frame) && (frame->getId() == id))
            frame->readCharacter();
    }
}

void PartyFrame::mousePressEvent(QMouseEvent * event)
{
    Q_UNUSED(event);

    if(!ui->lblIcon->frameGeometry().contains(event->pos()))
        return;

    ui->lblIcon->setFrameStyle(QFrame::Panel | QFrame::Sunken);
    _mouseDown = true;
}

void PartyFrame::mouseReleaseEvent(QMouseEvent * event)
{
    if(!_mouseDown)
        return;

    ui->lblIcon->setFrameStyle(QFrame::Panel | QFrame::Raised);
    _mouseDown = false;

    if((!_party) || (!ui->lblIcon->frameGeometry().contains(event->pos())))
        return;

    QString filename = QFileDialog::getOpenFileName(this, QString("Select New Image..."));
    const QString oldIcon = _party->getPartyIcon(true);
    if((filename.isEmpty()) || (filename == oldIcon))
        return;

    // The step changes the picture when it is pushed (without a history it is only changed)
    UndoSupport::push(getUndoStack(),
                      new UndoObjectValue(_party, _party->getID(), tr("Change Picture of %1").arg(_party->getName()),
                                          [](CampaignObjectBase* object, const QVariant& value) {
                                              if(Party* party = dynamic_cast<Party*>(object))
                                                  party->setIcon(value.toString());
                                          },
                                          oldIcon, filename));
    loadPartyImage();
}

void PartyFrame::resizeEvent(QResizeEvent *event)
{
    int newColumnCount = getColumnCount();
    if(newColumnCount == -1)
        return;

    qDebug() << "[PartyFrame] Frame resized: " << event->oldSize() << " to " << event->size() << ", columns: " << _layoutColumns << " to " << newColumnCount;
    qDebug() << "[PartyFrame]         character list: " << ui->characterList->size() << ", contents: " << ui->scrollAreaWidgetContents->size();

    if((_layoutColumns == -1) ||(_layoutColumns != newColumnCount))
        updateLayout();
}

void PartyFrame::updateAll()
{
    if(!_party)
        return;

    // Every party member linked to D&D Beyond, updated one after the other by a single importer
    QList<Characterv2*> updateCharacters;
    const QList<Characterv2*> allCharacters = _party->findChildren<Characterv2*>();
    for(Characterv2* character : allCharacters)
    {
        if((character) && (character->getDndBeyondID() != -1))
            updateCharacters.append(character);
    }

    if(updateCharacters.isEmpty())
        return;

    // One update run at a time; the button comes back when the importer has finished (it deletes itself)
    ui->btnUpdateAll->setEnabled(false);

    CharacterImporter* importer = new CharacterImporter();
    connect(importer, &CharacterImporter::characterImported, this, &PartyFrame::handleCharacterChanged);
    connect(importer, &QObject::destroyed, this, [this]() {
        ui->btnUpdateAll->setEnabled((_party) && (_characterFrames.count() > 0) && (hasDndBeyondCharacters()));
    });
    // Another party selected, or the campaign closed, mid-update: stop, the queued characters may be deleted
    connect(this, &PartyFrame::partyChanged, importer, &CharacterImporter::cancelUpdate);
    importer->updateCharacters(updateCharacters);
}

bool PartyFrame::hasDndBeyondCharacters() const
{
    if(!_party)
        return false;

    const QList<Characterv2*> allCharacters = _party->findChildren<Characterv2*>();
    for(const Characterv2* character : allCharacters)
    {
        if((character) && (character->getDndBeyondID() != -1))
            return true;
    }
    return false;
}

void PartyFrame::clearGrid()
{
    if(!_characterGrid)
        return;

    qDebug() << "[PartyFrame] Clearing the grid";

    _characterGrid->invalidate();

    // Delete the grid entries
    QLayoutItem *child = nullptr;
    while((child = _characterGrid->takeAt(0)) != nullptr)
    {
        delete child;
    }

    _layoutColumns = -1;
    delete _characterGrid;
    _characterGrid = nullptr;
}

void PartyFrame::clearList()
{
    // Make sure the grid is cleaned up before deleting the frames
    clearGrid();

    qDeleteAll(_characterFrames);
    _characterFrames.clear();
}

void PartyFrame::readPartyData()
{
    loadPartyImage();
    loadCharacters();
}

void PartyFrame::loadPartyImage()
{
    if(_party)
        ui->lblIcon->setPixmap(_party->getIconPixmap(DMHelper::PixmapSize_Battle).scaled(ui->lblIcon->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void PartyFrame::loadCharacters()
{
    if(!_party)
        return;

    clearList();

    bool canUpdate = false;
    QList<Characterv2*> allCharacters = _party->findChildren<Characterv2*>();
    for(Characterv2* character : allCharacters)
    {
        if(character)
        {
            PartyCharacterGridFrame* newCharacterFrame = new PartyCharacterGridFrame(*character);
            connect(newCharacterFrame, &PartyCharacterGridFrame::characterSelected, this, &PartyFrame::characterSelected);
            _characterFrames.append(newCharacterFrame);
            if(character->getDndBeyondID() != -1)
                canUpdate = true;
        }
    }

    ui->btnUpdateAll->setEnabled(canUpdate);

    updateLayout();
}

void PartyFrame::updateLayout()
{
    int columnCount = getColumnCount();
    qDebug() << "[PartyFrame] Updating frame layout. Previous columns " << _layoutColumns << ", new columns: " << columnCount;

    clearGrid();

    _characterGrid = new QGridLayout;
    _characterGrid->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    _characterGrid->setContentsMargins(PARTY_FRAME_SPACING, PARTY_FRAME_SPACING, PARTY_FRAME_SPACING, PARTY_FRAME_SPACING);
    _characterGrid->setSpacing(PARTY_FRAME_SPACING);
    ui->scrollAreaWidgetContents->setLayout(_characterGrid);

    for(PartyCharacterGridFrame* frame : _characterFrames)
    {
        int row = _characterGrid->count() / columnCount;
        int column = _characterGrid->count() % columnCount;

        _characterGrid->addWidget(frame, row, column);
    }

    _layoutColumns = columnCount;
    int spacingColumn = _characterGrid->columnCount();

    _characterGrid->addItem(new QSpacerItem(20, 40, QSizePolicy::Expanding), 0, spacingColumn);

    for(int i = 0; i < spacingColumn; ++i)
        _characterGrid->setColumnStretch(i, 1);

    _characterGrid->setColumnStretch(spacingColumn, 10);
}

int PartyFrame::getColumnCount()
{
    if(_characterFrames.count() == 0)
        return -1;

    qDebug() << "[PartyFrame] character list width: " << ui->characterList->width() << ", viewport: " << ui->characterList->viewport()->width();
    qDebug() << "[PartyFrame] single grid count: " << _characterFrames.at(0)->width() << ", hint: " << _characterFrames.at(0)->sizeHint();
    qDebug() << "[PartyFrame] calculated columns: " << (ui->characterList->width() - PARTY_FRAME_SPACING) / (_characterFrames.at(0)->width() + PARTY_FRAME_SPACING);

    // (Width of the scroll area minus the left margin) / (width of a frame plus spacing between frames)
    return (ui->characterList->width() - PARTY_FRAME_SPACING) / (320 + PARTY_FRAME_SPACING);
}

void PartyFrame::handlePublishClicked()
{
    if(!_party)
        return;

    QImage iconImg;
    QString iconFile = _party->getPartyIcon();
    if(!iconImg.load(iconFile))
        iconImg = _party->getIconPixmap(DMHelper::PixmapSize_Full).toImage();

    if(iconImg.isNull())
        return;

    if(_rotation != 0)
        iconImg = iconImg.transformed(QTransform().rotate(_rotation), Qt::SmoothTransformation);

    emit publishPartyImage(iconImg, _rotation);
}
