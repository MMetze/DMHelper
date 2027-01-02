#include "publishtransitionsdialog.h"
#include "ui_publishtransitionsdialog.h"
#include "dmconstants.h"

PublishTransitionsDialog::PublishTransitionsDialog(int transitionType, int durationMs, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PublishTransitionsDialog)
{
    ui->setupUi(this);

    ui->cmbTransition->addItem(tr("None"), QVariant(DMHelper::PublishTransition_None));
    ui->cmbTransition->addItem(tr("Crossfade"), QVariant(DMHelper::PublishTransition_Crossfade));
    ui->cmbTransition->addItem(tr("Fade through black"), QVariant(DMHelper::PublishTransition_FadeThroughBlack));
    ui->cmbTransition->addItem(tr("Wipe"), QVariant(DMHelper::PublishTransition_Wipe));

    int typeIndex = ui->cmbTransition->findData(transitionType);
    ui->cmbTransition->setCurrentIndex(typeIndex >= 0 ? typeIndex : 0);
    ui->spinDuration->setValue(durationMs);

    connect(ui->cmbTransition, &QComboBox::currentIndexChanged, this, &PublishTransitionsDialog::updateDurationEnabled);
    updateDurationEnabled();
}

PublishTransitionsDialog::~PublishTransitionsDialog()
{
    delete ui;
}

int PublishTransitionsDialog::getTransitionType() const
{
    return ui->cmbTransition->currentData().toInt();
}

int PublishTransitionsDialog::getTransitionDuration() const
{
    return ui->spinDuration->value();
}

void PublishTransitionsDialog::updateDurationEnabled()
{
    ui->spinDuration->setEnabled(getTransitionType() != DMHelper::PublishTransition_None);
}
