#include "ribbontabtools.h"
#include "ui_ribbontabtools.h"

RibbonTabTools::RibbonTabTools(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabTools)
{
    ui->setupUi(this);

    connect(ui->btnBestiary, SIGNAL(clicked(bool)), this, SIGNAL(bestiaryClicked()));

    connect(ui->btnScreen, SIGNAL(clicked(bool)), this, SIGNAL(screenClicked()));
    connect(ui->btnTables, SIGNAL(clicked(bool)), this, SIGNAL(tablesClicked()));
    connect(ui->btnQuickRef, SIGNAL(clicked(bool)), this, SIGNAL(referenceClicked()));
    connect(ui->btnSoundboard, SIGNAL(clicked(bool)), this, SIGNAL(soundboardClicked()));
    connect(ui->btnSpellbook, SIGNAL(clicked(bool)), this, SIGNAL(spellbookClicked()));
    connect(ui->btnSearch, SIGNAL(clicked(bool)), this, SIGNAL(searchClicked()));

    connect(ui->btnMapManager, SIGNAL(clicked(bool)), this, SIGNAL(mapManagerClicked()));

    connect(ui->btnLockedRatio, &QAbstractButton::toggled, this, &RibbonTabTools::lockRatioClicked);
    connect(ui->btnLockedGrid, &QAbstractButton::toggled, this, &RibbonTabTools::lockGridClicked);
    connect(ui->btnConfigureGrid, &QAbstractButton::clicked, this, &RibbonTabTools::configureGridClicked);
}

RibbonTabTools::~RibbonTabTools()
{
    delete ui;
}

PublishButtonRibbon* RibbonTabTools::getPublishRibbon()
{
    return ui->framePublish;
}

void RibbonTabTools::setRatioLocked(bool locked)
{
    if(ui->btnLockedRatio->isChecked() != locked)
        ui->btnLockedRatio->setChecked(locked);
}

void RibbonTabTools::setGridLocked(bool locked)
{
    if(ui->btnLockedGrid->isChecked() != locked)
        ui->btnLockedGrid->setChecked(locked);
}

void RibbonTabTools::setReferenceVisible(bool visible)
{
    ui->btnQuickRef->setVisible(visible);
}

void RibbonTabTools::setScreenVisible(bool visible)
{
    ui->btnScreen->setVisible(visible);
}

void RibbonTabTools::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->btnBestiary, frameHeight);
    setLineHeight(*ui->line, frameHeight);
    setStandardButtonSize(*ui->btnSpellbook, frameHeight);
    setLineHeight(*ui->line_3, frameHeight);
    setStandardButtonSize(*ui->btnSoundboard, frameHeight);
    setLineHeight(*ui->line_4, frameHeight);
    setStandardButtonSize(*ui->btnScreen, frameHeight);
    setStandardButtonSize(*ui->btnTables, frameHeight);
    setStandardButtonSize(*ui->btnQuickRef, frameHeight);
    setStandardButtonSize(*ui->btnSearch, frameHeight);
    setLineHeight(*ui->line_2, frameHeight);
    setStandardButtonSize(*ui->btnMapManager, frameHeight);
    setLineHeight(*ui->line_5, frameHeight);
    setStandardButtonSize(*ui->btnLockedRatio, frameHeight);
    setStandardButtonSize(*ui->btnLockedGrid, frameHeight);
    setStandardButtonSize(*ui->btnConfigureGrid, frameHeight);
}
