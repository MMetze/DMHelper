#include "mainwindow.h"
#include "dmhstyle.h"
#include "ui_mainwindow.h"
#include "dmversion.h"
#include "publishwindow.h"
#include "networksharecontroller.h"
#include "networkshareframe.h"
#include "streamnetworkaddress.h"
#include "playerwindowframesource.h"
#include "remoteinputrouter.h"
#include "tablecampaignlink.h"
#include "publishglframe.h"
#include "dicerolldialog.h"
#include "countdownframe.h"
#include "globalsearchframe.h"
#include "party.h"
#include "characterv2.h"
#include "characterimporter.h"
#include "characterimportdialog.h"
#include "characterv2converter.h"
#include "objectimportdialog.h"
#include "partyframe.h"
#include "charactertemplateframe.h"
#include "campaign.h"
#include "legacymapconverter.h"
#include "combatantfactory.h"
#include "campaignobjectfactory.h"
#include "map.h"
#include "battleframemapdrawer.h"
#include "mruhandler.h"
#include "encounterfactory.h"
#include "monsterfactory.h"
#include "spellbookfactory.h"
#include "spellv2.h"
#include "emptycampaignframe.h"
#include "encountertextedit.h"
#include "encounterbattle.h"
#include "campaignobjectframe.h"
#include "campaigntreemodel.h"
#include "campaigntreeitem.h"
#include "battleframe.h"
#include "soundboardframe.h"
#include "audiofactory.h"
#include "monsterclassv2.h"
#include "bestiary.h"
#include "spell.h"
#include "spellbook.h"
#include "campaignnotesdialog.h"
#include "bestiaryexportdialog.h"
#include "exportdialog.h"
#include "equipmentserver.h"
#include "rulefactory.h"
#include "randommarketdialog.h"
#include "quickref.h"
#include "quickrefframe.h"
#include "dmscreentabwidget.h"
#include "timeanddateframe.h"
#include "audiotrackedit.h"
#include "audiotrack.h"
#include "basicdateserver.h"
#include "dmhmessagebox.h"
#ifdef INCLUDE_NETWORK_SUPPORT
    #include "networkcontroller.h"
#endif
#include "mapmanagerdialog.h"
#include "aboutdialog.h"
#include "helpdialog.h"
#include "dmhlogger.h"
#include "newcampaigndialog.h"
#include "basicdateserver.h"
#include "welcomeframe.h"
#include "customtableframe.h"
#include "legaldialog.h"
#include "updatechecker.h"
#include "ribbonmain.h"
#include "controlhub.h"
#include "framehost.h"
#include "stagingpanelframe.h"
#include "playmodecontroller.h"
#include "modeswitch.h"
#include "battledialogmodel.h"
#include "ribbontabfile.h"
#include "ribbontabcampaign.h"
#include "publishbuttonribbon.h"
#include "ribbontabtools.h"
#include "ribbontabbattlemap.h"
#include "ribbontabbattleview.h"
#include "ribbontabbattle.h"
#include "ribbontabtext.h"
#include "ribbontabworldmap.h"
#include "ribbontabaudio.h"
#include "ribbontablegacy.h"
#include "dmhcache.h"
#include "dmh_vlc.h"
#include "dmh_opengl.h"
#include "whatsnewdialog.h"
#include "configurelockedgriddialog.h"
#include "layerimage.h"
#include "layervideo.h"
#include "layergrid.h"
#include "layertokens.h"
#include "layerreference.h"
#include "mapselectdialog.h"
#include "newentrydialog.h"
#include "overlayrenderer.h"
#include "overlayfear.h"
#include "overlayseditdialog.h"
#include "publishtransitionsdialog.h"
#include "undosupport.h"
#include "undolayer.h"
#include <QApplication>
#include <QResizeEvent>
#include <QUndoGroup>
#include <QUndoStack>
#include <QFileDialog>
#include <QMimeData>
#include <QMimeDatabase>
#include <QDomElement>
#include <QDomDocument>
#include <QFile>
#include <QTextStream>
#include <QImageReader>
#include <QPushButton>
#include <QVBoxLayout>
#include <QStandardItemModel>
#include <QInputDialog>
#include <QScrollBar>
#include <QMenu>
#include <QMessageBox>
#include <QTime>
#include <QScrollArea>
#include <QDesktopServices>
#include <QDebug>
#include <QLibraryInfo>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QScreen>
#include <QShortcut>
#include <QLineEdit>
#include <QAbstractSpinBox>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QKeyEvent>
#include "textbrowsermargins.h"
#include <QFontDatabase>
#include <QSurfaceFormat>
#include <QTimer>
#ifndef Q_OS_MAC
#include <QSplashScreen>
#endif

const int AUTOSAVE_TIMER_INTERVAL = 60000; // 1 minute
// Campaign file version from which maps are stored as battles (older files are converted on load)
static constexpr int MAPS_ARE_BATTLES_MAJOR_VERSION = 3;
static constexpr int MAPS_ARE_BATTLES_MINOR_VERSION = 1;
// The central pane's corner Publish button, matching the ribbon's Publish button
static const char* const PUBLISH_CORNER_ICON_ON = ":/img/data/icon_publishon.png";
static const char* const PUBLISH_CORNER_ICON_OFF = ":/img/data/icon_publish.png";

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    _pubWindow(nullptr),
    _networkShare(nullptr),
    _networkShareFrame(nullptr),
    _tableCampaignLink(nullptr),
    _shareAnchor(),
    _dmScreenDlg(nullptr),
    _tableDlg(nullptr),
    _quickRefFrame(nullptr),
    _quickRefDlg(nullptr),
    _soundDlg(nullptr),
    _timeAndDateFrame(nullptr),
    _calendarDlg(nullptr),
    _countdownDlg(nullptr),
    _globalSearchFrame(nullptr),
    _globalSearchDlg(nullptr),
    _centralHost(nullptr),
    _stagingHost(nullptr),
    _stagingPanel(nullptr),
    _playController(nullptr),
    _treeModel(nullptr),
    _activeItems(nullptr),
    _characterLayout(nullptr),
    _campaign(nullptr),
    _campaignFileName(),
    _autoSaveTimer(nullptr),
    _options(nullptr),
    _bestiaryDlg(),
    _spellDlg(),
#ifdef INCLUDE_NETWORK_SUPPORT
    _networkController(nullptr),
#endif
    _mouseDown(false),
    _mouseDownPos(),
    _undoAction(nullptr),
    _redoAction(nullptr),
    _recoveryMode(true),
    _treeRebuilding(false),
    _workspaceMode(DMHelper::WorkspaceMode_Prep),
    _modeSwitch(nullptr),
    _sidePanelsShown(false),
    _initialized(false),
    _dirty(false),
    _animationFrameCount(DMHelper::ANIMATION_TIMER_PREVIEW_FRAMES),
    _controlHub(nullptr)
{
    qDebug() << "[MainWindow] Initializing Main";

    qDebug() << "[MainWindow] DMHelper version information";
    qDebug() << "[MainWindow]     DMHelper Version: " << QString::number(DMHelper::DMHELPER_MAJOR_VERSION) + "." + QString::number(DMHelper::DMHELPER_MINOR_VERSION) + "." + QString::number(DMHelper::DMHELPER_ENGINEERING_VERSION);
    qDebug() << "[MainWindow]     Expected Bestiary Version: " << QString::number(DMHelper::BESTIARY_MAJOR_VERSION) + "." + QString::number(DMHelper::BESTIARY_MINOR_VERSION);
    qDebug() << "[MainWindow]     Expected Spellbook Version: " << QString::number(DMHelper::SPELLBOOK_MAJOR_VERSION) + "." + QString::number(DMHelper::SPELLBOOK_MINOR_VERSION);
    qDebug() << "[MainWindow]     Expected Campaign File Version: " << QString::number(DMHelper::CAMPAIGN_MAJOR_VERSION) + "." + QString::number(DMHelper::CAMPAIGN_MINOR_VERSION);
    qDebug() << "[MainWindow]     Build: " << __DATE__ << " " << __TIME__;
#ifdef Q_OS_MAC
    qDebug() << "[MainWindow]     OS: MacOS";
#elif defined(Q_OS_LINUX)
    qDebug() << "[MainWindow]     OS: Linux";
#else
    qDebug() << "[MainWindow]     OS: Windows";
#endif
    qDebug() << "[MainWindow]     Working Directory: " << QDir::currentPath();
    qDebug() << "[MainWindow]     Executable Directory: " << QCoreApplication::applicationDirPath();

    DMHCache cache;
    cache.ensureCacheExists();
    qDebug() << "[MainWindow]     Cache Directory: " << cache.getCachePath();

    qDebug() << "[MainWindow] Qt Information";
    qDebug() << "[MainWindow]     Qt Version: " << QLibraryInfo::version().toString();
    qDebug() << "[MainWindow]     Is Debug? " << QLibraryInfo::isDebugBuild();
    qDebug() << "[MainWindow]     PrefixPath: " << QLibraryInfo::path(QLibraryInfo::PrefixPath);
    qDebug() << "[MainWindow]     DocumentationPath: " << QLibraryInfo::path(QLibraryInfo::DocumentationPath);
    qDebug() << "[MainWindow]     HeadersPath: " << QLibraryInfo::path(QLibraryInfo::HeadersPath);
    qDebug() << "[MainWindow]     LibrariesPath: " << QLibraryInfo::path(QLibraryInfo::LibrariesPath);
    qDebug() << "[MainWindow]     LibraryExecutablesPath: " << QLibraryInfo::path(QLibraryInfo::LibraryExecutablesPath);
    qDebug() << "[MainWindow]     BinariesPath: " << QLibraryInfo::path(QLibraryInfo::BinariesPath);
    qDebug() << "[MainWindow]     PluginsPath: " << QLibraryInfo::path(QLibraryInfo::PluginsPath);
    qDebug() << "[MainWindow]     QmlImportsPath: " << QLibraryInfo::path(QLibraryInfo::QmlImportsPath);
    qDebug() << "[MainWindow]     Qml2ImportsPath: " << QLibraryInfo::path(QLibraryInfo::Qml2ImportsPath);
    qDebug() << "[MainWindow]     ArchDataPath: " << QLibraryInfo::path(QLibraryInfo::ArchDataPath);
    qDebug() << "[MainWindow]     DataPath: " << QLibraryInfo::path(QLibraryInfo::DataPath);
    qDebug() << "[MainWindow]     TranslationsPath: " << QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    qDebug() << "[MainWindow]     ExamplesPath: " << QLibraryInfo::path(QLibraryInfo::ExamplesPath);
    qDebug() << "[MainWindow]     TestsPath: " << QLibraryInfo::path(QLibraryInfo::TestsPath);
    qDebug() << "[MainWindow]     SettingsPath: " << QLibraryInfo::path(QLibraryInfo::SettingsPath);

    QSurfaceFormat fmt;
    qDebug() << "[MainWindow] OpenGL Information";
    qDebug() << "[MainWindow]     Version: " << fmt.majorVersion() << "." << fmt.minorVersion();
    qDebug() << "[MainWindow]     Device pixel ratio: " << this->devicePixelRatio();

    qDebug() << "[MainWindow] Standard Path Information";
    qDebug() << "[MainWindow]     DocumentsLocation: " << (QStandardPaths::standardLocations(QStandardPaths::DocumentsLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::DocumentsLocation).constFirst());
    qDebug() << "[MainWindow]     ApplicationsLocation: " << (QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation).constFirst());
    qDebug() << "[MainWindow]     RuntimeLocation: " << (QStandardPaths::standardLocations(QStandardPaths::RuntimeLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::RuntimeLocation).constFirst());
    qDebug() << "[MainWindow]     ConfigLocation: " << (QStandardPaths::standardLocations(QStandardPaths::ConfigLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::ConfigLocation).constFirst());
    qDebug() << "[MainWindow]     AppDataLocation: " << (QStandardPaths::standardLocations(QStandardPaths::AppDataLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::AppDataLocation).constFirst());
    qDebug() << "[MainWindow]     AppLocalDataLocation: " << (QStandardPaths::standardLocations(QStandardPaths::AppLocalDataLocation).isEmpty() ? QString() : QStandardPaths::standardLocations(QStandardPaths::AppLocalDataLocation).constFirst());

    qDebug() << "[MainWindow] Registering application fonts";
    QFontDatabase::addApplicationFont(":/img/data/fonts/Rellanic-Agx7.ttf");
    QFontDatabase::addApplicationFont(":/img/data/fonts/Davek-vGXA.ttf");
    QFontDatabase::addApplicationFont(":/img/data/fonts/Iokharic-dqvK.ttf");

    qDebug() << "[MainWindow] Reading Settings";
    _options = new OptionsContainer(this);
    MRUHandler* mruHandler = new MRUHandler(nullptr, DEFAULT_MRU_FILE_COUNT, this);
    connect(mruHandler, SIGNAL(triggerMRU(QString)), this, SLOT(openCampaign(QString)));
    _options->setMRUHandler(mruHandler);
    _options->readSettings();
    _recoveryMode = _options->isLoading();
    qDebug() << "[MainWindow] Recovery Mode: " << _recoveryMode;
    _options->setLoading(true);

    qDebug() << "[MainWindow] Settings Read";

    // Set the global font
    QFont f = qApp->font();
    f.setFamily(_options->getFontFamily());
    f.setPointSize(_options->getFontSize());
    qDebug() << "[MainWindow] Setting application font to: " << _options->getFontFamily() << " size " << _options->getFontSize();
    qApp->setFont(f);

    connect(_options, &OptionsContainer::autoSaveChanged, this, &MainWindow::handleAutoSaveChanged);
    connect(this, &MainWindow::campaignLoaded, this, &MainWindow::handleAutoSaveChanged);

    DMH_DEBUG_OPENGL_Singleton::Initialize();

    QScreen* screen = QGuiApplication::primaryScreen();

#ifndef Q_OS_MAC
    // Run the splash screen as soon as the application font has been selected to avoid font-change-popping
    QPixmap pixmap(":/img/data/dmhelper_opaque.png");
    QSize screenSize = screen != nullptr ? screen->availableSize() : QSize(1000, 1000);
    QSplashScreen splash(pixmap.scaled(screenSize.width() / 2, screenSize.height() / 2, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    splash.show();
    splash.showMessage(QString("Initializing DMHelper\n"), Qt::AlignBottom | Qt::AlignHCenter);
#endif

    QImageReader::setAllocationLimit(0);

    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    // Workspace side panels: campaign tree (left) and toolbox (right). Both start collapsed; the saved layout is
    // restored when a campaign is opened (see showSidePanels)
    ui->panelLeft->setStateButtons(ui->btnLeftCollapse, ui->btnLeftPin);
    ui->panelLeft->setEdgeTab(ui->btnLeftEdgeTab);
    ui->panelLeft->setOpenState(_options->getLeftPanelOpenState());
    ui->panelLeft->setPanelWidth(_options->getLeftPanelWidth());
    ui->panelLeft->setState(DMHelper::SidePanelState_Collapsed);
    ui->panelRight->setStateButtons(ui->btnRightCollapse, ui->btnRightPin);
    ui->panelRight->setEdgeTab(ui->btnRightEdgeTab);
    ui->panelRight->setOpenState(_options->getRightPanelOpenState());
    ui->panelRight->setPanelWidth(_options->getRightPanelWidth());
    ui->panelRight->setState(DMHelper::SidePanelState_Collapsed);
    ui->workspace->setAnimationEnabled(_options->getPanelAnimations());
    connect(_options, &OptionsContainer::panelAnimationsChanged, ui->workspace, &WorkspaceFrame::setAnimationEnabled);
    // Light / dark / follow the desktop (main() applied the stored setting before the window was created)
    connect(_options, &OptionsContainer::appearanceChanged, this, [](int appearance) { DMHStyle::setAppearance(appearance); });
    ui->workspace->setCentralPane(ui->stackedWidgetEncounter);
    ui->workspace->setLeftPanel(ui->panelLeft);
    ui->workspace->setRightPanel(ui->panelRight);
    // The central pane's top-right corner, right to left: Publish in the corner (PLAY only), the layer button of the
    // central pane's entry (PREP and PLAY), then the button that reopens the central battle's collapsed initiative list
    ui->workspace->addCornerButton(ui->btnPublishCorner);
    ui->workspace->addCornerButton(ui->btnLayersCorner);
    ui->workspace->addCornerButton(ui->btnShowInitiative);

    if(screen)
    {
        resize(screen->availableSize().width() * 4 / 5, screen->availableSize().height() * 4 / 5);
    }
    setupRibbonBar();

    // Set the MRU menu to the created menu bar
    mruHandler->setActionsMenu(_controlHub->getFileControls()->getMRUMenu());

    // PREP / PLAY switch in the bottom-right corner. Created here because Qt Designer cannot place widgets in a
    // status bar. The app always starts in PREP.
    _modeSwitch = new ModeSwitch(this);
    ui->statusBar->addPermanentWidget(_modeSwitch);
    connect(_modeSwitch, &QAbstractButton::toggled, this, [this](bool checked) {
        setWorkspaceMode(checked ? DMHelper::WorkspaceMode_Play : DMHelper::WorkspaceMode_Prep);
    });
    setWorkspaceMode(DMHelper::WorkspaceMode_Prep);
    _modeSwitch->hide(); // Shown once a campaign is open (handleCampaignLoaded)

    qDebug() << "[MainWindow] Initializing Bestiary";
    Bestiary::Initialize();
    qDebug() << "[MainWindow] Bestiary Initialized";

    qDebug() << "[MainWindow] Initializing Spellbook";
    Spellbook::Initialize();
    qDebug() << "[MainWindow] Spellbook Initialized";

    qDebug() << "[MainWindow] Initializing BasicDateServer";
    BasicDateServer::Initialize(_options->getCalendarFileName());
    connect(_options, &OptionsContainer::calendarFileNameChanged, BasicDateServer::Instance(), &BasicDateServer::readDateInformation);
    qDebug() << "[MainWindow] BasicDateServer Initialized";

    qDebug() << "[MainWindow] Initializing Rule Factory";
    RuleFactory::Initialize(_options->getDefaultRulesetFileName(), _options->getUserRulesetFileName());
    RuleFactory::Instance()->setDefaultBestiary(_options->getBestiaryFileName());
    connect(_options, &OptionsContainer::rulesetFileNameChanged, RuleFactory::Instance(), &RuleFactory::readRuleset);
    // Set the default ruleset
    if(!RuleFactory::Instance()->rulesetExists(_options->getLastRuleset()))
        _options->setLastRuleset(RuleFactory::DEFAULT_RULESET_NAME);
    qDebug() << "[MainWindow] Rule Factory Initialized";

    qDebug() << "[MainWindow] Initializing EquipmentServer";
    EquipmentServer::Initialize(_options->getEquipmentFileName());
    EquipmentServer* equipmentServer = EquipmentServer::Instance();
    connect(_options, &OptionsContainer::equipmentFileNameChanged, equipmentServer, &EquipmentServer::readEquipment);
    qDebug() << "[MainWindow] EquipmentServer Initialized";

    // File Menu
    connect(_controlHub->getFileControls(), SIGNAL(newClicked()), this, SLOT(newCampaign()));
    connect(_controlHub->getFileControls(), SIGNAL(openClicked()), this, SLOT(openFileDialog()));
    QShortcut* openShortcut = new QShortcut(QKeySequence(tr("Ctrl+O", "Open")), this);
    connect(openShortcut, SIGNAL(activated()), this, SLOT(openFileDialog()));
    connect(_controlHub->getFileControls(), &RibbonTabFile::saveClicked, this, &MainWindow::saveCampaign);
    QShortcut* saveShortcut = new QShortcut(QKeySequence(tr("Ctrl+S", "Save")), this);
    connect(saveShortcut, &QShortcut::activated, this, &MainWindow::saveCampaign);
    connect(_controlHub->getFileControls(), SIGNAL(saveAsClicked()), this, SLOT(saveCampaignAs()));
    connect(_controlHub->getFileControls(), &RibbonTabFile::optionsClicked, this, &MainWindow::handleEditSettings);
    connect(_controlHub->getFileControls(), SIGNAL(closeClicked()), this, SLOT(closeCampaign()));
    QShortcut* quitShortcut = new QShortcut(QKeySequence(tr("Ctrl+Q", "Quit")), this);
    connect(quitShortcut, SIGNAL(activated()), this, SLOT(close()));
    connect(ui->actionE_xit, SIGNAL(triggered()), this, SLOT(close()));

    // Campaign Menu
    connect(this, SIGNAL(campaignLoaded(Campaign*)), this, SLOT(handleCampaignLoaded(Campaign*)));
    connect(_controlHub->getCampaignControls(), SIGNAL(newPartyClicked()), this, SLOT(newParty()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newCharacterClicked()), this, SLOT(newCharacter()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newMapClicked()), this, SLOT(newMap()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newMediaClicked()), this, SLOT(newMedia()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newTextClicked()), this, SLOT(newTextEncounter()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newLinkedClicked()), this, SLOT(newLinkedText()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newBattleClicked()), this, SLOT(newBattleEncounter()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newSoundClicked()), this, SLOT(newAudioEntry()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newSyrinscapeClicked()), this, SLOT(newSyrinscapeEntry()));
    connect(_controlHub->getCampaignControls(), SIGNAL(newSyrinscapeOnlineClicked()), this, SLOT(newSyrinscapeOnlineEntry()));
    connect(_controlHub->getLegacyControls(), SIGNAL(newYoutubeClicked()), this, SLOT(newYoutubeEntry()));
    connect(_controlHub->getCampaignControls(), SIGNAL(removeItemClicked()), this, SLOT(removeCurrentItem()));
    connect(_controlHub->getCampaignControls(), SIGNAL(showNotesClicked()), this, SLOT(showNotes()));
    connect(_controlHub->getPlayersWindowControls(), &PublishButtonRibbon::overlaysClicked, this, &MainWindow::showOverlays);
    connect(_controlHub->getPlayersWindowControls(), &PublishButtonRibbon::transitionsClicked, this, &MainWindow::showPublishTransitions);
    QShortcut* notesShortcut = new QShortcut(QKeySequence(tr("Ctrl+Alt+N", "Add Note")), this);
    connect(notesShortcut, SIGNAL(activated()), this, SLOT(addNote()));
    connect(_controlHub->getCampaignControls(), SIGNAL(exportItemClicked()), this, SLOT(exportCurrentItem()));
    connect(_controlHub->getCampaignControls(), SIGNAL(importItemClicked()), this, SLOT(importItem()));
    connect(_controlHub->getCampaignControls(), SIGNAL(importCharacterClicked()), this, SLOT(importCharacter()));
    enableCampaignMenu();

    // Tools Menu
    connect(_controlHub->getFileControls(), SIGNAL(bestiaryClicked()), this, SLOT(openBestiary()));
    QShortcut* bestiaryShortcut = new QShortcut(QKeySequence(tr("Ctrl+M", "Open Bestiary")), this);
    connect(bestiaryShortcut, SIGNAL(activated()), this, SLOT(openBestiary()));
    connect(_controlHub->getCampaignControls(), SIGNAL(exportBestiaryClicked()), this, SLOT(exportBestiary()));
    connect(_controlHub->getCampaignControls(), SIGNAL(importBestiaryClicked()), this, SLOT(importBestiary()));
    connect(_controlHub->getFileControls(), SIGNAL(spellbookClicked()), this, SLOT(openSpellbook()));
    QShortcut* openSpellbookShortcut = new QShortcut(QKeySequence(tr("Ctrl+H", "Open Spellbook")), this);
    connect(openSpellbookShortcut, SIGNAL(activated()), this, SLOT(openSpellbook()));
    connect(_controlHub->getFileControls(), SIGNAL(mapManagerClicked()), this, SLOT(openMapManager()));
    connect(_controlHub->getLegacyControls(), SIGNAL(rollDiceClicked()), this, SLOT(openDiceDialog()));
    QShortcut* diceRollShortcut = new QShortcut(QKeySequence(tr("Ctrl+D", "Roll Dice")), this);
    connect(diceRollShortcut, SIGNAL(activated()), this, SLOT(openDiceDialog()));
    connect(_controlHub->getLegacyControls(), SIGNAL(randomMarketClicked()), this, SLOT(openRandomMarkets()));
    _controlHub->getToolsControls()->setRatioLocked(_options->getRatioLocked());
    connect(_controlHub->getToolsControls(), &RibbonTabTools::lockRatioClicked, _options, &OptionsContainer::setRatioLocked);
    _controlHub->getToolsControls()->setGridLocked(_options->getGridLocked());
    connect(_controlHub->getToolsControls(), &RibbonTabTools::lockGridClicked, _options, &OptionsContainer::setGridLocked);
    connect(_controlHub->getToolsControls(), &RibbonTabTools::configureGridClicked, this, &MainWindow::configureGridLock);

    // Help Menu
    connect(_controlHub->getFileControls(), SIGNAL(checkForUpdatesClicked()), this, SLOT(checkForUpdates()));
    connect(_controlHub->getFileControls(), SIGNAL(aboutClicked()), this, SLOT(openAboutDialog()));
    connect(_controlHub->getFileControls(), SIGNAL(helpClicked()), this, SLOT(openHelpDialog()));
    connect(ui->treeView, SIGNAL(expanded(QModelIndex)), this, SLOT(handleTreeItemExpanded(QModelIndex)));
    connect(ui->treeView, SIGNAL(collapsed(QModelIndex)), this, SLOT(handleTreeItemCollapsed(QModelIndex)));

    // Battle Menu
    // connections set up elsewhere

    // Battle Map Menu

    // Battle View Menu
    connect(_options, SIGNAL(pointerFileNameChanged(QString)), _controlHub->getBattleViewControls(), SLOT(setPointerFile(QString)));
    _controlHub->getBattleViewControls()->setPointerFile(_options->getPointerFile());
    _controlHub->getBattleViewControls()->setGridLocked(_options->getGridLocked());

    // Mini Map Menu
    // connections set up elsewhere

    // Text Menu
    // connections set up elsewhere

    qDebug() << "[MainWindow] Creating Player's Window";
    _pubWindow = new PublishWindow(QString("DMHelper Player's Window"));
    _pubWindow->resize(width() * 9 / 10, height() * 9 / 10);
    connect(_pubWindow, SIGNAL(windowVisible(bool)), _controlHub->getPublishControls(), SLOT(setPlayersWindow(bool)));
    connect(_controlHub->getPublishControls(), SIGNAL(colorChanged(const QColor&)), _pubWindow, SLOT(setBackgroundColor(const QColor&)));
    qDebug() << "[MainWindow] Player's Window Created";

    qDebug() << "[MainWindow] Creating Tree Model";
    ui->treeView->setHeaderHidden(true);
    _treeModel = new CampaignTreeModel(ui->treeView);
    ui->treeView->setModel(_treeModel);
    ui->treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    ui->treeView->setSelectionMode(QAbstractItemView::SingleSelection);

    if(ui->treeView->header())
    {
        ui->treeView->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
        ui->treeView->header()->setStretchLastSection(false);
    }

    connect(ui->treeView, SIGNAL(customContextMenuRequested(QPoint)), this, SLOT(handleCustomContextMenu(QPoint)));
    connect(ui->treeView->selectionModel(), SIGNAL(currentChanged(QModelIndex, QModelIndex)), this, SLOT(handleTreeItemSelected(QModelIndex, QModelIndex)));
    connect(ui->treeView, SIGNAL(activated(QModelIndex)), this, SLOT(handleTreeItemDoubleClicked(QModelIndex)));
    connect(ui->treeView, &CampaignTree::treeDrop, this, &MainWindow::handleTreeDrop);
    connect(_treeModel, &CampaignTreeModel::campaignChanged, ui->treeView, &CampaignTree::campaignChanged);
    connect(_treeModel, &CampaignTreeModel::itemMoved, ui->treeView, &CampaignTree::handleItemMoved);
    connect(_treeModel, SIGNAL(itemChanged(QStandardItem*)), this, SLOT(handleTreeItemChanged(QStandardItem*)));
    connect(_treeModel, &CampaignTreeModel::objectDropped, this, &MainWindow::handleTreeObjectDropped);
    qDebug() << "[MainWindow] Tree Model Created";

    qDebug() << "[MainWindow] Loading Default Bestiary";
#ifndef Q_OS_MAC
    splash.showMessage(QString("Initializing Default Bestiary...\n"), Qt::AlignBottom | Qt::AlignHCenter);
#endif
    qApp->processEvents();

    // Open the default UI template and prepare the bestiary dialog
    _bestiaryDlg.setOptions(_options);
    _bestiaryDlg.resize(width() * 9 / 10, height() * 9 / 10);
    RuleFactory::RulesetTemplate defaultRuleset = RuleFactory::Instance()->getRulesetTemplate(_options->getLastRuleset());
    qDebug() << "[MainWindow] Loading default Bestiary UI frame: " << defaultRuleset._monsterUI;
    MonsterFactory::Instance()->configureFactory(Ruleset(defaultRuleset), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);
    SpellbookFactory::Instance()->configureFactory(Ruleset(defaultRuleset), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);
    //_bestiaryDlg.loadMonsterUITemplate(defaultRuleset._monsterUI);
    connect(Bestiary::Instance(), &Bestiary::changed, &_bestiaryDlg, &BestiaryTemplateDialog::dataChanged);
    connect(Bestiary::Instance(), &Bestiary::bestiaryLoaded, this, &MainWindow::handleBestiaryRead);
    qDebug() << "[MainWindow] Default Bestiary UI Frame Loaded";

    //Bestiary::Instance()->readBestiary(_options->getBestiaryFileName());

    qDebug() << "[MainWindow] Bestiary Loaded";

    connect(this, SIGNAL(dispatchPublishImage(QImage, int)), this, SLOT(showPublishWindow()));
    connect(this, SIGNAL(dispatchPublishImage(QImage, const QColor&, int)), this, SLOT(showPublishWindow()));
    connect(this, SIGNAL(dispatchPublishImage(QImage, int)), _pubWindow, SLOT(setImage(QImage, int)));
    connect(this, SIGNAL(dispatchPublishImage(QImage, const QColor&, int)), _pubWindow, SLOT(setImage(QImage, const QColor&, int)));

    connect(&_bestiaryDlg, &BestiaryTemplateDialog::publishMonsterImage, _controlHub->getPublishControls(), &PublishButtonProxy::cancelPublish);
    connect(&_bestiaryDlg, &BestiaryTemplateDialog::publishMonsterImage, this, QOverload<QImage, const QColor&, int>::of(&MainWindow::dispatchPublishImage));
    connect(&_bestiaryDlg, &BestiaryTemplateDialog::dialogClosed, this, &MainWindow::writeBestiary);

    _spellDlg.resize(width() * 9 / 10, height() * 9 / 10);

    connect(&_spellDlg, &SpellbookTemplateDialog::dialogClosed, this, &MainWindow::writeSpellbook);

    // Add the encounter pages to the stacked widget - implicit mapping to EncounterType enum values
    qDebug() << "[MainWindow] Creating Encounter Pages";

    // The editor panes: the central pane, and staging (PLAY). Each has its own complete set of editor frames. The
    // ribbon is bound to the frames of the pane the DM works in (FrameHost / ControlHub).
    // The paste mode of the text ribbon is stored in the options.
    connect(_controlHub->getTextControls(), &RibbonTabText::pasteRichChanged, _options, &OptionsContainer::setPasteRich);
    _controlHub->getTextControls()->setPasteRich(_options->getPasteRich());
    connect(_options, SIGNAL(gridLockedChanged(bool)), _controlHub->getBattleViewControls(), SLOT(setGridLocked(bool)));
    // The tree marks the entry the publish controls act on: the central pane's entry
    connect(_controlHub->getPublishControls(), &PublishButtonProxy::clicked, this, [this](bool checked) {
        if(!_treeModel)
            return;

        FrameHost* centralHost = _playController ? _playController->getCentralHost() : nullptr;
        CampaignObjectBase* publishObject = centralHost ? centralHost->getObject() : nullptr;
        const QModelIndex publishIndex = publishObject ? _treeModel->getObjectIndex(publishObject->getID()) : QModelIndex();
        if((publishIndex.isValid()) || (!checked))
            _treeModel->setPublishIndex(publishIndex, checked);
    });

    _centralHost = new FrameHost(ui->stackedWidgetEncounter, _controlHub, _options, _pubWindow, true, this);
    _stagingPanel = new StagingPanelFrame(ui->workspace);
    _stagingPanel->setSide(_options->getStagingSide());
    _stagingPanel->setOpenFraction(_options->getStagingWidthFraction());
    _stagingPanel->setAnimationEnabled(_options->getPanelAnimations());
    connect(_options, &OptionsContainer::panelAnimationsChanged, _stagingPanel, &StagingPanelFrame::setAnimationEnabled);
    connect(_stagingPanel, &StagingPanelFrame::layoutChanged, this, [this]() {
        _options->setStagingLayout(_stagingPanel->getSide(), _stagingPanel->getOpenFraction());
    });
    _stagingHost = new FrameHost(_stagingPanel->getStack(), _controlHub, _options, _pubWindow, false, this);
    ui->workspace->setStagingPanel(_stagingPanel);
    // Each pane has its own layer button, acting on its own entry: the corner button for the central pane, the header
    // button for staging. The corner button is offered while the central entry has layers.
    connect(ui->btnLayersCorner, &LayerMenuButton::layersAvailableChanged, this, [this](bool available) {
        ui->workspace->setCornerButtonAvailable(ui->btnLayersCorner, available);
    });
    _centralHost->setLayerButton(ui->btnLayersCorner);
    _stagingHost->setLayerButton(_stagingPanel->getLayerButton());
    // _centralHost / _stagingHost are the panes as created. A publish swap exchanges their places, so code that needs
    // the pane currently in the centre or in staging asks _playController.
    _playController = new PlayModeController(_centralHost, _stagingHost, _stagingPanel, ui->workspace, _pubWindow, this);
    // The publish swap animation follows the side panel animation option
    _playController->setSwapAnimationEnabled(_options->getPanelAnimations());
    connect(_options, &OptionsContainer::panelAnimationsChanged, _playController, &PlayModeController::setSwapAnimationEnabled);
    // The tree marks the entry published from staging
    connect(_playController, &PlayModeController::objectPublished, this, [this](CampaignObjectBase* object) {
        if((!_treeModel) || (!object))
            return;

        const QModelIndex publishIndex = _treeModel->getObjectIndex(object->getID());
        if(publishIndex.isValid())
            _treeModel->setPublishIndex(publishIndex, true);
    });

    for(FrameHost* host : {_centralHost, _stagingHost})
    {
        connect(host, &FrameHost::linkActivated, this, &MainWindow::linkActivated);
        connect(host, &FrameHost::publishImage, this, QOverload<QImage, int>::of(&MainWindow::dispatchPublishImage));
        connect(host, &FrameHost::showPublishWindow, this, [this]() { showPublishWindow(); });
        // The same route as the publish buttons: the publish controls for the pane they act on, the staging header's
        // Publish (with its swap) for the staging pane
        connect(host, &FrameHost::publishRequested, this, [this, host]() {
            if(host->isPublishHost())
                _controlHub->getRibbon()->clickPublish();
            else if(_playController)
                _playController->publishStaged();
        });
        connect(host, &FrameHost::characterSelected, this, &MainWindow::openCharacter);
        connect(host, &FrameHost::encounterSelected, this, &MainWindow::openEncounter);
        connect(host, &FrameHost::monsterSelected, this, &MainWindow::openMonster);
        connect(host, &FrameHost::publishMonsterImage, _controlHub->getPublishControls(), &PublishButtonProxy::cancelPublish);
        connect(host, &FrameHost::publishMonsterImage, this, QOverload<QImage, const QColor&, int>::of(&MainWindow::dispatchPublishImage));
        connect(host, &FrameHost::bestiaryClosed, this, &MainWindow::writeBestiary);
        connect(host, &FrameHost::mapCreated, this, &MainWindow::updateCampaignTree);
        connect(host, &FrameHost::initiativePanelCollapsedChanged, this, &MainWindow::updateInitiativeButtons);
        connect(host->getStack(), &QStackedWidget::currentChanged, this, &MainWindow::updateInitiativeButtons);
        connect(this, &MainWindow::cancelSelect, host, &FrameHost::cancelSelect);
        connect(this, &MainWindow::characterChanged, host, &FrameHost::handleCharacterChanged);
    }
    connect(_playController, &PlayModeController::activeHostChanged, this, &MainWindow::updateInitiativeButtons);
    // Reopening a collapsed initiative list: the corner button for the central pane, the header button for staging
    connect(ui->btnShowInitiative, &QAbstractButton::clicked, this, [this]() {
        BattleFrame* battleFrame = _playController->getCentralHost()->getBattleFrame();
        if(battleFrame)
            battleFrame->setInitiativePanelCollapsed(false);
    });
    connect(_stagingPanel, &StagingPanelFrame::initiativeClicked, this, [this]() {
        BattleFrame* battleFrame = _playController->getStagingHost()->getBattleFrame();
        if(battleFrame)
            battleFrame->setInitiativePanelCollapsed(false);
    });

    // The corner Publish button acts like the ribbon's Publish button and shows the same state
    PublishButtonProxy* publishControls = _controlHub->getPublishControls();
    connect(ui->btnPublishCorner, &QAbstractButton::clicked, this, [this](bool checked) {
        // The state follows the publish controls, not the click: put it back until they report the change
        {
            QSignalBlocker blocker(ui->btnPublishCorner);
            ui->btnPublishCorner->setChecked(!checked);
        }
        _controlHub->getRibbon()->clickPublish();
    });
    connect(publishControls, &PublishButtonProxy::shareSetChecked, this, &MainWindow::updatePublishCornerButton);
    connect(publishControls, &PublishButtonProxy::sharePublishEnabled, this, &MainWindow::updatePublishCornerButton);
    updatePublishCornerButton();

    QShortcut* nextShortcut = new QShortcut(QKeySequence(tr("Ctrl+N", "New Entry")), this);
    connect(nextShortcut, SIGNAL(activated()), this, SLOT(newTextEncounter()));

    // EncounterType_WelcomeScreen
    WelcomeFrame* welcomeFrame = new WelcomeFrame(mruHandler);
    connect(welcomeFrame, SIGNAL(openCampaignFile(QString)), this, SLOT(openCampaign(QString)));
    connect(_controlHub->getFileControls(), &RibbonTabFile::userGuideClicked, this, &MainWindow::openUsersGuide);
    connect(this, &MainWindow::openUsersGuide, welcomeFrame, &WelcomeFrame::openUsersGuide);
    connect(_controlHub->getFileControls(), &RibbonTabFile::gettingStartedClicked, this, &MainWindow::openGettingStarted);
    connect(this, &MainWindow::openGettingStarted, welcomeFrame, &WelcomeFrame::openGettingStarted);
    connect(_controlHub->getFileControls(), SIGNAL(userGuideClicked()), welcomeFrame, SLOT(openUsersGuide()));
    connect(_controlHub->getFileControls(), SIGNAL(gettingStartedClicked()), welcomeFrame, SLOT(openGettingStarted()));
    connect(_controlHub->getFileControls(), SIGNAL(gettingStartedClicked()), welcomeFrame, SLOT(openGettingStarted()));
    ui->stackedWidgetEncounter->addFrame(DMHelper::CampaignType_WelcomeScreen, welcomeFrame);
    qDebug() << "[MainWindow]     Adding Welcome Frame widget as page #" << ui->stackedWidgetEncounter->count() - 1;

    qDebug() << "[MainWindow] Encounter Pages Created";

    // Load the quick reference tabs
#ifndef Q_OS_MAC
    splash.showMessage(QString("Initializing Quick Reference tabs...\n"), Qt::AlignBottom | Qt::AlignHCenter);
#endif
    qApp->processEvents();
    qDebug() << "[MainWindow] Creating Reference Tabs";

    QuickRef::Initialize();
    _quickRefFrame = new QuickRefFrame(this);
    _quickRefDlg = createDialog(_quickRefFrame, QSize(width() * 3 / 4, height() * 9 / 10));
    // The quick reference belongs to the campaign's ruleset: reload it whenever the campaign changes
    connect(this, &MainWindow::campaignLoaded, this, &MainWindow::readQuickRef);
    connect(QuickRef::Instance(), &QuickRef::changed, _quickRefFrame, &QuickRefFrame::refreshQuickRef);
    readQuickRef();

    // The DM Screen also belongs to the campaign's ruleset
    connect(this, &MainWindow::campaignLoaded, this, &MainWindow::updateDMScreen);
    updateDMScreen();

    connect(_controlHub->getFileControls(), &RibbonTabFile::screenClicked, this, &MainWindow::handleOpenDMScreen);
    QShortcut* dmScreenShortcut = new QShortcut(QKeySequence(tr("Ctrl+E", "DM Screen")), this);
    connect(dmScreenShortcut, &QShortcut::activated, this, &MainWindow::handleOpenDMScreen);

    connect(_controlHub->getFileControls(), &RibbonTabFile::tablesClicked, this, &MainWindow::handleOpenTables);
    QShortcut* tablesShortcut = new QShortcut(QKeySequence(tr("Ctrl+T", "Tables")), this);
    connect(tablesShortcut, &QShortcut::activated, this, &MainWindow::handleOpenTables);

    connect(_controlHub->getFileControls(), &RibbonTabFile::referenceClicked, this, [this]() {openQuickref(QString());});
    QShortcut* referenceShortcut = new QShortcut(QKeySequence(tr("Ctrl+R", "Reference")), this);
    connect(referenceShortcut, &QShortcut::activated, this, [=]() {openQuickref(QString());});

    connect(_controlHub->getFileControls(), &RibbonTabFile::soundboardClicked, this, &MainWindow::handleOpenSoundboard);
    QShortcut* soundboardShortcut = new QShortcut(QKeySequence(tr("Ctrl+G", "Soundboard")), this);
    connect(soundboardShortcut, &QShortcut::activated, this, &MainWindow::handleOpenSoundboard);

    connect(_controlHub->getLegacyControls(), &RibbonTabLegacy::calendarClicked, this, &MainWindow::handleOpenCalendar);
    QShortcut* calendarShortcut = new QShortcut(QKeySequence(tr("Ctrl+K", "Calendar")), this);
    connect(calendarShortcut, &QShortcut::activated, this, &MainWindow::handleOpenCalendar);

    connect(_controlHub->getLegacyControls(), &RibbonTabLegacy::countdownClicked, this, &MainWindow::handleOpenCountdown);

    connect(_controlHub->getCampaignControls(), &RibbonTabCampaign::searchClicked, this, &MainWindow::handleOpenGlobalSearch);
    QShortcut* searchShortcut = new QShortcut(QKeySequence(tr("Ctrl+F", "Search")), this);
    connect(searchShortcut, &QShortcut::activated, this, &MainWindow::handleOpenGlobalSearch);

    // Share on network: the Share button on the publish ribbon and its panel
    _networkShare = new NetworkShareController(this);
    PlayerWindowFrameSource* playerWindowSource = new PlayerWindowFrameSource(_pubWindow->getPublishFrame(), this);
    connect(_pubWindow, &PublishWindow::windowVisible, playerWindowSource, &PlayerWindowFrameSource::setWindowVisible);
    connect(playerWindowSource, &PlayerWindowFrameSource::streamSizeChangeRequested, _networkShare, &NetworkShareController::restartStream);
    _networkShare->setFrameSource(playerWindowSource);
    // Viewer taps come back as pings on the published map (dev/specs/viewer-interaction.md)
    RemoteInputRouter* remoteInput = new RemoteInputRouter(_networkShare->tableServer(), playerWindowSource, _pubWindow->getPublishFrame(), this);
    // Viewers join as the open campaign's PCs (dev/specs/viewer-identity.md)
    _tableCampaignLink = new TableCampaignLink(_networkShare->tableServer(), this);
    auto applyShareSettings = [this, remoteInput]() {
        remoteInput->setPingsAllowed(_options->getShareAllowViewerPings());
        NetworkShareSettings shareSettings;
        shareSettings.httpPort = static_cast<quint16>(_options->getShareHttpPort());
        shareSettings.icePort = static_cast<quint16>(_options->getShareIcePort());
        shareSettings.interfaceName = _options->getShareInterfaceName();
        shareSettings.preset = static_cast<StreamQualityPreset>(_options->getShareQualityPreset());
        shareSettings.bitrateKbps = _options->getShareBitrateKbps();
        shareSettings.framesPerSecond = _options->getShareFramesPerSecond();
        _networkShare->setSettings(shareSettings);
    };
    applyShareSettings();
    connect(_options, &OptionsContainer::shareSettingsChanged, this, applyShareSettings);

    _networkShareFrame = new NetworkShareFrame(_networkShare, _options, this);
    connect(_pubWindow, &PublishWindow::windowVisible, _networkShareFrame, &NetworkShareFrame::setPlayerWindowVisible);
    connect(_controlHub->getPublishControls(), &PublishButtonProxy::shareNetworkClicked, this, &MainWindow::handleShareNetworkClicked);
    connect(_controlHub->getPublishControls(), &PublishButtonProxy::shareNetworkPanelRequested, _networkShareFrame, &NetworkShareFrame::showAt);
    connect(_controlHub->getPublishControls(), &PublishButtonProxy::shareCopyAddressRequested, _networkShareFrame, &NetworkShareFrame::copyViewerAddress);
    connect(_controlHub->getPublishControls(), &PublishButtonProxy::shareQrCodeRequested, _networkShareFrame, &NetworkShareFrame::showQrCode);
    connect(_networkShare, &NetworkShareController::stateChanged, this, [this](NetworkShareState state) {
        _controlHub->getPublishControls()->setShareState(state);

        // An error (for example MediaMTX stopping while live) is shown in the share panel, with Restart
        if((state == NetworkShareState_Error) && (!_networkShareFrame->isVisible()))
            _networkShareFrame->showAt(_shareAnchor);

        // Debug millisecond clock for delay measurement, while sharing (setting shareDebugClock).
        const bool sharing = (state == NetworkShareState_Starting) || (state == NetworkShareState_Live);
        _pubWindow->getPublishFrame()->setDebugClockVisible(sharing && _options->getShareDebugClock());
    });


    qDebug() << "[MainWindow] Reference Tabs Created";

#ifndef Q_OS_MAC
    splash.showMessage(QString("Preparing DMHelper\n"), Qt::AlignBottom | Qt::AlignHCenter);
#endif
    qApp->processEvents();

    _activeItems = new CampaignTreeActiveStack(this);
    connect(_activeItems, &CampaignTreeActiveStack::activateItem, this, &MainWindow::selectItemFromStack);
    connect(_activeItems, &CampaignTreeActiveStack::activateMonster, this, &MainWindow::showMonsterInStaging);
    // A publish changes which entry PLAY skips
    connect(_playController, &PlayModeController::objectPublished, _activeItems, &CampaignTreeActiveStack::refresh);
    // One history for both modes. PREP shows entries in the central pane and monsters in the bestiary dialog, so it
    // skips monsters; PLAY shows entries and monsters in staging, so it skips the published entry (already central).
    _activeItems->setShowableCheck([this](const CampaignTreeActiveStack::Entry& entry) {
        const bool play = (_playController) && (_playController->isPlay());
        if(entry.type == CampaignTreeActiveStack::EntryType_Monster)
            return (play) && (Bestiary::Instance()) && (Bestiary::Instance()->exists(entry.monster));

        CampaignObjectBase* object = _campaign ? _campaign->getObjectById(entry.id) : nullptr;
        if(!object)
            return false;

        FrameHost* centralHost = _playController ? _playController->getCentralHost() : nullptr;
        return (!play) || (!centralHost) || (centralHost->getObject() != object);
    });
    connect(ui->btnBack, &QAbstractButton::clicked, _activeItems, &CampaignTreeActiveStack::backwards);
    connect(ui->btnForwards, &QAbstractButton::clicked, _activeItems, &CampaignTreeActiveStack::forwards);
    connect(_activeItems, &CampaignTreeActiveStack::backwardsAvailable, ui->btnBack, &QAbstractButton::setEnabled);
    connect(_activeItems, &CampaignTreeActiveStack::forwardsAvailable, ui->btnForwards, &QAbstractButton::setEnabled);
    for(FrameHost* host : {_centralHost, _stagingHost})
    {
        connect(host, &FrameHost::navigateBackwards, _activeItems, &CampaignTreeActiveStack::backwards);
        connect(host, &FrameHost::navigateForwards, _activeItems, &CampaignTreeActiveStack::forwards);
    }

    connect(CampaignObjectFactory::Instance(), &CampaignObjectFactory::objectCreated, ui->framePopups, &PopupsPreviewFrame::trackAdded);
    connect(this, &MainWindow::audioTrackAdded, ui->framePopups, &PopupsPreviewFrame::trackAdded);

#ifdef INCLUDE_NETWORK_SUPPORT
    /*
    _networkController = new NetworkController(this);
    _networkController->setNetworkLogin(_options->getURLString(), _options->getUserName(), _options->getPassword(), _options->getSessionID(), QString());
    _networkController->enableNetworkController(_options->getNetworkEnabled());
    connect(this, SIGNAL(dispatchPublishImage(QImage)), _networkController, SLOT(uploadImage(QImage)));
    connect(_options, SIGNAL(networkEnabledChanged(bool)), _networkController, SLOT(enableNetworkController(bool)));
    connect(_options, SIGNAL(networkSettingsChanged(QString, QString, QString, QString, QString)), _networkController, SLOT(setNetworkLogin(QString, QString, QString, QString, QString)));
    */
#endif

    emit campaignLoaded(nullptr);

#ifndef Q_OS_MAC
    splash.finish(this);
#endif

    qDebug() << "[MainWindow] Main Initialization complete";
}

MainWindow::~MainWindow()
{
    // These slots use ui, which goes below: nothing may call them during the teardown
    qApp->removeEventFilter(this);
    disconnect(qApp, &QApplication::focusChanged, this, &MainWindow::handleFocusChanged);
    if((_controlHub) && (_controlHub->getUndoGroup()))
        disconnect(_controlHub->getUndoGroup(), nullptr, this, nullptr);

    // Stop Share on network first: it captures the player window and uses libvlc.
    if(_networkShare)
        _networkShare->shutdown();

    deleteCampaign();

    if(Bestiary::Instance())
    {
        disconnect(Bestiary::Instance(), nullptr, &_bestiaryDlg, nullptr);
        disconnect(Bestiary::Instance(), nullptr, this, nullptr);
    }

    delete ui;

    CampaignObjectFactory::Shutdown(); //CombatantFactory::Shutdown(); is handled by the CampaignObjectFactory

    Bestiary::Shutdown();
    DMH_VLC::Shutdown();
    ScaledPixmap::cleanupDefaultPixmap();
    DMH_DEBUG_OPENGL_Singleton::Shutdown();
}

void MainWindow::newCampaign()
{
    if(!closeCampaign())
        return;

    // Always offer the default ruleset; the last one used still sets up the bestiary at startup
    NewCampaignDialog* newCampaignDialog = new NewCampaignDialog(RuleFactory::DEFAULT_RULESET_NAME, this);
    int result = newCampaignDialog->exec();
    if(result == QDialog::Accepted)
    {
        _options->setLastRuleset(newCampaignDialog->getRuleset());

        QString campaignName = newCampaignDialog->getCampaignName();
        if(campaignName.isEmpty())
            campaignName = QString("Campaign");

        _campaign = new Campaign(campaignName);

        _campaign->getRuleset().setObjectName(newCampaignDialog->getRuleset());
        _campaign->getRuleset().setRuleInitiative(newCampaignDialog->getInitiativeType());
        _campaign->getRuleset().setCharacterDataFile(newCampaignDialog->getCharacterDataFile());
        _campaign->getRuleset().setCharacterUIFile(newCampaignDialog->getCharacterUIFile());
        _campaign->getRuleset().setBestiaryFile(newCampaignDialog->getBestiaryFile());
        _campaign->getRuleset().setMonsterDataFile(newCampaignDialog->getMonsterDataFile());
        _campaign->getRuleset().setMonsterUIFile(newCampaignDialog->getMonsterUIFile());
        _campaign->getRuleset().setMovementString(newCampaignDialog->getMovementString());
        _campaign->getRuleset().setCombatantDoneCheckbox(newCampaignDialog->isCombatantDone());
        _campaign->getRuleset().setHitPointsCountDown(newCampaignDialog->isHitPointsCountDown());
        CampaignObjectFactory::configureFactories(_campaign->getRuleset(), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);
        MonsterFactory::Instance()->configureFactory(_campaign->getRuleset(), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);
        SpellbookFactory::Instance()->configureFactory(_campaign->getRuleset(), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);

        _campaign->addObject(EncounterFactory().createObject(DMHelper::CampaignType_Text, -1, QString("Notes"), false));
        _campaign->addObject(EncounterFactory().createObject(DMHelper::CampaignType_Party, -1, QString("Party"), false));
        _campaign->addObject(EncounterFactory().createObject(DMHelper::CampaignType_Text, -1, QString("Adventures"), false));
        _campaign->addObject(EncounterFactory().createObject(DMHelper::CampaignType_Text, -1, QString("World"), false));

        if(_campaign->getRuleset().objectName().contains(QString("daggerheart"), Qt::CaseInsensitive))
            _campaign->addOverlay(new OverlayFear());

        _bestiaryDlg.setMonster(nullptr);
        _bestiaryDlg.loadMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
        _centralHost->setMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
        _stagingHost->setMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
        Bestiary::Instance()->readBestiary(_campaign->getRuleset().getBestiaryFile());

        _spellDlg.setSpell(static_cast<Spellv2*>(nullptr));
        _spellDlg.loadSpellUITemplate(_campaign->getRuleset().getSpellUIFile());
        Spellbook::Instance()->readSpellbook(_campaign->getRuleset().getSpellbookFile());
        handleSpellbookRead(_campaign->getRuleset().getSpellbookFile());

        qDebug() << "[MainWindow] Campaign created: " << campaignName;
        selectItem(DMHelper::TreeType_Campaign, QUuid());
        emit campaignLoaded(_campaign);
        setDirty();
    }

    newCampaignDialog->deleteLater();
}

bool MainWindow::saveCampaign()
{
    return doSaveCampaign(_campaign ? _campaign->getName() + QString(".xml") : QString());
}

void MainWindow::saveCampaignAs()
{
    QString previousCampaignFileName = _campaignFileName;

    _campaignFileName.clear();

    if(doSaveCampaign(previousCampaignFileName) == false)
        _campaignFileName = previousCampaignFileName;
}

void MainWindow::openFileDialog()
{
    QString filename = QFileDialog::getOpenFileName(this, QString("Select Campaign"), QString(), QString("XML files (*.xml)"));
    if((!filename.isNull()) && (!filename.isEmpty()) && (QFile::exists(filename)))
        openCampaign(filename);
}

bool MainWindow::closeCampaign()
{
    // Every campaign starts in PREP, like the app: closing, opening or creating a campaign leaves PLAY
    if(!_campaign)
    {
        setWorkspaceMode(DMHelper::WorkspaceMode_Prep);
        return true;
    }

    qDebug() << "[MainWindow] Closing Campaign: " << _campaignFileName;

    if((_controlHub) && (_controlHub->getPublishControls()))
        _controlHub->getPublishControls()->cancelPublish();

    if(_dirty)
    {
        QMessageBox::StandardButton result = DMHMessageBox::question(this,
                                                                   QString("Save Campaign"),
                                                                   QString("Would you like to save the current campaign before proceeding? Unsaved changes will be lost."),
                                                                   QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        if(result == QMessageBox::Cancel)
        {
            qDebug() << "[MainWindow] Closing Campaign cancelled";
            return false;
        }

        if(result == QMessageBox::Yes)
            saveCampaign();
        else
            qDebug() << "[MainWindow] User decided not to save Campaign: " << _campaignFileName;
    }

    _campaign->setLastMonster(_bestiaryDlg.getMonster() ? _bestiaryDlg.getMonster()->getStringValue("name") : QString());

    writeBestiary();
    writeSpellbook();
    deleteCampaign();

    if(Bestiary::Instance())
        Bestiary::Instance()->closeBestiary();

    clearDirty();
    setWorkspaceMode(DMHelper::WorkspaceMode_Prep);

    qDebug() << "[MainWindow] Campaign closed";

    return true;
}

void MainWindow::openDiceDialog()
{
    DiceRollDialog *drDlg = new DiceRollDialog(this);
    drDlg->resize(width() / 2, height() / 2);
    drDlg->exec();
}

void MainWindow::openEncounter(QUuid id)
{
    selectItem(id);
}

void MainWindow::openCharacter(QUuid id)
{
    selectItem(id);
}

void MainWindow::openMonster(const QString& monsterClass)
{
    if((monsterClass.isEmpty()) || (!Bestiary::Instance()->exists(monsterClass)))
        return;

    // PLAY: monsters open in staging; PREP: in the bestiary dialog
    if((_playController) && (_playController->isPlay()))
    {
        showMonsterInStaging(monsterClass);
        return;
    }

    _bestiaryDlg.setMonster(monsterClass);
    openBestiary();
}

void MainWindow::showMonsterInStaging(const QString& monsterClass)
{
    if((!_playController) || (!_playController->isPlay()) || (!ui->treeView->selectionModel()))
        return;

    _activeItems->pushMonster(monsterClass);

    // The tree no longer shows what staging shows: clear its selection quietly, so selecting the previous entry again
    // is a real selection change
    {
        QSignalBlocker blocker(ui->treeView->selectionModel());
        ui->treeView->selectionModel()->clear();
    }
    ui->treeView->viewport()->update();

    _playController->showMonster(monsterClass);
}

void MainWindow::openSpell(const QString& spellName)
{
    if((spellName.isEmpty()) || (!Spellbook::Instance()->exists(spellName)))
        return;

    _spellDlg.setSpell(spellName);
    openSpellbook();
}

void MainWindow::openQuickref(const QString& quickRefSection)
{
    // Rulesets without a quick reference have nothing to show
    if((!QuickRef::Instance()) || (QuickRef::Instance()->count() == 0))
        return;

    _quickRefFrame->setQuickRefSection(quickRefSection);
    _quickRefDlg->exec();
}

void MainWindow::newCharacter()
{
    newEncounter(DMHelper::CampaignType_Combatant);
}

void MainWindow::importCharacter()
{
    importCharacter(QString());
}

void MainWindow::importCharacter(const QString& importLinkName)
{
    if(!_campaign)
        return;

    CharacterImporter* importer = new CharacterImporter();
    connect(importer, &CharacterImporter::characterCreated, this, &MainWindow::addNewObject);
    connect(importer, &CharacterImporter::characterImported, this, &MainWindow::updateCampaignTree);
    connect(importer, &CharacterImporter::characterImported, this, &MainWindow::openCharacter);
    connect(this, &MainWindow::campaignLoaded, importer, &CharacterImporter::campaignChanged);
    importer->importCharacter(_campaign, importLinkName, true);
}

void MainWindow::importItem()
{
    if(!_campaign)
        return;

    CampaignObjectBase* currentObject = ui->treeView->currentCampaignObject();

    ObjectImportDialog dlg(_campaign, currentObject ? currentObject : _campaign, _campaignFileName);
    connect(&dlg, &ObjectImportDialog::importComplete, this, &MainWindow::updateCampaignTree);
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        dlg.resize(primary->availableSize().width() / 2, primary->availableSize().height() / 4);
    dlg.exec();
}

void MainWindow::newParty()
{
    Party* newParty = dynamic_cast<Party*>(newEncounter(DMHelper::CampaignType_Party));
    if(newParty)
        _controlHub->getWorldMapControls()->registerPartyIcon(newParty);
}

void MainWindow::newTextEncounter()
{
    newEncounter(DMHelper::CampaignType_Text);//, QString("New Entry"), QString("Enter new entry name:"));
}

void MainWindow::newLinkedText()
{
    newEncounter(DMHelper::CampaignType_LinkedText);
}

void MainWindow::newBattleEncounter()
{
    newEncounter(DMHelper::CampaignType_Battle);
}

void MainWindow::newMap()
{
    newEncounter(DMHelper::CampaignType_Map);
}

void MainWindow::newMedia()
{
    newEncounter(DMHelper::CampaignType_Media);
}

void MainWindow::newAudioEntry()
{
    if(!_campaign)
        return;

    addNewAudioObject(QFileDialog::getOpenFileName(this, QString("Select local audio file")));
}

void MainWindow::newSyrinscapeEntry()
{
    if(!_campaign)
        return;

    QString syrinscapeInstructions("To add a link to a Syrinscape sound:\n\n1) Hit the '+' key or select ""3rd party app integration"" ENABLE in the settings menu\n2) Little pluses will appear next to all the MOODs and OneShots\n3) Click one of these pluses to copy a URI shortcut to the clipboard\n4) Paste this URI into the text box here:\n");

    bool ok = false;
    QString urlName = QInputDialog::getText(this, QString("Enter Syrinscape Audio URI"), syrinscapeInstructions, QLineEdit::Normal, QString(), &ok);
    if((!ok)||(urlName.isEmpty()))
        return;

    addNewAudioObject(urlName);
}

void MainWindow::newSyrinscapeOnlineEntry()
{
    if(!_campaign)
        return;

    QString syrinscapeInstructions("To add a link to a Syrinscape Online sound:\n\n1) Open the desired sound clip in the Syrinscape online player master control\n2) Open the menu (top right) and click 'Show Remote Control Links'\n3) Click the play icon to copy the play link\n4) Paste this URI into the text box here:\n");

    bool ok = false;
    QString urlName = QInputDialog::getText(this, QString("Enter Syrinscape Online Audio URI"), syrinscapeInstructions, QLineEdit::Normal, QString(), &ok);
    if((!ok)||(urlName.isEmpty()))
        return;

    addNewAudioObject(urlName);
}

void MainWindow::newYoutubeEntry()
{
    if(!_campaign)
        return;

    QString youtubeInstructions("To add a YouTube video as an audio file, paste the link/URL into the text box here:\n");

    bool ok = false;
    QString urlName = QInputDialog::getText(this, QString("Enter Youtube URL"), youtubeInstructions, QLineEdit::Normal, QString(), &ok);
    if((!ok)||(urlName.isEmpty()))
        return;

    addNewAudioObject(urlName);
}

void MainWindow::removeCurrentItem()
{
    if((!_campaign)||(!_treeModel))
        return;

    CampaignObjectBase* removeObject = ui->treeView->currentCampaignObject();
    if(!removeObject)
    {
        qDebug() << "[MainWindow] ERROR: cannot remove object because not able to find current campaign object.";
        return;
    }

    CampaignObjectBase* parentObject = dynamic_cast<CampaignObjectBase*>(removeObject->parent());
    if(!parentObject)
    {
        qDebug() << "[MainWindow] ERROR: cannot remove object because not able to find current object's parent. Current object: " << removeObject->getName() << ", ID: " << removeObject->getID();
        return;
    }

    // Deleting can be undone, so only an entry with entries below it asks first (user decision 2026-12-31)
    bool hasTreeChildren = false;
    const QList<CampaignObjectBase*> childObjects = removeObject->getChildObjects();
    for(CampaignObjectBase* childObject : childObjects)
    {
        if((childObject) && (childObject->isTreeVisible()))
            hasTreeChildren = true;
    }

    if((hasTreeChildren) &&
       (DMHMessageBox::question(this,
                                QString("Confirm Delete"),
                                QString("Are you sure you would like to delete the entry ") + removeObject->getName() + QString(" and the entries below it?")) != QMessageBox::Yes))
        return;

    qDebug() << "[MainWindow] Removing object from the campaign tree: " << removeObject->getName() << ", ID: " << removeObject->getID();

    // The entry is kept while the delete can be undone (UndoTreeAttach)
    UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                      new UndoTreeAttach(_campaign, this, removeObject, parentObject, UndoTreeAttach::Mode_Remove));
}

void MainWindow::releaseTreeObject(CampaignObjectBase* object)
{
    if(!object)
        return;

    // Stop publishing the entry, or an entry below it (a removed folder takes its entries with it): the player's window
    // would keep showing a removed entry, and use freed memory once its undo step leaves the history
    if(_pubWindow)
    {
        const QUuid publishId = _pubWindow->getObjectId();
        if((!publishId.isNull()) && (object->getObjectById(publishId)))
        {
            if((_controlHub) && (_controlHub->getPublishControls()))
                _controlHub->getPublishControls()->cancelPublish();

            // The Publish button stops only the entry in the pane it is bound to; anything still published goes here
            if(_pubWindow->getObjectId() == publishId)
                _pubWindow->setRenderer(nullptr);
        }
    }

    // Close the entry, or any entry below it, in the pane that shows it
    _playController->releaseObject(object);

    // The entry and everything below it leave the back/forward history
    QSet<QUuid> removedIds;
    QList<CampaignObjectBase*> pendingObjects({object});
    while(!pendingObjects.isEmpty())
    {
        CampaignObjectBase* pendingObject = pendingObjects.takeLast();
        if(!pendingObject)
            continue;
        removedIds.insert(pendingObject->getID());
        pendingObjects.append(pendingObject->getChildObjects());
    }
    _activeItems->removeObjects(removedIds);
}

void MainWindow::showTreeChange(const QUuid& selectId)
{
    if(!_treeModel)
        return;

    // The tree is rebuilt, which moves the current item to the first entry: ignore that and select the entry after
    _treeRebuilding = true;
    updateCampaignTree();
    _treeRebuilding = false;

    // Selecting the item that is already current changes nothing, so it is shown directly
    const QModelIndex nextIndex = selectId.isNull() ? QModelIndex() : _treeModel->getObjectIndex(selectId);
    if((nextIndex.isValid()) && (nextIndex != ui->treeView->currentIndex()))
    {
        selectIndex(nextIndex);
    }
    else
    {
        if(nextIndex.isValid())
            ui->treeView->scrollTo(nextIndex);
        handleTreeItemSelected(ui->treeView->currentIndex(), QModelIndex());
    }

    // The next Undo acts on the tree again
    ui->treeView->setFocus();
    if(_controlHub)
        _controlHub->setCampaignUndoActive(true);
}

void MainWindow::showNotes()
{
    if(!_campaign)
        return;

    CampaignNotesDialog dlg(_campaign->getNotes(), this);
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        dlg.resize(primary->availableSize().width() / 2, primary->availableSize().height() / 2);
    if(dlg.exec() == QDialog::Accepted)
        _campaign->setNotes(dlg.getNotes());
}

void MainWindow::addNote()
{
    if(!_campaign)
        return;

    QInputDialog inputDlg(this);
    inputDlg.setInputMode(QInputDialog::TextInput);
    inputDlg.setWindowTitle(QString("New Note"));
    inputDlg.setLabelText(QString("Note:"));
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        inputDlg.resize(primary->availableSize().width() / 2, inputDlg.height());

    inputDlg.exec();
    QString newNote = inputDlg.textValue();
    if(!newNote.isEmpty())
        _campaign->addNote(newNote);
}

void MainWindow::showOverlays()
{
    if(!_campaign)
        return;

    OverlaysEditDialog* dlg = new OverlaysEditDialog(*_campaign, this);
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        dlg->resize(primary->availableSize().width() / 2, primary->availableSize().height() / 2);

    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->open();
}

void MainWindow::showPublishTransitions()
{
    if(!_campaign)
        return;

    PublishTransitionsDialog dlg(_campaign->getPublishTransitionType(), _campaign->getPublishTransitionDuration(), this);
    if(dlg.exec() != QDialog::Accepted)
        return;

    const QVariantList oldValue = { _campaign->getPublishTransitionType(), _campaign->getPublishTransitionDuration() };
    const QVariantList newValue = { dlg.getTransitionType(), dlg.getTransitionDuration() };
    if(oldValue == newValue)
        return;

    // A campaign setting: a step in the campaign's history, which the next Undo acts on (as after a tree change)
    UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                      new UndoObjectValue(_campaign, _campaign->getID(), tr("Change Publish Transition"),
                                          [](CampaignObjectBase* object, const QVariant& value) {
                                              Campaign* campaign = dynamic_cast<Campaign*>(object);
                                              const QVariantList values = value.toList();
                                              if((campaign) && (values.count() == 2))
                                                  campaign->setPublishTransition(values.at(0).toInt(), values.at(1).toInt());
                                          },
                                          oldValue, newValue));
    ui->treeView->setFocus();
    if(_controlHub)
        _controlHub->setCampaignUndoActive(true);
}

void MainWindow::editCurrentItem()
{
    if((!_campaign)||(!_treeModel))
        return;

    QModelIndex index = ui->treeView->currentIndex();
    QStandardItem* editItem = _treeModel->itemFromIndex(index);
    int type = editItem->data(DMHelper::TreeItemData_Type).toInt();

    if(editItem->isEditable())
    {
        ui->treeView->edit(index);
    }
    else if(type == DMHelper::TreeType_Map)
    {
        Map* map = dynamic_cast<Map*>(_campaign->getObjectById(QUuid(editItem->data(DMHelper::TreeItemData_ID).toString())));

        if(map)
        {
            bool ok = false;
            QString mapName = QInputDialog::getText(this, QString("Enter Map Name"), QString("New Map"), QLineEdit::Normal, QString(), &ok);
            if((ok) && (mapName != map->getName()))
                UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                                  new UndoObjectValue(_campaign, map->getID(), tr("Rename %1").arg(map->getName()),
                                                      [](CampaignObjectBase* object, const QVariant& value) { object->setName(value.toString()); },
                                                      map->getName(), mapName));
        }
    }
}

void MainWindow::setCurrentItemIcon()
{
    CampaignObjectBase* currentObject = ui->treeView->currentCampaignObject();
    if(!currentObject)
        return;

    QString newIconFileName = QFileDialog::getOpenFileName(this, QString("Select Icon"));
    if(newIconFileName.isEmpty())
        return;

    QImageReader reader(newIconFileName);
    if((reader.canRead()) && (newIconFileName != currentObject->getIconFile()))
        UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                          new UndoObjectValue(_campaign, currentObject->getID(), tr("Change Icon of %1").arg(currentObject->getName()),
                                              [](CampaignObjectBase* object, const QVariant& value) { object->setIconFile(value.toString()); },
                                              currentObject->getIconFile(), newIconFileName));
}

void MainWindow::clearCurrentItemIcon()
{
    CampaignObjectBase* currentObject = ui->treeView->currentCampaignObject();
    if((!currentObject) || (currentObject->getIconFile().isEmpty()))
        return;

    UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                      new UndoObjectValue(_campaign, currentObject->getID(), tr("Clear Icon of %1").arg(currentObject->getName()),
                                          [](CampaignObjectBase* object, const QVariant& value) { object->setIconFile(value.toString()); },
                                          currentObject->getIconFile(), QString()));
}

void MainWindow::exportCurrentItem()
{
    if((!_campaign)||(!_treeModel))
        return;

    QModelIndex index = ui->treeView->currentIndex();
    QStandardItem* exportItem = _treeModel->itemFromIndex(index);
    if(!exportItem)
        return;

    QUuid exportId(exportItem->data(DMHelper::TreeItemData_ID).toString());

    ExportDialog dlg(*_campaign, exportId);
    dlg.resize(width() * 3 / 4, height() * 9 / 10);
    dlg.exec();

    qDebug() << "[MainWindow] Export complete";
}

void MainWindow::addNewObject(CampaignObjectBase* newObject)
{
    addNewObjectToTarget(newObject, nullptr);
}

void MainWindow::addNewObjectToTarget(CampaignObjectBase* newObject, CampaignObjectBase* targetObject)
{
    if(!_campaign || !_treeModel || !newObject)
        return;

    CampaignObjectBase* currentObject = targetObject ? targetObject : ui->treeView->currentCampaignObject();
    if(!currentObject)
        currentObject = _campaign;

    qDebug() << "[MainWindow] Adding object " << newObject->getName() << " (" << newObject->getID() << "), to object " << currentObject->getName() << " (" << currentObject->getID() << ")";

    // Adds the entry below currentObject, opens it and selects it (UndoTreeAttach)
    UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                      new UndoTreeAttach(_campaign, this, newObject, currentObject, UndoTreeAttach::Mode_Add));
}

void MainWindow::clearDirty()
{
    _dirty = false;
    setWindowModified(_dirty);
}

void MainWindow::setDirty()
{
    _dirty = true;
    setWindowModified(_dirty);
}

void MainWindow::checkForUpdates(bool silentUpdate)
{
    qDebug() << "[MainWindow] Check for updates starting.";

    UpdateChecker* checker = new UpdateChecker(*_options, silentUpdate, true, this);
    checker->checkForUpdates();

    qDebug() << "[MainWindow] Check for updates started.";
}

void MainWindow::showPublishWindow(bool visible)
{
    if(visible)
    {
        if(!_pubWindow->isVisible())
            _pubWindow->show();
    }
    else
    {
        _pubWindow->hide();
    }
}

void MainWindow::linkActivated(const QUrl & link)
{
    QString path = link.path();
    if(path.startsWith(QString("DMHelper@")))
    {
        QString linkName = path.remove(0, 9);
        CampaignTreeItem* item = _treeModel->getObjectItemByName(linkName);
        if(item)
            selectIndex(item->index());
    }
    else
    {
        QDesktopServices::openUrl(link);
    }
}

void MainWindow::readSpellbook()
{
    // Retained as a no-op stub; spellbook loading now happens per-campaign
    // via handleSpellbookRead, mirroring the bestiary pattern.
}

void MainWindow::handleSpellbookRead(const QString& spellbookFileName)
{
    qDebug() << "[MainWindow] Spellbook reading completed";

    if(spellbookFileName.isEmpty())
    {
        qDebug() << "[MainWindow] No spellbook file, resetting spellbook dialog";
        _spellDlg.dataChanged();
        return;
    }

    // Spellbook file seems ok, make a backup
    _options->backupFile(spellbookFileName);

    disconnect(Spellbook::Instance(), SIGNAL(changed()), &_spellDlg, SLOT(dataChanged()));

    _spellDlg.dataChanged();
    if(!_options->getLastSpell().isEmpty() && Spellbook::Instance()->exists(_options->getLastSpell()))
        _spellDlg.setSpell(_options->getLastSpell());
    else
        _spellDlg.setSpell(Spellbook::Instance()->getFirstSpell());

    connect(Spellbook::Instance(), SIGNAL(changed()), &_spellDlg, SLOT(dataChanged()));

    qDebug() << "[MainWindow] Spellbook setup complete.";
}

void MainWindow::readQuickRef()
{
    qDebug() << "[MainWindow] Requested to read Quick Reference";

    if(!QuickRef::Instance())
        QuickRef::Initialize();

    QString quickRefFile;
    if(_campaign)
    {
        quickRefFile = _campaign->getRuleset().getQuickRefFile();
        connect(&_campaign->getRuleset(), &Ruleset::rulesetChanged, this, &MainWindow::readQuickRef, Qt::UniqueConnection);
    }

    QuickRef::Instance()->readQuickRef(quickRefFile);

    // The Reference button is only shown while the campaign's ruleset has a quick reference
    _controlHub->getFileControls()->setReferenceVisible(QuickRef::Instance()->count() > 0);

    qDebug() << "[MainWindow] Quick Reference reading complete: " << quickRefFile;
}

void MainWindow::showEvent(QShowEvent * event)
{
    qDebug() << "[MainWindow] Main window Show event.";
    if(!_initialized)
    {
        if((_options) && (!_recoveryMode))
        {
            // Implement any one-time application initialization here
            bool firstStart = !_options->doDataSettingsExist();
            if(firstStart)
            {
                WhatsNewDialog* firstStartDlg = new WhatsNewDialog(QString(":/img/data/firststart.txt"), QString("Welcome to DMHelper!"), this);
                firstStartDlg->move((frameGeometry().center() - firstStartDlg->rect().center()) / 2);
                firstStartDlg->exec(); // Note: delete's itself "later"

                LegalDialog* legalDlg = new LegalDialog(this);
                legalDlg->exec();
                _options->setUpdatesEnabled(legalDlg->isUpdatesEnabled());
                _options->setStatisticsAccepted(legalDlg->isStatisticsAccepted());
                legalDlg->deleteLater();
            }
            else
            {
                QString versionString = QString("%1.%2.%3").arg(DMHelper::DMHELPER_MAJOR_VERSION)
                                            .arg(DMHelper::DMHELPER_MINOR_VERSION)
                                            .arg(DMHelper::DMHELPER_ENGINEERING_VERSION);
                if(_options->getLastAppVersion() != versionString)
                {
                    WhatsNewDialog* whatsNewDlg = new WhatsNewDialog(QString(":/img/data/whatsnew.txt"), QString("What's New"), this);
                    whatsNewDlg->show();
                    whatsNewDlg->move((frameGeometry().center() - whatsNewDlg->rect().center()) / 2);
                }

                checkForUpdates(true);

                if((_options->getMRUHandler()) && (_options->getMRUHandler()->getMRUList().count() == 1))
                    openCampaign(_options->getMRUHandler()->getMRUList().first());
            }
        }

        _initialized = true;
        if(_options)
            _options->setLoading(false);
    }

    int ribbonHeight = RibbonFrame::getCompactRibbonHeight();
    int iconSize = RibbonFrame::getIconSize(ribbonHeight, ribbonHeight);
    ui->btnBack->setMinimumWidth(ribbonHeight);
    ui->btnBack->setMaximumWidth(ribbonHeight);
    ui->btnBack->setMinimumHeight(ribbonHeight);
    ui->btnBack->setMaximumHeight(ribbonHeight);
    ui->btnBack->setIconSize(QSize(iconSize, iconSize));
    ui->btnForwards->setMinimumWidth(ribbonHeight);
    ui->btnForwards->setMaximumWidth(ribbonHeight);
    ui->btnForwards->setMinimumHeight(ribbonHeight);
    ui->btnForwards->setMaximumHeight(ribbonHeight);
    ui->btnForwards->setIconSize(QSize(iconSize, iconSize));
    for(QAbstractButton* button : {static_cast<QAbstractButton*>(ui->btnUndo), static_cast<QAbstractButton*>(ui->btnRedo)})
    {
        button->setMinimumWidth(ribbonHeight);
        button->setMaximumWidth(ribbonHeight);
        button->setMinimumHeight(ribbonHeight);
        button->setMaximumHeight(ribbonHeight);
        button->setIconSize(QSize(iconSize, iconSize));
    }

    QMainWindow::showEvent(event);
}

void MainWindow::closeEvent(QCloseEvent * event)
{
    Q_UNUSED(event);

    qDebug() << "[MainWindow] Close event received.";

    // Save the Bestiary
    writeBestiary();

    if((Spellbook::Instance()) && (Spellbook::Instance()->isDirty()))
        writeSpellbook();

    _options->setLastSpell(_spellDlg.getSpell() ? _spellDlg.getSpell()->getName() : "");
    storeSidePanelLayout();
    _options->writeSettings();

    if(!closeCampaign())
    {
        event->ignore();
        return;
    }

    qApp->quit();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
}

void MainWindow::mousePressEvent(QMouseEvent * event)
{
    _mouseDownPos = event->pos();
    _mouseDown = true;

    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent * event)
{
    _mouseDown = false;
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent * event)
{
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if(!event)
        return;

    if(event->modifiers() == Qt::AltModifier)
    {
        if(event->key() == Qt::Key_Left)
            _activeItems->backwards();
        else if(event->key() == Qt::Key_Right)
            _activeItems->forwards();
        return;
    }

    switch(event->key())
    {
        case Qt::Key_Escape:
            emit cancelSelect();
            return;
        default:
            break;
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    const QMimeData* data = event->mimeData();

    if((data->hasUrls()) &&
       (data->urls().count() == 1) &&
       (data->urls().constFirst().isLocalFile()))
    {
        QString filename = data->urls().constFirst().toLocalFile();
        QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filename);
        if((mimeType.isValid()) &&
           ((mimeType.name().startsWith("image/")) ||
            (mimeType.name().startsWith("video/")) ||
            (mimeType.name().startsWith("text/")) ||
            (mimeType.suffixes().contains("xml"))))
        {
            event->acceptProposedAction();
            return;
        }
    }

    event->ignore();
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    event->accept();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QMimeData* data = event->mimeData();

    if((data->hasUrls()) &&
        (data->urls().count() == 1) &&
        (data->urls().constFirst().isLocalFile()))
    {
        QString filename = data->urls().constFirst().toLocalFile();
        QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filename);
        if(mimeType.isValid())
        {
            if((mimeType.name().startsWith("image/")) || (mimeType.name().startsWith("video/")))
            {
                newEncounter(DMHelper::CampaignType_Map, filename);
                event->acceptProposedAction();
                return;
            }
            else if(mimeType.suffixes().contains("xml")) // XML first because it is a form of text
            {
                openCampaign(filename);
                event->acceptProposedAction();
                return;
            }
            else if(mimeType.suffixes().contains("md")) // Markdown first because it is a form of text
            {
                newEncounter(DMHelper::CampaignType_LinkedText, filename);
                event->acceptProposedAction();
                return;
            }
            else if(mimeType.name().startsWith("text/"))
            {
                newEncounter(DMHelper::CampaignType_Text, filename);
                event->acceptProposedAction();
                return;
            }
        }
    }

    event->ignore();
}

void MainWindow::setupRibbonBar()
{
    // The control hub creates the ribbon tabs and binds them to the active editor frame
    RibbonMain* ribbon = new RibbonMain(this);
    _controlHub = new ControlHub(ribbon, this, ui->layoutToolboxGroups, this);

    connect(ribbon->getPublishRibbon(), SIGNAL(playersWindowClicked(bool)), this, SLOT(showPublishWindow(bool)));
    QShortcut* publishShortcut = new QShortcut(QKeySequence(tr("Ctrl+P", "Publish")), this);
    connect(publishShortcut, SIGNAL(activated()), ribbon, SLOT(clickPublish()));

    setupUndoRedo();

    ribbon->setCurrentIndex(0);
    setMenuWidget(ribbon);
}

void MainWindow::setupUndoRedo()
{
    // Undo and Redo act on the undo history of the frame the DM works in (ControlHub). A text editor with the focus
    // takes the keys itself, for the same history (TextBrowserMargins).
    QUndoGroup* undoGroup = _controlHub ? _controlHub->getUndoGroup() : nullptr;
    if(!undoGroup)
        return;

    connect(ui->btnUndo, &QAbstractButton::clicked, undoGroup, &QUndoGroup::undo);
    connect(ui->btnRedo, &QAbstractButton::clicked, undoGroup, &QUndoGroup::redo);
    connect(undoGroup, &QUndoGroup::canUndoChanged, ui->btnUndo, &QAbstractButton::setEnabled);
    connect(undoGroup, &QUndoGroup::canRedoChanged, ui->btnRedo, &QAbstractButton::setEnabled);
    connect(undoGroup, &QUndoGroup::undoTextChanged, this, &MainWindow::updateUndoRedoToolTips);
    connect(undoGroup, &QUndoGroup::redoTextChanged, this, &MainWindow::updateUndoRedoToolTips);
    ui->btnUndo->setEnabled(undoGroup->canUndo());
    ui->btnRedo->setEnabled(undoGroup->canRedo());
    updateUndoRedoToolTips();

    // Not while a mouse button is held: a drag on the map (a token, a fog stroke, a drawing) is recorded when it ends,
    // and the map still holds on to what is under the mouse, so undoing in the middle of it could delete that.
    QShortcut* undoShortcut = new QShortcut(QKeySequence::Undo, this);
    connect(undoShortcut, &QShortcut::activated, undoGroup, [undoGroup]() {
        if(QGuiApplication::mouseButtons() == Qt::NoButton)
            undoGroup->undo();
    });
    QShortcut* redoShortcut = new QShortcut(QKeySequence::Redo, this);
    connect(redoShortcut, &QShortcut::activated, undoGroup, [undoGroup]() {
        if(QGuiApplication::mouseButtons() == Qt::NoButton)
            undoGroup->redo();
    });

    // The campaign tree's history while the tree has the focus, the entry's history while an editor has it
    connect(qApp, &QApplication::focusChanged, this, &MainWindow::handleFocusChanged);

    // A field takes the Undo/Redo keys for its own typing; with none to undo, they go to the history (eventFilter)
    qApp->installEventFilter(this);
}

namespace
{
    // Whether a field in focus has nothing of its own to undo (or redo). Only fields that take the Undo/Redo keys
    // themselves count; the text editor passes them to the history already (TextBrowserMargins).
    bool isFieldWithNothingToUndo(QWidget* widget, bool redo)
    {
        if((!widget) || (qobject_cast<TextBrowserMargins*>(widget)))
            return false;

        QLineEdit* lineEdit = qobject_cast<QLineEdit*>(widget);
        if(QAbstractSpinBox* spinBox = qobject_cast<QAbstractSpinBox*>(widget))
            lineEdit = spinBox->findChild<QLineEdit*>();
        if(lineEdit)
            return redo ? (!lineEdit->isRedoAvailable()) : (!lineEdit->isUndoAvailable());

        QTextDocument* document = nullptr;
        if(QTextEdit* textEdit = qobject_cast<QTextEdit*>(widget))
            document = textEdit->document();
        else if(QPlainTextEdit* plainTextEdit = qobject_cast<QPlainTextEdit*>(widget))
            document = plainTextEdit->document();
        if(document)
            return redo ? (!document->isRedoAvailable()) : (!document->isUndoAvailable());

        return false;
    }
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    // The field would take the keys (ShortcutOverride) and do nothing: not taken, the window's shortcut acts instead.
    // Only for fields in this window; dialogs keep their own behaviour.
    if((event) && (event->type() == QEvent::ShortcutOverride) && (watched) && (watched->isWidgetType()))
    {
        QWidget* widget = static_cast<QWidget*>(watched);
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        const bool isUndo = keyEvent->matches(QKeySequence::Undo);
        const bool isRedo = keyEvent->matches(QKeySequence::Redo);
        if(((isUndo) || (isRedo)) && (widget->window() == this) && (isFieldWithNothingToUndo(widget, isRedo)))
        {
            event->ignore();
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::handleFocusChanged(QWidget* oldWidget, QWidget* newWidget)
{
    Q_UNUSED(oldWidget);

    if(!_controlHub)
        return;

    // Anything else (the ribbon, the toolbox, the Undo button itself) keeps the current choice
    for(QWidget* widget = newWidget; widget; widget = widget->parentWidget())
    {
        if(widget == ui->treeView)
        {
            _controlHub->setCampaignUndoActive(true);
            return;
        }

        if(qobject_cast<CampaignObjectFrame*>(widget))
        {
            _controlHub->setCampaignUndoActive(false);
            return;
        }
    }
}

void MainWindow::handleTreeObjectDropped(const QUuid& objectId, const QUuid& oldParentId, int oldRow)
{
    // The view removes the dragged rows after the drop, so the move is recorded once the drop is done
    QTimer::singleShot(0, this, [this, objectId, oldParentId, oldRow]() {
        if((!_campaign) || (!_controlHub))
            return;

        CampaignObjectBase* object = _campaign->getObjectById(objectId);
        CampaignObjectBase* parentObject = object ? qobject_cast<CampaignObjectBase*>(object->parent()) : nullptr;
        if((!parentObject) || ((parentObject->getID() == oldParentId) && (object->getRow() == oldRow)))
            return;

        UndoSupport::push(_controlHub->getCampaignUndoStack(), new UndoTreeMove(_campaign, this, object, oldParentId, oldRow));
    });
}

void MainWindow::updateUndoRedoToolTips()
{
    QUndoGroup* undoGroup = _controlHub ? _controlHub->getUndoGroup() : nullptr;
    const QString undoText = undoGroup ? undoGroup->undoText() : QString();
    const QString redoText = undoGroup ? undoGroup->redoText() : QString();
    const QString undoKeys = QKeySequence(QKeySequence::Undo).toString(QKeySequence::NativeText);
    const QString redoKeys = QKeySequence(QKeySequence::Redo).toString(QKeySequence::NativeText);

    ui->btnUndo->setToolTip(undoText.isEmpty() ? tr("Undo (%1)").arg(undoKeys) : tr("Undo: %1 (%2)").arg(undoText, undoKeys));
    ui->btnRedo->setToolTip(redoText.isEmpty() ? tr("Redo (%1)").arg(redoKeys) : tr("Redo: %1 (%2)").arg(redoText, redoKeys));
}

bool MainWindow::doSaveCampaign(QString defaultFile)
{
    if(!_campaign)
        return true;

    _campaign->validateCampaignIds();
    if(!_campaign->isValid())
    {
        QMessageBox::StandardButton result = DMHMessageBox::critical(this,
                                                                   QString("Invalid Campaign"),
                                                                   QString("An invalid structure has been detected in the open campaign. Saving may corrupt the file and lead to data loss.\n\nIt is strongly recommended to back up your campaign file before saving!\n\nDo you wish to save now?"),
                                                                   QMessageBox::Yes | QMessageBox::No);
        if(result == QMessageBox::No)
        {
            qDebug() << "[MainWindow] Invalid campaign not saved";
            return false;
        }
        else
        {
            qDebug() << "[MainWindow] Invalid campaign saved despite warning!";
        }
    }

    if(_campaignFileName.isEmpty())
    {
        _campaignFileName = QFileDialog::getSaveFileName(this, QString("Save Campaign"), defaultFile, QString("XML files (*.xml)"));
        if(_campaignFileName.isEmpty())
            return false;
    }

    // One-time backup when the loaded campaign file is an older major or minor
    // version (e.g. pre-v3: "dmh:" attribute keys; pre-v3.1: maps converted to
    // battles): copy the on-disk version aside before we overwrite it with the
    // new format. The version stamp bumps and older DMHelper builds will refuse
    // to load the result, so the backup gives the user a safety net.
    if(_campaign->isLoadedVersionOlder())
    {
        const QString currentVersion = Campaign::currentVersionString();
        qDebug() << "[MainWindow] Loaded campaign is pre-v" << currentVersion << " (was v" << _campaign->getLoadedMajorVersion() << "." << _campaign->getLoadedMinorVersion() << "), writing pre-v" << currentVersion << " backup before save.";
        // No dot in the label: backupFile() splits the name at the first dot
        _options->backupFile(_campaignFileName, QString("pre-v%1-%2").arg(DMHelper::CAMPAIGN_MAJOR_VERSION).arg(DMHelper::CAMPAIGN_MINOR_VERSION));
        _campaign->clearLoadedVersion();
    }

    qDebug() << "[MainWindow] Saving Campaign: " << _campaignFileName;

    QDomDocument doc("DMHelperXML");

    QDomElement root = doc.createElement("root");
    doc.appendChild(root);

    QFileInfo fileInfo(_campaignFileName);
    QDir targetDir(fileInfo.absoluteDir());
    _campaign->outputXML(doc, root, targetDir, false);

    QDomElement campaignElement = Campaign::findCampaignElement(root);
    if(!campaignElement.isNull())
    {
        CampaignObjectBase* currentObject = ui->treeView->currentCampaignObject();
        if(currentObject)
        {
                campaignElement.setAttribute("lastElement", currentObject->getID().toString());
        }
    }

    QFile file(_campaignFileName);
    if(!file.open(QIODevice::WriteOnly))
    {
        qDebug() << "[MainWindow] Unable to open campaign file for writing: " << _campaignFileName;
        qDebug() << "       Error " << file.error() << ": " << file.errorString();
        QFileInfo info(file);
        qDebug() << "       Full filename: " << info.absoluteFilePath();

        _campaignFileName.clear();
        return false;
    }

    QTextStream ts(&file);
    ts.setEncoding(QStringConverter::Utf8);
    ts << doc.toString();

    file.close();

    clearDirty();

    qDebug() << "[MainWindow] Campaign saved: " << _campaignFileName;

    if(_options->getMRUHandler())
        _options->getMRUHandler()->addMRUFile(_campaignFileName);

    // Save the Bestiary
    writeBestiary();

    // Optionally save the Spellbook
    if((Spellbook::Instance()) && (Spellbook::Instance()->isDirty()))
    {
        if(DMHMessageBox::critical(this,
                                 QString("Save Spellbook"),
                                 QString("The Spellbook has been changed. Would you like to save it as well?"),
                                 QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
            writeSpellbook();
    }

    return true;
}

void MainWindow::deleteCampaign()
{
    if(_pubWindow)
    {
        _pubWindow->setRenderer(nullptr);
    }

    if(_treeModel)
    {
        // Deselect the current object
        handleTreeItemSelected(QModelIndex(), ui->treeView->currentIndex());
        // Clear the tree model
        _treeModel->clear();
    }

    if(_campaign)
    {
        Campaign* oldCampaign = _campaign;
        _campaign = nullptr;
        emit campaignLoaded(nullptr);

        // The campaign's undo history ends with it. It goes first: it deletes the entries kept for undoing a delete,
        // and those may still refer to the campaign.
        if(_controlHub)
            _controlHub->getCampaignUndoStack()->clear();

        // Clear the campaign itself
        delete oldCampaign;
    }
    else if(_controlHub)
    {
        _controlHub->getCampaignUndoStack()->clear();
    }

    // Ensure the file name is removed
    _campaignFileName.clear();
}

void MainWindow::enableCampaignMenu()
{
    _controlHub->setCampaignOpen(_campaign != nullptr);

    // Undo and Redo are for a campaign's entries
    ui->btnUndo->setVisible(_campaign != nullptr);
    ui->btnRedo->setVisible(_campaign != nullptr);
}

bool MainWindow::selectIndex(const QModelIndex& index)
{
    if((!index.isValid()) || (!_treeModel))
        return false;

    ui->treeView->setCurrentIndex(index);
    activateWindow();
    return true;
}

bool MainWindow::selectItem(QUuid itemId)
{
    if((!_treeModel) || (itemId.isNull()))
        return false;

    return selectIndex(_treeModel->getObjectIndex(itemId));
}

bool MainWindow::selectItem(int itemType, QUuid itemId)
{
    Q_UNUSED(itemType);
    return selectItem(itemId);
}

bool MainWindow::selectItem(int itemType, QUuid itemId, QUuid adventureId)
{
    Q_UNUSED(itemType);
    Q_UNUSED(adventureId);

    return selectItem(itemId);
}

void MainWindow::writeSpellbook()
{
    qDebug() << "[MainWindow] Writing Spellbook...";

    if(!Spellbook::Instance())
    {
        qDebug() << "[MainWindow] Spellbook instance not found, no file written.";
        return;
    }

    if(!_campaign)
    {
        qDebug() << "[MainWindow] No campaign loaded, no reason to write the Spellbook";
        return;
    }

    if(Spellbook::Instance()->count() <= 0)
    {
        qDebug() << "[MainWindow] Spellbook is empty, no file will be written";
        return;
    }

    if(!Spellbook::Instance()->isDirty())
    {
        qDebug() << "[MainWindow] Spellbook has not been changed, no file will be written";
        return;
    }

    Spellbook::Instance()->writeSpellbook(_campaign->getRuleset().getSpellbookFile());
}

CampaignObjectBase* MainWindow::newEncounter(DMHelper::CampaignType encounterType, const QString& filename, CampaignObjectBase* targetObject)
{
    if(!_campaign)
        return nullptr;

    NewEntryDialog dlg(_campaign, _options, ui->treeView->currentCampaignObject(), this);
    dlg.setEntryType(encounterType, filename);
    if(dlg.exec() != QDialog::Accepted)
        return nullptr;

    CampaignObjectBase* newEntry = dlg.createNewEntry();
    if(newEntry)
    {
        addNewObjectToTarget(newEntry, targetObject);
        // A new map is a battle without token layers: both start by sizing the grid (the token scale for a map)
        if((dlg.getEntryType() == DMHelper::CampaignType_Battle) || (dlg.getEntryType() == DMHelper::CampaignType_Map))
        {
            // Sized in the pane that shows the new entry
            FrameHost* host = _playController->findHost(newEntry);
            if((host) && (host->getBattleFrame()))
                host->getBattleFrame()->resizeGrid();
        }

        return newEntry;
    }
    else
    {
        if((dlg.isImportNeeded()) && (!dlg.getImportString().isEmpty()))
            importCharacter(CharacterImportDialog::getCharacterIdFromUrl(dlg.getImportString()));
    }

    return nullptr;
}

void MainWindow::addNewAudioObject(const QString& audioFile)
{
    if(!_campaign || audioFile.isEmpty())
        return;

    QUrl url(audioFile);
    QFileInfo fileInfo(url.path());
    bool ok = false;
    QString trackName = QInputDialog::getText(this, QString("Enter track name"), QString("New Track Name"), QLineEdit::Normal, fileInfo.baseName(), &ok);
    if((!ok)||(trackName.isEmpty()))
        return;

    AudioTrack* track = AudioFactory().createTrackFromUrl(url, trackName);
    if(!track)
        return;

    addNewObject(track);
    emit audioTrackAdded(track);
}

Layer* MainWindow::selectMapFile()
{
    QString filename = QFileDialog::getOpenFileName(this, QString("Select Map File..."));
    if(filename.isEmpty())
        return nullptr;

    QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filename);
    if(mimeType.isValid())
    {
        if(mimeType.name().startsWith("image/"))
        {
            QImageReader reader(filename);
            if(reader.canRead())
                return new LayerImage(QString("Map Image: ") + QFileInfo(filename).fileName(), filename);
        }
        else if(mimeType.name().startsWith("video/"))
        {
            return new LayerVideo(QString("Map Video: ") + QFileInfo(filename).fileName(), filename);
        }
    }

    return nullptr;
}

void MainWindow::openCampaign(const QString& filename)
{
    if(!closeCampaign())
        return;

    qDebug() << "[MainWindow] Loading Campaign: " << filename;

    QDomDocument doc("DMHelperXML");
    QFile file(filename);
    if(!file.open(QIODevice::ReadOnly))
    {
        DMHMessageBox::critical(this,
                              QString("Campaign file open failed"),
                              QString("Unable to open the campaign file: ") + filename);
        qDebug() << "[MainWindow] Loading Failed: Unable to open campaign file";
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QDomDocument::ParseResult contentResult = doc.setContent(in.readAll());

    file.close();

    if(!contentResult)
    {
        DMHMessageBox::critical(this, QString("Campaign file open failed"),
                              QString("Error reading the campaign file: (line ") + QString::number(contentResult.errorLine) + QString(", column ") + QString::number(contentResult.errorColumn) + QString("): ") + contentResult.errorMessage);
        qDebug() << "[MainWindow] Loading Failed: Error reading XML (line " << contentResult.errorLine << ", column " << contentResult.errorColumn << "): " << contentResult.errorMessage;
        return;
    }

    QDomElement root = doc.documentElement();
    if((root.isNull()) || (root.tagName() != "root"))
    {
        DMHMessageBox::critical(this, QString("Campaign file open failed"),
                              QString("Unable to find the root entry in the campaign file: ") + filename);
        qDebug() << "[MainWindow] Loading Failed: Error reading XML - unable to find root entry";
        return;
    }

    QDomElement campaignElement = Campaign::findCampaignElement(root);
    if(campaignElement.isNull())
    {
        DMHMessageBox::critical(this, QString("Campaign file open failed"),
                              QString("Unable to find the campaign entry in the campaign file: ") + filename);
        qDebug() << "[MainWindow] Loading Failed: Error reading XML - unable to find campaign entry";
        return;
    }

    // A file from a newer DMHelper must not be opened at all: it would be read as an empty campaign, and saving
    // (or the autosave) would overwrite the file
    int majorVersion = campaignElement.attribute("majorVersion", QString::number(0)).toInt();
    int minorVersion = campaignElement.attribute("minorVersion", QString::number(0)).toInt();
    if(!Campaign::isVersionSupported(majorVersion, minorVersion))
    {
        DMHMessageBox::critical(this, QString("Campaign file open failed"),
                              QString("This campaign file was saved by a newer version of DM Helper (file version %1.%2) and cannot be opened by this version, which reads files up to version %3. Please update DM Helper.")
                                  .arg(majorVersion).arg(minorVersion).arg(Campaign::currentVersionString()));
        qDebug() << "[MainWindow] Loading Failed: campaign file version " << majorVersion << "." << minorVersion << " is newer than " << Campaign::currentVersionString();
        return;
    }

    // Character template compatibility check
    if((majorVersion < 2) || ((majorVersion == 2) && (minorVersion < 4)))
    {
        qDebug() << "[Campaign] WARNING: Campaign file is an older format, informing user of character template conversion.";
        QMessageBox::StandardButton result = DMHMessageBox::critical(this,
                                                                   QString("Campaign file version check"),
                                                                   QString("PLEASE READ: IMPORTANT!") + QChar::LineFeed + QChar::LineFeed +
                                                                       QString("With version 3.6, DMHelper has added more flexible Bestiary data to the already flexible character data and UI template system added to support different game systems in v3.3. In a similar fashion to the changes with characters in v3.3, some of the previously built-in 5E assumptions and math for characters, such as ability modifiers, saving throws and proficiency modifiers are no longer automatically applied.") + QChar::LineFeed + QChar::LineFeed +
                                                                       QString("DM Helper will try to update your Bestiary automatically, but we do encourage you to double-check your monster entries and their stats.") + QChar::LineFeed + QChar::LineFeed +
                                                                       QString("To be 100% safe, we recommend backing up your Bestiary and Campaign XML files before opening them.") + QChar::LineFeed + QChar::LineFeed +
                                                                       QString("Once you save the Bestiary and Campaign files, they will be stored in the new format going forward.") + QChar::LineFeed + QChar::LineFeed +
                                                                       QString("Do you want to continue opening this campaign file?"),
                                                                   QMessageBox::Yes | QMessageBox::No);
        if(result == QMessageBox::No)
        {
            qDebug() << "[Campaign] INFO: User chose not to open campaign file due to version incompatibility: " << majorVersion << "." << minorVersion << ", " << filename;
            return;
        }
    }
    else if(Campaign::isVersionOlder(majorVersion, minorVersion))
    {
        // One-way upgrades. v2 -> v3: combatant attribute keys are now
        // namespaced ("dmh:health", "dmh:initiative", etc.) and older names are
        // upgraded via CombatantTemplateAdapter::legacyAliasTable. v3.0 -> v3.1:
        // maps become battles without token layers (LegacyMapConverter). On
        // save the file's version will be rewritten to the current value and
        // older DMHelper builds will no longer open it. doSaveCampaign takes a
        // backup automatically; warn the user up front so they know what to expect.
        const QString currentVersion = Campaign::currentVersionString();
        qDebug() << "[Campaign] INFO: Loading pre-v" << currentVersion << " campaign (v" << majorVersion << "." << minorVersion << "); user notified of one-way upgrade.";
        QString upgradeMessage = QString("This campaign file is from an older version of DM Helper (v%1.%2). It can be opened, but saving will rewrite it in the new v%3 format and older versions of DM Helper will no longer be able to open it.")
                                     .arg(majorVersion).arg(minorVersion).arg(currentVersion) + QChar::LineFeed + QChar::LineFeed;
        if((majorVersion < MAPS_ARE_BATTLES_MAJOR_VERSION) ||
           ((majorVersion == MAPS_ARE_BATTLES_MAJOR_VERSION) && (minorVersion < MAPS_ARE_BATTLES_MINOR_VERSION)))
            upgradeMessage += QString("Maps are now battles without combatants: every map in this campaign will be converted to a battle that shows the same layers, markers and party icon.") + QChar::LineFeed + QChar::LineFeed;
        upgradeMessage += QString("DM Helper will automatically write a backup of the original file the first time you save, but it is still strongly recommended that you back up your campaign and bestiary files yourself before continuing.") + QChar::LineFeed + QChar::LineFeed +
                          QString("Do you want to continue opening this campaign file?");

        QMessageBox::StandardButton result = DMHMessageBox::warning(this,
                                                                  QString("Campaign file version check"),
                                                                  upgradeMessage,
                                                                  QMessageBox::Yes | QMessageBox::No);
        if(result == QMessageBox::No)
        {
            qDebug() << "[Campaign] INFO: User declined v" << majorVersion << "." << minorVersion << " -> v" << currentVersion << " upgrade for: " << filename;
            return;
        }
    }

    QUuid lastElementId = QUuid(campaignElement.attribute(QString("lastElement")));

    _campaignFileName = filename;
    QFileInfo fileInfo(_campaignFileName);
    QDir::setCurrent(fileInfo.absolutePath());
    _campaign = new Campaign();

    _campaign->preloadRulesetXML(campaignElement, false);
    MonsterFactory::Instance()->configureFactory(_campaign->getRuleset(),
                                                 campaignElement.attribute("majorVersion", QString::number(0)).toInt(),
                                                 campaignElement.attribute("minorVersion", QString::number(0)).toInt());
    SpellbookFactory::Instance()->configureFactory(_campaign->getRuleset(),
                                                   campaignElement.attribute("majorVersion", QString::number(0)).toInt(),
                                                   campaignElement.attribute("minorVersion", QString::number(0)).toInt());
    _bestiaryDlg.setMonster(nullptr);
    _bestiaryDlg.loadMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
    _centralHost->setMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
    _stagingHost->setMonsterUITemplate(_campaign->getRuleset().getMonsterUIFile());
    Bestiary::Instance()->readBestiary(_campaign->getRuleset().getBestiaryFile());

    _spellDlg.setSpell(static_cast<Spellv2*>(nullptr));
    _spellDlg.loadSpellUITemplate(_campaign->getRuleset().getSpellUIFile());
    Spellbook::Instance()->readSpellbook(_campaign->getRuleset().getSpellbookFile());
    handleSpellbookRead(_campaign->getRuleset().getSpellbookFile());

    Bestiary::Instance()->startBatchProcessing();
    _campaign->inputXML(campaignElement, false);
    _campaign->postProcessXML(campaignElement, false);
    Bestiary::Instance()->finishBatchProcessing();

    // Maps are battles now: replace any legacy maps before anything is shown
    int convertedMaps = LegacyMapConverter::convert(_campaign);

    if((!_campaign->getLastMonster().isEmpty()) && (Bestiary::Instance()->exists(_campaign->getLastMonster())))
        _bestiaryDlg.setMonster(_campaign->getLastMonster());

    if(!_campaign->isValid())
    {
        QMessageBox::StandardButton result = DMHMessageBox::critical(this,
                                                                   QString("Invalid Campaign"),
                                                                   QString("The loaded campaign has an invalid structure: there is a high risk of data loss and/or program malfunction! Would you like to continue?"),
                                                                   QMessageBox::Yes | QMessageBox::No);
        if(result == QMessageBox::No)
        {
            DMHMessageBox::information(this,
                                     QString("Invalid Campaign"),
                                     QString("The campaign has not been opened."));
            qDebug() << "[MainWindow] Invalid campaign discarded";
            delete _campaign;
            _campaign = nullptr;
            return;
        }
    }

    // The campaign file seems good, back it up!
    _options->backupFile(_campaignFileName);

    selectItem(DMHelper::TreeType_Campaign, QUuid());
    emit campaignLoaded(_campaign);
    if(!lastElementId.isNull())
        selectItem(lastElementId);

    if(_options->getMRUHandler())
        _options->getMRUHandler()->addMRUFile(filename);

    clearDirty();

    // The conversion changed the campaign: it must be saved (the backup above is the original file)
    if(convertedMaps > 0)
        setDirty();
}

void MainWindow::reloadCampaign()
{
    if((!_campaign) || (_campaignFileName.isEmpty()))
        return;

    QMessageBox::StandardButton result = DMHMessageBox::question(this,
                                                               QString("Reload Campaign"),
                                                               QString("You have changed the ruleset for this campaign. To reconfigure it safely, the campaign needs to be closed and reopened:") + QChar::LineFeed + QChar::LineFeed + _campaignFileName + QChar::LineFeed + QChar::LineFeed + QString("Would you like to continue?"),
                                                               QMessageBox::Yes | QMessageBox::Cancel);
    if(result == QMessageBox::Cancel)
        return;

    QString currentCampaignFile = _campaignFileName;
    qDebug() << "[MainWindow] Reopening: " << currentCampaignFile;

    if(!closeCampaign())
        return;

    openCampaign(currentCampaignFile);
}

void MainWindow::setWorkspaceMode(int mode)
{
    if((mode != DMHelper::WorkspaceMode_Prep) && (mode != DMHelper::WorkspaceMode_Play))
        return;

    _workspaceMode = mode;
    const bool play = (_workspaceMode == DMHelper::WorkspaceMode_Play);
    qDebug() << "[MainWindow] Workspace mode set to " << (play ? "PLAY" : "PREP");

    if((_modeSwitch) && (_modeSwitch->isChecked() != play))
    {
        QSignalBlocker blocker(_modeSwitch);
        _modeSwitch->setChecked(play);
        _modeSwitch->update();
    }

    // No publishing in PREP: Ctrl+P does nothing. Anything already published stays on the player's window. The map
    // controls of the mode move into the Map tab and those of the other mode into the toolbox.
    if(_controlHub)
    {
        _controlHub->getRibbon()->setPublishVisible(play);
        _controlHub->setPlay(play);
    }
    _bestiaryDlg.setPublishVisible(play);
    updatePublishCornerButton();

    // PLAY: the central pane shows the published entry and the selected entry moves to staging. PREP: the central
    // pane shows the selected entry again.
    if(_playController)
    {
        if(play)
            _playController->enterPlay(_campaign);
        else
            _playController->enterPrep(ui->treeView->currentCampaignObject());
    }

    // What back/forward can reach depends on the mode
    if(_activeItems)
        _activeItems->refresh();
}

int MainWindow::getWorkspaceMode() const
{
    return _workspaceMode;
}

void MainWindow::showSidePanels(bool show)
{
    if(show == _sidePanelsShown)
        return;

    if(show)
    {
        ui->panelLeft->setState(_options->getLeftPanelState());
        ui->panelRight->setState(_options->getRightPanelState());
    }
    else
    {
        storeSidePanelLayout();
        ui->panelLeft->setState(DMHelper::SidePanelState_Collapsed);
        ui->panelRight->setState(DMHelper::SidePanelState_Collapsed);
    }

    _sidePanelsShown = show;
}

void MainWindow::storeSidePanelLayout()
{
    // Only the layout used with an open campaign is remembered: without a campaign both panels are always collapsed
    if(!_sidePanelsShown)
        return;

    _options->setLeftPanelLayout(ui->panelLeft->getState(), ui->panelLeft->getOpenState(), ui->panelLeft->getPanelWidth());
    _options->setRightPanelLayout(ui->panelRight->getState(), ui->panelRight->getOpenState(), ui->panelRight->getPanelWidth());
}

void MainWindow::handleCampaignLoaded(Campaign* campaign)
{
    qDebug() << "[MainWindow] Campaign Loaded: " << _campaignFileName;

    // don't need this, the setcampaign below should do it: updateCampaignTree();
    updateMapFiles();
    updateClock();

    _activeItems->clear();
    _treeModel->setCampaign(campaign);

    ui->framePopups->setCampaign(campaign);
    if(_tableCampaignLink)
        _tableCampaignLink->setCampaign(campaign);
    if(_pubWindow->getOverlayRenderer())
        _pubWindow->getOverlayRenderer()->setCampaign(campaign);

    // The player's window transition is a campaign setting
    if(campaign)
    {
        _pubWindow->setPublishTransition(campaign->getPublishTransitionType(), campaign->getPublishTransitionDuration());
        connect(campaign, &Campaign::publishTransitionChanged, _pubWindow, &PublishWindow::setPublishTransition);
    }
    else
    {
        _pubWindow->setPublishTransition(DMHelper::PublishTransition_None, DMHelper::PUBLISH_TRANSITION_DEFAULT_MS);
    }

    ui->framePopups->setMinimumWidth(ui->framePopups->sizeHint().width());
    ui->treeView->setMinimumWidth(ui->treeView->sizeHint().width());

    // The side panels and the PREP / PLAY switch are only shown while a campaign is open
    showSidePanels(campaign != nullptr);
    if(_modeSwitch)
        _modeSwitch->setVisible(campaign != nullptr);

    // Shows or hides the Campaign tab, before a tab is selected below
    enableCampaignMenu();

    if(campaign)
    {
        QModelIndex firstIndex = _treeModel->index(0, 0);
        if(firstIndex.isValid())
            selectIndex(firstIndex); //ui->treeView->setCurrentIndex(firstIndex); // Activate the first entry in the tree
        else
            _playController->getCentralHost()->showPage(DMHelper::CampaignType_Base);
        connect(campaign, &Campaign::dirty, this, &MainWindow::setDirty);
        connect(campaign, &Campaign::nameChanged, this, &MainWindow::setDirty);

        _centralHost->loadCharacterUITemplate(campaign->getRuleset().getCharacterUIFile());
        _stagingHost->loadCharacterUITemplate(campaign->getRuleset().getCharacterUIFile());
        connect(&campaign->getRuleset(), &Ruleset::rulesetChanged, this, &MainWindow::reloadCampaign);

        // Configure the factory to be the latest version, so that even if the campaign is loaded with an older version, it will still use the latest monster factory settings.
        MonsterFactory::Instance()->configureFactory(campaign->getRuleset(), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);
        SpellbookFactory::Instance()->configureFactory(campaign->getRuleset(), DMHelper::CAMPAIGN_MAJOR_VERSION, DMHelper::CAMPAIGN_MINOR_VERSION);

        connect(campaign, &Campaign::nameChanged, [=](CampaignObjectBase* object, const QString& name) {Q_UNUSED(object); setWindowTitle(QString("DMHelper - ") + name + QString("[*]")); });
        setWindowTitle(QString("DMHelper - ") + campaign->getName() + QString("[*]"));

        _controlHub->getRibbon()->setCurrentWidget(_controlHub->getCampaignControls()); // Shift to the Campaign tab
        QList<CampaignObjectBase*> parties = campaign->getChildObjectsByType(DMHelper::CampaignType_Party);
        for(CampaignObjectBase* party : parties)
            _controlHub->getWorldMapControls()->registerPartyIcon(dynamic_cast<Party*>(party));
    }
    else
    {
        setWindowTitle(QString("DMHelper [*]"));
        ui->stackedWidgetEncounter->setEnabled(true);
        // Close the entries in both panes and show the welcome screen (closeAll puts the panes back in their original
        // places, and the welcome page is only in the original central pane)
        _playController->closeAll();
        _playController->getCentralHost()->showPage(DMHelper::CampaignType_WelcomeScreen);
        _controlHub->getRibbon()->setCurrentWidget(_controlHub->getFileControls()); // Shift to the File tab
        _controlHub->getCampaignControls()->setAddPCButton(false);
        _controlHub->getWorldMapControls()->clearPartyIcons();

        // Reset the monster UI to the default
        //RuleFactory::RulesetTemplate defaultRuleset = RuleFactory::Instance()->getRulesetTemplate(_options->getLastRuleset());
        //_bestiaryDlg.loadMonsterUITemplate(defaultRuleset._monsterUI);


        //too many calls to loadUITemplate, and to setMonster - let's minimize this...
    }
}

void MainWindow::updateCampaignTree()
{
    qDebug() << "[MainWindow] Updating Campaign Tree";
    if(_treeModel)
        _treeModel->refresh();
}

void MainWindow::updateMapFiles()
{
    if(!_campaign)
        return;

    QFileInfo fileInfo(_campaignFileName);
    QDir sourceDir(fileInfo.absoluteDir());

    QList<Map*> mapList = _campaign->findChildren<Map*>();
    for(Map* map : mapList)
    {
        if((map) && (!map->getFileName().isEmpty()))
            map->setFileName(QDir::cleanPath(sourceDir.absoluteFilePath(map->getFileName())));
    }
}

void MainWindow::updateClock()
{
    if(!_timeAndDateFrame)
        return;

    if(_campaign)
    {
        connect(_timeAndDateFrame, SIGNAL(dateChanged(BasicDate)), _campaign, SLOT(setDate(BasicDate)));
        connect(_campaign, SIGNAL(dateChanged(BasicDate)), _timeAndDateFrame, SLOT(setDate(BasicDate)));
        connect(_timeAndDateFrame, SIGNAL(timeChanged(QTime)), _campaign, SLOT(setTime(QTime)));
        connect(_campaign, SIGNAL(timeChanged(QTime)), _timeAndDateFrame, SLOT(setTime(QTime)));

        _timeAndDateFrame->setDate(_campaign->getDate());
        _timeAndDateFrame->setTime(_campaign->getTime());
    }
    else
    {
        _timeAndDateFrame->setDate(BasicDate(1, 1, 0));
        _timeAndDateFrame->setTime(QTime(0, 0));
    }
}

void MainWindow::handleCustomContextMenu(const QPoint& point)
{
    // TODO: PROPERLY!
    if(!_treeModel)
        return;

    QModelIndex index = ui->treeView->indexAt(point);
    if(!index.isValid())
        return;

    CampaignTreeItem* campaignItem = _treeModel->campaignItemFromIndex(index);
    if(!campaignItem)
        return;

    CampaignObjectBase* campaignObject = campaignItem->getCampaignItemObject();
    if(!campaignObject)
        return;

    QMenu* contextMenu = new QMenu(ui->treeView);

    // New text entry
    QAction* addTextEntry = new QAction(QIcon(":/img/data/icon_newtextencounter.png"), QString("New Entry"), contextMenu);
    connect(addTextEntry, SIGNAL(triggered()), this, SLOT(newTextEncounter()));
    contextMenu->addAction(addTextEntry);

    // New linked text entry
    QAction* addLinkedEntry = new QAction(QIcon(":/img/data/icon_newlink.png"), QString("New Linked Entry"), contextMenu);
    connect(addLinkedEntry, SIGNAL(triggered()), this, SLOT(newLinkedText()));
    contextMenu->addAction(addLinkedEntry);

    // New media
    QAction* addMedia = new QAction(QIcon(":/img/data/icon_newmedia.png"), QString("New Media"), contextMenu);
    connect(addMedia, SIGNAL(triggered()), this, SLOT(newMedia()));
    contextMenu->addAction(addMedia);

    contextMenu->addSeparator();

    // New party
    QAction* addParty = new QAction(QIcon(":/img/data/icon_newparty.png"), QString("New Party"), contextMenu);
    connect(addParty, SIGNAL(triggered()), this, SLOT(newParty()));
    contextMenu->addAction(addParty);

    // Add a new character
    QAction* addNewCharacter = nullptr;
    if((campaignObject->getObjectType() == DMHelper::CampaignType_Party) || (campaignObject->getParentByType(DMHelper::CampaignType_Party) != nullptr))
        addNewCharacter = new QAction(QIcon(":/img/data/icon_newcharacter.png"), QString("New PC"), contextMenu);
    else
        addNewCharacter = new QAction(QIcon(":/img/data/icon_newnpc.png"), QString("New NPC"), contextMenu);
    connect(addNewCharacter, SIGNAL(triggered()), this, SLOT(newCharacter()));
    contextMenu->addAction(addNewCharacter);

    contextMenu->addSeparator();

    // New map
    QAction* addMap = new QAction(QIcon(":/img/data/icon_newmap.png"), QString("New Map"), contextMenu);
    connect(addMap, SIGNAL(triggered()), this, SLOT(newMap()));
    contextMenu->addAction(addMap);

    // New battle
    QAction* addBattle = new QAction(QIcon(":/img/data/icon_newbattle.png"), QString("New Combat"), contextMenu);
    connect(addBattle, SIGNAL(triggered()), this, SLOT(newBattleEncounter()));
    contextMenu->addAction(addBattle);

    contextMenu->addSeparator();

    // New audio file
    QAction* addAudioFile = new QAction(QIcon(":/img/data/icon_newsound.png"), QString("New Sound"), contextMenu);
    connect(addAudioFile, SIGNAL(triggered()), this, SLOT(newAudioEntry()));
    contextMenu->addAction(addAudioFile);

    // New Syrinscape sound
    QAction* addSyrinscape = new QAction(QIcon(":/img/data/icon_newsyrinscape.png"), QString("New Syrinscape Sound"), contextMenu);
    connect(addSyrinscape, SIGNAL(triggered()), this, SLOT(newSyrinscapeEntry()));
    contextMenu->addAction(addSyrinscape);

    // New Youtube sound
    QAction* addYoutube = new QAction(QIcon(":/img/data/icon_newyoutube.png"), QString("New Youtube Sound"), contextMenu);
    connect(addYoutube, SIGNAL(triggered()), this, SLOT(newYoutubeEntry()));
    contextMenu->addAction(addYoutube);

    contextMenu->addSeparator();

    // Remove item
    QAction* removeItem = new QAction(QIcon(":/img/data/icon_remove.png"), QString("Remove Item"), contextMenu);
    connect(removeItem, SIGNAL(triggered()), this, SLOT(removeCurrentItem()));
    contextMenu->addAction(removeItem);

    contextMenu->addSeparator();

    QAction* setIconItem = new QAction(QIcon(":/img/data/icon_contentscrollingtext.png"), QString("Set Icon..."), contextMenu);
    connect(setIconItem, SIGNAL(triggered()), this, SLOT(setCurrentItemIcon()));
    contextMenu->addAction(setIconItem);

    if(!campaignObject->getIconFile().isEmpty())
    {
        QAction* clearIconItem = new QAction(QIcon(":/img/data/icon_contentscrollingtext.png"), QString("Clear Icon"), contextMenu);
        connect(clearIconItem, SIGNAL(triggered()), this, SLOT(clearCurrentItemIcon()));
        contextMenu->addAction(clearIconItem);
    }

    if(campaignItem->isEditable())
    {
        QAction* editItem = new QAction(QIcon(":/img/data/icon_edit.png"), QString("Edit Item"), contextMenu);
        connect(editItem, SIGNAL(triggered()), this, SLOT(editCurrentItem()));
        contextMenu->addAction(editItem);

        contextMenu->addSeparator();
    }

    if((campaignObject->getObjectType() == DMHelper::CampaignType_Text) || (campaignObject->getObjectType() == DMHelper::CampaignType_LinkedText))
    {
        QAction* previewWindowItem = new QAction(QIcon(":/img/data/icon_preview.png"), QString("Preview Item..."));
        connect(previewWindowItem, SIGNAL(triggered()), this, SLOT(previewCurrentTextEntry()));
        contextMenu->addAction(previewWindowItem);
    }

    QAction* importItem = new QAction(QIcon(":/img/data/icon_importitem.png"), QString("Import Item..."));
    connect(importItem, SIGNAL(triggered()), this, SLOT(importItem()));
    contextMenu->addAction(importItem);

    QAction* exportItem = new QAction(QIcon(":/img/data/icon_exportitem.png"), QString("Export Item..."));
    connect(exportItem, SIGNAL(triggered()), this, SLOT(exportCurrentItem()));
    contextMenu->addAction(exportItem);

    if(contextMenu->actions().count() > 0)
        contextMenu->exec(ui->treeView->mapToGlobal(point));

    delete contextMenu;
}

void MainWindow::handleTreeItemChanged(QStandardItem * item)
{
    if((!item) || (!_campaign))
        return;

    CampaignTreeItem* campaignItem = dynamic_cast<CampaignTreeItem*>(item);
    if(!campaignItem)
        return;

    CampaignObjectBase* itemObject = campaignItem->getCampaignItemObject();
    if(!itemObject)
        return;

    qDebug() << "[MainWindow] Tree Item Changed: " << item << ", item name: " << campaignItem->text() << ", object name: " << itemObject->getName();

    if(campaignItem->text() != itemObject->getName())
    {
        UndoSupport::push(_controlHub ? _controlHub->getCampaignUndoStack() : nullptr,
                          new UndoObjectValue(_campaign, itemObject->getID(), tr("Rename %1").arg(itemObject->getName()),
                                              [](CampaignObjectBase* object, const QVariant& value) { object->setName(value.toString()); },
                                              itemObject->getName(), campaignItem->text()));
    }

    if(item->data(DMHelper::TreeItemData_Type).toInt() == DMHelper::TreeType_Character)
    {
        emit characterChanged(QUuid(item->data(DMHelper::TreeItemData_ID).toString()));
    }
}

void MainWindow::handleTreeItemSelected(const QModelIndex & current, const QModelIndex & previous)
{
    // TODO: refactor and abstract (make a deselect and select)
    Q_UNUSED(previous);

    if(_treeRebuilding)
        return;

    qDebug() << "[MainWindow] Tree Item Selected. Current: " << current << " Previous: " << previous;

    // Look for the next object to show it: in the central pane in PREP, in staging in PLAY
    CampaignTreeItem* item = _treeModel->campaignItemFromIndex(current);
    CampaignObjectBase* itemObject = nullptr;

    if(item)
    {
        // Add the item to the undo stack for IDs
        _activeItems->push(item->getCampaignItemId());
        itemObject = item->getCampaignItemObject();
    }

    if(itemObject)
        _playController->showObject(itemObject);
    else
        _playController->clearSelection();

    _controlHub->getCampaignControls()->setAddPCButton((itemObject) &&
                                       ((itemObject->getObjectType() == DMHelper::CampaignType_Party) ||
                                       (itemObject->getParentByType(DMHelper::CampaignType_Party) != nullptr)));
}

void MainWindow::handleTreeItemDoubleClicked(const QModelIndex & index)
{
    if(!index.isValid())
        return;
}

void MainWindow::handleTreeItemExpanded(const QModelIndex & index)
{
    handleTreeStateChanged(index, true);
}

void MainWindow::handleTreeItemCollapsed(const QModelIndex & index)
{
    handleTreeStateChanged(index, false);
}

void MainWindow::handleTreeStateChanged(const QModelIndex & index, bool expanded)
{
    CampaignTreeItem* item = _treeModel->campaignItemFromIndex(index);
    if(!item)
        return;

    CampaignObjectBase* object = item->getCampaignItemObject();
    if(!object)
        return;

    object->setExpanded(expanded);
}

void MainWindow::handleTreeDrop(const QModelIndex & index, const QString& filename)
{
    QMimeType mimeType = QMimeDatabase().mimeTypeForFile(filename);
    if(!mimeType.isValid())
        return;

    if(mimeType.suffixes().contains("xml")) // XML first because it is a form of text
    {
        openCampaign(filename);
        return;
    }

    CampaignTreeItem* item = _treeModel->campaignItemFromIndex(index);
    if(!item)
        return;

    CampaignObjectBase* targetObject = item->getCampaignItemObject();
    if(!targetObject)
        return;

    if((mimeType.name().startsWith("image/")) || (mimeType.name().startsWith("video/")))
        newEncounter(DMHelper::CampaignType_Map, filename, targetObject);
    else if(mimeType.suffixes().contains("md")) // Markdown first because it is a form of text
        newEncounter(DMHelper::CampaignType_LinkedText, filename, targetObject);
    else if(mimeType.name().startsWith("text/"))
        newEncounter(DMHelper::CampaignType_Text, filename, targetObject);
}

void MainWindow::handleEditSettings()
{
    _options->editSettings(_campaign);
}

void MainWindow::handleOpenDMScreen()
{
    // Rulesets without a DM Screen have nothing to show
    if((!_campaign) || (_campaign->getRuleset().getDMScreenFile().isEmpty()))
        return;

    if(!_dmScreenDlg)
    {
        const QString dmScreenFile = _campaign->getRuleset().getDMScreenFile();
        DMScreenTabWidget* dmScreen = new DMScreenTabWidget(dmScreenFile, this);
        if(!dmScreen->isLoaded())
        {
            delete dmScreen;
            DMHMessageBox::warning(this, tr("DM Screen"), tr("The DM Screen file of this campaign's ruleset could not be read:") + QChar::LineFeed + QChar::LineFeed + dmScreenFile);
            return;
        }

        _dmScreenDlg = createDialog(dmScreen, QSize(width() * 9 / 10, height() * 9 / 10));
    }

    _dmScreenDlg->exec();
}

void MainWindow::updateDMScreen()
{
    // Drop the DM Screen of the previous campaign or ruleset: it is built again from the ruleset's file when opened
    if(_dmScreenDlg)
    {
        _dmScreenDlg->deleteLater();
        _dmScreenDlg = nullptr;
    }

    QString dmScreenFile;
    if(_campaign)
    {
        dmScreenFile = _campaign->getRuleset().getDMScreenFile();
        connect(&_campaign->getRuleset(), &Ruleset::rulesetChanged, this, &MainWindow::updateDMScreen, Qt::UniqueConnection);
    }

    // The DM Screen button is only shown while the campaign's ruleset has a DM Screen
    _controlHub->getFileControls()->setScreenVisible(!dmScreenFile.isEmpty());
}

void MainWindow::handleOpenTables()
{
    if(!_tableDlg)
        _tableDlg = createDialog(new CustomTableFrame(_options->getTablesDirectory(), this), QSize(width() * 9 / 10, height() * 9 / 10));

    _tableDlg->exec();
}

void MainWindow::handleOpenSoundboard()
{
    if(!_soundDlg)
    {
        SoundboardFrame* soundboard = new SoundboardFrame(this);
        connect(this, SIGNAL(campaignLoaded(Campaign*)), soundboard, SLOT(setCampaign(Campaign*)));
        connect(this, SIGNAL(audioTrackAdded(AudioTrack*)), soundboard, SLOT(addTrackToTree(AudioTrack*)));
        connect(soundboard, SIGNAL(trackCreated(CampaignObjectBase*)), this, SLOT(addNewObject(CampaignObjectBase*)));
        connect(soundboard, &SoundboardFrame::trackCreated, ui->framePopups, &PopupsPreviewFrame::trackAdded);
        connect(soundboard, &SoundboardFrame::dirty, this, &MainWindow::setDirty);
        _soundDlg = createDialog(soundboard, QSize(width() * 9 / 10, height() * 9 / 10));

        if(_campaign)
            soundboard->setCampaign(_campaign);
    }

    _soundDlg->exec();
}

void MainWindow::handleOpenCalendar()
{
    if((!_calendarDlg) || (!_timeAndDateFrame))
    {
        _timeAndDateFrame = new TimeAndDateFrame(this);
        _calendarDlg = createDialog(_timeAndDateFrame, QSize(width() / 2, height() * 9 / 10));
        updateClock();
    }

    _calendarDlg->exec();
}

void MainWindow::handleOpenCountdown()
{
    if(!_countdownDlg)
        _countdownDlg = createDialog(new CountdownFrame(this));

    _countdownDlg->exec();
}

void MainWindow::handleOpenGlobalSearch()
{
    if((!_globalSearchDlg) || (!_globalSearchFrame))
    {
        _globalSearchFrame = new GlobalSearchFrame(this);
        _globalSearchDlg = createDialog(_globalSearchFrame, QSize(width() / 2, height() * 9 / 10));
        connect(_globalSearchFrame, &GlobalSearchFrame::frameAccept, _globalSearchDlg, &QDialog::accept);
        connect(_globalSearchFrame, &GlobalSearchFrame::campaignObjectSelected, this, &MainWindow::selectItemFromStack);
        connect(_globalSearchFrame, &GlobalSearchFrame::monsterSelected, this, &MainWindow::openMonster);
        connect(_globalSearchFrame, &GlobalSearchFrame::spellSelected, this, &MainWindow::openSpell);
        connect(_globalSearchFrame, &GlobalSearchFrame::toolSelected, this, &MainWindow::openQuickref);
    }

    _globalSearchFrame->setCampaign(_campaign);
    _globalSearchDlg->exec();
}

void MainWindow::handleShareNetworkClicked(bool checked, QWidget* anchor)
{
    if((!_networkShare) || (!_networkShareFrame))
        return;

    _shareAnchor = anchor;

    if(!checked)
    {
        _networkShare->stop();
        _networkShareFrame->hide();
        return;
    }

    // With several real network connections and none chosen yet, the DM picks the one the players use (remembered)
    const QList<StreamNetworkChoice> ranked = StreamNetworkAddress::rank(StreamNetworkAddress::systemCandidates());
    if(StreamNetworkAddress::needsUserChoice(ranked, _options->getShareInterfaceName()))
    {
        QStringList choiceNames;
        QStringList interfaceNames;
        for(const StreamNetworkChoice& choice : ranked)
        {
            if((choice.isVirtual) || (interfaceNames.contains(choice.interfaceName)))
                continue;

            choiceNames.append(QString("%1 (%2)").arg(choice.humanReadableName, choice.address.toString()));
            interfaceNames.append(choice.interfaceName);
        }

        bool ok = false;
        const QString chosen = QInputDialog::getItem(this,
                                                     QString("Share on network"),
                                                     QString("This computer is connected to more than one network. Which one do the players use?") + QChar::LineFeed +
                                                         QString("You can change this later in Options > Network Sharing."),
                                                     choiceNames, 0, false, &ok);
        if((!ok) || (choiceNames.indexOf(chosen) < 0))
            return;

        _options->setShareInterfaceName(interfaceNames.at(choiceNames.indexOf(chosen)));
    }

    _networkShare->start();
    _networkShareFrame->showAt(anchor);
}

void MainWindow::handleAutoSaveExpired()
{
    if((_campaign) && (_dirty) && (_options->getAutoSave()))
        saveCampaign();

    handleAutoSaveChanged();
}

void MainWindow::handleAutoSaveChanged()
{
    if(!_campaign)
        return;

    if(_options->getAutoSave())
    {
        if(!_autoSaveTimer)
        {
            _autoSaveTimer = new QTimer(this);
            _autoSaveTimer->setSingleShot(true);
            connect(_autoSaveTimer, &QTimer::timeout, this, &MainWindow::handleAutoSaveExpired);
        }

        _autoSaveTimer->start(AUTOSAVE_TIMER_INTERVAL);

    }
    else
    {
        if(_autoSaveTimer)
            _autoSaveTimer->stop();
    }
}

void MainWindow::handleAnimationStarted()
{
    if(_pubWindow)
        _pubWindow->setBackgroundColor();
    _animationFrameCount = DMHelper::ANIMATION_TIMER_PREVIEW_FRAMES;
}

void MainWindow::previewCurrentTextEntry()
{
    if(!_treeModel)
        return;

    QModelIndex index = ui->treeView->currentIndex();
    if(!index.isValid())
        return;

    CampaignTreeItem* campaignItem = _treeModel->campaignItemFromIndex(index);
    if(!campaignItem)
        return;

    EncounterText* encounter = dynamic_cast<EncounterText*>(campaignItem->getCampaignItemObject());
    if(!encounter)
        return;

    QDialog* previewDialog = new QDialog(this);
    EncounterTextEdit* editWidget = new EncounterTextEdit();
    editWidget->activateObject(encounter, nullptr);
    QVBoxLayout *layout = new QVBoxLayout(previewDialog);
    layout->addWidget(editWidget);

    previewDialog->setWindowTitle(QString("Entry Preview: ") + encounter->getName());
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        previewDialog->resize(primary->availableSize().width() / 2, primary->availableSize().height() / 2);
    else
        previewDialog->resize(600, 400);
    previewDialog->setAttribute(Qt::WA_DeleteOnClose);
    previewDialog->show();
}

bool MainWindow::selectItemFromStack(const QUuid& itemId)
{
    if((!_treeModel) || (itemId.isNull()))
        return false;

    QModelIndex itemIndex = _treeModel->getObjectIndex(itemId);
    if(!itemIndex.isValid())
        return false;

    // Already the tree's current entry (staging showed a monster since): selecting it again changes nothing, so show
    // it directly
    if(ui->treeView->currentIndex() == itemIndex)
    {
        CampaignTreeItem* item = _treeModel->campaignItemFromIndex(itemIndex);
        CampaignObjectBase* itemObject = item ? item->getCampaignItemObject() : nullptr;
        if((itemObject) && (_playController))
            _playController->showObject(itemObject);
        activateWindow();
        return true;
    }

    ui->treeView->setCurrentIndex(itemIndex);
    activateWindow();
    return true;
}

void MainWindow::openBestiary()
{
    if((!_campaign) || (!Bestiary::Instance()))
        return;

    qDebug() << "[MainWindow] Opening Bestiary";

    // PLAY: the bestiary opens in staging, on the monster last shown
    if((_playController) && (_playController->isPlay()) && (Bestiary::Instance()->count() > 0))
    {
        QString monsterClass = _bestiaryDlg.getMonster() ? _bestiaryDlg.getMonster()->getStringValue("name") : _campaign->getLastMonster();
        if((!Bestiary::Instance()->exists(monsterClass)) && (Bestiary::Instance()->getFirstMonsterClass()))
            monsterClass = Bestiary::Instance()->getFirstMonsterClass()->getStringValue("name");
        showMonsterInStaging(monsterClass);
        return;
    }

    if(Bestiary::Instance()->count() == 0)
    {
        qDebug() << "[MainWindow]    ...Bestiary is empty, creating a first monster";
        _bestiaryDlg.createNewMonster();
    }
    else
    {
        _bestiaryDlg.setFocus();
        _bestiaryDlg.show();
        _bestiaryDlg.activateWindow();
    }
}

void MainWindow::exportBestiary()
{
    qDebug() << "[MainWindow] Exporting Bestiary...";
    if(!Bestiary::Instance())
        return;

    BestiaryExportDialog dlg(this);
    dlg.exec();
}

void MainWindow::importBestiary()
{
    qDebug() << "[MainWindow] Importing Bestiary...";

    if(!Bestiary::Instance())
        return;

    QString filename = QFileDialog::getOpenFileName(this, QString("Select exported file for import"), QString(), QString("XML files (*.xml)"));
    if((!filename.isNull()) && (!filename.isEmpty()) && (QFile::exists(filename)))
    {
        qDebug() << "[MainWindow] Importing bestiary: " << filename;

        QDomDocument doc("DMHelperBestiaryXML");
        QFile file(filename);
        if(!file.open(QIODevice::ReadOnly))
        {
            qDebug() << "[MainWindow] Opening bestiary import file failed.";
            return;
        }

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        QDomDocument::ParseResult contentResult = doc.setContent(in.readAll());

        file.close();

        if(!contentResult)
        {
            qDebug() << "[MainWindow] Error reading bestiary import XML content at line " << contentResult.errorLine << ", column " << contentResult.errorColumn << ": " << contentResult.errorMessage;
            return;
        }

        QDomElement root = doc.documentElement();
        if((root.isNull()) || (root.tagName() != "root"))
        {
            qDebug() << "[MainWindow] Bestiary import file missing root item";
            return;
        }

        Bestiary::Instance()->inputXML(root, filename);
        openBestiary();

        qDebug() << "[MainWindow] Bestiary import complete.";
    }
}

void MainWindow::writeBestiary()
{
    qDebug() << "[MainWindow] Writing Bestiary...";

    if(!Bestiary::Instance())
    {
        qDebug() << "[MainWindow] Bestiary instance not found, no file written.";
        return;
    }

    if(!_campaign)
    {
        qDebug() << "[MainWindow] No campaign loaded, no reason to write the Bestiary";
        return;
    }

    if(!Bestiary::Instance()->isDirty())
    {
        if(Bestiary::Instance()->isVersionIdentical())
        {
            qDebug() << "[MainWindow] Bestiary has not been changed, no file will be written";
            return;
        }
        else
        {
            qDebug() << "[MainWindow] Bestiary has not been changed, but it is an older version so it will be written anyways...";
        }
    }

    Bestiary::Instance()->writeBestiary(_campaign->getRuleset().getBestiaryFile());
}

void MainWindow::handleBestiaryRead(const QString& bestiaryFileName, bool converted)
{
    if(bestiaryFileName.isEmpty())
    {
        qDebug() << "[MainWindow] Bestiary closed, resetting bestiary dialog";
        _bestiaryDlg.dataChanged();
    }

    qDebug() << "[MainWindow] Bestiary reading completed";

    // Bestiary file seems ok, make a backup
    _options->backupFile(bestiaryFileName, converted ? QString("_converted_%1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd-hh-mm-ss")) : QString());

    // Try to reset the monster to the previously selected one
    if((_campaign) && (!_campaign->getLastMonster().isEmpty()) && (Bestiary::Instance()->exists(_campaign->getLastMonster())))
        _bestiaryDlg.setMonster(_campaign->getLastMonster());
    else
        _bestiaryDlg.setMonster(Bestiary::Instance()->getFirstMonsterClass());
}

void MainWindow::openSpellbook()
{
    qDebug() << "[MainWindow] Opening Spellbook";
    if(!_campaign)
    {
        qDebug() << "[MainWindow] No campaign loaded, ignoring Spellbook button";
        return;
    }

    if(!Spellbook::Instance())
        return;

    if(Spellbook::Instance()->count() == 0)
    {
        qDebug() << "[MainWindow]    ...Spellbook is empty, creating a first spell";
        _spellDlg.createNewSpell();
    }
    else
    {
        _spellDlg.setFocus();
        _spellDlg.show();
        _spellDlg.activateWindow();
    }
}

void MainWindow::exportSpellbook()
{
    // TODO: add import/export for spells
}

void MainWindow::importSpellbook()
{
    // TODO: add import/export for spells
}

void MainWindow::openMapManager()
{
    if(!_options)
        return;

    qDebug() << "[MainWindow] Opening Map Manager";

    MapManagerDialog* dlg = new MapManagerDialog(*_options, this);
    connect(dlg, &MapManagerDialog::createEntryImage, this, &MainWindow::handleCreateMap);
    connect(dlg, &MapManagerDialog::addLayerImage, this, &MainWindow::handleAddMapLayer);

    dlg->setCampaignOpen(_campaign != nullptr);

    dlg->resize(qMax(dlg->width(), width() * 3 / 4), qMax(dlg->height(), height() * 3 / 4));
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->open();
}

void MainWindow::handleCreateMap(const QString& mapFile)
{
    if((!_campaign) || (mapFile.isEmpty()))
        return;

    CampaignObjectBase* currentObject = ui->treeView->currentCampaignObject();
    if(!currentObject)
        return;

    newEncounter(DMHelper::CampaignType_Map, mapFile, currentObject);
}

void MainWindow::handleAddMapLayer(const QString& mapFile)
{
    if((!_campaign) || (mapFile.isEmpty()))
        return;

    EncounterBattle* currentBattle = dynamic_cast<EncounterBattle*>(ui->treeView->currentCampaignObject());
    if((!currentBattle) || (!currentBattle->getBattleDialogModel()))
    {
        DMHMessageBox::warning(this, tr("Add Layer"), tr("Please select a map or battle entry in the campaign tree to add the layer to."));
        return;
    }

    QMimeType mimeType = QMimeDatabase().mimeTypeForFile(mapFile);
    Layer* newLayer = nullptr;

    if(mimeType.isValid() && mimeType.name().startsWith("video/"))
        newLayer = new LayerVideo(QString("Map Video: ") + QFileInfo(mapFile).fileName(), mapFile);
    else
        newLayer = new LayerImage(QString("Map Image: ") + QFileInfo(mapFile).fileName(), mapFile);

    // The new picture goes directly above the topmost picture, so it stays under the grid, tokens and FoW
    LayerScene& layerScene = currentBattle->getBattleDialogModel()->getLayerScene();
    int insertPosition = 0;
    for(int i = 0; i < layerScene.layerCount(); ++i)
    {
        Layer* layer = layerScene.layerAt(i);
        if((layer) &&
           ((layer->getFinalType() == DMHelper::LayerType_Image) ||
            (layer->getFinalType() == DMHelper::LayerType_Video) ||
            (layer->getFinalType() == DMHelper::LayerType_Blank)))
            insertPosition = i + 1;
    }

    if(insertPosition < layerScene.layerCount())
        layerScene.insertLayer(insertPosition, newLayer);
    else
        layerScene.appendLayer(newLayer);

    // Undone in the battle's own history (the battle needn't be shown)
    UndoSupport::push(UndoSupport::getEntryStack(currentBattle), new UndoLayerAttach(&layerScene, newLayer, UndoLayerAttach::Mode_Add));
}

void MainWindow::openAboutDialog()
{
    qDebug() << "[MainWindow] Opening About Box";

    AboutDialog dlg(this);
    dlg.resize(qMax(dlg.width(), width() * 3 / 4), qMax(dlg.height(), height() * 3 / 4));
    dlg.exec();
}

void MainWindow::openHelpDialog()
{
    qDebug() << "[MainWindow] Opening Help Dialog";

    HelpDialog dlg(this);
    connect(&dlg, &HelpDialog::openGettingStarted, this, &MainWindow::openGettingStarted);
    connect(&dlg, &HelpDialog::openUsersGuide, this, &MainWindow::openUsersGuide);
    connect(&dlg, &HelpDialog::openBackupDirectory, this, &MainWindow::openBackupDirectory);
    connect(&dlg, &HelpDialog::openLogsDirectory, this, &MainWindow::openLogsDirectory);
    dlg.exec();
}

void MainWindow::openBackupDirectory()
{
    QString backupPath = _options->getStandardDirectory("backup");
    if(!backupPath.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(backupPath));
}

void MainWindow::openLogsDirectory()
{
    QString logsPath = DMHLogger::getLogDirPath();
    if(!logsPath.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(logsPath));
}

void MainWindow::openRandomMarkets()
{
    RandomMarketDialog dlg(_options->getShopsFileName());
    dlg.exec();
}

void MainWindow::configureGridLock()
{
    ConfigureLockedGridDialog dlg(this);
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
        dlg.resize(primary->availableSize().width() * 3 / 4, primary->availableSize().height() * 2 / 3);

    dlg.setGridScale(_options->getGridLockScale());

    if(dlg.exec() == QDialog::Accepted)
        _options->setGridLockScale(dlg.getGridScale());
}

QDialog* MainWindow::createDialog(QWidget* contents, const QSize& dlgSize)
{
    QDialog* resultDlg = new QDialog(this);
    if(!dlgSize.isNull())
        resultDlg->resize(dlgSize);

    if(contents)
    {
        QVBoxLayout *dlgLayout = new QVBoxLayout;
        dlgLayout->addWidget(contents);
        dlgLayout->setSpacing(3);
        resultDlg->setLayout(dlgLayout);
    }
    else
    {
        qDebug() << "[MainWindow] ERROR: createDialog - contents is null.";
    }

    return resultDlg;
}

void MainWindow::updatePublishCornerButton()
{
    if(!_controlHub)
        return;

    // Publishing is a PLAY action, like the ribbon's publish controls
    PublishButtonProxy* publishControls = _controlHub->getPublishControls();
    const bool checked = (publishControls) && (publishControls->isChecked());
    {
        QSignalBlocker blocker(ui->btnPublishCorner);
        ui->btnPublishCorner->setChecked(checked);
    }
    ui->btnPublishCorner->setIcon(QIcon(QString(checked ? PUBLISH_CORNER_ICON_ON : PUBLISH_CORNER_ICON_OFF)));
    ui->btnPublishCorner->setToolTip(checked ? QString("Unpublish: Stop showing this entry on the Player's Window (Ctrl+P)")
                                             : QString("Publish: Show this entry on the Player's Window (Ctrl+P)"));

    ui->workspace->setCornerButtonAvailable(ui->btnPublishCorner,
                                            (_workspaceMode == DMHelper::WorkspaceMode_Play) && (publishControls) && (publishControls->isPublishEnabled()));
}

void MainWindow::updateInitiativeButtons()
{
    // A pane offers its button only while it shows a battle whose initiative list is collapsed
    auto hasCollapsedInitiative = [](FrameHost* host) {
        BattleFrame* battleFrame = host ? host->getBattleFrame() : nullptr;
        return (battleFrame) &&
               (host->getCurrentFrame() == battleFrame) &&
               (battleFrame->isInitiativePanelCollapsed());
    };

    ui->workspace->setCornerButtonAvailable(ui->btnShowInitiative, (_playController) && (hasCollapsedInitiative(_playController->getCentralHost())));

    // An open initiative list runs along the central pane's right edge with its own buttons (Roll, Next, Top...) at the
    // top: the corner buttons move to its left so they don't cover them
    FrameHost* centralHost = _playController ? _playController->getCentralHost() : nullptr;
    BattleFrame* centralBattle = centralHost ? centralHost->getBattleFrame() : nullptr;
    const bool centralListOpen = (centralBattle) && (centralHost->getCurrentFrame() == centralBattle) &&
                                 (!centralBattle->isInitiativePanelCollapsed());
    ui->workspace->setCornerClearWidget(centralListOpen ? centralBattle->getInitiativePanel() : nullptr);

    if(_stagingPanel)
        _stagingPanel->setInitiativeButtonVisible((_playController) && (hasCollapsedInitiative(_playController->getStagingHost())));
}
