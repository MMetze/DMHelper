#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include "campaignobjectbase.h"
#include "basicdate.h"
#include "ruleset.h"
#include <QTime>
#include <QList>
#include <QPointer>

class Characterv2;
class LayerReference;
class Combatant;
class Adventure;
class Encounter;
class Map;
class AudioTrack;
class SoundboardGroup;
class Overlay;
class QDomDocument;
class QDomElement;

class Campaign : public CampaignObjectBase
{
    Q_OBJECT
public:
    explicit Campaign(const QString& campaignName = QString(), QObject *parent = nullptr);
    virtual ~Campaign() override;

    // From CampaignObjectBase
    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual void postProcessXML(const QDomElement &element, bool isImport) override;
    virtual int getObjectType() const override;

    // Local Interface
    virtual void preloadRulesetXML(const QDomElement &element, bool isImport);
    virtual void beginBatchChanges();
    virtual void endBatchChanges();

    // Layer references that couldn't find their layer while loading, because the entry they refer to comes later in
    // the file (LayerReference::postProcessXML). resolveLayerReferences() is the second pass, once every entry has
    // its layers: postProcessXML() calls it, and so does the import after reading the imported battles. Returns the
    // number of references still unresolved.
    void addUnresolvedLayerReference(LayerReference* reference);
    int resolveLayerReferences();

    Characterv2* getCharacterById(QUuid id);
    const Characterv2* getCharacterById(QUuid id) const;
    Characterv2* getCharacterByDndBeyondId(int id);
    Characterv2* getCharacterOrNPCByDndBeyondId(int id);
    QList<Characterv2*> getActiveCharacters();
    Characterv2* getNPCById(QUuid id);
    const Characterv2* getNPCById(QUuid id) const;
    AudioTrack* getTrackById(QUuid id);

    QList<SoundboardGroup*> getSoundboardGroups() const;
    void addSoundboardGroup(SoundboardGroup* soundboardGroup);
    void removeSoundboardGroup(SoundboardGroup* soundboardGroup);

    QList<Overlay*> getOverlays();
    int getOverlayCount() const;
    int getOverlayIndex(Overlay* overlay);
    bool addOverlay(Overlay* overlay);
    bool removeOverlay(Overlay* overlay);
    bool moveOverlay(int from, int to);
    void clearOverlays();

    BasicDate getDate() const;
    QTime getTime() const;
    QStringList getNotes() const;
    QString getLastMonster() const;

    int getFearCount() const;
    int getTokenHealthBarMode() const;
    bool getShowTokenHealthBars() const;

    // Player's window transition between published entries (DMHelper::PublishTransition)
    int getPublishTransitionType() const;
    int getPublishTransitionDuration() const;

    Ruleset& getRuleset();
    const Ruleset& getRuleset() const;

    bool isValid() const;
    void cleanupCampaign(bool deleteAll);

    // Version of the campaign file that was last loaded into this object
    // (zero if this campaign was created from scratch and has never been read
    // from disk). MainWindow uses this to decide whether to write a one-time
    // backup before the first save under a newer format (major or minor).
    int getLoadedMajorVersion() const { return _loadedMajorVersion; }
    int getLoadedMinorVersion() const { return _loadedMinorVersion; }
    bool isLoadedVersionOlder() const { return isVersionOlder(_loadedMajorVersion, _loadedMinorVersion); }
    void clearLoadedVersion() { _loadedMajorVersion = 0; _loadedMinorVersion = 0; }

    // True for a known (non-zero) file version older than the current campaign file version
    static bool isVersionOlder(int majorVersion, int minorVersion);
    // False for a file written by a newer DMHelper: it must not be opened (reading it would lose its contents)
    static bool isVersionSupported(int majorVersion, int minorVersion);

    // The campaign element under <root>. Files from v3.1 on use CAMPAIGN_ELEMENT_NAME, which DMHelper builds before
    // v3.1 cannot find, so they refuse the file instead of opening it as an empty campaign (and saving over it).
    // Older files use LEGACY_CAMPAIGN_ELEMENT_NAME; both are read.
    static constexpr const char* CAMPAIGN_ELEMENT_NAME = "campaign-v3";
    static constexpr const char* LEGACY_CAMPAIGN_ELEMENT_NAME = "campaign";
    static QDomElement findCampaignElement(const QDomElement& root);
    static QString currentVersionString();

signals:
    void dateChanged(const BasicDate& date);
    void timeChanged(const QTime& time);
    void fearChanged(int fearCount);
    void tokenHealthBarModeChanged(int mode);
    void overlaysChanged();
    void showTokenHealthBarsChanged(bool show);
    void publishTransitionChanged(int type, int durationMs);

public slots:
    void setDate(const BasicDate& date);
    void setTime(const QTime& time);
    void setNotes(const QString& notes);
    void addNote(const QString& note);
    void setLastMonster(const QString& monsterName);
    void setFearCount(int fearCount);
    void setTokenHealthBarMode(int mode);
    void setShowTokenHealthBars(bool show);
    void setPublishTransition(int type, int durationMs);
    bool validateCampaignIds();
    bool correctDuplicateIds();

protected slots:
    virtual void handleInternalChange() override;
    virtual void handleInternalDirty() override;

protected:
    virtual QDomElement createOutputXML(QDomDocument &doc) override;
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;
    virtual bool belongsToObject(QDomElement& element) override;
    virtual void internalPostProcessXML(const QDomElement &element, bool isImport) override;

    void loadOverlayXML(const QDomElement &element);
    bool validateSingleId(QList<QUuid>& knownIds, CampaignObjectBase* baseObject, bool correctDuplicates = false);
    bool isVersionCompatible(int majorVersion, int minorVersion) const;

    BasicDate _date;
    QTime _time;
    QStringList _notes;
    QString _lastMonster;
    int _fearCount; // Todo: add ruleset-specific data storage
    int _tokenHealthBarMode;
    int _publishTransitionType;
    int _publishTransitionDuration;

    Ruleset _ruleset;

    bool _batchChanges;
    bool _changesMade;
    bool _dirtyMade;

    bool _isValid;

    QList<SoundboardGroup*> _soundboardGroups;
    QList<Overlay*> _overlays;

    // See addUnresolvedLayerReference(). Only filled while loading.
    QList<QPointer<LayerReference>> _unresolvedLayerReferences;

    // See getLoadedMajorVersion(). Set during inputXML(); not serialised.
    int _loadedMajorVersion = 0;
    int _loadedMinorVersion = 0;
};

#endif // CAMPAIGN_H
