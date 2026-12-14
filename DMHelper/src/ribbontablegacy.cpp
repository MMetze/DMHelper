#include "ribbontablegacy.h"
#include "ui_ribbontablegacy.h"

RibbonTabLegacy::RibbonTabLegacy(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabLegacy)
{
    ui->setupUi(this);

    connect(ui->btnStatistics, SIGNAL(clicked(bool)), this, SIGNAL(statisticsClicked()));
    connect(ui->btnYouTube, SIGNAL(clicked(bool)), this, SIGNAL(newYoutubeClicked()));
    connect(ui->btnImportBestiary, SIGNAL(clicked(bool)), this, SIGNAL(importBestiaryClicked()));
    connect(ui->btnExportBestiary, SIGNAL(clicked(bool)), this, SIGNAL(exportBestiaryClicked()));
    connect(ui->btnRollDice, SIGNAL(clicked(bool)), this, SIGNAL(rollDiceClicked()));
    connect(ui->btnRandomMarket, SIGNAL(clicked(bool)), this, SIGNAL(randomMarketClicked()));
    connect(ui->btnTimeDate, SIGNAL(clicked(bool)), this, SIGNAL(calendarClicked()));
    connect(ui->btnCountdown, SIGNAL(clicked(bool)), this, SIGNAL(countdownClicked()));

    ui->btnStatistics->setEnabled(false);
}

RibbonTabLegacy::~RibbonTabLegacy()
{
    delete ui;
}

PublishButtonRibbon* RibbonTabLegacy::getPublishRibbon()
{
    return ui->framePublish;
}

void RibbonTabLegacy::setCampaignEnabled(bool enabled)
{
    ui->btnYouTube->setEnabled(enabled);
}

void RibbonTabLegacy::setStatisticsEnabled(bool enabled)
{
    ui->btnStatistics->setEnabled(enabled);
}

void RibbonTabLegacy::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->btnStatistics, frameHeight);
    setLineHeight(*ui->line, frameHeight);
    setStandardButtonSize(*ui->btnYouTube, frameHeight);
    setLineHeight(*ui->line_2, frameHeight);
    setStandardButtonSize(*ui->btnImportBestiary, frameHeight);
    setStandardButtonSize(*ui->btnExportBestiary, frameHeight);
    setLineHeight(*ui->line_3, frameHeight);
    setStandardButtonSize(*ui->btnRollDice, frameHeight);
    setStandardButtonSize(*ui->btnRandomMarket, frameHeight);
    setStandardButtonSize(*ui->btnTimeDate, frameHeight);
    setStandardButtonSize(*ui->btnCountdown, frameHeight);
}
