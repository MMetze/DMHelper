#ifndef OPTIONSCONTAINER_H
#define OPTIONSCONTAINER_H

#include <QMainWindow>
#include <QString>
#include <QUuid>
#include <QDate>
#include <QDir>
#include <QStringList>
#include "mruhandler.h"

class OptionsAccessor;
class Campaign;

class OptionsContainer : public QObject
{
    Q_OBJECT
public:
    explicit OptionsContainer(QMainWindow *parent = nullptr);
    ~OptionsContainer();

    bool isLoading() const;

    // General settings
    QString getBestiaryFileName() const;
    QString getSpellbookFileName() const;
    QString getQuickReferenceFileName() const;
    QString getCalendarFileName() const;
    QString getEquipmentFileName() const;
    QString getShopsFileName() const;
    QString getTablesDirectory() const;
    QString getDefaultRulesetFileName();
    QString getUserRulesetFileName() const;
    QString getLastSpell() const;
    QString getLastRuleset() const;
    bool getShowAnimations() const;
    bool getAutoSave() const;

    // Workspace layout settings
    bool getPanelAnimations() const;
    int getAppearance() const; // DMHelper::Appearance
    // The stored appearance, for main() before any OptionsContainer exists
    static int readStoredAppearance();
    int getLeftPanelState() const;
    int getLeftPanelOpenState() const;
    int getLeftPanelWidth() const;
    int getRightPanelState() const;
    int getRightPanelOpenState() const;
    int getRightPanelWidth() const;
    int getStagingSide() const; // Qt::Edge, left or right of the central pane
    qreal getStagingWidthFraction() const; // open staging width as a fraction of the central pane

    // Font settings
    QString getFontFamily() const;
    int getFontSize() const;
    qreal getLogicalDPI() const;

    // Text settings
    bool getPasteRich() const;

    // Audio settings
    int getAudioVolume() const;

    // Battle settings
    int getInitiativeType() const;
    qreal getInitiativeScale() const;
    int getCombatantTokenType() const;
    bool getShowCountdown() const;
    int getCountdownDuration() const;
    // Share on network
    int getShareHttpPort() const;
    int getShareIcePort() const;
    QString getShareInterfaceName() const;
    int getShareQualityPreset() const;      // StreamQualityPreset
    int getShareBitrateKbps() const;        // 0 = the preset's default
    int getShareFramesPerSecond() const;    // 30 or 60
    bool getShareFirstUseShown() const;
    bool getShareDebugClock() const;
    bool getShareAllowViewerPings() const;
    QString getPointerFile() const;
    QString getSelectedIcon() const;
    QString getActiveIcon() const;
    QString getCombatantFrame() const;
    QString getCountdownFrame() const;
    bool getRatioLocked() const;
    bool getGridLocked() const;
    qreal getGridLockScale() const;

    // Data settings
    QString getLastAppVersion() const;
    static QString getCurrentAppVersion();
    // True if this build's major.minor version is at most the given one
    static bool isCurrentVersionUpTo(int major, int minor);

    // Installs one shipped data file into the user's data folder. See
    // dev/architecture/data-files.md for which files are app-owned.
    static bool installAppFile(const QString& sourceFile, const QString& destinationFile, bool replace, const QString& backupDirectory, const QString& backupTag);
    // installAppFile for every file in sourceDir matching patterns; returns the number of files that could not be installed
    static int installAppFiles(const QDir& sourceDir, const QStringList& patterns, const QDir& destinationDir, bool replace, const QString& backupDirectory, const QString& backupTag);
    static QString getResetBackupTag();
    bool doDataSettingsExist() const;
    bool isUpdatesEnabled() const;
    bool isStatisticsAccepted() const;
    QUuid getInstanceUuid();
    QString getInstanceUuidStr();
    QDate getLastUpdateCheck() const;
    QString getHeroForgeToken() const;
    QString getLastMapDirectory() const;
    QStringList getMapDirectories() const;

    // Token search settings
    QString getTokenSearchString() const;
    bool getTokenBackgroundFill() const;
    QColor getTokenBackgroundFillColor() const;
    bool getTokenTransparent() const;
    QColor getTokenTransparentColor() const;
    int getTokenTransparentLevel() const;
    bool getTokenMaskApplied() const;
    QString getTokenMaskFile() const;
    bool getTokenFrameApplied() const;
    QString getTokenFrameFile() const;

#ifdef INCLUDE_NETWORK_SUPPORT
    // Network settings
    bool getNetworkEnabled() const;
    QString getURLString() const;
    QString getUserName() const;
    bool getSavePassword() const;
    QString getPassword() const; // note: password will not be stored in settings
    QString getSessionID() const;
    QString getInviteID() const;
#endif

    MRUHandler* getMRUHandler() const;
    void setMRUHandler(MRUHandler* mruHandler);

signals:
    // General settings
    void bestiaryFileNameChanged();
    void spellbookFileNameChanged();
    void quickReferenceFileNameChanged(const QString& filename);
    void calendarFileNameChanged(const QString& filename);
    void equipmentFileNameChanged(const QString& filename);
    void shopsFileNameChanged(const QString& filename);
    void tablesDirectoryChanged();
    void rulesetFileNameChanged(const QString& filename);
    void showAnimationsChanged(bool showAnimations);
    void autoSaveChanged(bool autoSave);

    // Workspace layout settings
    void panelAnimationsChanged(bool panelAnimations);
    void appearanceChanged(int appearance);

    // Font settings
    void fontFamilyChanged(const QString& fontFamily);
    void fontSizeChanged(int fontSize);

    // Text settings
    void pasteRichChanged(bool pasteRich);

    // Audio settings
    void audioVolumeChanged(int volume);

    // Battle settings
    void initiativeTypeChanged(int initiativeType);
    void initiativeScaleChanged(qreal initiativeScale);
    void combatantTokenTypeChanged(int combatantTokenType);
    void showCountdownChanged(bool showCountdown);
    void countdownDurationChanged(int countdownDuration);
    void shareSettingsChanged();
    void pointerFileNameChanged(const QString& filename);
    void selectedIconChanged(const QString& selectedIcon);
    void activeIconChanged(const QString& activeIcon);
    void combatantFrameChanged(const QString& combatantFrame);
    void countdownFrameChanged(const QString& countdownFrame);
    void ratioLockedChanged(bool ratioLocked);
    void gridLockedChanged(bool gridLocked);
    void gridLockScaleChanged(qreal gridLockScale);

    // Data settings
    void heroForgeTokenChanged(const QString& token);
    void mapDirectoriesChanged(const QStringList& directories);

    // Token search settings
    void tokenSearchStringChanged(const QString& tokenSearchString);
    void tokenBackgroundFillChanged(bool backgroundFill);
    void tokenBackgroundFillColorChanged(const QColor& transparentColor);
    void tokenTransparentChanged(bool transparent);
    void tokenTransparentColorChanged(const QColor& transparentColor);
    void tokenTransparentLevelChanged(int transparentLevel);
    void tokenMaskAppliedChanged(bool applied);
    void tokenMaskFileChanged(const QString& tokenMaskFile);
    void tokenFrameAppliedChanged(bool applied);
    void tokenFrameFileChanged(const QString& tokenFrameFile);

#ifdef INCLUDE_NETWORK_SUPPORT
    // Network settings
    void networkEnabledChanged(bool enabled);
    void urlStringChanged(const QString& urlString);
    void userNameChanged(const QString& username);
    void savePasswordChanged(bool savePassword);
    void passwordChanged(const QString& password); // note: password will not be stored in settings
    void sessionIDChanged(const QString& sessionID);
    void inviteIDChanged(const QString& inviteID);
    void networkSettingsChanged(const QString& urlString, const QString& username, const QString& password, const QString& sessionID, const QString& inviteID);
#endif

public slots:
    void editSettings(Campaign* currentCampaign);
    void readSettings();
    void writeSettings();

    void setLoading(bool loading);

    // General settings
    void setBestiaryFileName(const QString& filename);
    void setSpellbookFileName(const QString& filename);
    void setQuickReferenceFileName(const QString& filename);
    void setCalendarFileName(const QString& filename);
    void setEquipmentFileName(const QString& filename);
    void setShopsFileName(const QString& filename);
    QString getSettingsFile(OptionsAccessor& settings, const QString& key, const QString& defaultFilename, bool* exists = nullptr);
    QString getStandardFile(const QString& defaultFilename, bool* exists = nullptr);
    void setTablesDirectory(const QString& directory);
    void setRulesetFileName(const QString& filename);
    QString getSettingsDirectory(OptionsAccessor& settings, const QString& key, const QString& defaultDir);
    QString getDataDirectory(const QString& defaultDir, bool overwrite = false);
    void copyCoreData(const QString& fileRoot, bool overwrite = false);
    void retireUnloadableCoreData(const QString& filename, const QString& expectedRootTag);
    void refreshAppOwnedData(bool versionChanged);
    QString getStandardDirectory(const QString& defaultDir, bool* created = nullptr);
    void backupFile(const QString& filename, const QString& overrideFilename = QString());
    void resetFileSettings();

    static QString getAppFile(const QString& filename);
    static QStringList getExpectedAppResources();
    static QStringList getExpectedAppDirectories();

    void setLastSpell(const QString& lastSpell);
    void setLastRuleset(const QString& lastRuleset);
    void setShowAnimations(bool showAnimations);
    void setAutoSave(bool autoSave);

    // Workspace layout settings
    void setPanelAnimations(bool panelAnimations);
    void setAppearance(int appearance);
    void setLeftPanelLayout(int state, int openState, int width);
    void setRightPanelLayout(int state, int openState, int width);
    void setStagingLayout(int side, qreal widthFraction);

    // Font settings
    void setFontFamily(const QString& fontFamily);
    void setFontFamilyFromFont(const QFont& font);
    void setFontSize(int fontSize);
    void setLogicalDPI(qreal logicalDPI);

    // Text settings
    void setPasteRich(bool pasteRich);

    // Audio settings
    void setAudioVolume(int volume);

    // Battle settings
    void setInitiativeType(int initiativeType);
    void setInitiativeScale(int initiativeScale);
    void setInitiativeScale(qreal initiativeScale);
    void setCombatantTokenType(int combatantTokenType);
    void setShowCountdown(bool showCountdown);
    void setCountdownDuration(int countdownDuration);
    void setCountdownDuration(const QString& countdownDuration);
    void setShareHttpPort(int port);
    void setShareIcePort(int port);
    void setShareInterfaceName(const QString& interfaceName);
    void setShareQualityPreset(int preset);
    void setShareBitrateKbps(int bitrateKbps);
    void setShareFramesPerSecond(int framesPerSecond);
    void setShareFirstUseShown(bool shown);
    void setShareDebugClock(bool visible);
    void setShareAllowViewerPings(bool allow);
    void setPointerFileName(const QString& filename);
    void setSelectedIcon(const QString& selectedIcon);
    void setActiveIcon(const QString& activeIcon);
    void setCombatantFrame(const QString& combatantFrame);
    void setCountdownFrame(const QString& countdownFrame);
    void setRatioLocked(bool ratioLocked);
    void setGridLocked(bool gridLocked);
    void setGridLockScale(qreal gridLockScale);

    // Data settings
    void setUpdatesEnabled(bool updatesEnabled);
    void setStatisticsAccepted(bool statisticsAccepted);
    void setLastUpdateDate(const QDate& date);
    void setHeroForgeToken(const QString& token);
    void setLastMapDirectory(const QString& mapDirectory);
    void setMapDirectories(const QStringList& directories);
    void addMapDirectory(const QString& directory);
    void removeMapDirectory(const QString& directory);

    // Token search settings
    void setTokenSearchString(const QString& tokenSearchString);
    void setTokenBackgroundFill(bool backgroundFill);
    void setTokenBackgroundFillColor(const QColor& transparentColor);
    void setTokenTransparent(bool transparent);
    void setTokenTransparentColor(const QColor& transparentColor);
    void setTokenTransparentLevel(int transparentLevel);
    void setTokenMaskApplied(bool maskApplied);
    void setTokenMaskFile(const QString& tokenMaskFile);
    void setTokenFrameApplied(bool frameApplied);
    void setTokenFrameFile(const QString& tokenFrameFile);

#ifdef INCLUDE_NETWORK_SUPPORT
    // Network settings
    void setNetworkEnabled(bool enabled);
    void setURLString(const QString& urlString);
    void setUserName(const QString& username);
    void setSavePassword(bool savePassword);
    void setPassword(const QString& password); // note: password will not be stored in settings
    void setSessionID(const QString& sessionID);
    void setInviteID(const QString& inviteID);
#endif

private slots:
    void registerFontChange();

private:
    void copy(OptionsContainer* other);
    QMainWindow* getMainWindow();
    void cleanupLegacy(OptionsAccessor& settings);

    bool _loading;

    // General settings
    QString _bestiaryFileName;
    QString _spellbookFileName;
    QString _lastSpell;
    QString _lastRuleset;
    QString _quickReferenceFileName;
    QString _calendarFileName;
    QString _equipmentFileName;
    QString _shopsFileName;
    QString _tablesDirectory;
    QString _rulesetFileName;
    bool _showAnimations;
    bool _autoSave;

    // Workspace layout settings
    bool _panelAnimations;
    int _appearance;
    int _leftPanelState;
    int _leftPanelOpenState;
    int _leftPanelWidth;
    int _rightPanelState;
    int _rightPanelOpenState;
    int _rightPanelWidth;
    int _stagingSide;
    qreal _stagingWidthFraction;

    // Font settings
    QString _fontFamily;
    int _fontSize;
    qreal _logicalDPI;
    bool _fontChanged;

    // Text settings
    bool _pasteRich;

    // Audio settings
    int _audioVolume;

    // Battle settings
    int _initiativeType;
    qreal _initiativeScale;
    int _combatantTokenType;
    bool _showCountdown;
    int _countdownDuration;
    int _shareHttpPort;
    int _shareIcePort;
    QString _shareInterfaceName;
    int _shareQualityPreset;
    int _shareBitrateKbps;
    int _shareFramesPerSecond;
    bool _shareFirstUseShown;
    bool _shareDebugClock;
    bool _shareAllowViewerPings;
    QString _pointerFile;
    QString _selectedIcon;
    QString _activeIcon;
    QString _combatantFrame;
    QString _countdownFrame;
    bool _ratioLocked;
    bool _gridLocked;
    qreal _gridLockScale;

    // Data settings
    QString _lastAppVersion;
    bool _dataSettingsExist;
    bool _updatesEnabled;
    bool _statisticsAccepted;
    QUuid _instanceUuid;
    QDate _lastUpdateDate;
    QString _heroForgeToken;
    QString _lastMapDirectory;
    QStringList _mapDirectories;

    // Token search settings
    QString _tokenSearchString;
    bool _tokenBackgroundFill;
    QColor _tokenBackgroundFillColor;
    bool _tokenTransparent;
    QColor _tokenTransparentColor;
    int _tokenTransparentLevel;
    bool _tokenMaskApplied;
    QString _tokenMaskFile;
    bool _tokenFrameApplied;
    QString _tokenFrameFile;

#ifdef INCLUDE_NETWORK_SUPPORT
    // Network settings
    bool _networkEnabled;
    QString _urlString;
    QString _userName;
    bool _savePassword;
    QString _password; // note: password will not be stored in settings
    QString _sessionID;
    QString _inviteID;
#endif

    MRUHandler* _mruHandler;
};

#endif // OPTIONSCONTAINER_H
