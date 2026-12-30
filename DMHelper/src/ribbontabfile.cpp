#include "ribbontabfile.h"
#include "ui_ribbontabfile.h"
#include <QMenu>

// The recent-campaigns arrow under the Open button takes this fraction of the ribbon height
static constexpr int RIBBON_FILE_RECENT_HEIGHT_DIVISOR = 4;

RibbonTabFile::RibbonTabFile(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabFile),
    _mruMenu(new QMenu(this))
{
    ui->setupUi(this);

    connect(ui->btnRecent, SIGNAL(clicked(bool)), this, SLOT(showMRUMenu()));
    connect(_mruMenu, SIGNAL(aboutToHide()), this, SLOT(hideMRUMenu()));

    connect(ui->btnNew, SIGNAL(clicked(bool)), this, SIGNAL(newClicked()));
    connect(ui->btnOpen, SIGNAL(clicked(bool)), this, SIGNAL(openClicked()));
    connect(ui->btnSave, SIGNAL(clicked(bool)), this, SIGNAL(saveClicked()));
    connect(ui->btnSaveAs, SIGNAL(clicked(bool)), this, SIGNAL(saveAsClicked()));
    connect(ui->btnClose, SIGNAL(clicked(bool)), this, SIGNAL(closeClicked()));

    connect(ui->btnBestiary, &QAbstractButton::clicked, this, &RibbonTabFile::bestiaryClicked);
    connect(ui->btnSpellbook, &QAbstractButton::clicked, this, &RibbonTabFile::spellbookClicked);
    connect(ui->btnSoundboard, &QAbstractButton::clicked, this, &RibbonTabFile::soundboardClicked);
    connect(ui->btnScreen, &QAbstractButton::clicked, this, &RibbonTabFile::screenClicked);
    connect(ui->btnTables, &QAbstractButton::clicked, this, &RibbonTabFile::tablesClicked);
    connect(ui->btnQuickRef, &QAbstractButton::clicked, this, &RibbonTabFile::referenceClicked);
    connect(ui->btnMapManager, &QAbstractButton::clicked, this, &RibbonTabFile::mapManagerClicked);

    connect(ui->btnUsersGuide, SIGNAL(clicked(bool)), this, SIGNAL(userGuideClicked()));
    connect(ui->btnGettingStarted, SIGNAL(clicked(bool)), this, SIGNAL(gettingStartedClicked()));
    connect(ui->btnPreferences, SIGNAL(clicked(bool)), this, SIGNAL(optionsClicked()));
    connect(ui->btnCheckForUpdates, SIGNAL(clicked(bool)), this, SIGNAL(checkForUpdatesClicked()));
    connect(ui->btnHelp, SIGNAL(clicked(bool)), this, SIGNAL(helpClicked()));
    connect(ui->btnAbout, SIGNAL(clicked(bool)), this, SIGNAL(aboutClicked()));
}

RibbonTabFile::~RibbonTabFile()
{
    delete ui;
}

QMenu* RibbonTabFile::getMRUMenu() const
{
    return _mruMenu;
}

void RibbonTabFile::setReferenceVisible(bool visible)
{
    ui->btnQuickRef->setVisible(visible);
}

void RibbonTabFile::setScreenVisible(bool visible)
{
    ui->btnScreen->setVisible(visible);
}

void RibbonTabFile::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    setStandardButtonSize(*ui->btnNew, frameHeight);
    setStandardButtonSize(*ui->btnOpen, frameHeight);
    setStandardButtonSize(*ui->btnSave, frameHeight);
    setStandardButtonSize(*ui->btnSaveAs, frameHeight);
    setLineHeight(*ui->line, frameHeight);
    setStandardButtonSize(*ui->btnClose, frameHeight);

    setLineHeight(*ui->lineTools, frameHeight);
    setStandardButtonSize(*ui->btnBestiary, frameHeight);
    setStandardButtonSize(*ui->btnSpellbook, frameHeight);
    setStandardButtonSize(*ui->btnSoundboard, frameHeight);
    setStandardButtonSize(*ui->btnScreen, frameHeight);
    setStandardButtonSize(*ui->btnTables, frameHeight);
    setStandardButtonSize(*ui->btnQuickRef, frameHeight);
    setStandardButtonSize(*ui->btnMapManager, frameHeight);

    // Open shares its column with the recent-campaigns arrow underneath
    int mruHeight = frameHeight / RIBBON_FILE_RECENT_HEIGHT_DIVISOR;
    int openHeight = frameHeight - mruHeight;
    setButtonSize(*ui->btnOpen, frameHeight, openHeight);
    setWidgetSize(*ui->btnRecent, frameHeight, mruHeight);

    setStandardButtonSize(*ui->btnUsersGuide, frameHeight);
    setStandardButtonSize(*ui->btnGettingStarted, frameHeight);
    setStandardButtonSize(*ui->btnPreferences, frameHeight);
    setStandardButtonSize(*ui->btnCheckForUpdates, frameHeight);
    setStandardButtonSize(*ui->btnHelp, frameHeight);
    setStandardButtonSize(*ui->btnAbout, frameHeight);
}

void RibbonTabFile::showMRUMenu()
{
    _mruMenu->exec(mapToGlobal(ui->btnRecent->geometry().bottomLeft()));
}

void RibbonTabFile::hideMRUMenu()
{
    ui->btnRecent->setChecked(false);
}
