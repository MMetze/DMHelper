#include "newentrydialog.h"
#include "ui_newentrydialog.h"
#include "dmconstants.h"
#include "encounterfactory.h"
#include "combatantfactory.h"
#include "encountertext.h"
#include "encountertextlinked.h"
#include "optionscontainer.h"
#include "campaignobjectbase.h"
#include "party.h"
#include "characterv2.h"
#include "tokeneditdialog.h"
#include "characterimportheroforgedialog.h"
#include "bestiary.h"
#include "monsterclassv2.h"
#include "layerimage.h"
#include "layervideo.h"
#include "layerfow.h"
#include "layergrid.h"
#include "layertokens.h"
#include "layerreference.h"
#include "layerblank.h"
#include "layerdraw.h"
#include "layereffect.h"
#include "layerparticle.h"
#include "videoplayerscreenshot.h"
#include "layerscene.h"
#include "encounterbattle.h"
#include "mapselectdialog.h"
#include "mapblankdialog.h"
#include "campaign.h"
#include "battledialogmodel.h"
#include "battledialogmodelcharacter.h"
#include <QFile>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QMimeDatabase>
#include <QMimeData>
#include <QImageReader>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QDebug>
#include "dmhmessagebox.h"

// The map page's blank layer: its color until the user picks one, and the space around its preview
static const QColor DEFAULT_MAP_BLANK_COLOR(Qt::white);
static constexpr int MAP_PREVIEW_MARGIN = 20;

NewEntryDialog::NewEntryDialog(Campaign* campaign, OptionsContainer* options, CampaignObjectBase* currentObject, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::NewEntryDialog),
    _campaign(campaign),
    _options(options),
    _currentObject(currentObject),
    _primaryImageFile(),
    _screenshot(nullptr),
    _imageType(DMHelper::FileType_Unknown),
    _gridSizeGuess(DMHelper::STARTING_GRID_SCALE),
    _mediaSize(),
    _mapBlankChosen(false),
    _referenceMap(nullptr),
    _imageSize(),
    _imageColor()
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->edtEntryName, &QLineEdit::textChanged, this, &NewEntryDialog::validateNewEntry);
    connect(ui->edtLinkedFile, &QLineEdit::textChanged, this, &NewEntryDialog::validateNewEntry);

    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, &NewEntryDialog::newPageSelected);

    connect(ui->btnTypeText, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageEntry);});
    connect(ui->btnTypeLinked, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageLinkedEntry);});
    connect(ui->btnTypeParty, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageParty);});
    connect(ui->btnTypeCharacter, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageCharacter);});
    connect(ui->btnTypeMedia, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageMedia);});
    connect(ui->btnTypeMap, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageMap);});
    connect(ui->btnTypeCombat, &QPushButton::clicked, this, [this]() {ui->stackedWidget->setCurrentWidget(ui->pageCombat);});

    ui->btnTypeText->setChecked(true);
    ui->stackedWidget->setCurrentWidget(ui->pageEntry);

    // Text Page
    ui->textBrowserEntry->viewport()->installEventFilter(this);

    // Linked Page
    connect(ui->btnBrowseLinkedFile, &QPushButton::clicked, this, &NewEntryDialog::browseLinkedTextFile);

    // Party Page
    connect(ui->btnPartyIcon, &QPushButton::clicked, this, &NewEntryDialog::selectPartyIcon);
    ui->btnPartyIcon->installEventFilter(this);

    // Character Page
    connect(ui->btnCharacterIcon, &QPushButton::clicked, this, &NewEntryDialog::selectCharacterIcon);
    connect(ui->btnCharacterEditIcon, &QPushButton::clicked, this, &NewEntryDialog::editCharacterIcon);
    connect(ui->cmbCharacterMonster, &QComboBox::currentTextChanged, this, &NewEntryDialog::loadMonsterIcon);
    connect(ui->cmbCharacterMonster, &QComboBox::currentTextChanged, this, [this]() {ui->btnCharacterMonster->setChecked(true);});
    connect(ui->cmbCharacterMonster, &QComboBox::textActivated, this, [this](const QString& monsterName) {suggestEntryName(monsterName);});
    connect(ui->edtCharacterDndBeyond, &QLineEdit::textChanged, this, [this]() {ui->btnCharacterDnDBeyond->setChecked(true);});
    ui->btnCharacterIcon->installEventFilter(this);

    // Media Page
    connect(ui->edtMediaFile, &QLineEdit::editingFinished, this, &NewEntryDialog::readMediaFileFromEdit);
    connect(ui->btnMediaBrowse, &QPushButton::clicked, this, &NewEntryDialog::browseMediaFile);
    ui->lblMediaPreview->installEventFilter(this);

    // Map Page
    connect(ui->edtMapFile, &QLineEdit::editingFinished, this, &NewEntryDialog::readMapFileFromEdit);
    connect(ui->btnMapBrowse, &QPushButton::clicked, this, &NewEntryDialog::browseMapFile);
    ui->lblMapPreview->installEventFilter(this);
    ui->btnMapBlankColor->setRotationVisible(false);
    ui->btnMapBlankColor->setColor(DEFAULT_MAP_BLANK_COLOR);
    connect(ui->chkMapBlank, &QCheckBox::clicked, this, [this]() {_mapBlankChosen = true;});
    connect(ui->chkMapBlank, &QCheckBox::toggled, ui->btnMapBlankColor, &QWidget::setEnabled);
    connect(ui->chkMapBlank, &QCheckBox::toggled, ui->spinMapBlankWidth, &QWidget::setEnabled);
    connect(ui->chkMapBlank, &QCheckBox::toggled, ui->spinMapBlankHeight, &QWidget::setEnabled);
    connect(ui->chkMapBlank, &QCheckBox::toggled, this, &NewEntryDialog::updateMapPreview);
    connect(ui->chkMapBlank, &QCheckBox::toggled, this, &NewEntryDialog::validateNewEntry);
    connect(ui->btnMapBlankColor, &ColorPushButton::colorChanged, this, &NewEntryDialog::updateMapPreview);
    connect(ui->spinMapBlankWidth, &QSpinBox::valueChanged, this, &NewEntryDialog::updateMapPreview);
    connect(ui->spinMapBlankHeight, &QSpinBox::valueChanged, this, &NewEntryDialog::updateMapPreview);

    // Combat Page
    connect(ui->edtCombatFile, &QLineEdit::editingFinished, this, &NewEntryDialog::readCombatFileFromEdit);
    connect(ui->btnCombatBrowse, &QPushButton::clicked, this, &NewEntryDialog::browseCombatFile);
    connect(ui->btnCombatSelectMap, &QPushButton::clicked, this, &NewEntryDialog::selectCombatSource);
    ui->lblCombatPreview->installEventFilter(this);

    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Create Entry"));
    ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
}

NewEntryDialog::~NewEntryDialog()
{
    disconnectScreenshot();
    delete ui;
}

void NewEntryDialog::setEntryType(DMHelper::CampaignType type, const QString& filename)
{
    switch (type)
    {
        case DMHelper::CampaignType_Text:
            ui->btnTypeText->click();
            break;
        case DMHelper::CampaignType_LinkedText:
            ui->btnTypeLinked->click();
            break;
        case DMHelper::CampaignType_Party:
            ui->btnTypeParty->click();
            break;
        case DMHelper::CampaignType_Combatant:
            ui->btnTypeCharacter->click();
            break;
        case DMHelper::CampaignType_Media:
            ui->btnTypeMedia->click();
            break;
        case DMHelper::CampaignType_Map:
            ui->btnTypeMap->click();
            break;
        case DMHelper::CampaignType_Battle:
            ui->btnTypeCombat->click();
            break;
        default:
            break;
    }

    if(!filename.isEmpty())
        setEntryFile(filename);
}

void NewEntryDialog::setEntryFile(const QString& filename)
{
    if((filename.isEmpty()) || (!QFile::exists(filename)))
        return;

    if(ui->buttonGroupType->checkedButton() == ui->btnTypeText)
        readTextFile(filename);
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
        setLinkedTextFile(filename);
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeParty)
        setNewPrimaryImage(filename, nullptr, ui->btnPartyIcon, 128, 128, QString(":/img/data/icon_contentparty.png"));
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
        setNewPrimaryImage(filename, nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"));
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
        readMediaFile(filename);
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        readMapFile(filename);
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
        readCombatFile(filename);
    else
        return;

}

CampaignObjectBase* NewEntryDialog::createNewEntry()
{
    if(getNewEntryName().isEmpty())
    {
        DMHMessageBox::warning(this, tr("Invalid Entry Name"), tr("Please enter a valid name for the new entry."));
        return nullptr;
    }

    if(ui->buttonGroupType->checkedButton() == ui->btnTypeText)
        return createTextEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
        return createLinkedEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeParty)
        return createPartyEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
        return createCharacterEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
        return createMediaEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        return createMapEntry();
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
        return createBattleEntry();
    else
        return nullptr;
}

bool NewEntryDialog::isImportNeeded()
{
    return((ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter) &&
           (ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterDnDBeyond) &&
           (!ui->edtCharacterDndBeyond->text().isEmpty()));
}

DMHelper::CampaignType NewEntryDialog::getEntryType()
{
    if(ui->buttonGroupType->checkedButton() == ui->btnTypeText)
        return DMHelper::CampaignType_Text;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
        return DMHelper::CampaignType_LinkedText;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeParty)
        return DMHelper::CampaignType_Party;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
        return DMHelper::CampaignType_Combatant;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
        return DMHelper::CampaignType_Media;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        return DMHelper::CampaignType_Map;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
        return DMHelper::CampaignType_Battle;
    else
        return DMHelper::CampaignType_Placeholder;
}

QString NewEntryDialog::getNewEntryName() const
{
    return ui->edtEntryName->text().trimmed();
}

QString NewEntryDialog::getImportString() const
{
    return ui->edtCharacterDndBeyond->text();
}

bool NewEntryDialog::eventFilter(QObject *obj, QEvent *event)
{
    if((event) && (obj))
    {
        if((event->type() == QEvent::Resize) && (obj == ui->lblMapPreview))
        {
            updateMapPreview();
        }
        else if(event->type() == QEvent::DragEnter)
        {
            if((obj == ui->textBrowserEntry->viewport()) || (obj == ui->btnPartyIcon) || (obj == ui->btnCharacterIcon) ||
               (obj == ui->lblMediaPreview) || (obj == ui->lblMapPreview) || (obj == ui->lblCombatPreview))
            {
                QDragEnterEvent* dragEnterEvent = dynamic_cast<QDragEnterEvent*>(event);
                if(dragEnterEvent)
                {
                    if((dragEnterEvent->mimeData()) && (dragEnterEvent->mimeData()->hasUrls()))
                        dragEnterEvent->accept();
                    else
                        dragEnterEvent->ignore();
                }
            }
        }
        else if(event->type() == QEvent::Drop)
        {
            QDropEvent* dropEvent = dynamic_cast<QDropEvent*>(event);
            if((dropEvent) && (dropEvent->mimeData()) && (dropEvent->mimeData()->hasUrls()))
            {
                QList<QUrl> urlList = dropEvent->mimeData()->urls();
                if(urlList.size() > 0)
                {
                    QString filename = urlList.at(0).toLocalFile();
                    if((!filename.isEmpty()) && (QFile::exists(filename)))
                    {
                        if(obj == ui->textBrowserEntry->viewport())
                            readTextFile(filename);
                        else if(obj == ui->btnPartyIcon)
                            setNewPrimaryImage(filename, nullptr, ui->btnPartyIcon, 128, 128, QString(":/img/data/icon_contentparty.png"));
                        else if(obj == ui->btnCharacterIcon)
                            setNewPrimaryImage(filename, nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"));
                        else if(obj == ui->lblMediaPreview)
                            readMediaFile(filename);
                        else if(obj == ui->lblMapPreview)
                            readMapFile(filename);
                        else if(obj == ui->lblCombatPreview)
                            readCombatFile(filename);

                        dropEvent->accept();
                        return true;
                    }
                }
            }
        }
    }

    return QDialog::eventFilter(obj, event);
}

CampaignObjectBase* NewEntryDialog::createTextEntry()
{
    EncounterText* encounter = qobject_cast<EncounterText*>(EncounterFactory().createObject(DMHelper::CampaignType_Text, -1, getNewEntryName(), false));
    if(!encounter)
        return nullptr;

    encounter->setText(ui->textBrowserEntry->toHtml());

    return encounter;
}

CampaignObjectBase* NewEntryDialog::createLinkedEntry()
{
    if((ui->edtLinkedFile->text().isEmpty()) || (!QFile::exists(ui->edtLinkedFile->text())))
    {
        DMHMessageBox::warning(this, tr("Invalid Linked File"), tr("Please enter a valid file name for the linked entry: ") + ui->edtLinkedFile->text());
        return nullptr;
    }

    EncounterTextLinked* encounter = qobject_cast<EncounterTextLinked*>(EncounterFactory().createObject(DMHelper::CampaignType_LinkedText, -1, getNewEntryName(), false));
    if(!encounter)
        return nullptr;

    encounter->setLinkedFile(ui->edtLinkedFile->text().trimmed());

    return encounter;
}

CampaignObjectBase* NewEntryDialog::createPartyEntry()
{
    Party* party = qobject_cast<Party*>(EncounterFactory().createObject(DMHelper::CampaignType_Party, -1, getNewEntryName(), false));
    if(!party)
        return nullptr;

    party->setIcon(_primaryImageFile);

    return party;
}

CampaignObjectBase* NewEntryDialog::createCharacterEntry()
{
    if(!CombatantFactory::Instance())
    {
        qDebug() << "[NewEntryDialog] New character not created because the combatant factory could not be found";
        return nullptr;
    }

    if (ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterNew)
    {
        Characterv2* character = qobject_cast<Characterv2*>(CombatantFactory::Instance()->createObject(DMHelper::CampaignType_Combatant, DMHelper::CombatantType_Character, getNewEntryName(), false));
        if(!character)
            return nullptr;

        if(!_primaryImageFile.isEmpty())
            character->setIcon(_primaryImageFile);

        return character;
    }
    else if (ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterMonster)
    {
        QString selectedMonster = ui->cmbCharacterMonster->currentText();
        if(selectedMonster.isEmpty())
            return nullptr;

        MonsterClassv2* monsterClass = Bestiary::Instance()->getMonsterClass(selectedMonster);
        if(!monsterClass)
            return nullptr;

        Characterv2* character = qobject_cast<Characterv2*>(CombatantFactory::Instance()->createObject(DMHelper::CampaignType_Combatant, DMHelper::CombatantType_Character, getNewEntryName(), false));
        if(!character)
            return nullptr;

        if(!_primaryImageFile.isEmpty())
            character->setIcon(_primaryImageFile);

        character->copyMonsterValues(*monsterClass);
        character->setName(getNewEntryName());

        return character;
    }
    else if (ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterDnDBeyond)
    {
        return nullptr; // Handled in MainWindow with isImportNeeded()
    }
    else
        return nullptr;
}

CampaignObjectBase* NewEntryDialog::createMediaEntry()
{
    if((_primaryImageFile.isEmpty())|| (_imageType == DMHelper::FileType_Unknown))
        return nullptr;

    Layer* mediaLayer;
    if(_imageType == DMHelper::FileType_Image)
    {
        LayerImage* imageLayer = new LayerImage(QString("Media Image: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
        mediaLayer = imageLayer;
    }
    else if(_imageType == DMHelper::FileType_Video)
    {
        LayerVideo* videoLayer = new LayerVideo(QString("Media Video: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
        videoLayer->setPlayAudio(ui->btnPlayAudio->isChecked());
        videoLayer->setLooping(ui->btnLooping->isChecked());
        mediaLayer = videoLayer;
    }
    else
    {
        return nullptr;
    }

    return createMapBattle(QList<Layer*>{mediaLayer}, mediaLayer);
}

CampaignObjectBase* NewEntryDialog::createMapEntry()
{
    const bool hasMapFile = isMapFileValid();
    if((!hasMapFile) && ((!ui->edtMapFile->text().trimmed().isEmpty()) || (!ui->chkMapBlank->isChecked())))
        return nullptr;

    // From the bottom layer to the top one
    QList<Layer*> layers;
    Layer* mainLayer = nullptr;

    if(ui->chkMapBlank->isChecked())
    {
        LayerBlank* blankLayer = new LayerBlank(QString("Blank Layer"), ui->btnMapBlankColor->getColor());
        blankLayer->setSize(QSize(ui->spinMapBlankWidth->value(), ui->spinMapBlankHeight->value()));
        layers.append(blankLayer);
        mainLayer = blankLayer;
    }

    if(hasMapFile)
    {
        if(_imageType == DMHelper::FileType_Video)
            mainLayer = new LayerVideo(QString("Media Video: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
        else
            mainLayer = new LayerImage(QString("Media Image: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
        layers.append(mainLayer);
    }

    if(ui->chkMapGrid->isChecked())
        layers.append(new LayerGrid(QString("Grid")));

    if(ui->chkMapDraw->isChecked())
        layers.append(new LayerDraw(QString("Draw Layer")));

    if(ui->chkMapFow->isChecked())
        layers.append(new LayerFow(QString("FoW")));

    // Effects go above the fog: a token layer added later goes below the fog, and so below the weather too
    if(ui->chkMapCloud->isChecked())
        layers.append(new LayerEffect(QString("Cloud Effect")));

    if(ui->chkMapParticle->isChecked())
        layers.append(new LayerParticle(QString("Particle Effect")));

    return createMapBattle(layers, mainLayer);
}

CampaignObjectBase* NewEntryDialog::createMapBattle(const QList<Layer*>& layers, Layer* mainLayer)
{
    if(!mainLayer)
    {
        qDeleteAll(layers);
        return nullptr;
    }

    EncounterBattle* battle = dynamic_cast<EncounterBattle*>(EncounterFactory().createObject(DMHelper::CampaignType_Battle, -1, getNewEntryName(), false));
    if(!battle)
    {
        qDeleteAll(layers);
        return nullptr;
    }

    battle->createBattleDialogModel();
    BattleDialogModel* model = battle->getBattleDialogModel();
    if(!model)
    {
        qDeleteAll(layers);
        delete battle;
        return nullptr;
    }

    // The scale comes first: every layer, a grid included, takes it over when it is added
    LayerScene& layerScene = model->getLayerScene();
    layerScene.setScale(_gridSizeGuess > 0 ? _gridSizeGuess : DMHelper::STARTING_GRID_SCALE);

    // No token layer: the entry is shown and used as a map. Adding a combatant offers to create one.
    mainLayer->initialize(QSize());
    for(Layer* layer : layers)
        layerScene.appendLayer(layer);

    layerScene.setSelectedLayer(mainLayer);
    model->setInitiativeType(DMHelper::InitiativeType_None);
    model->setInitiativePanelCollapsed(true);
    model->setMapRect(layerScene.boundingRect().toRect());

    return battle;
}
CampaignObjectBase* NewEntryDialog::createBattleEntry()
{
    if(ui->edtCombatFile->text().isEmpty())
        return nullptr;

    EncounterBattle* battle = dynamic_cast<EncounterBattle*>(EncounterFactory().createObject(DMHelper::CampaignType_Battle, -1, getNewEntryName(), false));
    if(!battle)
        return nullptr;

    battle->createBattleDialogModel();
    if(!battle->getBattleDialogModel())
        return nullptr;

    LayerTokens* monsterTokens = nullptr;
    LayerTokens* pcTokens = nullptr;

    if((_referenceMap) && (_referenceMap->getBattleDialogModel()))
    {
        // Refer to the layers of an existing map (a battle), never to its token layers: tokens belong to one battle
        LayerScene& referenceScene = _referenceMap->getBattleDialogModel()->getLayerScene();
        if(referenceScene.getScale() > 0)
            _gridSizeGuess = referenceScene.getScale();
        battle->getBattleDialogModel()->getLayerScene().setScale(_gridSizeGuess);

        // A monster token layer goes before the FoW
        for(int i = 0; i < referenceScene.layerCount(); ++i)
        {
            Layer* layer = referenceScene.layerAt(i);
            if((!layer) || (layer->getFinalType() == DMHelper::LayerType_Tokens))
                continue;

            // A reference in the source points at the original layer, so the new reference does too
            CampaignObjectBase* referenceObject = _referenceMap;
            LayerReference* sourceReference = dynamic_cast<LayerReference*>(layer);
            if(sourceReference)
            {
                referenceObject = sourceReference->getReferenceObject();
                layer = sourceReference->getReferenceLayer();
                if((!referenceObject) || (!layer) || (layer->getType() == DMHelper::LayerType_Tokens))
                    continue;
            }

            if((!monsterTokens) && (layer->getType() == DMHelper::LayerType_Fow))
            {
                monsterTokens = new LayerTokens(battle->getBattleDialogModel(), QString("Monster tokens"));
                battle->getBattleDialogModel()->getLayerScene().appendLayer(monsterTokens);
            }

            battle->getBattleDialogModel()->getLayerScene().appendLayer(new LayerReference(referenceObject, layer, layer->getOrder()));
        }
    }
    else if(!_primaryImageFile.isEmpty())
    {
        // load a new image file
        QMimeType mimeType = QMimeDatabase().mimeTypeForFile(_primaryImageFile);
        Layer* mapLayer = nullptr;

        if(mimeType.isValid())
        {
            if(mimeType.name().startsWith("image/"))
            {
                QImageReader reader(_primaryImageFile);
                if(reader.canRead())
                    mapLayer = new LayerImage(QString("Map Image: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
            }
            else if(mimeType.name().startsWith("video/"))
            {
                mapLayer = new LayerVideo(QString("Map Video: ") + QFileInfo(_primaryImageFile).fileName(), _primaryImageFile);
            }
        }

        if(mapLayer)
        {
            mapLayer->initialize(QSize());
            battle->getBattleDialogModel()->getLayerScene().appendLayer(mapLayer);
        }
    }
    else
    {
        // a plain background color
        LayerBlank* blankLayer = new LayerBlank(QString("Blank Layer"), _imageColor);
        blankLayer->setSize(_imageSize);
        battle->getBattleDialogModel()->getLayerScene().appendLayer(blankLayer);
    }

    int gridScale = ui->edtCombatGrid->text().toInt();
    if((gridScale > 0) && ((_gridSizeGuess <= 0) || (_gridSizeGuess == DMHelper::STARTING_GRID_SCALE)))
        _gridSizeGuess = gridScale;

    if(ui->chkCombatGrid->isChecked())
    {
        LayerGrid* gridLayer = new LayerGrid(QString("Grid"));
        battle->getBattleDialogModel()->getLayerScene().appendLayer(gridLayer);
        gridLayer->getConfig().setGridScale(_gridSizeGuess);
    }
    else
    {
        battle->getBattleDialogModel()->getLayerScene().setScale(_gridSizeGuess);
    }

    if(!monsterTokens)
    {
        monsterTokens = new LayerTokens(battle->getBattleDialogModel(), QString("Monster tokens"));
        battle->getBattleDialogModel()->getLayerScene().appendLayer(monsterTokens);
    }

    if(ui->chkCombatFow->isChecked())
    {
        LayerFow* fowLayer = new LayerFow(QString("Fog of War"));
        battle->getBattleDialogModel()->getLayerScene().appendLayer(fowLayer);
    }

    pcTokens = new LayerTokens(battle->getBattleDialogModel(), QString("PC tokens"));
    battle->getBattleDialogModel()->getLayerScene().appendLayer(pcTokens);

    if(_campaign)
    {
        // Add the active characters
        if(_gridSizeGuess <= 0)
            _gridSizeGuess = DMHelper::STARTING_GRID_SCALE;

        battle->getBattleDialogModel()->getLayerScene().setSelectedLayer(pcTokens);
        QPointF mapCenter = battle->getBattleDialogModel()->getLayerScene().boundingRect().center();
        if(mapCenter.isNull())
            mapCenter = QPointF(_gridSizeGuess, _gridSizeGuess);
        QPointF multiplePos(_gridSizeGuess / 10.0, _gridSizeGuess / 10.0);
        QList<Characterv2*> activeCharacters = _campaign->getActiveCharacters();
        for(int i = 0; i < activeCharacters.count(); ++i)
        {
            BattleDialogModelCharacter* newCharacter = new BattleDialogModelCharacter(activeCharacters.at(i));
            newCharacter->setPosition(mapCenter + (multiplePos * i));
            battle->getBattleDialogModel()->appendCombatant(newCharacter);
        }
    }

    // Select the monster layer as a default to add monsters
    battle->getBattleDialogModel()->getLayerScene().setSelectedLayer(monsterTokens);
    battle->getBattleDialogModel()->setMapRect(battle->getBattleDialogModel()->getLayerScene().boundingRect().toRect());

    return battle;
}

void NewEntryDialog::validateNewEntry()
{
    bool valid = isSelectedEntryValid();
    QPushButton* okButton = ui->buttonBox->button(QDialogButtonBox::Ok);
    okButton->setEnabled(valid);

    if(valid)
    {
        okButton->setToolTip(QString());
    }
    else
    {
        QStringList missing;

        if(getNewEntryName().isEmpty())
            missing << tr("Entry name is required");

        if(ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
        {
            if(ui->edtLinkedFile->text().isEmpty())
                missing << tr("Linked file must be specified");
        }
        else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
        {
            if((ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterMonster) && (ui->cmbCharacterMonster->currentText().isEmpty()))
                missing << tr("Monster must be selected");
            else if((ui->buttonGroupCharacter->checkedButton() == ui->btnCharacterDnDBeyond) && (ui->edtCharacterDndBeyond->text().isEmpty()))
                missing << tr("D&D Beyond link is required");
        }
        else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
        {
            if(ui->edtMediaFile->text().isEmpty())
                missing << tr("Media file must be specified");
            else if(_imageType == DMHelper::FileType_Unknown)
                missing << tr("Media file type is not recognized");
        }
        else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        {
            const QString mapFile = ui->edtMapFile->text().trimmed();
            if(mapFile.isEmpty())
            {
                if(!ui->chkMapBlank->isChecked())
                    missing << tr("A map file or a blank layer is required");
            }
            else if(!QFile::exists(mapFile))
                missing << tr("Map file was not found");
            else if(!isMapFileValid())
                missing << tr("Map file type is not recognized");
        }
        else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
        {
            if(ui->edtCombatFile->text().isEmpty())
                missing << tr("Combat map must be specified");
        }

        okButton->setToolTip(missing.join(QStringLiteral("\n")));
    }
}

void NewEntryDialog::newPageSelected()
{
    if (ui->buttonGroupType->checkedButton() == ui->btnTypeText)
    {
        disconnectScreenshot();
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
    {
        disconnectScreenshot();
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeParty)
    {
        if(_imageType == DMHelper::FileType_Video)
        {
            disconnectScreenshot();
            _primaryImageFile = QString();
            _imageType = DMHelper::FileType_Unknown;
        }

        loadPrimaryImage(nullptr, ui->btnPartyIcon, 128, 128, QString(":/img/data/icon_contentparty.png"));
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
    {
        if(_imageType == DMHelper::FileType_Video)
        {
            disconnectScreenshot();
            _primaryImageFile = QString();
            _imageType = DMHelper::FileType_Unknown;
        }

        loadPrimaryImage(nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"));
        loadMonsterList();
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
    {
        loadPrimaryImage(ui->lblMediaPreview, nullptr, ui->lblMediaPreview->width() - 20, ui->lblMediaPreview->height() - 20, QString());
        ui->edtMediaFile->setText(_primaryImageFile);

        bool isMediaVideo = (_imageType == DMHelper::FileType_Video);
        ui->btnPlayAudio->setEnabled(isMediaVideo);
        ui->btnLooping->setEnabled(isMediaVideo);
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
    {
        loadPrimaryImage(ui->lblMapPreview, nullptr, ui->lblMapPreview->width() - 20, ui->lblMapPreview->height() - 20, QString());
        ui->edtMapFile->setText(_primaryImageFile);
        updateMapBlankOptions();
        updateMapPreview();
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
    {
        loadPrimaryImage(ui->lblCombatPreview, nullptr, ui->lblCombatPreview->width() - 20, ui->lblCombatPreview->height() - 20, QString());
        ui->edtCombatFile->setText(_primaryImageFile);
        ui->edtCombatFile->setReadOnly(false);
        ui->btnCombatBrowse->setEnabled(true);
        ui->chkCombatFow->setEnabled(true);
        ui->chkCombatGrid->setEnabled(true);
        ui->chkCombatGrid->setChecked(false);
        ui->edtCombatGrid->setText(QString::number(_gridSizeGuess));
    }

    validateNewEntry();
    ui->edtEntryName->setFocus();
}

void NewEntryDialog::readTextFile(const QString& filename)
{
    if((filename.isEmpty()) || (!QFile::exists(filename)))
        return;

    QFileInfo fileInfo(filename);
    if((fileInfo.suffix() == QString("txt")) || (fileInfo.suffix() == QString("htm")) || (fileInfo.suffix() == QString("html")) || (fileInfo.suffix() == QString("md")))
    {
        QFile textFile(filename);
        if(!textFile.open(QIODevice::ReadOnly))
        {
            DMHMessageBox::critical(this, QString("Invalid Text File"), QString("The added text file is not able to be opened.") + QChar::LineFeed + QChar::LineFeed + filename);
            qDebug() << "[NewEntryDialog] ERROR: unabled to open the text file for reading: " << filename;
            return;
        }

        QTextStream in(&textFile);
        in.setEncoding(QStringConverter::Utf8);
        QString inputString;
        QString line;
        while(in.readLineInto(&line))
            inputString += line + QChar::LineFeed;

        if(fileInfo.suffix() == QString("md"))
        {
            static QRegularExpression re(QString("---((\\s|.)*)---((\\s|.)*)"));
            QRegularExpressionMatch reMatch = re.match(inputString);
            if((reMatch.hasMatch()) && (!reMatch.captured(3).isNull()))
                inputString = reMatch.captured(3);
        }

        ui->textBrowserEntry->setHtml(inputString);

        suggestEntryName(fileInfo.completeBaseName());
    }
    else
    {
        DMHMessageBox::critical(this, QString("Invalid Text File"), QString("The added text file is not a supported file type for inputing text into DMHelper. Supported file types are text, HTML and markdown.") + QChar::LineFeed + QChar::LineFeed + filename);
        qDebug() << "[NewEntryDialog] ERROR: trying to add an unsupported file type as a text file: " << filename;
    }
}

void NewEntryDialog::setLinkedTextFile(const QString& filename)
{
    if((filename.isEmpty()) || (!QFile::exists(filename)))
        return;

    QFileInfo fileInfo(filename);
    if((fileInfo.suffix() == QString("txt")) || (fileInfo.suffix() == QString("htm")) || (fileInfo.suffix() == QString("html")) || (fileInfo.suffix() == QString("md")))
    {
        ui->edtLinkedFile->setText(filename);

        suggestEntryName(fileInfo.completeBaseName());
    }
    else
    {
        DMHMessageBox::critical(this, QString("Invalid Linked File"), QString("The selected file is not a supported file type for linking into DMHelper. Supported file types are text, HTML and markdown.") + QChar::LineFeed + QChar::LineFeed + filename);
        qDebug() << "[NewEntryDialog] ERROR: trying to add an unsupported file type as a linked file: " << filename;
    }
}

void NewEntryDialog::browseLinkedTextFile()
{
    QString newLinkedFile = QFileDialog::getOpenFileName(this, QString("Select File to link"));
    if(newLinkedFile.isEmpty())
        return;

    setLinkedTextFile(newLinkedFile);
}

void NewEntryDialog::selectPartyIcon()
{
    selectNewPrimaryImage(nullptr, ui->btnPartyIcon, 128, 128, tr("Select Party Icon"), QString(":/img/data/icon_contentparty.png"));
}

void NewEntryDialog::selectCharacterIcon()
{
    selectNewPrimaryImage(nullptr, ui->btnCharacterIcon, 180, 260, tr("Select Character Token"), QString(":/img/data/portrait.png"));
}

void NewEntryDialog::editCharacterIcon()
{
    // Use the TokenEditDialog to edit the character icon
    if(!_options)
        return;

    QImage currentToken(_primaryImageFile.isEmpty() ? QString(":/img/data/portrait.png") : _primaryImageFile);

    TokenEditDialog* dlg = new TokenEditDialog(currentToken, *_options, 1.0, QPoint(), false, this);
    if(dlg->exec() == QDialog::Accepted)
    {
        QImage newToken = dlg->getFinalImage();
        if(newToken.isNull())
            return;

        QString tokenPath = QFileDialog::getExistingDirectory(this, tr("Select Token Directory"), _primaryImageFile.isEmpty() ? QString() : QFileInfo(_primaryImageFile).absolutePath());
        if(tokenPath.isEmpty())
            return;

        QDir tokenDir(tokenPath);

        int fileIndex = 1;
        QString characterNameBase = getNewEntryName().isEmpty() ? QString("Character") : getNewEntryName();
        QString tokenFile = characterNameBase + QString(".png");
        while(tokenDir.exists(tokenFile))
            tokenFile = characterNameBase + QString::number(fileIndex++) + QString(".png");

        QString finalTokenPath = tokenDir.absoluteFilePath(tokenFile);
        newToken.save(finalTokenPath);

        setNewPrimaryImage(finalTokenPath, nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"), false);

        if(dlg->getEditor())
            dlg->getEditor()->applyEditorToOptions(*_options);

    }

    dlg->deleteLater();
}

void NewEntryDialog::importHeroForge()
{
    if(!_options)
        return;

    QString token = _options->getHeroForgeToken();
    if(token.isEmpty())
    {
        token = QInputDialog::getText(this, QString("Enter Hero Forge Access Key"), QString("Please enter your Hero Forge Access Key. You can find this in your Hero Forge account information."));
        if(!token.isEmpty())
        {
            if(DMHMessageBox::question(this,
                                      QString("Confirm Store Access Key"),
                                      QString("Should DMHelper store your access key for ease of use in the future?") + QChar::LineFeed + QChar::LineFeed + QString("Please note: the Access Key will be stored locally on your computer without encryption, it is possible that other applications will be able to access it.")) == QMessageBox::Yes)
            {
                _options->setHeroForgeToken(token);
            }
        }
    }

    if(token.isEmpty())
    {
        qDebug() << "[NewEntryDialog] No Hero Forge token provided, importer can't be started.";
        return;
    }

    CharacterImportHeroForgeDialog importDialog(token);
    importDialog.resize(width(), height());
    if(importDialog.exec() != QDialog::Accepted)
        return;

    QImage selectedImage = importDialog.getSelectedImage();
    if(selectedImage.isNull())
        return;

    QString filename = QFileDialog::getSaveFileName(this, QString("Choose a filename for the selected token"), importDialog.getSelectedName() + QString(".png"));
    if(filename.isEmpty())
        return;

    if(!selectedImage.save(filename))
        return;

    setNewPrimaryImage(filename, nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"));
}

void NewEntryDialog::loadMonsterList()
{
    if(ui->cmbCharacterMonster->count() > 0)
        return; // Monster list already loaded

    ui->cmbCharacterMonster->addItems(Bestiary::Instance()->getMonsterList());
}

void NewEntryDialog::loadMonsterIcon()
{
    if(!_primaryImageFile.isEmpty())
        return;

    QString selectedMonster = ui->cmbCharacterMonster->currentText();
    if(selectedMonster.isEmpty())
        return;

    MonsterClassv2* monsterClass = Bestiary::Instance()->getMonsterClass(selectedMonster);
    if(!monsterClass)
        return;

    setNewPrimaryImage(monsterClass->getIcon(), nullptr, ui->btnCharacterIcon, 180, 260, QString(":/img/data/portrait.png"), false);
}

void NewEntryDialog::readMediaFile(const QString& mediaFile)
{
    if((mediaFile.isEmpty()) || (!QFile::exists(mediaFile)))
        return;

    if(ui->edtMediaFile->text() != mediaFile)
        ui->edtMediaFile->setText(mediaFile.trimmed());
    readNewFile(mediaFile.trimmed(), ui->lblMediaPreview, ui->lblMediaPreview->width() - 20, ui->lblMediaPreview->height() - 20, QString(":/img/data/icon_media.png"));

    suggestEntryName(QFileInfo(mediaFile.trimmed()).completeBaseName());
}

void NewEntryDialog::readMediaFileFromEdit()
{
    readMediaFile(ui->edtMediaFile->text());
}

void NewEntryDialog::browseMediaFile()
{
    readMediaFile(QFileDialog::getOpenFileName(this, QString("Select Media File")));
}

void NewEntryDialog::readMapFile(const QString& mapFile)
{
    if((mapFile.isEmpty()) || (!QFile::exists(mapFile)))
        return;

    if(ui->edtMapFile->text() != mapFile)
        ui->edtMapFile->setText(mapFile);
    readNewFile(mapFile.trimmed(), ui->lblMapPreview, ui->lblMapPreview->width() - 20, ui->lblMapPreview->height() - 20, QString(":/img/data/icon_map.png"));

    updateMapBlankOptions();
    validateNewEntry();

    suggestEntryName(QFileInfo(mapFile.trimmed()).completeBaseName());
}

void NewEntryDialog::readMapFileFromEdit()
{
    const QString mapFile = ui->edtMapFile->text().trimmed();

    if(mapFile.isEmpty())
        clearMapFile();
    else if(!QFile::exists(mapFile))
        validateNewEntry();
    else if(!isMapFileValid()) // Leaving the field without a change keeps the size the user may have set
        readMapFile(mapFile);
}

void NewEntryDialog::browseMapFile()
{
    readMapFile(QFileDialog::getOpenFileName(this, QString("Select Map File")));
}

void NewEntryDialog::clearMapFile()
{
    disconnectScreenshot();
    _primaryImageFile = QString();
    _imageType = DMHelper::FileType_Unknown;
    _gridSizeGuess = DMHelper::STARTING_GRID_SCALE;
    _mediaSize = QSize();

    updateMapBlankOptions();
    updateMapPreview();
    validateNewEntry();
}

bool NewEntryDialog::isMapFileValid() const
{
    // The file named in the field must be the one that was read
    const QString mapFile = ui->edtMapFile->text().trimmed();
    return ((!mapFile.isEmpty()) && (mapFile == _primaryImageFile) && (_imageType != DMHelper::FileType_Unknown));
}

void NewEntryDialog::updateMapBlankOptions()
{
    // A map file covers the background, so the blank layer is only suggested without one
    const bool hasMapFile = isMapFileValid();
    if(!_mapBlankChosen)
        ui->chkMapBlank->setChecked(!hasMapFile);

    if((hasMapFile) && (!_mediaSize.isEmpty()))
    {
        ui->spinMapBlankWidth->setValue(_mediaSize.width());
        ui->spinMapBlankHeight->setValue(_mediaSize.height());
    }
}

void NewEntryDialog::updateMapPreview()
{
    // With a map file, the preview shows the file
    if(!ui->edtMapFile->text().trimmed().isEmpty())
        return;

    QPixmap blankPixmap;
    if(ui->chkMapBlank->isChecked())
    {
        const QSize availableSize = ui->lblMapPreview->size() - QSize(MAP_PREVIEW_MARGIN, MAP_PREVIEW_MARGIN);
        const QSize blankSize(ui->spinMapBlankWidth->value(), ui->spinMapBlankHeight->value());
        if(!availableSize.isEmpty())
        {
            blankPixmap = QPixmap(blankSize.scaled(availableSize, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
            blankPixmap.fill(ui->btnMapBlankColor->getColor());
        }
    }

    ui->lblMapPreview->setPixmap(blankPixmap);
}

void NewEntryDialog::readCombatFile(const QString& combatFile)
{
    if((combatFile.isEmpty()) || (!QFile::exists(combatFile)))
        return;

    if(ui->edtCombatFile->text() != combatFile)
    {
        ui->edtCombatFile->setText(combatFile);
        ui->edtCombatFile->setReadOnly(false);
    }

    readNewFile(combatFile.trimmed(), ui->lblCombatPreview, ui->lblCombatPreview->width() - 20, ui->lblCombatPreview->height() - 20, QString(":/img/data/icon_combat.png"));
    ui->edtCombatGrid->setText(QString::number(_gridSizeGuess));

    suggestEntryName(QFileInfo(combatFile.trimmed()).completeBaseName());
}

void NewEntryDialog::readCombatFileFromEdit()
{
    readCombatFile(ui->edtCombatFile->text());
}

void NewEntryDialog::browseCombatFile()
{
    readCombatFile(QFileDialog::getOpenFileName(this, QString("Select Combat Map File")));
}

void NewEntryDialog::selectCombatSource()
{
    if(!_campaign)
        return;

    _referenceMap = nullptr;

    MapSelectDialog mapSelectDlg(*_campaign, (_currentObject ? _currentObject->getID() : QUuid()));
    if(mapSelectDlg.exec() != QDialog::Accepted)
        return;

    if(mapSelectDlg.isMapSelected())
    {
        _referenceMap = mapSelectDlg.getSelectedMap();
        if(!_referenceMap)
            return;

        ui->edtCombatFile->setText(QString("Map: ") + _referenceMap->getName());
        ui->edtCombatFile->setReadOnly(true);
        ui->btnCombatBrowse->setEnabled(false);

        suggestEntryName(_referenceMap->getName());

        readNewFile(_referenceMap->getMapFileName(), ui->lblCombatPreview, ui->lblCombatPreview->width() - 20, ui->lblCombatPreview->height() - 20, QString(":/img/data/icon_combat.png"));

        LayerGrid* gridLayer = _referenceMap->getBattleDialogModel() ? dynamic_cast<LayerGrid*>(_referenceMap->getBattleDialogModel()->getLayerScene().getFirst(DMHelper::LayerType_Grid)) : nullptr;
        ui->edtCombatGrid->setText(QString::number(gridLayer ? gridLayer->getConfig().getGridScale() : _gridSizeGuess));
        ui->chkCombatGrid->setEnabled(true);

        ui->chkCombatFow->setEnabled(true);
    }
    else if(mapSelectDlg.isBlankMap())
    {
        _imageColor = Qt::white;
        _imageSize = QSize(400, 300);
        MapBlankDialog blankDlg(this);
        int result = blankDlg.exec();
        if(result == QDialog::Accepted)
        {
            _imageColor = blankDlg.getMapColor();
            _imageSize = blankDlg.getMapSize();
        }

        QPixmap blankPixmap(ui->lblCombatPreview->width() - 20, ui->lblCombatPreview->height() - 20);
        blankPixmap.fill(_imageColor);
        ui->lblCombatPreview->setPixmap(blankPixmap);

        _primaryImageFile = QString();
        _imageType = DMHelper::FileType_Unknown;
        _gridSizeGuess = _imageSize.width() / DMHelper::DEFAULT_GRID_COUNT;

        ui->edtCombatFile->setText(QString("Blank Map"));
        ui->edtCombatFile->setReadOnly(true);
        ui->btnCombatBrowse->setEnabled(false);
        ui->chkCombatFow->setEnabled(true);
        ui->chkCombatGrid->setEnabled(true);
        ui->chkCombatGrid->setChecked(false);
        ui->edtCombatGrid->setText(QString::number(_gridSizeGuess));
    }
    else if(mapSelectDlg.isNewMapImage())
    {
        browseCombatFile();

        ui->btnCombatBrowse->setEnabled(true);
        ui->chkCombatFow->setEnabled(true);
        ui->chkCombatGrid->setEnabled(true);
        ui->chkCombatGrid->setChecked(false);
        ui->edtCombatGrid->setText(QString::number(_gridSizeGuess));
    }

    validateNewEntry();
}

bool NewEntryDialog::isSelectedEntryValid()
{
    if(getNewEntryName().isEmpty())
        return false;

    if (ui->buttonGroupType->checkedButton() == ui->btnTypeText)
    {
        // No further checks
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeLinked)
    {
        if(ui->edtLinkedFile->text().isEmpty())
            return false;
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeParty)
    {
        // No further checks
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)
    {
        if(((ui->buttonGroupType->checkedButton() == ui->btnCharacterMonster) && (ui->cmbCharacterMonster->currentText().isEmpty())) ||
           ((ui->buttonGroupType->checkedButton() == ui->btnCharacterDnDBeyond) && (ui->edtCharacterDndBeyond->text().isEmpty())))
            return false;
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
    {
        if((ui->edtMediaFile->text().isEmpty()) || (_imageType == DMHelper::FileType_Unknown))
            return false;
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
    {
        // The map file is optional, but something has to give the map its size
        if((!isMapFileValid()) && ((!ui->edtMapFile->text().trimmed().isEmpty()) || (!ui->chkMapBlank->isChecked())))
            return false;
    }
    else if (ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
    {
        if(ui->edtCombatFile->text().isEmpty())
            return false;
    }

    return true;
}

void NewEntryDialog::suggestEntryName(const QString& suggestedName)
{
    QString trimmedName = suggestedName.trimmed();
    if((trimmedName.isEmpty()) || (!ui->edtEntryName->text().trimmed().isEmpty()))
        return;

    ui->edtEntryName->setText(trimmedName);
}

void NewEntryDialog::readNewFile(const QString& filename, QLabel* label, int width, int height, const QString& defaultIcon)
{
    if((filename == _primaryImageFile) && (!label))
        return;

    disconnectScreenshot();
    _mediaSize = QSize();

    QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filename);
    if(mimeType.name().startsWith("image/"))
    {
        setNewPrimaryImage(filename, label, nullptr, width, height, defaultIcon);
    }
    else if(mimeType.name().startsWith("video/"))
    {
        label->setPixmap(QPixmap());

        _screenshot = new VideoPlayerScreenshot(filename);
        connect(_screenshot, &VideoPlayerScreenshot::screenshotReady, this, &NewEntryDialog::handleScreenshotReady);
        connect(_screenshot, &QObject::destroyed, this, &NewEntryDialog::disconnectScreenshot);
        _screenshot->retrieveScreenshot();

        _primaryImageFile = filename;
        _imageType = DMHelper::FileType_Video;
    }
    else
    {
        label->setPixmap(QPixmap(defaultIcon).scaled(width, height, Qt::KeepAspectRatio));
        _imageType = DMHelper::FileType_Unknown;
    }

    if(label == ui->lblMediaPreview)
    {
        bool isMediaVideo = (_imageType == DMHelper::FileType_Video);
        ui->btnPlayAudio->setEnabled(isMediaVideo);
        ui->btnLooping->setEnabled(isMediaVideo);
    }

    validateNewEntry();
}

void NewEntryDialog::selectNewPrimaryImage(QLabel* label, QPushButton* button, int width, int height, const QString& query, const QString& defaultIcon)
{
    setNewPrimaryImage(QFileDialog::getOpenFileName(this, query), label, button, width, height, defaultIcon);
}

void NewEntryDialog::setNewPrimaryImage(const QString& newPrimaryImage, QLabel* label, QPushButton* button, int width, int height, const QString& defaultIcon, bool guessName)
{
    _primaryImageFile = QString();
    _imageType = DMHelper::FileType_Unknown;
    _gridSizeGuess = DMHelper::STARTING_GRID_SCALE;
    _mediaSize = QSize();

    QPixmap newPrimaryImagePixmap;

    if(!newPrimaryImage.isEmpty())
    {
        QImage tempLoadImage(newPrimaryImage);
        if(!tempLoadImage.isNull())
        {
            newPrimaryImagePixmap = QPixmap::fromImage(tempLoadImage);
            if(!newPrimaryImagePixmap.isNull())
            {
                _primaryImageFile = newPrimaryImage;
                _imageType = DMHelper::FileType_Image;
                _mediaSize = tempLoadImage.size();
                _gridSizeGuess = qRound(static_cast<qreal>(tempLoadImage.dotsPerMeterX()) * 0.0254);
            }
        }
    }

    if(newPrimaryImagePixmap.isNull())
        newPrimaryImagePixmap = QPixmap(defaultIcon);

    newPrimaryImagePixmap = newPrimaryImagePixmap.scaled(width, height, Qt::KeepAspectRatio);

    if(label)
        label->setPixmap(newPrimaryImagePixmap);

    if(button)
        button->setIcon(QIcon(newPrimaryImagePixmap));

    if((guessName) && (!_primaryImageFile.isEmpty()) &&
       ((ui->buttonGroupType->checkedButton() == ui->btnTypeParty) || (ui->buttonGroupType->checkedButton() == ui->btnTypeCharacter)))
        suggestEntryName(QFileInfo(_primaryImageFile).completeBaseName());

    validateNewEntry();
}

void NewEntryDialog::loadPrimaryImage(QLabel* label, QPushButton* button, int width, int height, const QString& defaultIcon)
{
    QPixmap primaryImagePixmap = QPixmap(_primaryImageFile.isEmpty() ? defaultIcon : _primaryImageFile).scaled(width, height, Qt::KeepAspectRatio);

    if(label)
        label->setPixmap(primaryImagePixmap);

    if(button)
        button->setIcon(QIcon(primaryImagePixmap));
}

void NewEntryDialog::handleScreenshotReady(const QImage& image)
{
    if(image.isNull())
    {
        _imageType = DMHelper::FileType_Unknown;
        validateNewEntry();
        return;
    }

    _mediaSize = image.size();
    if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        updateMapBlankOptions();

    QLabel* targetLabel = nullptr;

    if(ui->buttonGroupType->checkedButton() == ui->btnTypeMedia)
        targetLabel = ui->lblMediaPreview;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeMap)
        targetLabel = ui->lblMapPreview;
    else if(ui->buttonGroupType->checkedButton() == ui->btnTypeCombat)
        targetLabel = ui->lblCombatPreview;

    if(!targetLabel)
        return;

    _gridSizeGuess = qRound(static_cast<qreal>(image.dotsPerMeterX()) * 0.0254);
    QPixmap imagePixmap = QPixmap::fromImage(image).scaled(targetLabel->width() - 20, targetLabel->height() - 20, Qt::KeepAspectRatio);
    targetLabel->setPixmap(imagePixmap);
}

void NewEntryDialog::disconnectScreenshot()
{
    if(!_screenshot)
        return;

    disconnect(_screenshot, &VideoPlayerScreenshot::screenshotReady, this, &NewEntryDialog::handleScreenshotReady);
    disconnect(_screenshot, &QObject::destroyed, this, &NewEntryDialog::disconnectScreenshot);

    _screenshot = nullptr;
}
