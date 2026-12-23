#include "ribbontabcampaign.h"
#include "ui_ribbontabcampaign.h"

RibbonTabCampaign::RibbonTabCampaign(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabCampaign)
{
    ui->setupUi(this);

    connect(ui->btnNewParty, SIGNAL(clicked(bool)), this, SIGNAL(newPartyClicked()));
    connect(ui->btnNewCharacter, SIGNAL(clicked(bool)), this, SIGNAL(newCharacterClicked()));
    connect(ui->btnNewMap, SIGNAL(clicked(bool)), this, SIGNAL(newMapClicked()));
    connect(ui->btnNewMedia, SIGNAL(clicked(bool)), this, SIGNAL(newMediaClicked()));
    connect(ui->btnNewText, SIGNAL(clicked(bool)), this, SIGNAL(newTextClicked()));
    connect(ui->btnNewLinked, SIGNAL(clicked(bool)), this, SIGNAL(newLinkedClicked()));
    connect(ui->btnNewBattle, SIGNAL(clicked(bool)), this, SIGNAL(newBattleClicked()));
    connect(ui->btnAddSound, SIGNAL(clicked(bool)), this, SIGNAL(newSoundClicked()));
    connect(ui->btnSyrinscape, SIGNAL(clicked(bool)), this, SIGNAL(newSyrinscapeClicked()));
    connect(ui->btnSyrinscapeOnline, SIGNAL(clicked(bool)), this, SIGNAL(newSyrinscapeOnlineClicked()));
    connect(ui->btnRemove, SIGNAL(clicked(bool)), this, SIGNAL(removeItemClicked()));
    connect(ui->btnNotes, SIGNAL(clicked(bool)), this, SIGNAL(showNotesClicked()));
    connect(ui->btnOverlays, SIGNAL(clicked(bool)), this, SIGNAL(showOverlaysClicked()));
    connect(ui->btnTransitions, SIGNAL(clicked(bool)), this, SIGNAL(showTransitionsClicked()));
    connect(ui->btnImportCharacter, SIGNAL(clicked(bool)), this, SIGNAL(importCharacterClicked()));
    connect(ui->btnExportItem, SIGNAL(clicked(bool)), this, SIGNAL(exportItemClicked()));
    connect(ui->btnImportItem, SIGNAL(clicked(bool)), this, SIGNAL(importItemClicked()));
    connect(ui->btnImportBestiary, SIGNAL(clicked(bool)), this, SIGNAL(importBestiaryClicked()));
    connect(ui->btnExportBestiary, SIGNAL(clicked(bool)), this, SIGNAL(exportBestiaryClicked()));

    connect(ui->btnUndo, SIGNAL(clicked(bool)), this, SIGNAL(undoClicked()));
    connect(ui->btnRedo, SIGNAL(clicked(bool)), this, SIGNAL(redoClicked()));

    ui->btnUndo->setEnabled(false);
    ui->btnRedo->setEnabled(false);

    // Todo: add a proper undo/redo behavior
    ui->btnUndo->hide();
    ui->btnRedo->hide();
}

RibbonTabCampaign::~RibbonTabCampaign()
{
    delete ui;
}

PublishButtonRibbon* RibbonTabCampaign::getPublishRibbon()
{
    return ui->framePublish;
}

void RibbonTabCampaign::setCampaignEnabled(bool enabled)
{
    ui->btnNewParty->setEnabled(enabled);
    ui->btnNewCharacter->setEnabled(enabled);
    ui->btnNewMap->setEnabled(enabled);
    ui->btnNewMedia->setEnabled(enabled);
    ui->btnNewText->setEnabled(enabled);
    ui->btnNewLinked->setEnabled(enabled);
    ui->btnNewBattle->setEnabled(enabled);
    ui->btnAddSound->setEnabled(enabled);
    ui->btnSyrinscape->setEnabled(enabled);
    ui->btnSyrinscapeOnline->setEnabled(enabled);
    ui->btnRemove->setEnabled(enabled);
    ui->btnNotes->setEnabled(enabled);
    ui->btnOverlays->setEnabled(enabled);
    ui->btnTransitions->setEnabled(enabled);
    ui->btnExportItem->setEnabled(enabled);
    ui->btnImportItem->setEnabled(enabled);
    ui->btnImportCharacter->setEnabled(enabled);
}

void RibbonTabCampaign::setUndoEnabled(bool enabled)
{
    ui->btnUndo->setEnabled(enabled);
    ui->btnRedo->setEnabled(enabled);
}

void RibbonTabCampaign::setAddPCButton(bool isPC)
{
    ui->btnNewCharacter->setToolTip(isPC ? tr("PC: Add a character to the party") : tr("NPC: Add a non-player character to the campaign"));
    ui->btnNewCharacter->setIcon(isPC ? QIcon(":/img/data/icon_newcharacter.png") : QIcon(":/img/data/icon_newnpc.png"));
}

void RibbonTabCampaign::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->btnNewText, frameHeight);
    setStandardButtonSize(*ui->btnNewLinked, frameHeight);
    setStandardButtonSize(*ui->btnNewMedia, frameHeight);
    setStandardButtonSize(*ui->btnNewParty, frameHeight);
    setStandardButtonSize(*ui->btnNewCharacter, frameHeight);
    setStandardButtonSize(*ui->btnNewMap, frameHeight);
    setStandardButtonSize(*ui->btnNewBattle, frameHeight);
    setLineHeight(*ui->line_5, frameHeight);
    setStandardButtonSize(*ui->btnAddSound, frameHeight);
    setStandardButtonSize(*ui->btnSyrinscape, frameHeight);
    setStandardButtonSize(*ui->btnSyrinscapeOnline, frameHeight);
    setLineHeight(*ui->line_6, frameHeight);
    setStandardButtonSize(*ui->btnRemove, frameHeight);
    setLineHeight(*ui->line, frameHeight);
    setStandardButtonSize(*ui->btnNotes, frameHeight);
    setStandardButtonSize(*ui->btnOverlays, frameHeight);
    setStandardButtonSize(*ui->btnTransitions, frameHeight);
    setLineHeight(*ui->line_3, frameHeight);
    setStandardButtonSize(*ui->btnImportCharacter, frameHeight);
    setStandardButtonSize(*ui->btnExportItem, frameHeight);
    setStandardButtonSize(*ui->btnImportItem, frameHeight);
    setStandardButtonSize(*ui->btnImportBestiary, frameHeight);
    setStandardButtonSize(*ui->btnExportBestiary, frameHeight);
    setLineHeight(*ui->line_2, frameHeight);
    setStandardButtonSize(*ui->btnUndo, frameHeight);
    setStandardButtonSize(*ui->btnRedo, frameHeight);
}
