#ifndef SMOKETESTRUNNER_H
#define SMOKETESTRUNNER_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class MediaMtxApiClient;
class QDomDocument;

class SmokeTestRunner
{
public:
    explicit SmokeTestRunner(bool skipOpenGL = false);

    int run(bool healthResourcesOnly = false, const QString& reportPath = QString());

private:
    void addResult(const QString& name, bool passed, const QString& detail = QString());
    void addSkipped(const QString& name, const QString& detail = QString());

    void checkEmbeddedResources();
    void checkFontRegistration();
    void checkAppResources();
    void checkAppDirectories();
    void checkVlcFiles();
    void checkVlcInit();
    void checkOpenGL();
    void checkHealthResources();
    void checkCombatModel();
    void checkMonsterIcons();
    void checkRulesetData();
    void checkCharacterPlayerField(const QDomDocument& doc, const QString& rulesetName, int& templateCount, QStringList& problems);
    void checkDataFileInstall();
    void checkDice();
    void checkCalendar();
    void checkSmokeFixtures();
    // A battle that comes before the battle it takes layers from still finds them, also after a save and reload
    void checkLayerReferenceOrder();
    // A grabbed Player's Window frame (transition start, still after unpublishing) keeps its colours
    void checkOpaqueFrame();
    void checkLinkedTextSave();
    void checkLinkedTextEditor();
    // Fog undo: backups put back exactly what was painted over, and stay small
    void checkFowUndo();
    void checkCombatUndo();
    void checkLayerUndo();
    void checkSettingsUndo();
    // Share on network (smoketestrunnerstream.cpp)
    void checkStreamConfig();
    void checkStreamSidecar();
    void checkStreamEncoder();
    void checkStreamPacer();
    void checkStreamCapture();
    void checkStreamQrCode();
    void checkStreamDiagnostics();
    void checkStreamThroughput();
    void checkStreamPacerLoad();
    void checkStreamRgbaInput();
    // Viewer interaction (smoketestrunnertable.cpp)
    void checkTableProtocol();
    void checkTableProtocolIdentity();
    void checkTablePlayerList();
    void checkTableServer();
    void checkTableServerJoin();
    void checkTableCampaignLink();
    void checkWhepProxy();
    void checkRemoteInputMapping();
    void checkPingItem();
    void checkPointerPlacement();
    void checkEraserReach();
    // Called by checkStreamEncoder while its MediaMTX path is live
    void checkWhepProxyReal(quint16 mediaMtxHttpPort, MediaMtxApiClient* api, const QString& pathName);

    bool _skipOpenGL;
    QJsonArray _checks;
    int _passed;
    int _failed;
    int _skipped;
};

#endif // SMOKETESTRUNNER_H
