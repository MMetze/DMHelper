#include "optionscontainer.h"
#include "dmconstants.h"
#include "optionsdialog.h"
#include "optionsaccessor.h"
#include "dmversion.h"
#include "tokeneditor.h"
#include "mediamtxconfig.h"
#include "istreamencoder.h"
#include <QDir>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>
#include <QMessageBox>
#include <QFileDialog>
#include <QDebug>
#include <QDomDocument>
#include <QTextStream>
#include "dmhmessagebox.h"

// Data file ownership and update rules: see dev/architecture/data-files.md.
//
// App-owned files are replaced from the shipped copy whenever the app version
// changes (a differing user copy is moved to backup/ first). Every other
// shipped data file is user data and is only ever copied when missing.
static const char* const APP_OWNED_CORE_DATA_PATTERNS[] = { "ruleset.xml", "monster*.xml", "character*.xml", "conditions*.xml", "spell5e.xml", "dmscreen*.xml" };
static const char* const APP_OWNED_UI_DIR = "ui";
static const char* const APP_OWNED_UI_PATTERNS[] = { "*.xml", "*.png", "*.jpg", "*.ui" };
static const char* const BACKUP_DIR = "backup";
static const char* const BACKUP_NAME_FORMAT = "%1_%2_%3.%4"; // base name, tag, timestamp, suffix
static const char* const BACKUP_TIMESTAMP = "yyyyMMddhhmmss";
static constexpr int SHARE_MAX_PORT = 65535;
static const char* const BACKUP_TAG_UNKNOWN_VERSION = "unknown";
static const char* const BACKUP_TAG_VERSION_PREFIX = "v";
static const char* const BACKUP_TAG_UNLOADABLE = "unloadable";
static const char* const BACKUP_TAG_RESET = "reset";
static const char* const DATA_DIRECTORY_PATTERNS[] = { "*.xml", "*.png", "*.jpg", "*.ui" };

// Workspace side panels (campaign tree left, toolbox right)
static constexpr bool DEFAULT_PANEL_ANIMATIONS = true;
static constexpr int DEFAULT_APPEARANCE = DMHelper::Appearance_System;
static constexpr int DEFAULT_LEFT_PANEL_STATE = DMHelper::SidePanelState_Pinned;
static constexpr int DEFAULT_RIGHT_PANEL_STATE = DMHelper::SidePanelState_Collapsed;
static constexpr int DEFAULT_PANEL_OPEN_STATE = DMHelper::SidePanelState_Pinned;
static constexpr int DEFAULT_PANEL_WIDTH = 250;
static constexpr int DEFAULT_STAGING_SIDE = Qt::LeftEdge;
static constexpr qreal DEFAULT_STAGING_WIDTH_FRACTION = 0.5;
static constexpr bool DEFAULT_SHOW_COUNTDOWN = false;
// The first start of each new version up to and including this one turns the countdown timer off
static constexpr int COUNTDOWN_RESET_LAST_MAJOR = 4;
static constexpr int COUNTDOWN_RESET_LAST_MINOR = 0;

// The 3.5e bestiary shipped in an unloadable format before v3.11.1 (K11).
// Bestiaries are user data, so instead of a version refresh an AppData copy
// is retired only if it can't be loaded at all.
static const char* const LEGACY_35E_BESTIARY_FILE = "DMHelperBestiary3-5e.xml";
static const char* const LEGACY_35E_BESTIARY_ROOT = "root";

// TODO: consider copy of MRU functionality

OptionsContainer::OptionsContainer(QMainWindow *parent) :
    QObject(parent),
    _loading(false),
    _bestiaryFileName(),
    _spellbookFileName(),
    _lastSpell(),
    _lastRuleset(),
    _quickReferenceFileName(),
    _calendarFileName(),
    _equipmentFileName(),
    _shopsFileName(),
    _tablesDirectory(),
    _rulesetFileName(),
    _showAnimations(false),
    _autoSave(true),
    _panelAnimations(DEFAULT_PANEL_ANIMATIONS),
    _appearance(DEFAULT_APPEARANCE),
    _leftPanelState(DEFAULT_LEFT_PANEL_STATE),
    _leftPanelOpenState(DEFAULT_PANEL_OPEN_STATE),
    _leftPanelWidth(DEFAULT_PANEL_WIDTH),
    _rightPanelState(DEFAULT_RIGHT_PANEL_STATE),
    _rightPanelOpenState(DEFAULT_PANEL_OPEN_STATE),
    _rightPanelWidth(DEFAULT_PANEL_WIDTH),
    _stagingSide(DEFAULT_STAGING_SIDE),
    _stagingWidthFraction(DEFAULT_STAGING_WIDTH_FRACTION),
    _fontFamily("Trebuchet MS"),
    _fontSize(12),
    _logicalDPI(0.0),
    _pasteRich(false),
    _audioVolume(100),
    _initiativeType(DMHelper::InitiativeType_None),
    _initiativeScale(1.0),
    _combatantTokenType(DMHelper::CombatantTokenType_CharactersAndMonsters),
    _showCountdown(DEFAULT_SHOW_COUNTDOWN),
    _countdownDuration(15),
    _shareHttpPort(MediaMtxConfig::DEFAULT_HTTP_PORT),
    _shareIcePort(MediaMtxConfig::DEFAULT_ICE_PORT),
    _shareInterfaceName(),
    _shareQualityPreset(StreamQualityPreset_1080p),
    _shareBitrateKbps(0),
    _shareFramesPerSecond(StreamEncoderSettings::HIGH_FRAMES_PER_SECOND),
    _shareFirstUseShown(false),
    _shareDebugClock(false),
    _shareAllowViewerPings(true),
    _pointerFile(),
    _selectedIcon(),
    _activeIcon(),
    _combatantFrame(),
    _countdownFrame(),
    _ratioLocked(false),
    _gridLocked(false),
    _gridLockScale(100.0),
    _lastAppVersion(),
    _dataSettingsExist(false),
    _updatesEnabled(false),
    _statisticsAccepted(false),
    _instanceUuid(),
    _lastUpdateDate(),
    _heroForgeToken(),
    _lastMapDirectory(),
    _mapDirectories(),
    _tokenSearchString(),
    _tokenBackgroundFill(false),
    _tokenBackgroundFillColor(Qt::white),
    _tokenTransparent(false),
    _tokenTransparentColor(Qt::white),
    _tokenTransparentLevel(TokenEditor::TRANSPARENT_LEVEL_DEFAULT),
    _tokenMaskApplied(false),
    _tokenMaskFile(),
    _tokenFrameApplied(false),
    _tokenFrameFile(),
#ifdef INCLUDE_NETWORK_SUPPORT
    _networkEnabled(false),
    _urlString(),
    _userName(),
    _savePassword(false),
    _password(), // note: password will not be stored in settings
    _sessionID(),
    _inviteID(),
#endif
    _mruHandler(nullptr)
{
}

OptionsContainer::~OptionsContainer()
{
}

bool OptionsContainer::isLoading() const
{
    return _loading;
}

QString OptionsContainer::getBestiaryFileName() const
{
    return _bestiaryFileName;
}

QString OptionsContainer::getSpellbookFileName() const
{
    return _spellbookFileName;
}

QString OptionsContainer::getQuickReferenceFileName() const
{
    return _quickReferenceFileName;
}

QString OptionsContainer::getCalendarFileName() const
{
    return _calendarFileName;
}

QString OptionsContainer::getEquipmentFileName() const
{
    return _equipmentFileName;
}

QString OptionsContainer::getShopsFileName() const
{
    return _shopsFileName;
}

QString OptionsContainer::getTablesDirectory() const
{
    return _tablesDirectory;
}

QString OptionsContainer::getDefaultRulesetFileName()
{
#ifdef QT_DEBUG
    const QString appRulesetFile = getAppFile(QString("ruleset.xml"));
    if(QFileInfo::exists(appRulesetFile))
        return appRulesetFile;
#endif

    return getStandardFile(QString("ruleset.xml"));
}

QString OptionsContainer::getUserRulesetFileName() const
{
    return _rulesetFileName;
}

QString OptionsContainer::getLastSpell() const
{
    return _lastSpell;
}

QString OptionsContainer::getLastRuleset() const
{
    return _lastRuleset;
}

bool OptionsContainer::getShowAnimations() const
{
    return _showAnimations;
}

bool OptionsContainer::getAutoSave() const
{
    return _autoSave;
}

bool OptionsContainer::getPanelAnimations() const
{
    return _panelAnimations;
}

int OptionsContainer::getAppearance() const
{
    return _appearance;
}

int OptionsContainer::readStoredAppearance()
{
    // Read before the main window exists, so the first window is already drawn in the right colours
    OptionsAccessor settings;
    return settings.value("appearance", QVariant(DEFAULT_APPEARANCE)).toInt();
}

int OptionsContainer::getLeftPanelState() const
{
    return _leftPanelState;
}

int OptionsContainer::getLeftPanelOpenState() const
{
    return _leftPanelOpenState;
}

int OptionsContainer::getLeftPanelWidth() const
{
    return _leftPanelWidth;
}

int OptionsContainer::getRightPanelState() const
{
    return _rightPanelState;
}

int OptionsContainer::getRightPanelOpenState() const
{
    return _rightPanelOpenState;
}

int OptionsContainer::getRightPanelWidth() const
{
    return _rightPanelWidth;
}

int OptionsContainer::getStagingSide() const
{
    return _stagingSide;
}

qreal OptionsContainer::getStagingWidthFraction() const
{
    return _stagingWidthFraction;
}

QString OptionsContainer::getFontFamily() const
{
    return _fontFamily;
}

int OptionsContainer::getFontSize() const
{
    return _fontSize;
}

qreal OptionsContainer::getLogicalDPI() const
{
    return _logicalDPI;
}

bool OptionsContainer::getPasteRich() const
{
    return _pasteRich;
}

int OptionsContainer::getAudioVolume() const
{
    return _audioVolume;
}

int OptionsContainer::getInitiativeType() const
{
    return _initiativeType;
}

qreal OptionsContainer::getInitiativeScale() const
{
    return _initiativeScale;
}

int OptionsContainer::getCombatantTokenType() const
{
    return _combatantTokenType;
}

bool OptionsContainer::getShowCountdown() const
{
    return _showCountdown;
}

int OptionsContainer::getCountdownDuration() const
{
    return _countdownDuration;
}

int OptionsContainer::getShareHttpPort() const
{
    return _shareHttpPort;
}

int OptionsContainer::getShareIcePort() const
{
    return _shareIcePort;
}

QString OptionsContainer::getShareInterfaceName() const
{
    return _shareInterfaceName;
}

int OptionsContainer::getShareQualityPreset() const
{
    return _shareQualityPreset;
}

int OptionsContainer::getShareBitrateKbps() const
{
    return _shareBitrateKbps;
}

int OptionsContainer::getShareFramesPerSecond() const
{
    return _shareFramesPerSecond;
}

bool OptionsContainer::getShareFirstUseShown() const
{
    return _shareFirstUseShown;
}

bool OptionsContainer::getShareAllowViewerPings() const
{
    return _shareAllowViewerPings;
}

bool OptionsContainer::getShareDebugClock() const
{
    return _shareDebugClock;
}

QString OptionsContainer::getPointerFile() const
{
    return _pointerFile;
}

QString OptionsContainer::getSelectedIcon() const
{
    return _selectedIcon;
}

QString OptionsContainer::getActiveIcon() const
{
    return _activeIcon;
}

QString OptionsContainer::getCombatantFrame() const
{
    return _combatantFrame;
}

QString OptionsContainer::getCountdownFrame() const
{
    return _countdownFrame;
}

bool OptionsContainer::getRatioLocked() const
{
    return _ratioLocked;
}

bool OptionsContainer::getGridLocked() const
{
    return _gridLocked;
}

qreal OptionsContainer::getGridLockScale() const
{
    return _gridLockScale;
}

QString OptionsContainer::getLastAppVersion() const
{
    return _lastAppVersion;
}

bool OptionsContainer::doDataSettingsExist() const
{
    return _dataSettingsExist;
}

bool OptionsContainer::isUpdatesEnabled() const
{
    return _updatesEnabled;
}

bool OptionsContainer::isStatisticsAccepted() const
{
    return _statisticsAccepted;
}

QUuid OptionsContainer::getInstanceUuid()
{
    if(!_statisticsAccepted)
        return QUuid();

    if(_instanceUuid.isNull())
        _instanceUuid = QUuid::createUuid();

    return _instanceUuid;
}

QString OptionsContainer::getInstanceUuidStr()
{
    return getInstanceUuid().toString();
}

QDate OptionsContainer::getLastUpdateCheck() const
{
    return _lastUpdateDate;
}

QString OptionsContainer::getHeroForgeToken() const
{
    return _heroForgeToken;
}

QString OptionsContainer::getLastMapDirectory() const
{
    return _lastMapDirectory;
}

QStringList OptionsContainer::getMapDirectories() const
{
    return _mapDirectories;
}

QString OptionsContainer::getTokenSearchString() const
{
    return _tokenSearchString;
}

bool OptionsContainer::getTokenBackgroundFill() const
{
    return _tokenBackgroundFill;
}

QColor OptionsContainer::getTokenBackgroundFillColor() const
{
    return _tokenBackgroundFillColor;
}

bool OptionsContainer::getTokenTransparent() const
{
    return _tokenTransparent;
}

QColor OptionsContainer::getTokenTransparentColor() const
{
    return _tokenTransparentColor;
}

int OptionsContainer::getTokenTransparentLevel() const
{
    return _tokenTransparentLevel;
}

bool OptionsContainer::getTokenMaskApplied() const
{
    return _tokenMaskApplied;
}

QString OptionsContainer::getTokenMaskFile() const
{
    return _tokenMaskFile;
}

bool OptionsContainer::getTokenFrameApplied() const
{
    return _tokenFrameApplied;
}

QString OptionsContainer::getTokenFrameFile() const
{
    return _tokenFrameFile;
}

#ifdef INCLUDE_NETWORK_SUPPORT

bool OptionsContainer::getNetworkEnabled() const
{
    return _networkEnabled;
}

QString OptionsContainer::getURLString() const
{
    return _urlString;
}

QString OptionsContainer::getUserName() const
{
    return _userName;
}

bool OptionsContainer::getSavePassword() const
{
    return _savePassword;
}

QString OptionsContainer::getPassword() const
{
    return _password;
}

QString OptionsContainer::getSessionID() const
{
    return _sessionID;
}

QString OptionsContainer::getInviteID() const
{
    return _inviteID;
}

#endif //INCLUDE_NETWORK_SUPPORT

MRUHandler* OptionsContainer::getMRUHandler() const
{
    return _mruHandler;
}

void OptionsContainer::setMRUHandler(MRUHandler* mruHandler)
{
    mruHandler->setParent(this);
    _mruHandler = mruHandler;
}

void OptionsContainer::editSettings(Campaign* currentCampaign)
{
    OptionsContainer* editCopyContainer = new OptionsContainer(getMainWindow());
    MRUHandler* editCopyMRUHandler = new MRUHandler(nullptr, 0);
    editCopyContainer->setMRUHandler(editCopyMRUHandler);
    editCopyContainer->copy(this);

    _fontChanged = false;
    connect(editCopyContainer, &OptionsContainer::fontFamilyChanged, this, &OptionsContainer::registerFontChange);
    connect(editCopyContainer, &OptionsContainer::fontSizeChanged, this, &OptionsContainer::registerFontChange);

    OptionsDialog dlg(editCopyContainer, currentCampaign);
    QScreen* primary = QGuiApplication::primaryScreen();
    if(primary)
    {
        QSize screenSize = primary->availableSize();
        dlg.resize(screenSize.width() * 2 / 3, screenSize.height() * 4 / 5);
    }

    if(dlg.exec() == QDialog::Accepted)
    {
        if(_fontChanged)
            DMHMessageBox::information(nullptr, QString("Font Changed"), QString("Changes made in the font used by the DMHelper will only be applied when then application is restarted."));

        copy(editCopyContainer);
        dlg.applyCampaignChanges();
    }

    delete editCopyContainer;
}

void OptionsContainer::readSettings()
{
    OptionsAccessor settings;

    setLoading(settings.value("loading", false).toBool());

    // Read first: refreshing app-owned data files below depends on it
    _lastAppVersion = settings.value("lastAppVersion").toString();
    const bool versionChanged = (_lastAppVersion != getCurrentAppVersion());

    QMainWindow* mainWindow = getMainWindow();
    if(mainWindow)
    {
        mainWindow->restoreGeometry(settings.value("geometry").toByteArray());
        mainWindow->restoreState(settings.value("windowState").toByteArray());
        qDebug() << "[OptionsContainer] Restoring window geometry and state to: " << mainWindow->frameGeometry();
    }

    // Note: password will not be stored in settings
    bool bestiaryExists = true;
    setBestiaryFileName(getSettingsFile(settings, QString("bestiary"), QString("DMHelperBestiary.xml"), &bestiaryExists));
    if((!settings.contains(QString("bestiary"))) || (!bestiaryExists))
        getDataDirectory(QString("Images"));

    bool spellbookExists = true;
    setSpellbookFileName(getSettingsFile(settings, QString("spellbook"), QString("spellbook.xml"), &spellbookExists));
    if((!settings.contains(QString("spellbook"))) || (!spellbookExists))
        getDataDirectory(QString("Images"));
    setLastSpell(settings.value("lastSpell", "").toString());

    setLastRuleset(settings.value("lastRuleset", "").toString());

    setQuickReferenceFileName(getSettingsFile(settings, QString("quickReference"), QString("quickref_data.xml")));
    setCalendarFileName(getSettingsFile(settings, QString("calendar"), QString("calendar.xml")));
    setEquipmentFileName(getSettingsFile(settings, QString("equipment"), QString("equipment.xml")));
    setShopsFileName(getSettingsFile(settings, QString("shops"), QString("shops.xml")));

    //setTablesDirectory(settings.value("tables", getTablesDirectory()).toString());
    setTablesDirectory(getSettingsDirectory(settings, QString("tables"), QString("tables")));

    // App-owned: ruleset.xml, templates, conditions and ui/ (refreshed on a new version)
    refreshAppOwnedData(versionChanged);
    QString settingsRulesetFile = settings.value(QString("ruleset"), QVariant()).toString();
    setRulesetFileName(settingsRulesetFile);

    // User data: bestiaries are only copied when missing
    retireUnloadableCoreData(QString::fromLatin1(LEGACY_35E_BESTIARY_FILE), QString::fromLatin1(LEGACY_35E_BESTIARY_ROOT));
    copyCoreData(QString("DMHelperBestiary"));

    setShowAnimations(settings.value("showAnimations", QVariant(false)).toBool());
    setAutoSave(settings.value("autoSave", QVariant(true)).toBool());
    setPanelAnimations(settings.value("panelAnimations", QVariant(DEFAULT_PANEL_ANIMATIONS)).toBool());
    setAppearance(settings.value("appearance", QVariant(DEFAULT_APPEARANCE)).toInt());
    setLeftPanelLayout(settings.value("leftPanelState", QVariant(DEFAULT_LEFT_PANEL_STATE)).toInt(),
                       settings.value("leftPanelOpenState", QVariant(DEFAULT_PANEL_OPEN_STATE)).toInt(),
                       settings.value("leftPanelWidth", QVariant(DEFAULT_PANEL_WIDTH)).toInt());
    setRightPanelLayout(settings.value("rightPanelState", QVariant(DEFAULT_RIGHT_PANEL_STATE)).toInt(),
                        settings.value("rightPanelOpenState", QVariant(DEFAULT_PANEL_OPEN_STATE)).toInt(),
                        settings.value("rightPanelWidth", QVariant(DEFAULT_PANEL_WIDTH)).toInt());
    setStagingLayout(settings.value("stagingSide", QVariant(DEFAULT_STAGING_SIDE)).toInt(),
                     settings.value("stagingWidthFraction", QVariant(DEFAULT_STAGING_WIDTH_FRACTION)).toReal());
    setFontFamily(settings.value("fontFamily", "Trebuchet MS").toString());

    //12*96/72 = 16 Pixels
    //10*96/72 = 13 Pixels
    // 8*96/72 = 10 Pixels
    int defaultFontSize = 10;
    if(_logicalDPI > 0)
        defaultFontSize = (20*72)/_logicalDPI;
    setFontSize(settings.value("fontSize", QVariant(defaultFontSize)).toInt());
    setPasteRich(settings.value("pasteRich", QVariant(false)).toBool());
    setAudioVolume(settings.value("audioVolume", QVariant(100)).toInt());
    if(settings.contains("initiativeType"))
        setInitiativeType(settings.value("initiativeType", QVariant(0)).toInt());
    else
        setInitiativeType(settings.value("showOnDeck", QVariant(true)).toBool() ? DMHelper::InitiativeType_ImageName : DMHelper::InitiativeType_None);
    setInitiativeScale(settings.value("initiativeScale", QVariant(1.0)).toReal());
    setCombatantTokenType(settings.value("combatantTokenType", QVariant(DMHelper::CombatantTokenType_CharactersAndMonsters)).toInt());
    // The countdown timer is off by default. The first start of a new version up to COUNTDOWN_RESET_LAST_VERSION turns
    // it off once, also for users who had it on; they can turn it on again in the options.
    if((versionChanged) && (isCurrentVersionUpTo(COUNTDOWN_RESET_LAST_MAJOR, COUNTDOWN_RESET_LAST_MINOR)))
        setShowCountdown(DEFAULT_SHOW_COUNTDOWN);
    else
        setShowCountdown(settings.value("showCountdown", QVariant(DEFAULT_SHOW_COUNTDOWN)).toBool());
    setCountdownDuration(settings.value("countdownDuration", QVariant(15)).toInt());
    setShareHttpPort(settings.value("shareHttpPort", QVariant(MediaMtxConfig::DEFAULT_HTTP_PORT)).toInt());
    setShareIcePort(settings.value("shareIcePort", QVariant(MediaMtxConfig::DEFAULT_ICE_PORT)).toInt());
    setShareInterfaceName(settings.value("shareInterfaceName", QString()).toString());
    setShareQualityPreset(settings.value("shareQualityPreset", QVariant(StreamQualityPreset_1080p)).toInt());
    setShareBitrateKbps(settings.value("shareBitrateKbps", QVariant(0)).toInt());
    setShareFramesPerSecond(settings.value("shareFramesPerSecond", QVariant(StreamEncoderSettings::HIGH_FRAMES_PER_SECOND)).toInt());
    setShareFirstUseShown(settings.value("shareFirstUseShown", QVariant(false)).toBool());
    setShareDebugClock(settings.value("shareDebugClock", QVariant(false)).toBool());
    setShareAllowViewerPings(settings.value("shareAllowViewerPings", QVariant(true)).toBool());
    setPointerFileName(settings.value("pointerFile").toString());
    setSelectedIcon(settings.value("selectedIcon").toString());
    setActiveIcon(settings.value("activeIcon").toString());
    setCombatantFrame(settings.value("combatantFrame").toString());
    setCountdownFrame(settings.value("countdownFrame").toString());
    setRatioLocked(settings.value("ratioLocked", QVariant(false)).toBool());
    setGridLocked(settings.value("gridLocked", QVariant(false)).toBool());
    setGridLockScale(settings.value("gridLockScale", QVariant(0.0)).toReal());

    _dataSettingsExist = (settings.contains("updatesEnabled") || settings.contains("statisticsAccepted"));
    if(_dataSettingsExist)
    {
        setUpdatesEnabled(settings.value("updatesEnabled", QVariant(false)).toBool());
        setStatisticsAccepted(settings.value("statisticsAccepted", QVariant(false)).toBool());
        setLastUpdateDate(settings.value("lastUpdateCheck", "").toDate());
    }

    setHeroForgeToken(settings.value("heroforgeToken").toString());
    setLastMapDirectory(settings.value("lastMapDirectory").toString());

    // Load map directories list; migrate from single lastMapDirectory if list is empty
    QStringList mapDirs = settings.value("mapDirectories").toStringList();
    if(mapDirs.isEmpty() && !_lastMapDirectory.isEmpty())
        mapDirs.append(_lastMapDirectory);
    setMapDirectories(mapDirs);

    setTokenSearchString(settings.value("tokenSearchString", QVariant(QString("dnd 5e"))).toString());
    setTokenFrameFile(getSettingsFile(settings, QString("tokenFrame"), QString("dmh_default_frame.png")));
    setTokenMaskFile(getSettingsFile(settings, QString("tokenMask"), QString("dmh_default_mask.png")));

    QString uuidString = settings.value("instanceUuid").toString();
    if(uuidString.isEmpty())
        _instanceUuid = QUuid();
    else
        _instanceUuid = QUuid::fromString(uuidString);

#ifdef INCLUDE_NETWORK_SUPPORT
    setNetworkEnabled(settings.value("networkEnabled", QVariant(false)).toBool());
    setURLString(settings.value("url", "").toString());
    setUserName(settings.value("username", "").toString());
    setSavePassword(settings.value("savePassword", QVariant(false)).toBool());
    setPassword(settings.value("password", "").toString());
    setSessionID(settings.value("sessionID", "").toString());
    setInviteID(settings.value("inviteID", "").toString());
#endif

    if(_mruHandler)
        _mruHandler->readMRUFromSettings(settings);
}

void OptionsContainer::writeSettings()
{
    OptionsAccessor settings;

    QMainWindow* mainWindow = getMainWindow();
    if(mainWindow)
    {
        qDebug() << "[OptionsContainer] Storing window geometry and state: " << mainWindow->frameGeometry();
        settings.setValue("geometry", mainWindow->saveGeometry());
        settings.setValue("windowState", mainWindow->saveState());
    }

    // Note: password will not be stored in settings
    settings.setValue("bestiary", getBestiaryFileName());
    settings.setValue("spellbook", getSpellbookFileName());
    settings.setValue("lastSpell", getLastSpell());
    settings.setValue("lastRuleset", getLastRuleset());
    settings.setValue("quickReference", getQuickReferenceFileName());
    settings.setValue("calendar", getCalendarFileName());
    settings.setValue("equipment", getEquipmentFileName());
    settings.setValue("shops", getShopsFileName());
    settings.setValue("tables", getTablesDirectory());
    settings.setValue("ruleset", getUserRulesetFileName());
    settings.setValue("showAnimations", getShowAnimations());
    settings.setValue("autoSave", getAutoSave());
    settings.setValue("panelAnimations", getPanelAnimations());
    settings.setValue("appearance", getAppearance());
    settings.setValue("leftPanelState", getLeftPanelState());
    settings.setValue("leftPanelOpenState", getLeftPanelOpenState());
    settings.setValue("leftPanelWidth", getLeftPanelWidth());
    settings.setValue("rightPanelState", getRightPanelState());
    settings.setValue("rightPanelOpenState", getRightPanelOpenState());
    settings.setValue("rightPanelWidth", getRightPanelWidth());
    settings.setValue("stagingSide", getStagingSide());
    settings.setValue("stagingWidthFraction", getStagingWidthFraction());
    settings.setValue("fontFamily", getFontFamily());
    settings.setValue("fontSize", getFontSize());
    settings.setValue("pasteRich", getPasteRich());
    settings.setValue("audioVolume", getAudioVolume());
    settings.setValue("initiativeType", getInitiativeType());
    settings.setValue("initiativeScale", getInitiativeScale());
    settings.setValue("combatantTokenType", getCombatantTokenType());
    settings.setValue("showCountdown", getShowCountdown());
    settings.setValue("countdownDuration", getCountdownDuration());
    settings.setValue("shareHttpPort", getShareHttpPort());
    settings.setValue("shareIcePort", getShareIcePort());
    settings.setValue("shareInterfaceName", getShareInterfaceName());
    settings.setValue("shareQualityPreset", getShareQualityPreset());
    settings.setValue("shareBitrateKbps", getShareBitrateKbps());
    settings.setValue("shareFramesPerSecond", getShareFramesPerSecond());
    settings.setValue("shareFirstUseShown", getShareFirstUseShown());
    settings.setValue("shareDebugClock", getShareDebugClock());
    settings.setValue("shareAllowViewerPings", getShareAllowViewerPings());
    settings.setValue("pointerFile", getPointerFile());
    settings.setValue("selectedIcon", getSelectedIcon());
    settings.setValue("activeIcon", getActiveIcon());
    settings.setValue("combatantFrame", getCombatantFrame());
    settings.setValue("countdownFrame", getCountdownFrame());
    settings.setValue("ratioLocked", getRatioLocked());
    settings.setValue("gridLocked", getGridLocked());
    settings.setValue("gridLockScale", getGridLockScale());

    settings.setValue("lastAppVersion", getCurrentAppVersion());

    if(_dataSettingsExist)
    {
        settings.setValue("updatesEnabled", isUpdatesEnabled());
        settings.setValue("statisticsAccepted", isStatisticsAccepted());

        if((!_instanceUuid.isNull()) && (_statisticsAccepted))
            settings.setValue("instanceUuid", _instanceUuid.toString());
        else
            settings.setValue("instanceUuid", QUuid().toString());

        if(isUpdatesEnabled())
            settings.setValue("lastUpdateCheck", _lastUpdateDate);
    }

    if(_heroForgeToken.isEmpty())
        settings.remove("heroforgeToken");
    else
        settings.setValue("heroforgeToken", _heroForgeToken);

    if(_lastMapDirectory.isEmpty())
        settings.remove("lastMapDirectory");
    else
        settings.setValue("lastMapDirectory", _lastMapDirectory);

    if(_mapDirectories.isEmpty())
        settings.remove("mapDirectories");
    else
        settings.setValue("mapDirectories", _mapDirectories);

    settings.setValue("tokenSearchString", getTokenSearchString());
    if(_tokenFrameFile.isEmpty())
        settings.remove("tokenFrame");
    else
        settings.setValue("tokenFrame", getTokenFrameFile());
    if(_tokenMaskFile.isEmpty())
        settings.remove("tokenMask");
    else
        settings.setValue("tokenMask", getTokenMaskFile());


#ifdef INCLUDE_NETWORK_SUPPORT
    settings.setValue("networkEnabled", getNetworkEnabled());
    settings.setValue("url", getURLString());
    settings.setValue("username", getUserName());
    settings.setValue("savePassword", getSavePassword());
    if(getSavePassword())
        settings.setValue("password", getPassword());
    settings.setValue("sessionID", getSessionID());
    settings.setValue("inviteID", getInviteID());
#endif

    if(_mruHandler)
    {
        _mruHandler->writeMRUToSettings(settings);
    }

    cleanupLegacy(settings);
}

void OptionsContainer::setLoading(bool loading)
{
    if(_loading == loading)
        return;

    OptionsAccessor settings;
    _loading = loading;
    settings.setValue("loading", _loading);
}

void OptionsContainer::setBestiaryFileName(const QString& filename)
{
    if(_bestiaryFileName != filename)
    {
        _bestiaryFileName = filename;
        qDebug() << "[OptionsContainer] Bestiary filename set to: " << filename;
        emit bestiaryFileNameChanged();
    }
}

void OptionsContainer::setSpellbookFileName(const QString& filename)
{
    if(_spellbookFileName != filename)
    {
        _spellbookFileName = filename;
        qDebug() << "[OptionsContainer] Spellbook filename set to: " << filename;
        emit spellbookFileNameChanged();
    }
}

void OptionsContainer::setQuickReferenceFileName(const QString& filename)
{
    if(_quickReferenceFileName!= filename)
    {
        _quickReferenceFileName = filename;
        qDebug() << "[OptionsContainer] Quick Reference filename set to: " << filename;
        emit quickReferenceFileNameChanged(filename);
    }
}

void OptionsContainer::setCalendarFileName(const QString& filename)
{
    if(_calendarFileName != filename)
    {
        _calendarFileName = filename;
        qDebug() << "[OptionsContainer] Calendar filename set to: " << filename;
        emit calendarFileNameChanged(filename);
    }
}

void OptionsContainer::setEquipmentFileName(const QString& filename)
{
    if(_equipmentFileName != filename)
    {
        _equipmentFileName = filename;
        qDebug() << "[OptionsContainer] Equipment filename set to: " << filename;
        emit equipmentFileNameChanged(filename);
    }
}

void OptionsContainer::setShopsFileName(const QString& filename)
{
    if(_shopsFileName != filename)
    {
        _shopsFileName = filename;
        qDebug() << "[OptionsContainer] Shops filename set to: " << filename;
        emit shopsFileNameChanged(filename);
    }
}

QString OptionsContainer::getSettingsFile(OptionsAccessor& settings, const QString& key, const QString& defaultFilename, bool* exists)
{
    QString result = settings.value(key, QVariant()).toString();

    if(result == QString("./bestiary/DMHelperBestiary.xml"))
    {
        qDebug() << "[OptionsContainer] WARNING: old style relative path found for bestiary. Asking user for how to proceed...";
        QMessageBox::StandardButton response = DMHMessageBox::warning(nullptr,
                                                                    QString("Invalid bestiary path"),
                                                                    QString("Older versions of the DMHelper had a bad choice of location for the bestiary. The file itself is fine, but sometimes the application would get confused where the file is actually located.") + QChar::LineFeed + QChar::LineFeed + QString("Would you like to point the DMHelper at the right location of your Bestiary file now?") + QChar::LineFeed + QChar::LineFeed + QString("If you answer No, it will create a new default bestiary in the ""right"" location for your system."),
                                                                    QMessageBox::Yes | QMessageBox::No);
        if(response == QMessageBox::Yes)
        {
            result = QFileDialog::getOpenFileName(nullptr, QString("Select Bestiary File..."), QString(), QString("XML files (*.xml)"));
            qDebug() << "[OptionsContainer] WARNING: ... user selected file: " << result;
        }
        else
        {
            result = QString();
            qDebug() << "[OptionsContainer] WARNING: ... user does not want to locate their Bestiary, default bestiary will be created";
        }
    }

    // A stored path to the standard data folder whose file has gone missing is treated like no setting: the shipped
    // copy is installed again (copy if missing). A missing file elsewhere is the user's own choice and is kept.
    if((!result.isEmpty()) && (!QFileInfo::exists(result)))
    {
        QString standardFile = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QString("/") + defaultFilename;
        if(QFileInfo(result).absoluteFilePath() == QFileInfo(standardFile).absoluteFilePath())
        {
            qDebug() << "[OptionsContainer] WARNING: standard data file missing, installing the shipped copy: " << result;
            result.clear();
        }
    }

    if(!result.isEmpty())
    {
        if(exists)
            *exists = true;
        return result;
    }
    else
    {
        return getStandardFile(defaultFilename, exists);
    }
}

QString OptionsContainer::getStandardFile(const QString& defaultFilename, bool* exists)
{
    QString standardPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString standardFile = standardPath + QString("/") + defaultFilename;
    if(QFileInfo::exists(standardFile))
    {
        if(exists)
            *exists = true;
        qDebug() << "[OptionsContainer] Standard File found: " << standardFile;
        return standardFile;
    }

    QString appFile = getAppFile(defaultFilename);

    QDir().mkpath(standardPath);
    QDir().mkpath(standardPath + QString("/ui"));

    if(exists)
        *exists = false;

    if(QFile::copy(appFile, standardFile))
    {
        qDebug() << "[OptionsContainer] Standard default file copied from " << appFile << QString(" to ") << standardFile;
        return standardFile;
    }
    else
    {
        qDebug() << "[OptionsContainer] ERROR: Standard default file copy failed from " << appFile << QString(" to ") << standardFile;
        return QString();
    }
}

void OptionsContainer::setTablesDirectory(const QString& directory)
{
    if(_tablesDirectory != directory)
    {
        _tablesDirectory = directory;
        qDebug() << "[OptionsContainer] Tables directory set to: " << directory;
        emit tablesDirectoryChanged();
    }
}

void OptionsContainer::setRulesetFileName(const QString& filename)
{
    if(_rulesetFileName == filename)
        return;

    QFileInfo newRulesetFile(filename);
    QFileInfo defaultRulesetFile(getDefaultRulesetFileName());

    QString newRulesetFileCanonicalPath = newRulesetFile.canonicalFilePath();
    QString defaultRulesetFileCanonicalPath = defaultRulesetFile.canonicalFilePath();

    if((!newRulesetFileCanonicalPath.isEmpty()) && (newRulesetFileCanonicalPath == defaultRulesetFileCanonicalPath))
    {
        qDebug() << "[OptionsContainer] Custom ruleset file being set to default ruleset, no need to duplicate: " << filename;
        if(_rulesetFileName.isEmpty())
            return;

        _rulesetFileName = QString();
    }
    else
    {
        _rulesetFileName = filename;
    }

    qDebug() << "[OptionsContainer] Custom ruleset file set to: " << _rulesetFileName;
    emit rulesetFileNameChanged(_rulesetFileName);
}

QString OptionsContainer::getSettingsDirectory(OptionsAccessor& settings, const QString& key, const QString& defaultDir)
{
    QString result = settings.value(key, QVariant()).toString();
    if(!result.isEmpty())
        return result;
    else
        return getDataDirectory(defaultDir);
}

QString OptionsContainer::getDataDirectory(const QString& defaultDir, bool overwrite)
{
    QString standardPath = getStandardDirectory(defaultDir);
    QDir standardDir(standardPath);
    if(!standardDir.exists())
    {
        qDebug() << "[OptionsContainer] ERROR: Data directory NOT FOUND: " << standardPath;
        return QString();
    }

    QString applicationPath = QCoreApplication::applicationDirPath();
    QDir fileDirPath(applicationPath);
#ifdef Q_OS_MAC
    fileDirPath.cdUp();
    if(!fileDirPath.cd(QString("Resources/") + defaultDir))
        return QString();
#else
    if(!fileDirPath.cd(QString("resources/") + defaultDir))
        return QString();
#endif

    QStringList filters;
    for(const char* pattern : DATA_DIRECTORY_PATTERNS)
        filters << QString::fromLatin1(pattern);

    // Copy-if-missing (user data: tables, Images). Only an explicit reset (Options > Reset File Locations)
    // replaces existing files, and then any differing user copy is moved to backup/<dir> first (K22).
    // App-owned ui/ files are refreshed by refreshAppOwnedData instead.
    const QString backupPath = QDir(getStandardDirectory(QString::fromLatin1(BACKUP_DIR))).filePath(defaultDir);
    installAppFiles(fileDirPath, filters, standardDir, overwrite, backupPath, getResetBackupTag());

    qDebug() << "[OptionsContainer] Data Directory identified: " << standardPath;
    return standardPath;
}

void OptionsContainer::copyCoreData(const QString& fileRoot, bool overwrite)
{
    QString standardPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir standardDir(standardPath);
    if(!standardDir.exists())
    {
        qDebug() << "[OptionsContainer] Creating standard directory: " << standardPath;
        QDir().mkpath(standardPath);

        if(!standardDir.exists())
        {
            qDebug() << "[OptionsContainer] ERROR: Standard directory creation failed! " << standardPath;
            return;
        }

        qDebug() << "[OptionsContainer] Standard directory created.";
    }

    QString applicationPath = QCoreApplication::applicationDirPath();
    QDir fileDirPath(applicationPath);
#ifdef Q_OS_MAC
    fileDirPath.cdUp();
    if(!fileDirPath.cd(QString("Resources/")))
    {
        qDebug() << "[OptionsContainer] ERROR: Resources directory NOT FOUND: " << fileDirPath.absolutePath();
        return;
    }
#else
    if(!fileDirPath.cd(QString("resources/")))
    {
        qDebug() << "[OptionsContainer] ERROR: Resources directory NOT FOUND: " << fileDirPath.absolutePath();
        return;
    }
#endif

    // Copy-if-missing; an explicit reset replaces existing files, backing up any differing user copy first (K22)
    installAppFiles(fileDirPath, QStringList(fileRoot + QString("*.xml")), standardDir, overwrite,
                    getStandardDirectory(QString::fromLatin1(BACKUP_DIR)), getResetBackupTag());
}

void OptionsContainer::retireUnloadableCoreData(const QString& filename, const QString& expectedRootTag)
{
    const QString standardPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString userFile = QDir(standardPath).filePath(filename);
    if(!QFile::exists(userFile))
        return;

    // Only retire the user's copy if a shipped replacement is there to take its place
    if(!QFile::exists(getAppFile(filename)))
        return;

    // Read it the way the loaders do (UTF-8 text stream); any file that loads is left alone
    QFile file(userFile);
    if(!file.open(QIODevice::ReadOnly))
        return;
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QDomDocument doc;
    const QDomDocument::ParseResult parseResult = doc.setContent(in.readAll());
    file.close();
    if((parseResult) && (doc.documentElement().tagName() == expectedRootTag))
        return;

    const QString backupPath = getStandardDirectory(QString::fromLatin1(BACKUP_DIR));
    if(backupPath.isEmpty())
    {
        qDebug() << "[OptionsContainer] ERROR: No backup directory, unloadable core data file left in place: " << userFile;
        return;
    }

    // Replace (with backup) rather than remove, so copyCoreData can't be blocked by a failed move
    installAppFile(getAppFile(filename), userFile, true, backupPath, QString::fromLatin1(BACKUP_TAG_UNLOADABLE));
}

bool OptionsContainer::isCurrentVersionUpTo(int major, int minor)
{
    return (DMHelper::DMHELPER_MAJOR_VERSION < major) ||
           ((DMHelper::DMHELPER_MAJOR_VERSION == major) && (DMHelper::DMHELPER_MINOR_VERSION <= minor));
}

QString OptionsContainer::getCurrentAppVersion()
{
    return QString("%1.%2.%3").arg(DMHelper::DMHELPER_MAJOR_VERSION)
                              .arg(DMHelper::DMHELPER_MINOR_VERSION)
                              .arg(DMHelper::DMHELPER_ENGINEERING_VERSION);
}

bool OptionsContainer::installAppFile(const QString& sourceFile, const QString& destinationFile, bool replace, const QString& backupDirectory, const QString& backupTag)
{
    if(!QFile::exists(sourceFile))
        return false;

    if(QFile::exists(destinationFile))
    {
        if(!replace)
            return true;

        QFile source(sourceFile);
        QFile destination(destinationFile);
        if((!source.open(QIODevice::ReadOnly)) || (!destination.open(QIODevice::ReadOnly)))
        {
            qDebug() << "[OptionsContainer] ERROR: Unable to compare app file with the user copy, left in place: " << destinationFile;
            return false;
        }
        const bool identical = (source.readAll() == destination.readAll());
        source.close();
        destination.close();
        if(identical)
            return true;

        // Never discard a user copy: if it can't be backed up, leave it in place
        if((backupDirectory.isEmpty()) || (!QDir().mkpath(backupDirectory)))
        {
            qDebug() << "[OptionsContainer] ERROR: No backup directory, user copy left in place: " << destinationFile;
            return false;
        }

        const QFileInfo destinationInfo(destinationFile);
        const QString backupName = QString::fromLatin1(BACKUP_NAME_FORMAT).arg(destinationInfo.completeBaseName(),
                                                                               backupTag,
                                                                               QDateTime::currentDateTime().toString(QString::fromLatin1(BACKUP_TIMESTAMP)),
                                                                               destinationInfo.suffix());
        const QString backupFile = QDir(backupDirectory).filePath(backupName);
        if(!QFile::rename(destinationFile, backupFile))
        {
            qDebug() << "[OptionsContainer] ERROR: Unable to move the user copy to backup, left in place: " << destinationFile;
            return false;
        }
        qDebug() << "[OptionsContainer] User copy moved to backup before replacing with the app version: " << destinationFile << " -> " << backupFile;
    }
    else
    {
        QDir().mkpath(QFileInfo(destinationFile).absolutePath());
    }

    if(!QFile::copy(sourceFile, destinationFile))
    {
        qDebug() << "[OptionsContainer] ERROR: Unable to install app file: " << sourceFile << " -> " << destinationFile;
        return false;
    }

    // Shipped files can be read-only (e.g. inside a macOS bundle); the user copy must stay writable
    QFile::setPermissions(destinationFile, QFile::permissions(destinationFile) | QFileDevice::WriteOwner);
    qDebug() << "[OptionsContainer] App file installed: " << sourceFile << " -> " << destinationFile;
    return true;
}

int OptionsContainer::installAppFiles(const QDir& sourceDir, const QStringList& patterns, const QDir& destinationDir, bool replace, const QString& backupDirectory, const QString& backupTag)
{
    int failures = 0;
    const QStringList fileEntries = sourceDir.entryList(patterns, QDir::Files);
    for(const QString& fileName : fileEntries)
    {
        if(!installAppFile(sourceDir.filePath(fileName), destinationDir.filePath(fileName), replace, backupDirectory, backupTag))
            ++failures;
    }
    return failures;
}

QString OptionsContainer::getResetBackupTag()
{
    return QString::fromLatin1(BACKUP_TAG_RESET);
}

void OptionsContainer::refreshAppOwnedData(bool versionChanged)
{
    const QString standardPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QDir standardDir(standardPath);
    const QDir appDir(QFileInfo(getAppFile(QString::fromLatin1(APP_OWNED_CORE_DATA_PATTERNS[0]))).absolutePath());
    const QString backupPath = QDir(standardPath).filePath(QString::fromLatin1(BACKUP_DIR));
    const QString backupTag = QString::fromLatin1(BACKUP_TAG_VERSION_PREFIX) +
                              (_lastAppVersion.isEmpty() ? QString::fromLatin1(BACKUP_TAG_UNKNOWN_VERSION) : _lastAppVersion);

    if(versionChanged)
        qDebug() << "[OptionsContainer] App version changed from " << _lastAppVersion << " to " << getCurrentAppVersion() << ", refreshing app-owned data files";

    QStringList corePatterns;
    for(const char* pattern : APP_OWNED_CORE_DATA_PATTERNS)
        corePatterns << QString::fromLatin1(pattern);
    const QStringList coreFiles = appDir.entryList(corePatterns, QDir::Files);
    for(const QString& fileName : coreFiles)
        installAppFile(appDir.filePath(fileName), standardDir.filePath(fileName), versionChanged, backupPath, backupTag);

    // Only files shipped in ui/ are refreshed; anything the user added there is untouched
    const QString uiDirName = QString::fromLatin1(APP_OWNED_UI_DIR);
    const QDir appUiDir(appDir.filePath(uiDirName));
    if(!appUiDir.exists())
        return;

    QStringList uiPatterns;
    for(const char* pattern : APP_OWNED_UI_PATTERNS)
        uiPatterns << QString::fromLatin1(pattern);
    const QDir standardUiDir(standardDir.filePath(uiDirName));
    const QString uiBackupPath = QDir(backupPath).filePath(uiDirName);
    const QStringList uiFiles = appUiDir.entryList(uiPatterns, QDir::Files);
    for(const QString& fileName : uiFiles)
        installAppFile(appUiDir.filePath(fileName), standardUiDir.filePath(fileName), versionChanged, uiBackupPath, backupTag);
}

QString OptionsContainer::getStandardDirectory(const QString& defaultDir, bool* created)
{
    QString standardPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString result = standardPath + QString("/") + defaultDir;
    QDir standardDir(result);
    if(standardDir.exists())
    {
        qDebug() << "[OptionsContainer] Standard directory found: " << result;
        if(created)
            *created = false;
        return result;
    }

    qDebug() << "[OptionsContainer] Creating standard directory: " << result;
    QDir().mkpath(result);

    if(!standardDir.exists())
    {
        qDebug() << "[OptionsContainer] ERROR: Standard directory creation failed!";
        if(created)
            *created = false;
        return QString();
    }

    qDebug() << "[OptionsContainer] Standard directory created";
    if(created)
        *created = true;
    return result;
}

void OptionsContainer::backupFile(const QString& filename, const QString& overrideFilename)
{
    QString backupPath = getStandardDirectory("backup");
    if(backupPath.isEmpty())
    {
        qDebug() << "[OptionsContainer] ERROR: Unable to find standard BACKUP path. File not backed up: " << filename;
        return;
    }

    QFileInfo fileInfo(filename);
    if(!overrideFilename.isEmpty())
    {
        fileInfo.setFile(fileInfo.baseName() + QString("_") + overrideFilename + QString(".") + fileInfo.completeSuffix());
        qDebug() << "[OptionsContainer] Backup file prepared with override for filename: " << fileInfo.fileName();
    }

    QDir backupDir(backupPath);
    QFile previousBackup(backupDir.filePath(fileInfo.fileName()));
    QFileInfo backupFileInfo(previousBackup);
    qDebug() << "[OptionsContainer] Checking backup file: " << previousBackup.fileName() << " exists: " << backupFileInfo.exists() << ", size: " << backupFileInfo.size() << ", current file size: " << fileInfo.size();

    if(backupFileInfo.exists())
    {
        if(backupFileInfo.size() == fileInfo.size())
        {
            qDebug() << "[OptionsContainer] Backup file and current file are the same size, no further action needed.";
            return;
        }

        QString backupRetainer = backupDir.filePath(backupFileInfo.baseName() + QString("_") + QDateTime::currentDateTime().toString("yyyyMMddhhmmss") + QString(".") + backupFileInfo.completeSuffix());
        if(backupFileInfo.size() > fileInfo.size())
        {
            qDebug() << "[OptionsContainer] WARNING: Previous backup is LARGER than recent save file, keeping previous backup as: " << backupRetainer;
            previousBackup.rename(backupRetainer);
        }
        else if(fileInfo.size() > backupFileInfo.size() * 120 / 100)
        {
            qDebug() << "[OptionsContainer] WARNING: Recent save file is over 20% larger than the previous backup, keeping previous backup as: " << backupRetainer;
            previousBackup.rename(backupRetainer);
        }
        else
        {
            qDebug() << "[OptionsContainer] Replacing file backup, removing current backup.";
            previousBackup.remove();
        }
    }

    qDebug() << "[OptionsContainer] Backing up file to: " << backupDir.filePath(fileInfo.fileName());
    QFile file(filename);
    file.copy(backupDir.filePath(fileInfo.fileName()));
}

void OptionsContainer::resetFileSettings()
{
    setBestiaryFileName(getStandardFile(QString("DMHelperBestiary.xml")));
    setSpellbookFileName(getStandardFile(QString("spellbook.xml")));
    setQuickReferenceFileName(getStandardFile(QString("quickref_data.xml")));
    setCalendarFileName(getStandardFile(QString("calendar.xml")));
    setEquipmentFileName(getStandardFile(QString("equipment.xml")));
    setShopsFileName(getStandardFile(QString("shops.xml")));
    setTablesDirectory(getDataDirectory(QString("tables"), true));
    getDataDirectory(QString("ui"), true);
    setRulesetFileName(QString());
    getDataDirectory(QString("Images"), true);
    copyCoreData(QString("DMHelperBestiary"), true);
    copyCoreData(QString("monster"), true);
    copyCoreData(QString("character"), true);
    copyCoreData(QString("conditions"), true);
    copyCoreData(QString("spell"), true);
}

void OptionsContainer::setLastSpell(const QString& lastSpell)
{
    if(_lastSpell!= lastSpell)
    {
        _lastSpell = lastSpell;
    }
}

void OptionsContainer::setLastRuleset(const QString& lastRuleset)
{
    if(_lastRuleset!= lastRuleset)
    {
        _lastRuleset = lastRuleset;
    }
}

void OptionsContainer::setShowAnimations(bool showAnimations)
{
    if(_showAnimations != showAnimations)
    {
        _showAnimations = showAnimations;
        emit showAnimationsChanged(_showAnimations);
    }
}

void OptionsContainer::setAutoSave(bool autoSave)
{
    if(_autoSave != autoSave)
    {
        _autoSave = autoSave;
        emit autoSaveChanged(_autoSave);
    }
}

void OptionsContainer::setPanelAnimations(bool panelAnimations)
{
    if(_panelAnimations != panelAnimations)
    {
        _panelAnimations = panelAnimations;
        emit panelAnimationsChanged(_panelAnimations);
    }
}

void OptionsContainer::setAppearance(int appearance)
{
    if((appearance < DMHelper::Appearance_System) || (appearance > DMHelper::Appearance_Dark))
        appearance = DEFAULT_APPEARANCE;

    if(_appearance != appearance)
    {
        _appearance = appearance;
        emit appearanceChanged(_appearance);
    }
}

void OptionsContainer::setLeftPanelLayout(int state, int openState, int width)
{
    _leftPanelState = state;
    _leftPanelOpenState = openState;
    _leftPanelWidth = width;
}

void OptionsContainer::setRightPanelLayout(int state, int openState, int width)
{
    _rightPanelState = state;
    _rightPanelOpenState = openState;
    _rightPanelWidth = width;
}

void OptionsContainer::setStagingLayout(int side, qreal widthFraction)
{
    _stagingSide = (side == Qt::LeftEdge) ? Qt::LeftEdge : Qt::RightEdge;
    _stagingWidthFraction = widthFraction;
}

void OptionsContainer::setFontFamily(const QString& fontFamily)
{
    if(_fontFamily != fontFamily)
    {
        _fontFamily = fontFamily;
        emit fontFamilyChanged(_fontFamily);
    }
}

void OptionsContainer::setFontFamilyFromFont(const QFont& font)
{
    setFontFamily(font.family());
}


void OptionsContainer::setFontSize(int fontSize)
{
    if(_fontSize != fontSize)
    {
        _fontSize = fontSize;
        emit fontSizeChanged(_fontSize);
    }
}

void OptionsContainer::setLogicalDPI(qreal logicalDPI)
{
    if(logicalDPI != _logicalDPI)
    {
        _logicalDPI = logicalDPI;
    }
}

void OptionsContainer::setPasteRich(bool pasteRich)
{
    if(_pasteRich != pasteRich)
    {
        _pasteRich = pasteRich;
        emit pasteRichChanged(_pasteRich);
    }
}

void OptionsContainer::setAudioVolume(int volume)
{
    if(volume < 0) volume = 0;
    if(volume > 100) volume = 100;

    if(_audioVolume != volume)
    {
        _audioVolume = volume;
        emit audioVolumeChanged(_audioVolume);
    }
}

void OptionsContainer::setInitiativeType(int initiativeType)
{
    if(_initiativeType != initiativeType)
    {
        _initiativeType = initiativeType;
        emit initiativeTypeChanged(_initiativeType);
    }
}

void OptionsContainer::setInitiativeScale(int initiativeScale)
{
    setInitiativeScale(static_cast<qreal>(initiativeScale) / 100.0);
}

void OptionsContainer::setInitiativeScale(qreal initiativeScale)
{
    if(_initiativeScale != initiativeScale)
    {
        _initiativeScale = initiativeScale;
        emit initiativeScaleChanged(_initiativeScale);
    }
}

void OptionsContainer::setCombatantTokenType(int combatantTokenType)
{
    if(_combatantTokenType != combatantTokenType)
    {
        _combatantTokenType = combatantTokenType;
        emit combatantTokenTypeChanged(_combatantTokenType);
    }
}

void OptionsContainer::setShowCountdown(bool showCountdown)
{
    if(_showCountdown != showCountdown)
    {
        _showCountdown = showCountdown;
        emit showCountdownChanged(_showCountdown);
    }
}

void OptionsContainer::setCountdownDuration(int countdownDuration)
{
    if(_countdownDuration != countdownDuration)
    {
        _countdownDuration = countdownDuration;
        emit countdownDurationChanged(_countdownDuration);
    }
}

void OptionsContainer::setShareHttpPort(int port)
{
    if((port <= 0) || (port > SHARE_MAX_PORT) || (_shareHttpPort == port))
        return;
    _shareHttpPort = port;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareIcePort(int port)
{
    if((port <= 0) || (port > SHARE_MAX_PORT) || (_shareIcePort == port))
        return;
    _shareIcePort = port;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareInterfaceName(const QString& interfaceName)
{
    if(_shareInterfaceName == interfaceName)
        return;
    _shareInterfaceName = interfaceName;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareQualityPreset(int preset)
{
    if(((preset != StreamQualityPreset_720p) && (preset != StreamQualityPreset_1080p)) || (_shareQualityPreset == preset))
        return;
    _shareQualityPreset = preset;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareBitrateKbps(int bitrateKbps)
{
    if((bitrateKbps < 0) || (_shareBitrateKbps == bitrateKbps))
        return;
    _shareBitrateKbps = bitrateKbps;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareFramesPerSecond(int framesPerSecond)
{
    if(((framesPerSecond != StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND) && (framesPerSecond != StreamEncoderSettings::HIGH_FRAMES_PER_SECOND)) ||
       (_shareFramesPerSecond == framesPerSecond))
        return;
    _shareFramesPerSecond = framesPerSecond;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareFirstUseShown(bool shown)
{
    if(_shareFirstUseShown == shown)
        return;
    _shareFirstUseShown = shown;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareAllowViewerPings(bool allow)
{
    if(_shareAllowViewerPings == allow)
        return;
    _shareAllowViewerPings = allow;
    emit shareSettingsChanged();
}

void OptionsContainer::setShareDebugClock(bool visible)
{
    if(_shareDebugClock == visible)
        return;
    _shareDebugClock = visible;
    emit shareSettingsChanged();
}

void OptionsContainer::setPointerFileName(const QString& filename)
{
    if(_pointerFile != filename)
    {
        _pointerFile = filename;
        qDebug() << "[OptionsContainer] Pointer filename set to: " << _pointerFile;
        emit pointerFileNameChanged(_pointerFile);
    }
}

void OptionsContainer::setSelectedIcon(const QString& selectedIcon)
{
    if(_selectedIcon != selectedIcon)
    {
        _selectedIcon = selectedIcon;
        qDebug() << "[OptionsContainer] Selected icon set to: " << _selectedIcon;
        emit selectedIconChanged(_selectedIcon);
    }
}

void OptionsContainer::setActiveIcon(const QString& activeIcon)
{
    if(_activeIcon != activeIcon)
    {
        _activeIcon = activeIcon;
        qDebug() << "[OptionsContainer] Active icon set to: " << _activeIcon;
        emit activeIconChanged(_activeIcon);
    }
}

void OptionsContainer::setCombatantFrame(const QString& combatantFrame)
{
    if(_combatantFrame != combatantFrame)
    {
        _combatantFrame = combatantFrame;
        qDebug() << "[OptionsContainer] Combatant frame set to: " << _combatantFrame;
        emit combatantFrameChanged(_combatantFrame);
    }
}

void OptionsContainer::setCountdownFrame(const QString& countdownFrame)
{
    if(_countdownFrame != countdownFrame)
    {
        _countdownFrame = countdownFrame;
        qDebug() << "[OptionsContainer] Countdown frame set to: " << _countdownFrame;
        emit countdownFrameChanged(_countdownFrame);
    }
}

void OptionsContainer::setCountdownDuration(const QString& countdownDuration)
{
    bool ok;
    int newDuration = countdownDuration.toInt(&ok);
    if(ok)
    {
        setCountdownDuration(newDuration);
    }
}

void OptionsContainer::setRatioLocked(bool ratioLocked)
{
    if(_ratioLocked != ratioLocked)
    {
        _ratioLocked = ratioLocked;
        qDebug() << "[OptionsContainer] Ratio locked set to: " << _ratioLocked;
        emit ratioLockedChanged(_ratioLocked);
    }
}

void OptionsContainer::setGridLocked(bool gridLocked)
{
    if(_gridLocked != gridLocked)
    {
        _gridLocked = gridLocked;
        qDebug() << "[OptionsContainer] Grid locked set to: " << _gridLocked;
        emit gridLockedChanged(_gridLocked);
    }
}

void OptionsContainer::setGridLockScale(qreal gridLockScale)
{
    if(_gridLockScale != gridLockScale)
    {
        _gridLockScale = gridLockScale;
        qDebug() << "[OptionsContainer] Grid lock scale set to: " << _gridLockScale;
        emit gridLockScaleChanged(_gridLockScale);
    }
}

void OptionsContainer::setUpdatesEnabled(bool updatesEnabled)
{
    _updatesEnabled = updatesEnabled;
    _dataSettingsExist = true;
}

void OptionsContainer::setStatisticsAccepted(bool statisticsAccepted)
{
    _statisticsAccepted = statisticsAccepted;
    _dataSettingsExist = true;
}

void OptionsContainer::setLastUpdateDate(const QDate& date)
{
    _lastUpdateDate = date;
}

void OptionsContainer::setHeroForgeToken(const QString& token)
{
    if(_heroForgeToken != token)
    {
        _heroForgeToken = token;
        qDebug() << "[OptionsContainer] Heroforge Token set to: " << _heroForgeToken;
        emit heroForgeTokenChanged(_heroForgeToken);
    }
}

void OptionsContainer::setLastMapDirectory(const QString& mapDirectory)
{
    _lastMapDirectory = mapDirectory;
}

void OptionsContainer::setMapDirectories(const QStringList& directories)
{
    if(_mapDirectories != directories)
    {
        _mapDirectories = directories;
        if(!_mapDirectories.isEmpty())
            _lastMapDirectory = _mapDirectories.first();
        emit mapDirectoriesChanged(_mapDirectories);
    }
}

void OptionsContainer::addMapDirectory(const QString& directory)
{
    if(!directory.isEmpty() && !_mapDirectories.contains(directory))
    {
        _mapDirectories.append(directory);
        if(_mapDirectories.count() == 1)
            _lastMapDirectory = directory;
        emit mapDirectoriesChanged(_mapDirectories);
    }
}

void OptionsContainer::removeMapDirectory(const QString& directory)
{
    if(_mapDirectories.removeAll(directory) > 0)
    {
        if(_lastMapDirectory == directory)
            _lastMapDirectory = _mapDirectories.isEmpty() ? QString() : _mapDirectories.first();
        emit mapDirectoriesChanged(_mapDirectories);
    }
}

void OptionsContainer::setTokenSearchString(const QString& tokenSearchString)
{
    if(_tokenSearchString != tokenSearchString)
    {
        _tokenSearchString = tokenSearchString;
        qDebug() << "[OptionsContainer] Token search string set to: " << _tokenSearchString;
        emit tokenSearchStringChanged(_tokenSearchString);
    }
}

void OptionsContainer::setTokenBackgroundFill(bool backgroundFill)
{
    if(_tokenBackgroundFill != backgroundFill)
    {
        _tokenBackgroundFill = backgroundFill;
        qDebug() << "[OptionsContainer] Token background fill set to: " << _tokenBackgroundFill;
        emit tokenBackgroundFillChanged(_tokenBackgroundFill);
    }
}

void OptionsContainer::setTokenBackgroundFillColor(const QColor& transparentColor)
{
    if(_tokenBackgroundFillColor != transparentColor)
    {
        _tokenBackgroundFillColor = transparentColor;
        qDebug() << "[OptionsContainer] Token background fill color set to: " << _tokenBackgroundFillColor;
        emit tokenBackgroundFillColorChanged(_tokenBackgroundFillColor);
    }
}

void OptionsContainer::setTokenTransparent(bool transparent)
{
    if(_tokenTransparent != transparent)
    {
        _tokenTransparent = transparent;
        qDebug() << "[OptionsContainer] Token transparent set to: " << _tokenTransparent;
        emit tokenTransparentChanged(_tokenTransparent);
    }
}

void OptionsContainer::setTokenTransparentColor(const QColor& transparentColor)
{
    if(_tokenTransparentColor != transparentColor)
    {
        _tokenTransparentColor = transparentColor;
        qDebug() << "[OptionsContainer] Token transparent color set to: " << _tokenTransparentColor;
        emit tokenTransparentColorChanged(_tokenTransparentColor);
    }
}

void OptionsContainer::setTokenTransparentLevel(int transparentLevel)
{
    if(_tokenTransparentLevel != transparentLevel)
    {
        _tokenTransparentLevel = transparentLevel;
        qDebug() << "[OptionsContainer] Token transparent level set to: " << _tokenTransparentLevel;
        emit tokenTransparentLevelChanged(_tokenTransparentLevel);
    }
}

void OptionsContainer::setTokenMaskApplied(bool maskApplied)
{
    if(_tokenMaskApplied != maskApplied)
    {
        _tokenMaskApplied = maskApplied;
        qDebug() << "[OptionsContainer] Token mask applied set to: " << _tokenMaskApplied;
        emit tokenMaskAppliedChanged(_tokenMaskApplied);
    }
}

void OptionsContainer::setTokenMaskFile(const QString& tokenMaskFile)
{
    if(_tokenMaskFile != tokenMaskFile)
    {
        _tokenMaskFile = tokenMaskFile;
        qDebug() << "[OptionsContainer] Token mask file set to: " << _tokenMaskFile;
        emit tokenMaskFileChanged(_tokenMaskFile);
    }
}
void OptionsContainer::setTokenFrameApplied(bool frameApplied)
{
    if(_tokenFrameApplied != frameApplied)
    {
        _tokenFrameApplied = frameApplied;
        qDebug() << "[OptionsContainer] Token frame applied set to: " << _tokenFrameApplied;
        emit tokenFrameAppliedChanged(_tokenFrameApplied);
    }
}

void OptionsContainer::setTokenFrameFile(const QString& tokenFrameFile)
{
    if(_tokenFrameFile != tokenFrameFile)
    {
        _tokenFrameFile = tokenFrameFile;
        qDebug() << "[OptionsContainer] Token frame file set to: " << _tokenFrameFile;
        emit tokenFrameFileChanged(_tokenFrameFile);
    }
}


#ifdef INCLUDE_NETWORK_SUPPORT

void OptionsContainer::setNetworkEnabled(bool enabled)
{
    if(_networkEnabled != enabled)
    {
        _networkEnabled = enabled;
        emit networkEnabledChanged(_networkEnabled);
    }
}

void OptionsContainer::setURLString(const QString& urlString)
{
    if(_urlString != urlString)
    {
        _urlString = urlString;
        emit urlStringChanged(_urlString);
        emit networkSettingsChanged(_urlString, _userName, _password, _sessionID, _inviteID);
    }
}

void OptionsContainer::setUserName(const QString& username)
{
    if(_userName != username)
    {
        _userName = username;
        emit userNameChanged(_userName);
        emit networkSettingsChanged(_urlString, _userName, _password, _sessionID, _inviteID);
    }
}

void OptionsContainer::setSavePassword(bool savePassword)
{
    if(_savePassword != savePassword)
    {
        _savePassword = savePassword;
        emit savePasswordChanged(_savePassword);
    }
}

void OptionsContainer::setPassword(const QString& password)
{
    if(_password != password)
    {
        _password = password;
        emit passwordChanged(_password);
        emit networkSettingsChanged(_urlString, _userName, _password, _sessionID, _inviteID);
    }
}

void OptionsContainer::setSessionID(const QString& sessionID)
{
    if(_sessionID != sessionID)
    {
        _sessionID = sessionID;
        emit sessionIDChanged(_sessionID);
        emit networkSettingsChanged(_urlString, _userName, _password, _sessionID, _inviteID);
    }
}

void OptionsContainer::setInviteID(const QString& inviteID)
{
    if(_inviteID != inviteID)
    {
        _inviteID = inviteID;
        emit inviteIDChanged(_inviteID);
        emit networkSettingsChanged(_urlString, _userName, _password, _sessionID, _inviteID);
    }
}

#endif //INCLUDE_NETWORK_SUPPORT

void OptionsContainer::registerFontChange()
{
    _fontChanged = true;
}

void OptionsContainer::copy(OptionsContainer* other)
{
    if(other)
    {
        setBestiaryFileName(other->_bestiaryFileName);
        setSpellbookFileName(other->_spellbookFileName);
        setQuickReferenceFileName(other->_quickReferenceFileName);
        setCalendarFileName(other->_calendarFileName);
        setEquipmentFileName(other->_equipmentFileName);
        setShopsFileName(other->_shopsFileName);
        setTablesDirectory(other->_tablesDirectory);
        setRulesetFileName(other->_rulesetFileName);
        setLastSpell(other->_lastSpell);
        setLastRuleset(other->_lastRuleset);
        setShowAnimations(other->_showAnimations);
        setAutoSave(other->_autoSave);
        setPanelAnimations(other->_panelAnimations);
        setAppearance(other->_appearance);
        setFontFamily(other->_fontFamily);
        setFontSize(other->_fontSize);
        setInitiativeType(other->_initiativeType);
        setInitiativeScale(other->_initiativeScale);
        setCombatantTokenType(other->_combatantTokenType);
        setShowCountdown(other->_showCountdown);
        setCountdownDuration(other->_countdownDuration);
        setShareHttpPort(other->_shareHttpPort);
        setShareIcePort(other->_shareIcePort);
        setShareInterfaceName(other->_shareInterfaceName);
        setShareQualityPreset(other->_shareQualityPreset);
        setShareBitrateKbps(other->_shareBitrateKbps);
        setShareFramesPerSecond(other->_shareFramesPerSecond);
        setShareFirstUseShown(other->_shareFirstUseShown);
        setShareDebugClock(other->_shareDebugClock);
        setShareAllowViewerPings(other->_shareAllowViewerPings);
        setPointerFileName(other->_pointerFile);
        setSelectedIcon(other->_selectedIcon);
        setActiveIcon(other->_activeIcon);
        setCombatantFrame(other->_combatantFrame);
        setCountdownFrame(other->_countdownFrame);
        setGridLocked(other->_gridLocked);
        setGridLockScale(other->_gridLockScale);
        _lastAppVersion = other->_lastAppVersion;
        _dataSettingsExist = other->_dataSettingsExist;
        _updatesEnabled = other->_updatesEnabled;
        _statisticsAccepted = other->_statisticsAccepted;
        _instanceUuid = QUuid::fromString(other->_instanceUuid.toString());
        _lastUpdateDate = other->_lastUpdateDate;

        setHeroForgeToken(other->_heroForgeToken);
        setTokenSearchString(other->_tokenSearchString);
        setTokenFrameFile(other->_tokenFrameFile);
        setTokenMaskFile(other->_tokenMaskFile);
#ifdef INCLUDE_NETWORK_SUPPORT
        setNetworkEnabled(other->_networkEnabled);
        setURLString(other->_urlString);
        setUserName(other->_userName);
        setSavePassword(other->_savePassword);
        setPassword(other->_password);
        setSessionID(other->_sessionID);
        setInviteID(other->_inviteID);
#endif

        if((_mruHandler) && (other->_mruHandler))
        {
            _mruHandler->setMRUCount(other->_mruHandler->getMRUCount());
            _mruHandler->setMRUList(other->_mruHandler->getMRUList());
        }
    }
}

QMainWindow* OptionsContainer::getMainWindow()
{
    return dynamic_cast<QMainWindow*>(parent());
}

void OptionsContainer::cleanupLegacy(OptionsAccessor& settings)
{
    settings.remove("showOnDeck");
}

QString OptionsContainer::getAppFile(const QString& filename)
{
#ifdef Q_OS_MAC
    QDir fileDirPath(QCoreApplication::applicationDirPath());
    fileDirPath.cdUp();
    return fileDirPath.path() + QString("/Resources/") + filename;
#else
    QDir fileDirPath(QCoreApplication::applicationDirPath());
    return fileDirPath.path() + QString("/resources/") + filename;
#endif
}

QStringList OptionsContainer::getExpectedAppResources()
{
    return QStringList{
        getAppFile(QString("DMHelperBestiary.xml")),
        getAppFile(QString("spellbook.xml")),
        getAppFile(QString("quickref_data.xml")),
        getAppFile(QString("calendar.xml")),
        getAppFile(QString("equipment.xml")),
        getAppFile(QString("shops.xml")),
        getAppFile(QString("ruleset.xml")),
        getAppFile(QString("dmh_default_frame.png")),
        getAppFile(QString("dmh_default_mask.png"))
    };
}

QStringList OptionsContainer::getExpectedAppDirectories()
{
    QString applicationPath = QCoreApplication::applicationDirPath();
    QDir appDir(applicationPath);

#ifdef Q_OS_MAC
    appDir.cdUp();
    QString base = appDir.path() + QString("/Resources/");
#else
    QString base = appDir.path() + QString("/resources/");
#endif

    return QStringList{
        base + QString("tables"),
        base + QString("ui"),
        base + QString("Images")
    };
}
