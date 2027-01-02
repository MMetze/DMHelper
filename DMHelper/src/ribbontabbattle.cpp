#include "ribbontabbattle.h"
#include "ui_ribbontabbattle.h"
#include "dmconstants.h"
#include <QMenu>
#include <QActionGroup>

// Icons for the player's window initiative display types (the button shows the selected one)
static const char* const ICON_INITIATIVE_NONE = ":/img/data/icon_initiativenone.png";
static const char* const ICON_INITIATIVE_ICONS = ":/img/data/icon_initiativeicons.png";
static const char* const ICON_INITIATIVE_NAMES = ":/img/data/icon_initiativenames.png";
static const char* const ICON_INITIATIVE_PC_NAMES = ":/img/data/icon_initiativepcnames.png";

RibbonTabBattle::RibbonTabBattle(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabBattle),
    _initiativeTypeGroup(nullptr)
{
    ui->setupUi(this);

    connect(ui->btnAddCharacter, SIGNAL(clicked(bool)), this, SIGNAL(addCharacterClicked()));
    connect(ui->btnAddMonsters, SIGNAL(clicked(bool)), this, SIGNAL(addMonsterClicked()));
    connect(ui->btnAddNPC, SIGNAL(clicked(bool)), this, SIGNAL(addNPCClicked()));
    connect(ui->btnAddObject, SIGNAL(clicked(bool)), this, SIGNAL(addObjectClicked()));
    connect(ui->btnCastSpell, SIGNAL(clicked(bool)), this, SIGNAL(castSpellClicked()));
    connect(ui->btnDuplicate, SIGNAL(clicked(bool)), this, SIGNAL(duplicateClicked()));
    connect(ui->btnShowLiving, SIGNAL(clicked(bool)), this, SIGNAL(showLivingClicked(bool)));
    connect(ui->btnShowDead, SIGNAL(clicked(bool)), this, SIGNAL(showDeadClicked(bool)));
    connect(ui->btnShowEffects, SIGNAL(clicked(bool)), this, SIGNAL(showEffectsClicked(bool)));
    connect(ui->btnShowMovement, SIGNAL(clicked(bool)), this, SIGNAL(showMovementClicked(bool)));
    connect(ui->btnLairActions, SIGNAL(clicked(bool)), this, SIGNAL(lairActionsClicked(bool)));
    connect(ui->btnAddEvent, SIGNAL(clicked(bool)), this, SIGNAL(addEventClicked()));
    connect(ui->btnSort, &QAbstractButton::clicked, this, &RibbonTabBattle::sortClicked);
    connect(ui->btnClear, &QAbstractButton::clicked, this, &RibbonTabBattle::clearDoneClicked);

    QMenu* effectMenu = new QMenu(this);
    QAction* actionAddRadius = new QAction(QIcon(":/img/data/icon_neweffectradius.png"), QString("Add Radius" ));
    effectMenu->addAction(actionAddRadius);
    connect(actionAddRadius, &QAction::triggered, this, &RibbonTabBattle::addEffectRadiusClicked);
    QAction* actionAddCube = new QAction(QIcon(":/img/data/icon_neweffectcube.png"), QString("Add Cube" ));
    effectMenu->addAction(actionAddCube);
    connect(actionAddCube, &QAction::triggered, this, &RibbonTabBattle::addEffectCubeClicked);
    QAction* actionAddCone = new QAction(QIcon(":/img/data/icon_neweffectcone.png"), QString("Add Cone" ));
    effectMenu->addAction(actionAddCone);
    connect(actionAddCone, &QAction::triggered, this, &RibbonTabBattle::addEffectConeClicked);
    QAction* actionAddLine = new QAction(QIcon(":/img/data/icon_neweffectline.png"), QString("Add Line" ));
    effectMenu->addAction(actionAddLine);
    connect(actionAddLine, &QAction::triggered, this, &RibbonTabBattle::addEffectLineClicked);
    effectMenu->addSeparator();
    QAction* actionAddSmoke = new QAction(QIcon(":/img/data/icon_neweffectsmoke.png"), QString("Add Smoke" ));
    effectMenu->addAction(actionAddSmoke);
    connect(actionAddSmoke, &QAction::triggered, this, &RibbonTabBattle::addEffectSmokeClicked);
    QAction* actionAddFire = new QAction(QIcon(":/img/data/icon_neweffectfire.png"), QString("Add Fire" ));
    effectMenu->addAction(actionAddFire);
    connect(actionAddFire, &QAction::triggered, this, &RibbonTabBattle::addEffectFireClicked);
    QAction* actionAddSparks = new QAction(QIcon(":/img/data/icon_neweffectsparks.png"), QString("Add Sparks" ));
    effectMenu->addAction(actionAddSparks);
    connect(actionAddSparks, &QAction::triggered, this, &RibbonTabBattle::addEffectSparksClicked);
    QAction* actionAddLight = new QAction(QIcon(":/img/data/icon_neweffectlight.png"), QString("Add Light" ));
    effectMenu->addAction(actionAddLight);
    connect(actionAddLight, &QAction::triggered, this, &RibbonTabBattle::addEffectLightClicked);

    connect(effectMenu, &QMenu::triggered, this, &RibbonTabBattle::selectEffectAction);
    ui->btnEffects->setPopupMode(QToolButton::MenuButtonPopup);
    ui->btnEffects->setMenu(effectMenu);
    
    selectEffectAction(actionAddRadius);

    // Player's window initiative display for the current battle
    QMenu* initiativeMenu = new QMenu(this);
    _initiativeTypeGroup = new QActionGroup(this);
    _initiativeTypeGroup->setExclusive(true);
    struct InitiativeTypeEntry
    {
        int type;
        QString text;
        const char* icon;
    };
    const QList<InitiativeTypeEntry> initiativeTypes = {
        {DMHelper::InitiativeType_None, tr("No Initiative"), ICON_INITIATIVE_NONE},
        {DMHelper::InitiativeType_Image, tr("Icons Only"), ICON_INITIATIVE_ICONS},
        {DMHelper::InitiativeType_ImageName, tr("Icons and All Names"), ICON_INITIATIVE_NAMES},
        {DMHelper::InitiativeType_ImagePCNames, tr("Icons and PC Names Only"), ICON_INITIATIVE_PC_NAMES}
    };
    for(const InitiativeTypeEntry& initiativeType : initiativeTypes)
    {
        QAction* action = initiativeMenu->addAction(QIcon(initiativeType.icon), initiativeType.text);
        action->setCheckable(true);
        action->setData(initiativeType.type);
        _initiativeTypeGroup->addAction(action);
    }
    connect(_initiativeTypeGroup, &QActionGroup::triggered, this, [this](QAction* action) {
        if(!action)
            return;
        ui->btnInitiativeDisplay->setIcon(action->icon());
        emit initiativeTypeSelected(action->data().toInt());
    });
    ui->btnInitiativeDisplay->setMenu(initiativeMenu);
}

RibbonTabBattle::~RibbonTabBattle()
{
    delete ui;
}

void RibbonTabBattle::setShowLiving(bool checked)
{
    ui->btnShowLiving->setChecked(checked);
}

void RibbonTabBattle::setShowDead(bool checked)
{
    ui->btnShowDead->setChecked(checked);
}

void RibbonTabBattle::setShowEffects(bool checked)
{
    ui->btnShowEffects->setChecked(checked);
}

void RibbonTabBattle::setShowMovement(bool checked)
{
    ui->btnShowMovement->setChecked(checked);
}

void RibbonTabBattle::setLairActionsVisible(bool visible)
{
    ui->btnLairActions->setVisible(visible);
}

void RibbonTabBattle::setLairActionsChecked(bool checked)
{
    ui->btnLairActions->setChecked(checked);
}

void RibbonTabBattle::setInitiativeType(int initiativeType)
{
    if(!_initiativeTypeGroup)
        return;

    for(QAction* action : _initiativeTypeGroup->actions())
    {
        if((action) && (action->data().toInt() == initiativeType))
        {
            action->setChecked(true);
            ui->btnInitiativeDisplay->setIcon(action->icon());
        }
    }
}

QList<QWidget*> RibbonTabBattle::getAddControls() const
{
    return {ui->btnAddCharacter, ui->btnAddMonsters, ui->btnAddNPC, ui->btnAddObject, ui->btnAddEvent};
}

QList<QWidget*> RibbonTabBattle::getActionControls() const
{
    return {ui->btnCastSpell, ui->btnEffects, ui->btnDuplicate};
}

QList<QWidget*> RibbonTabBattle::getDisplayControls() const
{
    return {ui->btnShowLiving, ui->btnShowDead, ui->btnShowEffects, ui->btnShowMovement};
}

QList<QWidget*> RibbonTabBattle::getCombatControls() const
{
    return {ui->btnInitiativeDisplay, ui->btnLairActions, ui->btnSort, ui->btnClear};
}

void RibbonTabBattle::setSortEnabled(bool enabled)
{
    ui->btnSort->setEnabled(enabled);
}

void RibbonTabBattle::setSortVisible(bool visible)
{
    ui->btnSort->setVisible(visible);
}

void RibbonTabBattle::setClearDoneVisible(bool visible)
{
    ui->btnClear->setVisible(visible);
}

void RibbonTabBattle::selectEffectAction(QAction* action)
{
    if(!action)
        return;

    ui->btnEffects->setDefaultAction(action);
    ui->btnEffects->setIcon(action->icon());
    ui->btnEffects->setToolTip(tr("Effects: %1").arg(action->text()));
}
