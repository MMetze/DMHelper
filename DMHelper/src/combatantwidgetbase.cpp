#include "combatantwidgetbase.h"
#include "ui_combatantwidgetbase.h"
#include "entryswitchprofiler.h"

CombatantWidgetBase::CombatantWidgetBase(QWidget* parent) :
    QFrame(parent),
    ui(new Ui::CombatantWidgetBase)
{
    EntrySwitchProfiler::Scope profileScope("combatant: base ui");
    ui->setupUi(this);
}

CombatantWidgetBase::~CombatantWidgetBase()
{
    delete ui;
}

QFrame* CombatantWidgetBase::contentFrame() const
{
    return ui->frameCombatant;
}

QLabel* CombatantWidgetBase::iconLabel() const
{
    return ui->lblIcon;
}

QAbstractButton* CombatantWidgetBase::knownCheckbox() const
{
    return ui->chkKnown;
}

QAbstractButton* CombatantWidgetBase::visibleCheckbox() const
{
    return ui->chkVisible;
}

QAbstractButton* CombatantWidgetBase::doneCheckbox() const
{
    return ui->chkDone;
}
