#include "ribbontabtools.h"
#include "ui_ribbontabtools.h"

RibbonTabTools::RibbonTabTools(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabTools)
{
    ui->setupUi(this);

    connect(ui->btnLockedRatio, &QAbstractButton::toggled, this, &RibbonTabTools::lockRatioClicked);
    connect(ui->btnLockedGrid, &QAbstractButton::toggled, this, &RibbonTabTools::lockGridClicked);
    connect(ui->btnConfigureGrid, &QAbstractButton::clicked, this, &RibbonTabTools::configureGridClicked);
}

RibbonTabTools::~RibbonTabTools()
{
    delete ui;
}

QList<QWidget*> RibbonTabTools::getTableDisplayControls() const
{
    return {ui->btnLockedRatio, ui->btnLockedGrid, ui->btnConfigureGrid};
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
