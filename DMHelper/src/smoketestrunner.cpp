#include "smoketestrunner.h"
#include "optionscontainer.h"
#include "dmh_vlc.h"
#include "battledialogmodel.h"
#include "battledialogmodelmonsterclass.h"
#include "battledialogmodelcharacter.h"
#include "characterv2.h"
#include "combatanttemplateadapter.h"
#include "bestiary.h"
#include "monsterclassv2.h"
#include "monsterfactory.h"
#include "campaign.h"
#include "encounterbattle.h"
#include "layertokens.h"
#include "rulehealthdaggerheart.h"
#include "rulehealth5e.h"
#include "ruleinitiative2e.h"
#include "ruleinitiative5e.h"
#include "battledialogmodelinitiativeevent.h"
#include "perroundresource.h"
#include "templatefactory.h"
#include "dmversion.h"
#include "dice.h"
#include "basicdate.h"
#include "basicdateserver.h"
#include "rulefactory.h"
#include "encountertext.h"
#include "encountertextlinked.h"
#include "encountertextedit.h"
#include "audiotrack.h"
#include "party.h"
#include "layerfow.h"
#include "undofowpath.h"
#include "undofowshape.h"
#include "undofowfill.h"
#include "mapcontent.h"
#include "undobattle.h"
#include "undolayer.h"
#include "undocampaignobject.h"
#include "layergrid.h"
#include "layervideo.h"
#include "undosupport.h"
#include "layerblank.h"
#include "layerreference.h"
#include "publishglframe.h"
#include "battledialogmodeleffectradius.h"
#include <QUndoStack>
#include <QPointer>
#include <QDomDocument>
#include <QImageReader>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextFrame>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QTextStream>
#include <QDebug>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>

namespace
{
    static constexpr int TEST_HEALTH_MAX = 8;
    static constexpr int TEST_LEGACY_HEALTH = 4;
    static constexpr int TEST_EDITED_HEALTH = 2;
    static constexpr int TEST_STRESS_MAX = 5;
    static constexpr int TEST_DAMAGE = 3;
    static constexpr int TEST_TOKEN_SIZE = 16;
    static const QColor TEST_TOKEN_COLOR(Qt::red);
    static constexpr int TEST_INITIATIVE_HIGH = 15;
    static constexpr int TEST_INITIATIVE_MID = 10;
    static constexpr int TEST_INITIATIVE_LOW = 5;
    static constexpr int TEST_EVENT_INITIATIVE = 20;
    static constexpr int TEST_RESOURCE_MAX = 3;
    static constexpr int TEST_SORT_COMBATANT_COUNT = 3;

    // Monster token files: one renamed on disk while the monster still refers to it
    static const char* const TEST_ICON_OLD_FILE = "Icon Test Old.png";
    static const char* const TEST_ICON_RENAMED_FILE = "Icon Test Renamed.png";
    static const char* const TEST_ICON_OTHER_FILE = "Icon Test Other.png";

    // Ruleset data (WP-F2): one converted 3.5e monster, pinned to its source stat block
    static const char* const TEST_RULESET_FILE = "ruleset.xml";
    static const char* const TEST_35E_RULESET = "DnD 3.5e";
    static const char* const TEST_35E_MONSTER = "Anaxim";
    static const char* const TEST_35E_HIT_DICE = "38d10";
    static constexpr int TEST_35E_ARMOR_CLASS = 37;
    static constexpr int TEST_35E_HIT_POINTS = 420;
    static constexpr int TEST_35E_INITIATIVE = 7;

    // Data file install rules (dev/architecture/data-files.md)
    static const char* const TEST_INSTALL_FILE = "template.xml";
    static const char* const TEST_INSTALL_SHIPPED = "<shipped/>";
    static const char* const TEST_INSTALL_USER = "<user-edited/>";
    static const char* const TEST_INSTALL_TAG = "v0.0.0";
    static const char* const TEST_INSTALL_BACKUP_DIR = "backup";
    static const char* const TEST_RESET_SHIPPED_DIR = "reset-app";
    static const char* const TEST_RESET_USER_DIR = "reset-user";
    static const char* const TEST_RESET_BACKUP_DIR = "reset-backup";
    static const char* const TEST_RESET_EDITED_FILE = "edited.xml";
    static const char* const TEST_RESET_SAME_FILE = "same.xml";
    static const char* const TEST_RESET_OWN_FILE = "own.xml";

    // Ruleset registry attribute names (K23)
    static const char* const TEST_REGISTRY_FILE = "registry.xml";
    static const char* const TEST_REGISTRY_DONE_NAME = "Done System";
    static const char* const TEST_REGISTRY_NOT_DONE_NAME = "Plain System";
    static const char* const TEST_REGISTRY_CONTENT =
        "<root>"
        "<ruleset name=\"Done System\" initiative=\"5e\" health=\"5e\" combatantDone=\"1\"/>"
        "<ruleset name=\"Plain System\" initiative=\"5e\" health=\"5e\" combatantDone=\"0\"/>"
        "</root>";

    // Dice (WP5c): bounds of a fixed expression; no distribution claims
    static const char* const TEST_DICE_EXPRESSION = "2d6+3";
    static constexpr int TEST_DICE_COUNT = 2;
    static constexpr int TEST_DICE_TYPE = 6;
    static constexpr int TEST_DICE_BONUS = 3;
    static constexpr int TEST_DICE_MIN = 5;
    static constexpr int TEST_DICE_MAX = 15;
    static constexpr int TEST_DICE_ROLLS = 500;
    static const char* const TEST_DICE_NEGATIVE = "1d20-2";
    static constexpr int TEST_DICE_NEGATIVE_BONUS = -2;

    // Calendar (WP5c): shipped Gregorian calendar, leap day every 4 years
    static const char* const TEST_CALENDAR_FILE = "calendar.xml";
    static const char* const TEST_CALENDAR_NAME = "Gregorian";
    static constexpr int TEST_LEAP_YEAR = 1492;
    static constexpr int TEST_COMMON_YEAR = 1491;
    static constexpr int TEST_DECEMBER = 12;
    static constexpr int TEST_FEBRUARY = 2;
    static constexpr int TEST_MARCH = 3;
    static constexpr int TEST_LAST_DECEMBER_DAY = 31;
    static constexpr int TEST_LAST_FEBRUARY_DAY = 28;
    static constexpr int TEST_LEAP_DAY = 29;

    // Smoke fixture pack (WP5b/5c): testdata/smoke, passed in by CTest (see testdata/smoke/README.md)
    static const char* const TEST_FIXTURE_ENV = "DMH_SMOKE_DATA";
    static const char* const TEST_FIXTURE_CAMPAIGN = "Smoke Realm.xml";
    static const char* const TEST_FIXTURE_BESTIARY = "smoke-bestiary.xml";
    static const char* const TEST_FIXTURE_TABLE = "tables/Smoke Weather.xml";
    static const char* const TEST_FIXTURE_LINKED = "smoke-linked.md";
    static const char* const TEST_FIXTURE_IMAGES[] = { "smoke-map-square.png", "smoke-map-wide.png", "smoke-token.png" };
    static const char* const TEST_FIXTURE_TONES[] = { "smoke-tone-a.wav", "smoke-tone-b.wav" };
    static const char* const TEST_FIXTURE_SECRET = "DM SECRET";
    static const char* const TEST_FIXTURE_SECRET_ENTRY = "Secret Notes";
    static const char* const TEST_FIXTURE_NOTES_SENTINEL = "SMOKE-NOTES-001";
    static const char* const TEST_FIXTURE_LINKED_SENTINEL = "SMOKE-LINKED-004";
    static const char* const TEST_FIXTURE_MONSTER = "Smoke Sentinel";
    static const char* const TEST_FIXTURE_MONSTER_HIT_DICE = "4d8+4";
    static constexpr int TEST_FIXTURE_MONSTER_AC = 17;
    static constexpr int TEST_FIXTURE_MONSTER_HP = 22;
    static constexpr int TEST_FIXTURE_MONSTER_COUNT = 2;
    static constexpr int TEST_FIXTURE_TABLE_ENTRIES = 3;
    static const char* const TEST_FIXTURE_TREE[] = { "Notes", "Party", "Smoke Fighter", "Smoke Wizard", "Adventures",
                                                     "Smoke Adventure", "Secret Notes", "World", "Linked Lore", "Smoke Tone A" };
    static const char* const TEST_FIXTURE_CHILD_PARENT[][2] = { { "Smoke Fighter", "Party" }, { "Secret Notes", "Smoke Adventure" },
                                                                { "Smoke Adventure", "Adventures" }, { "Linked Lore", "World" } };

    // Layer references: a battle saved before the battle whose layer it shows
    static const char* const TEST_REFERENCE_CAMPAIGN = "Reference Order";
    static const char* const TEST_REFERENCE_BATTLE = "Battle First";
    static const char* const TEST_REFERENCE_MAP = "Map Second";
    static const char* const TEST_REFERENCE_LAYER = "Room";
    static const QColor TEST_REFERENCE_LAYER_COLOR(Qt::blue);
    static const QPoint TEST_REFERENCE_LAYER_POSITION(40, 60);
    static const QSize TEST_REFERENCE_LAYER_SIZE(320, 240);

    // Grabbed Player's Window frames: a soft-effect pixel, its colour above its alpha (warm candle light), as the
    // framebuffer holds it
    static constexpr int TEST_FRAME_RED = 230;
    static constexpr int TEST_FRAME_GREEN = 160;
    static constexpr int TEST_FRAME_BLUE = 40;
    static constexpr int TEST_FRAME_ALPHA = 120;
    static constexpr int TEST_FRAME_SIZE = 4;

    // Linked text entries: saving the campaign must leave the linked file alone
    static const char* const TEST_LINKED_FILE = "linked.md";
    static const char* const TEST_LINKED_MISSING_FILE = "missing.md";
    static const char* const TEST_LINKED_ORIGINAL = "Original text";
    static const char* const TEST_LINKED_EXTERNAL = "Edited in another program";
    static const char* const TEST_LINKED_EDITED = "Edited in DMHelper";
    static const char* const TEST_LINKED_MISSING_HTML_FILE = "missing.html";
    static const char* const TEST_LINKED_TEXT_BROWSER = "textBrowser";
    static constexpr qreal TEST_LINKED_RENDER_MARGIN = 40.0;
    // Valid Markdown that Qt writes back differently (blank line after the heading), so any rewrite shows up
    static const char* const TEST_LINKED_MARKDOWN = "# Title\n* one\n* two\n\nSome *text* here\n";

    bool writeTextFile(const QString& filename, const QString& text)
    {
        QFile file(filename);
        const QByteArray data = text.toUtf8();
        return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && (file.write(data) == data.size());
    }

    QString readTextFile(const QString& filename)
    {
        QFile file(filename);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    // Collects name -> object for every object below root
    void collectObjects(CampaignObjectBase* root, QHash<QString, CampaignObjectBase*>& objects)
    {
        if(!root)
            return;
        const QList<CampaignObjectBase*> children = root->getChildObjects();
        for(CampaignObjectBase* child : children)
        {
            if(child)
            {
                objects.insert(child->getName(), child);
                collectObjects(child, objects);
            }
        }
    }

    // Empty string if the campaign tree matches the fixture, otherwise what's wrong
    QString checkFixtureTree(Campaign& campaign)
    {
        QHash<QString, CampaignObjectBase*> objects;
        collectObjects(&campaign, objects);
        QStringList problems;
        for(const char* name : TEST_FIXTURE_TREE)
        {
            if(!objects.contains(QString::fromLatin1(name)))
                problems.append(QStringLiteral("missing ") + QString::fromLatin1(name));
        }
        for(const auto& pair : TEST_FIXTURE_CHILD_PARENT)
        {
            CampaignObjectBase* child = objects.value(QString::fromLatin1(pair[0]));
            CampaignObjectBase* parent = child ? qobject_cast<CampaignObjectBase*>(child->parent()) : nullptr;
            if((child) && ((!parent) || (parent->getName() != QString::fromLatin1(pair[1]))))
                problems.append(QString::fromLatin1(pair[0]) + QStringLiteral(" not under ") + QString::fromLatin1(pair[1]));
        }

        // The secret text must be in its own entry and nowhere else
        for(auto it = objects.cbegin(); it != objects.cend(); ++it)
        {
            const EncounterText* text = dynamic_cast<const EncounterText*>(it.value());
            if(!text)
                continue;
            const bool hasSecret = text->getText().contains(QString::fromLatin1(TEST_FIXTURE_SECRET));
            if(hasSecret != (it.key() == QString::fromLatin1(TEST_FIXTURE_SECRET_ENTRY)))
                problems.append(QStringLiteral("secret text misplaced in ") + it.key());
        }

        const EncounterText* notes = dynamic_cast<const EncounterText*>(objects.value(QStringLiteral("Notes")));
        if((!notes) || (!notes->getText().contains(QString::fromLatin1(TEST_FIXTURE_NOTES_SENTINEL))))
            problems.append(QStringLiteral("notes sentinel missing"));
        if(!dynamic_cast<const Party*>(objects.value(QStringLiteral("Party"))))
            problems.append(QStringLiteral("Party is not a party"));
        if(!dynamic_cast<const AudioTrack*>(objects.value(QStringLiteral("Smoke Tone A"))))
            problems.append(QStringLiteral("Smoke Tone A is not a sound track"));

        return problems.join(QStringLiteral("; "));
    }

    bool writeTestFile(const QString& path, const char* content)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && (file.write(content) >= 0);
    }

    QByteArray readTestFile(const QString& path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // Reads an XML file the way the app's loaders do (UTF-8 text stream).
    // Returns an empty string on success, otherwise the reason it failed.
    QString readXmlFile(const QString& path, QDomDocument& doc)
    {
        if(path.isEmpty() || !QFile::exists(path))
            return QStringLiteral("missing: ") + path;

        QFile file(path);
        if(!file.open(QIODevice::ReadOnly))
            return QStringLiteral("cannot open: ") + path;

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        QDomDocument::ParseResult result = doc.setContent(in.readAll());
        if(!result)
            return QStringLiteral("invalid XML in %1 at line %2: %3").arg(QFileInfo(path).fileName()).arg(result.errorLine).arg(result.errorMessage);

        return QString();
    }

    class HealthTestCharacterCombatant : public BattleDialogModelCharacter
    {
    public:
        using BattleDialogModelCharacter::BattleDialogModelCharacter;

        QPixmap getIconPixmap(DMHelper::PixmapSize) const override
        {
            QPixmap icon(TEST_TOKEN_SIZE, TEST_TOKEN_SIZE);
            icon.fill(TEST_TOKEN_COLOR);
            return icon;
        }
    };

    class HealthTestFactory : public MonsterFactory
    {
    public:
        explicit HealthTestFactory(bool resources)
        {
            _attributes.insert(QStringLiteral("name"), DMHAttribute(TemplateType_string, QString()));
            _attributes.insert(QStringLiteral("hit_points"), DMHAttribute(resources ? TemplateType_resource : TemplateType_integer, QStringLiteral("0")));
            _attributes.insert(QStringLiteral("stress"), DMHAttribute(TemplateType_resource, QStringLiteral("0")));
        }
    };
}

SmokeTestRunner::SmokeTestRunner(bool skipOpenGL) :
    _skipOpenGL(skipOpenGL),
    _checks(),
    _passed(0),
    _failed(0),
    _skipped(0)
{
}

int SmokeTestRunner::run(bool healthResourcesOnly, const QString& reportPath)
{
    qInfo() << "[SmokeTest] Starting smoke test...";

    if(!healthResourcesOnly)
    {
        checkEmbeddedResources();
        checkFontRegistration();
        checkAppResources();
        checkAppDirectories();
        checkVlcFiles();
        checkVlcInit();
        checkOpenGL();
    }
    checkHealthResources();
    checkCombatModel();
    checkMonsterIcons();
    checkRulesetData();
    checkDataFileInstall();
    checkDice();
    checkCalendar();
    checkSmokeFixtures();
    checkLayerReferenceOrder();
    checkOpaqueFrame();
    checkLinkedTextSave();
    checkLinkedTextEditor();
    checkFowUndo();
    checkCombatUndo();
    checkLayerUndo();
    checkSettingsUndo();
    checkStreamConfig();
    checkStreamSidecar();
    checkStreamEncoder();
    checkStreamRgbaInput();
    checkStreamPacer();
    checkStreamCapture();
    checkStreamQrCode();
    checkTableProtocol();
    checkTablePlayerList();
    checkTableServer();
    checkWhepProxy();
    checkRemoteInputMapping();
    checkPingItem();
    checkPointerPlacement();
    checkEraserReach();
    checkStreamDiagnostics();
    checkStreamThroughput();
    checkStreamPacerLoad();

    int total = _passed + _failed + _skipped;
    bool allPassed = (_failed == 0);

    QJsonObject summary;
    summary[QString("total")] = total;
    summary[QString("passed")] = _passed;
    summary[QString("failed")] = _failed;
    summary[QString("skipped")] = _skipped;

    QJsonObject root;
    root[QString("passed")] = allPassed;
    root[QString("checks")] = _checks;
    root[QString("summary")] = summary;

    QJsonDocument doc(root);
    if(!reportPath.isEmpty())
    {
        QFile report(reportPath);
        const QByteArray json = doc.toJson(QJsonDocument::Indented);
        if(!report.open(QIODevice::WriteOnly) || report.write(json) != json.size())
        {
            qCritical() << "[SmokeTest] Cannot write report:" << reportPath << report.errorString();
            return 1;
        }
    }
    QTextStream out(stdout);
    out << doc.toJson(QJsonDocument::Compact) << Qt::endl;

    qInfo() << "[SmokeTest] Complete:" << _passed << "passed," << _failed << "failed," << _skipped << "skipped";
    return allPassed ? 0 : 1;
}

void SmokeTestRunner::addResult(const QString& name, bool passed, const QString& detail)
{
    QJsonObject check;
    check[QString("name")] = name;
    check[QString("passed")] = passed;
    if(!detail.isEmpty())
        check[QString("detail")] = detail;
    _checks.append(check);

    if(passed)
        _passed++;
    else
        _failed++;
}

void SmokeTestRunner::addSkipped(const QString& name, const QString& detail)
{
    QJsonObject check;
    check[QString("name")] = name;
    check[QString("skipped")] = true;
    if(!detail.isEmpty())
        check[QString("detail")] = detail;
    _checks.append(check);
    _skipped++;
}

void SmokeTestRunner::checkHealthResources()
{
    HealthTestFactory resourceFactory(true);
    MonsterClassv2 source(QStringLiteral("Health resource test"));
    source.setFactory(&resourceFactory);
    source.setResourceValue(QStringLiteral("hit_points"), ResourcePair(0, TEST_HEALTH_MAX));
    source.setResourceValue(QStringLiteral("stress"), ResourcePair(0, TEST_STRESS_MAX));

    Campaign campaign;
    campaign.getRuleset().setRuleHealth(RuleHealthDaggerheart::HealthType);
    EncounterBattle encounter(QString(), &campaign);
    BattleDialogModel model(&encounter);
    LayerTokens* layer = new LayerTokens(&model);
    model.getLayerScene().appendLayer(layer);

    BattleDialogModelMonsterClass monster(&source);
    monster.setLayer(layer);
    RuleHealth* health = RuleHealth::forCombatant(&monster);
    addResult(QStringLiteral("health_ruleset_resolution"), health != nullptr);
    if(!health)
        return;

    QDomDocument legacyDoc;
    QDomElement legacy = legacyDoc.createElement(QStringLiteral("battlecombatant"));
    legacy.setAttribute(QStringLiteral("monsterHP"), TEST_LEGACY_HEALTH);
    legacy.setAttribute(QStringLiteral("monsterMaxHP"), TEST_HEALTH_MAX);
    monster.inputXML(legacy, false);
    int dirtyCount = 0;
    QObject::connect(&monster, &BattleDialogModelCombatant::dirty, &monster, [&dirtyCount]() { ++dirtyCount; });
    monster.postProcessXML(legacy, false);
    addResult(QStringLiteral("health_legacy_migration"),
              health->getHealth(&monster) == TEST_LEGACY_HEALTH &&
              health->getMaxHealth(&monster) == TEST_HEALTH_MAX &&
              !monster.hasOverride(QString::fromLatin1(BattleDialogModelCombatant::DMH_KEY_HEALTH)) && dirtyCount == 0);

    CombatantTemplateAdapter adapter(&monster);
    adapter.setValue(QStringLiteral("stress"), QString::number(TEST_EDITED_HEALTH));
    addResult(QStringLiteral("resource_scalar_current"),
              adapter.getResourceValue(QStringLiteral("stress")) == ResourcePair(TEST_EDITED_HEALTH, TEST_STRESS_MAX));
    adapter.setResourceValue(QStringLiteral("hit_points"), ResourcePair(TEST_EDITED_HEALTH, TEST_HEALTH_MAX));
    addResult(QStringLiteral("health_tracker_authoritative"),
              health->getHealth(&monster) == TEST_EDITED_HEALTH && monster.getHitPoints() == TEST_EDITED_HEALTH && !health->isDead(&monster));
    health->applyDamage(&monster, TEST_DAMAGE);
    addResult(QStringLiteral("health_damage_updates_tracker"),
              adapter.getResourceValue(QStringLiteral("hit_points")) == ResourcePair(TEST_EDITED_HEALTH + TEST_DAMAGE, TEST_HEALTH_MAX));
    health->applyDamage(&monster, TEST_HEALTH_MAX);
    addResult(QStringLiteral("health_dead_at_max"), RuleHealth::combatantIsDead(&monster) && health->getHealthFraction(&monster) == 0.0);
    health->applyDamage(&monster, -TEST_HEALTH_MAX - TEST_DAMAGE);
    addResult(QStringLiteral("health_healing_floor"), !RuleHealth::combatantIsDead(&monster) && health->getHealthFraction(&monster) == 1.0);

    monster.setOverride(QString::fromLatin1(BattleDialogModelCombatant::DMH_KEY_HEALTH), TEST_LEGACY_HEALTH);
    monster.postProcessXML(legacy, false);
    addResult(QStringLiteral("health_resource_precedence"), health->getHealth(&monster) == 0);

    BattleDialogModelMonsterClass legacyOverrideMonster(&source);
    legacyOverrideMonster.setLayer(layer);
    legacyOverrideMonster.inputXML(legacy, false);
    legacyOverrideMonster.setOverride(QString::fromLatin1(BattleDialogModelCombatant::DMH_KEY_HEALTH), TEST_EDITED_HEALTH);
    legacyOverrideMonster.postProcessXML(legacy, false);
    addResult(QStringLiteral("health_legacy_override_precedence"),
              health->getHealth(&legacyOverrideMonster) == TEST_EDITED_HEALTH);

    QDomDocument savedDoc;
    QDomElement root = savedDoc.createElement(QStringLiteral("combatants"));
    QDir target;
    QDomElement saved = monster.outputXML(savedDoc, root, target, false);
    addResult(QStringLiteral("health_no_duplicate_xml"),
              !saved.hasAttribute(QStringLiteral("monsterHP")) && !saved.hasAttribute(QStringLiteral("monsterMaxHP")));
    BattleDialogModelMonsterClass reloaded(&source);
    reloaded.setLayer(layer);
    reloaded.inputXML(saved, false);
    reloaded.postProcessXML(saved, false);
    addResult(QStringLiteral("health_resource_roundtrip"),
              health->getHealth(&reloaded) == health->getHealth(&monster) && health->getMaxHealth(&reloaded) == TEST_HEALTH_MAX);
    health->rollInitial(&reloaded);
    addResult(QStringLiteral("health_initial_track"), health->getHealth(&reloaded) == 0);

    adapter.setResourceValue(QStringLiteral("hit_points"), ResourcePair(TEST_EDITED_HEALTH, TEST_LEGACY_HEALTH));
    adapter.setValue(QStringLiteral("hit_points"), QString::number(TEST_LEGACY_HEALTH));
    addResult(QStringLiteral("health_instance_maximum"),
              health->getMaxHealth(&monster) == TEST_LEGACY_HEALTH && health->isDead(&monster));
    addResult(QStringLiteral("health_source_unchanged"),
              source.getResourceValue(QStringLiteral("hit_points")) == ResourcePair(0, TEST_HEALTH_MAX));

    Characterv2 character;
    character.setFactory(&resourceFactory);
    character.setResourceValue(QStringLiteral("hit_points"), ResourcePair(0, TEST_HEALTH_MAX));
    HealthTestCharacterCombatant characterCombatant(&character);
    characterCombatant.setLayer(layer);
    health->applyDamage(&characterCombatant, TEST_DAMAGE);
    addResult(QStringLiteral("health_character_resource"),
              health->getHealth(&characterCombatant) == TEST_DAMAGE &&
              characterCombatant.getHitPoints() == TEST_DAMAGE &&
              health->getMaxHealth(&characterCombatant) == TEST_HEALTH_MAX);
    addResult(QStringLiteral("health_character_source_unchanged"),
              character.getResourceValue(QStringLiteral("hit_points")) == ResourcePair(0, TEST_HEALTH_MAX));

    QGraphicsScene tokenScene;
    layer->addCombatant(&characterCombatant);
    layer->dmInitialize(&tokenScene);
    QGraphicsPixmapItem* characterItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(layer->getCombatantItem(&characterCombatant));
    const auto tokenIsGrey = [characterItem]() {
        return characterItem && characterItem->pixmap().toImage().isGrayscale();
    };
    addResult(QStringLiteral("daggerheart_pc_healthy_token_colored"),
              characterItem && !tokenIsGrey() && !RuleHealth::combatantIsUnconscious(&characterCombatant));
    health->setHealth(&characterCombatant, TEST_HEALTH_MAX);
    addResult(QStringLiteral("daggerheart_pc_full_track_token_grey"),
              tokenIsGrey() && RuleHealth::combatantIsUnconscious(&characterCombatant) && characterItem->isVisible());
    addResult(QStringLiteral("daggerheart_pc_grey_visual_only"),
              !characterCombatant.hasConditionId(QStringLiteral("unconscious")) && !model.getActiveCombatant());
    health->applyDamage(&characterCombatant, -1);
    addResult(QStringLiteral("daggerheart_pc_healed_token_colored"), characterItem && !tokenIsGrey());
    characterCombatant.clearOverride(QStringLiteral("hit_points"));
    character.setResourceValue(QStringLiteral("hit_points"), ResourcePair(TEST_HEALTH_MAX, TEST_HEALTH_MAX));
    addResult(QStringLiteral("daggerheart_pc_sheet_update_token_grey"), tokenIsGrey());
    layer->dmUninitialize();
    layer->dmInitialize(&tokenScene);
    characterItem = qgraphicsitem_cast<QGraphicsPixmapItem*>(layer->getCombatantItem(&characterCombatant));
    addResult(QStringLiteral("daggerheart_pc_initial_full_track_token_grey"),
              characterItem && characterItem->pixmap().toImage().isGrayscale());
    layer->removeCombatant(&characterCombatant);
    layer->dmUninitialize();

    campaign.getRuleset().setRuleHealth(RuleHealth5e::HealthType);
    health = campaign.getRuleset().getRuleHealth();
    characterCombatant.setLayer(layer);
    health->setHealth(&characterCombatant, TEST_HEALTH_MAX);
    addResult(QStringLiteral("dnd_pc_full_hp_not_unconscious"), !RuleHealth::combatantIsUnconscious(&characterCombatant));
    health->setHealth(&characterCombatant, 0);
    addResult(QStringLiteral("dnd_pc_zero_hp_unconscious"), RuleHealth::combatantIsUnconscious(&characterCombatant));
    health->setHealth(&characterCombatant, 1);
    addResult(QStringLiteral("dnd_pc_healed_not_unconscious"), !RuleHealth::combatantIsUnconscious(&characterCombatant));

    HealthTestFactory scalarFactory(false);
    MonsterClassv2 scalarSource(QStringLiteral("Scalar health test"));
    scalarSource.setFactory(&scalarFactory);
    scalarSource.setIntValue(QStringLiteral("hit_points"), TEST_HEALTH_MAX);
    BattleDialogModelMonsterClass scalarMonster(&scalarSource);
    RuleHealth5e scalarHealth;
    scalarHealth.rollInitial(&scalarMonster);
    scalarHealth.applyDamage(&scalarMonster, TEST_DAMAGE);
    addResult(QStringLiteral("health_5e_unchanged"),
              scalarHealth.getHealth(&scalarMonster) == TEST_HEALTH_MAX - TEST_DAMAGE &&
              scalarHealth.getMaxHealth(&scalarMonster) == TEST_HEALTH_MAX && !scalarHealth.isDead(&scalarMonster));
}

// Headless battle-model regressions (WP-F1): initiative ordering per ruleset
// (K3), fresh per-round resources being spendable (K5) and an active
// initiative event surviving save/reload (K6).
void SmokeTestRunner::checkCombatModel()
{
    HealthTestFactory scalarFactory(false);
    MonsterClassv2 source(QStringLiteral("Combat model test"));
    source.setFactory(&scalarFactory);
    source.setIntValue(QStringLiteral("hit_points"), TEST_HEALTH_MAX);
    const QString resourceName = QStringLiteral("Legendary Actions");
    source.setPerRoundResources(QList<PerRoundResource>() << PerRoundResource(resourceName, TEST_RESOURCE_MAX, QString::fromLatin1(PerRoundResource::RECHARGE_ROUND)));

    Campaign campaign;
    campaign.getRuleset().setRuleInitiative(RuleInitiative2e::InitiativeType);
    EncounterBattle encounter(QString(), &campaign);
    BattleDialogModel model(&encounter);
    LayerTokens* layer = new LayerTokens(&model);
    model.getLayerScene().appendLayer(layer);

    BattleDialogModelMonsterClass high(&source);
    BattleDialogModelMonsterClass mid(&source);
    BattleDialogModelMonsterClass low(&source);
    high.setInitiative(TEST_INITIATIVE_HIGH);
    mid.setInitiative(TEST_INITIATIVE_MID);
    low.setInitiative(TEST_INITIATIVE_LOW);
    model.appendCombatant(&high, layer);
    model.appendCombatant(&mid, layer);
    model.appendCombatant(&low, layer);

    const auto orderIs = [&model](const BattleDialogModelCombatant* first, const BattleDialogModelCombatant* second, const BattleDialogModelCombatant* third) {
        return (model.getCombatantCount() == TEST_SORT_COMBATANT_COUNT) &&
               (model.getCombatant(0) == first) && (model.getCombatant(1) == second) && (model.getCombatant(2) == third);
    };

    model.sortCombatants();
    addResult(QStringLiteral("combat_2e_initiative_lower_first"), orderIs(&low, &mid, &high));

    campaign.getRuleset().setRuleInitiative(RuleInitiative5e::InitiativeType);
    model.sortCombatants();
    addResult(QStringLiteral("combat_5e_initiative_higher_first"), orderIs(&high, &mid, &low));

    const bool freshFull = (!high.hasResourceCounter(resourceName)) && (high.getResourceCount(resourceName) == TEST_RESOURCE_MAX);
    high.setResourceCount(resourceName, high.getResourceCount(resourceName) - 1);
    addResult(QStringLiteral("combat_fresh_resource_spendable"),
              freshFull && (high.getResourceCount(resourceName) == TEST_RESOURCE_MAX - 1) && (mid.getResourceCount(resourceName) == TEST_RESOURCE_MAX));

    layer->removeCombatant(&high);
    layer->removeCombatant(&mid);
    layer->removeCombatant(&low);

    // Active initiative event round-trip, in a battle of its own.
    BattleDialogModel eventModel(&encounter);
    BattleDialogModelInitiativeEvent* event = new BattleDialogModelInitiativeEvent(QStringLiteral("Lair"), TEST_EVENT_INITIATIVE);
    eventModel.appendInitiativeEvent(event);
    eventModel.setActiveCombatant(event);

    QDomDocument savedDoc;
    QDomElement root = savedDoc.createElement(QStringLiteral("battles"));
    QDir target;
    QDomElement saved = eventModel.outputXML(savedDoc, root, target, false);

    BattleDialogModel reloaded(&encounter);
    reloaded.inputXML(saved, false);
    const BattleDialogModelCombatant* active = reloaded.getActiveCombatant();
    addResult(QStringLiteral("combat_active_event_restored"),
              (!event->getID().isNull()) && (active != nullptr) &&
              (dynamic_cast<const BattleDialogModelInitiativeEvent*>(active) != nullptr) && (active->getID() == event->getID()));
}

// Monster token list after a token file is renamed on disk: a refresh drops the
// missing file from the monster, and removing the last token is then safe (it
// used to run past the end of the pixmap list and crash).
void SmokeTestRunner::checkMonsterIcons()
{
    QTemporaryDir tempDir;
    if(!tempDir.isValid())
    {
        addResult(QStringLiteral("monster_icon_tempdir"), false, tempDir.errorString());
        return;
    }

    const bool ownBestiary = (Bestiary::Instance() == nullptr);
    if(ownBestiary)
        Bestiary::Initialize();

    // Absolute paths, so the result doesn't depend on the bestiary's directory
    const QDir root(tempDir.path());
    const QString oldFile = root.filePath(QString::fromLatin1(TEST_ICON_OLD_FILE));
    const QString renamedFile = root.filePath(QString::fromLatin1(TEST_ICON_RENAMED_FILE));
    const QString otherFile = root.filePath(QString::fromLatin1(TEST_ICON_OTHER_FILE));
    QPixmap token(TEST_TOKEN_SIZE, TEST_TOKEN_SIZE);
    token.fill(TEST_TOKEN_COLOR);
    const bool filesWritten = token.save(oldFile) && token.save(otherFile);

    {
        HealthTestFactory factory(false);
        MonsterClassv2 monster(QStringLiteral("Icon Test"));
        monster.setFactory(&factory);
        monster.addIcon(oldFile);
        monster.addIcon(otherFile);
        const bool renamed = QFile::rename(oldFile, renamedFile);
        monster.addIcon(renamedFile);
        const bool setupOk = filesWritten && renamed && (monster.getIconList() == (QStringList() << oldFile << otherFile << renamedFile));

        monster.refreshIconPixmaps();
        const bool refreshed = setupOk && (monster.getIconList() == (QStringList() << otherFile << renamedFile));
        addResult(QStringLiteral("monster_icon_refresh_drops_missing"), refreshed, monster.getIconList().join(QStringLiteral(", ")));

        // Only safe to run when the lists line up: a mismatch here is an out-of-range access, not a failed check
        if(refreshed)
        {
            int dirtyCount = 0;
            QObject::connect(&monster, &MonsterClassv2::dirty, &monster, [&dirtyCount]() { ++dirtyCount; });
            monster.removeIcon(monster.getIconCount() - 1);
            addResult(QStringLiteral("monster_icon_remove_last"),
                      (monster.getIconList() == QStringList(otherFile)) && (dirtyCount == 1) &&
                      (monster.getIconPixmap(DMHelper::PixmapSize_Full, 0).size() == token.size()));
        }
        else
        {
            addResult(QStringLiteral("monster_icon_remove_last"), false, QStringLiteral("not run: the refresh check failed"));
        }
    }

    // A token picked with a file dialog has an absolute path, a refresh finds the same file relative to the
    // bestiary: it has to stay one token, however it was added. Only on a bestiary created here, as this moves it.
    if(ownBestiary)
    {
        Bestiary::Instance()->setDirectory(root);
        const QString otherName = QString::fromLatin1(TEST_ICON_OTHER_FILE);
        const QString renamedName = QString::fromLatin1(TEST_ICON_RENAMED_FILE);

        HealthTestFactory factory(false);
        MonsterClassv2 monster(QStringLiteral("Icon Test"));
        monster.setFactory(&factory);
        const int addedIndex = monster.addIcon(otherFile);
        const int repeatedIndex = monster.addIcon(QStringLiteral("./") + otherName);
        const bool added = (addedIndex == 0) && (repeatedIndex == addedIndex) && (monster.getIconList() == QStringList(otherName));
        monster.searchForIcons();
        monster.searchForIcons();
        addResult(QStringLiteral("monster_icon_add_then_refresh_no_duplicate"),
                  added && (monster.getIconList() == (QStringList() << otherName << renamedName)),
                  monster.getIconList().join(QStringLiteral(", ")));

        monster.setIcon(0, otherFile);
        addResult(QStringLiteral("monster_icon_replace_stored_relative"), monster.getIcon(0) == otherName, monster.getIcon(0));
    }
    else
    {
        addResult(QStringLiteral("monster_icon_add_then_refresh_no_duplicate"), false, QStringLiteral("not run: a bestiary is already loaded"));
    }

    if(ownBestiary)
        Bestiary::Shutdown();
}

// Shipped ruleset data (WP-F2, K11): every ruleset's data files exist and load
// the way the app reads them, and the converted 3.5e bestiary carries clean
// numeric fields. Parses files directly: the template/bestiary loaders show
// modal message boxes on failure, which would hang a headless run.
void SmokeTestRunner::checkRulesetData()
{
    const QString rulesetPath = TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_RULESET_FILE));
    QDomDocument rulesetDoc;
    const QString rulesetError = readXmlFile(rulesetPath, rulesetDoc);
    addResult(QStringLiteral("ruleset_list"), rulesetError.isEmpty(), rulesetError);
    if(!rulesetError.isEmpty())
        return;

    const QDir rulesetDir = QFileInfo(rulesetPath).absoluteDir();
    const QStringList templateKeys = { QStringLiteral("characterdata"), QStringLiteral("monsterdata"), QStringLiteral("spelldata") };
    const QStringList uiKeys = { QStringLiteral("characterui"), QStringLiteral("monsterui"), QStringLiteral("combatantui"), QStringLiteral("spellui") };
    const QStringList dataKeys = { QStringLiteral("spellbook"), QStringLiteral("conditions") };
    static const QRegularExpression nonWordChars(QStringLiteral("[^A-Za-z0-9]+"));
    int playerFieldTemplates = 0;
    QStringList playerFieldProblems;

    QDomElement rulesetElement = rulesetDoc.documentElement().firstChildElement(QStringLiteral("ruleset"));
    while(!rulesetElement.isNull())
    {
        const QString rulesetName = rulesetElement.attribute(QStringLiteral("name"));
        QStringList problems;
        const auto pathFor = [&rulesetElement, &rulesetDir](const QString& key) {
            const QString value = rulesetElement.attribute(key);
            return value.isEmpty() ? QString() : rulesetDir.absoluteFilePath(value);
        };

        for(const QString& key : templateKeys)
        {
            const QString path = pathFor(key);
            if(path.isEmpty())
                continue;
            QDomDocument doc;
            QString error = readXmlFile(path, doc);
            if(error.isEmpty() && (doc.documentElement().tagName() != QString::fromLatin1(TemplateFactory::TEMPLATEVALUES[TemplateFactory::TemplateType_template])))
                error = QStringLiteral("unexpected template root in ") + QFileInfo(path).fileName();
            if(!error.isEmpty())
                problems.append(error);
            else if(key == QStringLiteral("characterdata"))
                checkCharacterPlayerField(doc, rulesetName, playerFieldTemplates, playerFieldProblems);
        }

        for(const QString& key : uiKeys)
        {
            const QString path = pathFor(key);
            if(!path.isEmpty() && !QFile::exists(path))
                problems.append(QStringLiteral("missing: ") + path);
        }

        for(const QString& key : dataKeys)
        {
            const QString path = pathFor(key);
            if(path.isEmpty())
                continue;
            QDomDocument doc;
            const QString error = readXmlFile(path, doc);
            if(!error.isEmpty())
                problems.append(error);
        }

        // The DM Screen is optional, but a ruleset that names one must ship a readable file with at least one tab
        const QString dmScreenPath = pathFor(QStringLiteral("dmscreen"));
        if(!dmScreenPath.isEmpty())
        {
            QDomDocument doc;
            QString error = readXmlFile(dmScreenPath, doc);
            if(error.isEmpty() && (doc.documentElement().tagName() != QStringLiteral("dmscreen")))
                error = QStringLiteral("unexpected DM Screen root in ") + QFileInfo(dmScreenPath).fileName();
            else if(error.isEmpty() && doc.documentElement().firstChildElement(QStringLiteral("tab")).isNull())
                error = QStringLiteral("DM Screen has no tabs: ") + QFileInfo(dmScreenPath).fileName();
            if(!error.isEmpty())
                problems.append(error);
        }

        QDomDocument bestiaryDoc;
        const QString bestiaryError = readXmlFile(pathFor(QStringLiteral("bestiary")), bestiaryDoc);
        QDomElement bestiaryElement;
        if(!bestiaryError.isEmpty())
        {
            problems.append(bestiaryError);
        }
        else
        {
            bestiaryElement = bestiaryDoc.documentElement().firstChildElement(QStringLiteral("bestiary"));
            if((bestiaryDoc.documentElement().tagName() != QStringLiteral("root")) || bestiaryElement.isNull())
                problems.append(QStringLiteral("bestiary is not <root><bestiary>"));
            else if(bestiaryElement.attribute(QStringLiteral("majorversion")).toInt() != DMHelper::BESTIARY_MAJOR_VERSION)
                problems.append(QStringLiteral("incompatible bestiary major version ") + bestiaryElement.attribute(QStringLiteral("majorversion")));
            else if(bestiaryElement.firstChildElement(QStringLiteral("monster")).attribute(QStringLiteral("name")).isEmpty())
                problems.append(QStringLiteral("bestiary has no named monsters"));
        }

        const QString checkName = QStringLiteral("ruleset_data_") + QString(rulesetName).replace(nonWordChars, QStringLiteral("_"));
        addResult(checkName, problems.isEmpty(), problems.join(QStringLiteral("; ")));

        if((rulesetName == QString::fromLatin1(TEST_35E_RULESET)) && (!bestiaryElement.isNull()))
        {
            QDomElement monster = bestiaryElement.firstChildElement(QStringLiteral("monster"));
            while((!monster.isNull()) && (monster.attribute(QStringLiteral("name")) != QString::fromLatin1(TEST_35E_MONSTER)))
                monster = monster.nextSiblingElement(QStringLiteral("monster"));

            bool armorOk = false;
            bool hitPointsOk = false;
            bool initiativeOk = false;
            const bool found = !monster.isNull();
            const int armorClass = monster.attribute(QStringLiteral("armor_class")).toInt(&armorOk);
            const int hitPoints = monster.attribute(QStringLiteral("hit_points")).toInt(&hitPointsOk);
            const int initiative = monster.attribute(QStringLiteral("dmh:initiativeMod")).toInt(&initiativeOk);
            const Dice hitDice(monster.attribute(QStringLiteral("hit_dice")));
            addResult(QStringLiteral("ruleset_data_3_5e_monster_fields"),
                      found && armorOk && (armorClass == TEST_35E_ARMOR_CLASS) &&
                      hitPointsOk && (hitPoints == TEST_35E_HIT_POINTS) &&
                      initiativeOk && (initiative == TEST_35E_INITIATIVE) &&
                      (hitDice.toString() == QString::fromLatin1(TEST_35E_HIT_DICE)),
                      found ? QString() : QStringLiteral("monster not found: ") + QString::fromLatin1(TEST_35E_MONSTER));
        }

        rulesetElement = rulesetElement.nextSiblingElement(QStringLiteral("ruleset"));
    }

    // Viewer identity (dev/specs/viewer-identity.md, D3): a joining player is stored in the PC's "player" value
    if(playerFieldTemplates == 0)
        playerFieldProblems.prepend(QStringLiteral("no character templates found"));
    addResult(QStringLiteral("ruleset_character_player_field"), playerFieldProblems.isEmpty(),
              playerFieldProblems.isEmpty() ? QStringLiteral("%1 templates").arg(playerFieldTemplates) : playerFieldProblems.join(QStringLiteral("; ")));
}

void SmokeTestRunner::checkCharacterPlayerField(const QDomDocument& doc, const QString& rulesetName, int& templateCount, QStringList& problems)
{
    ++templateCount;
    QDomElement attribute = doc.documentElement().firstChildElement(QStringLiteral("dmh:attribute"));
    while(!attribute.isNull())
    {
        if(attribute.attribute(QStringLiteral("name")) == QStringLiteral("player"))
        {
            if(attribute.attribute(QStringLiteral("type")) != QStringLiteral("dmh:string"))
                problems.append(rulesetName + QStringLiteral(": player is not dmh:string"));
            return;
        }
        attribute = attribute.nextSiblingElement(QStringLiteral("dmh:attribute"));
    }
    problems.append(rulesetName + QStringLiteral(": no player attribute"));
}

// Data file install rules (dev/architecture/data-files.md): copy when missing,
// leave user data alone, and on a version refresh replace an app-owned file
// only after moving a differing user copy to backup.
void SmokeTestRunner::checkDataFileInstall()
{
    QTemporaryDir tempDir;
    if(!tempDir.isValid())
    {
        addResult(QStringLiteral("data_install_tempdir"), false, tempDir.errorString());
        return;
    }

    const QDir root(tempDir.path());
    root.mkpath(QStringLiteral("app"));
    root.mkpath(QStringLiteral("user"));
    const QString fileName = QString::fromLatin1(TEST_INSTALL_FILE);
    const QString source = root.filePath(QStringLiteral("app/") + fileName);
    const QString destination = root.filePath(QStringLiteral("user/") + fileName);
    const QString backupDir = root.filePath(QString::fromLatin1(TEST_INSTALL_BACKUP_DIR));
    const QString tag = QString::fromLatin1(TEST_INSTALL_TAG);
    const QByteArray shipped(TEST_INSTALL_SHIPPED);
    const QByteArray user(TEST_INSTALL_USER);
    const auto backupCount = [&backupDir]() { return QDir(backupDir).entryList(QDir::Files).count(); };

    writeTestFile(source, TEST_INSTALL_SHIPPED);
    const bool copied = OptionsContainer::installAppFile(source, destination, false, backupDir, tag);
    addResult(QStringLiteral("data_install_copy_if_missing"), copied && (readTestFile(destination) == shipped));

    writeTestFile(destination, TEST_INSTALL_USER);
    OptionsContainer::installAppFile(source, destination, false, backupDir, tag);
    addResult(QStringLiteral("data_install_user_data_kept"), (readTestFile(destination) == user) && (backupCount() == 0));

    OptionsContainer::installAppFile(source, destination, true, backupDir, tag);
    const QStringList backups = QDir(backupDir).entryList(QDir::Files);
    addResult(QStringLiteral("data_install_refresh_backs_up"),
              (readTestFile(destination) == shipped) && (backups.count() == 1) &&
              backups.first().contains(tag) && (readTestFile(QDir(backupDir).filePath(backups.first())) == user));

    OptionsContainer::installAppFile(source, destination, true, backupDir, tag);
    addResult(QStringLiteral("data_install_identical_no_backup"), (readTestFile(destination) == shipped) && (backupCount() == 1));

    // Reset File Locations (K22): a whole folder is replaced, edited copies go to backup, user-added files stay
    QDir resetRoot(tempDir.path());
    resetRoot.mkpath(QString::fromLatin1(TEST_RESET_SHIPPED_DIR));
    resetRoot.mkpath(QString::fromLatin1(TEST_RESET_USER_DIR));
    const QDir resetShipped(resetRoot.filePath(QString::fromLatin1(TEST_RESET_SHIPPED_DIR)));
    const QDir resetUser(resetRoot.filePath(QString::fromLatin1(TEST_RESET_USER_DIR)));
    const QString resetBackup = resetRoot.filePath(QString::fromLatin1(TEST_RESET_BACKUP_DIR));
    const QString editedName = QString::fromLatin1(TEST_RESET_EDITED_FILE);
    const QString sameName = QString::fromLatin1(TEST_RESET_SAME_FILE);
    const QString ownName = QString::fromLatin1(TEST_RESET_OWN_FILE);
    const bool resetWritten = writeTestFile(resetShipped.filePath(editedName), TEST_INSTALL_SHIPPED) &&
                              writeTestFile(resetShipped.filePath(sameName), TEST_INSTALL_SHIPPED) &&
                              writeTestFile(resetUser.filePath(editedName), TEST_INSTALL_USER) &&
                              writeTestFile(resetUser.filePath(sameName), TEST_INSTALL_SHIPPED) &&
                              writeTestFile(resetUser.filePath(ownName), TEST_INSTALL_USER);

    const int resetFailures = OptionsContainer::installAppFiles(resetShipped, QStringList(QStringLiteral("*.xml")), resetUser, true,
                                                                resetBackup, OptionsContainer::getResetBackupTag());
    const QStringList resetBackups = QDir(resetBackup).entryList(QDir::Files);
    const QString resetBackupList = resetBackups.join(QStringLiteral(", "));
    addResult(QStringLiteral("data_install_reset_backs_up_user_data"),
              resetWritten && (resetFailures == 0) &&
              (readTestFile(resetUser.filePath(editedName)) == shipped) &&
              (readTestFile(resetUser.filePath(sameName)) == shipped) &&
              (readTestFile(resetUser.filePath(ownName)) == user) &&
              (resetBackups.count() == 1) && resetBackups.first().contains(OptionsContainer::getResetBackupTag()) &&
              (readTestFile(QDir(resetBackup).filePath(resetBackups.first())) == user),
              resetBackupList);

    // Ruleset registry flags (K23): combatantDone is read under its documented name
    const QString registryPath = root.filePath(QString::fromLatin1(TEST_REGISTRY_FILE));
    writeTestFile(registryPath, TEST_REGISTRY_CONTENT);
    RuleFactory registry(registryPath, QString());
    addResult(QStringLiteral("ruleset_registry_combatant_done"),
              registry.getRulesetTemplate(QString::fromLatin1(TEST_REGISTRY_DONE_NAME))._combatantDone &&
              (!registry.getRulesetTemplate(QString::fromLatin1(TEST_REGISTRY_NOT_DONE_NAME))._combatantDone));
}

void SmokeTestRunner::checkEmbeddedResources()
{
    const QStringList resources = {
        QString(":/img/data/dmhelper_opaque.png"),
        QString(":/img/data/fonts/Rellanic-Agx7.ttf"),
        QString(":/img/data/fonts/Davek-vGXA.ttf"),
        QString(":/img/data/fonts/Iokharic-dqvK.ttf"),
        QString(":/img/data/plus.png")
    };

    for(const QString& res : resources)
    {
        bool exists = QFile::exists(res);
        QString shortName = res.mid(res.lastIndexOf('/') + 1);
        addResult(QString("embedded_") + shortName, exists, exists ? QString() : QString("not found: ") + res);
    }
}

void SmokeTestRunner::checkFontRegistration()
{
    const QStringList fonts = {
        QString(":/img/data/fonts/Rellanic-Agx7.ttf"),
        QString(":/img/data/fonts/Davek-vGXA.ttf"),
        QString(":/img/data/fonts/Iokharic-dqvK.ttf")
    };

    for(const QString& font : fonts)
    {
        int id = QFontDatabase::addApplicationFont(font);
        QString shortName = font.mid(font.lastIndexOf('/') + 1);
        addResult(QString("font_") + shortName, id >= 0, id >= 0 ? QString() : QString("registration failed"));
    }
}

void SmokeTestRunner::checkAppResources()
{
    QStringList expected = OptionsContainer::getExpectedAppResources();
    for(const QString& filePath : expected)
    {
        bool exists = QFile::exists(filePath);
        QString shortName = QFileInfo(filePath).fileName();
        addResult(QString("app_resource_") + shortName, exists, exists ? QString() : QString("not found: ") + filePath);
    }
}

void SmokeTestRunner::checkAppDirectories()
{
    QStringList expected = OptionsContainer::getExpectedAppDirectories();
    for(const QString& dirPath : expected)
    {
        bool exists = QDir(dirPath).exists();
        QString shortName = QDir(dirPath).dirName();
        addResult(QString("app_dir_") + shortName, exists, exists ? QString() : QString("not found: ") + dirPath);
    }
}

void SmokeTestRunner::checkVlcFiles()
{
    QString appDir = QCoreApplication::applicationDirPath();

#ifdef Q_OS_MAC
    QDir frameworksDir(appDir);
    frameworksDir.cdUp();
    QString libPath = frameworksDir.filePath(QString("Frameworks/libvlc.dylib"));
    QString pluginsPath = frameworksDir.filePath(QString("Frameworks/plugins"));

    addResult(QString("vlc_library"), QFile::exists(libPath), QFile::exists(libPath) ? QString() : QString("not found: ") + libPath);
    addResult(QString("vlc_plugins_dir"), QDir(pluginsPath).exists(), QDir(pluginsPath).exists() ? QString() : QString("not found: ") + pluginsPath);
#else
    QString libPath = appDir + QString("/libvlc.dll");
    QString pluginsPath = appDir + QString("/plugins/plugins.dat");

    addResult(QString("vlc_library"), QFile::exists(libPath), QFile::exists(libPath) ? QString() : QString("not found: ") + libPath);
    addResult(QString("vlc_plugins_dat"), QFile::exists(pluginsPath), QFile::exists(pluginsPath) ? QString() : QString("not found: ") + pluginsPath);
#endif
}

void SmokeTestRunner::checkVlcInit()
{
    // Create a standalone VLC instance with --reset-plugins-cache to avoid
    // stale cache errors that produce massive stderr noise on CI.
    const char *args[] = {
        "--reset-plugins-cache",
        "--no-audio",
        "--no-video",
        "--verbose=0",
        ""
    };

    libvlc_instance_t* instance = libvlc_new(sizeof(args) / sizeof(*args), args);
    bool ok = (instance != nullptr);
    addResult(QString("vlc_init"), ok, ok ? QString() : QString("libvlc_new returned null"));
    if(instance)
        libvlc_release(instance);
}

void SmokeTestRunner::checkOpenGL()
{
    if(_skipOpenGL)
    {
        addSkipped(QString("opengl_context"), QString("skipped via --skip-opengl"));
        return;
    }

    QOffscreenSurface surface;
    surface.create();
    if(!surface.isValid())
    {
        addResult(QString("opengl_context"), false, QString("QOffscreenSurface creation failed"));
        return;
    }

    QOpenGLContext context;
    bool created = context.create();
    if(!created)
    {
        addResult(QString("opengl_context"), false, QString("QOpenGLContext creation failed"));
        surface.destroy();
        return;
    }

    context.makeCurrent(&surface);
    QSurfaceFormat fmt = context.format();
    QString version = QString::number(fmt.majorVersion()) + QString(".") + QString::number(fmt.minorVersion());
    context.doneCurrent();
    surface.destroy();

    addResult(QString("opengl_context"), true, version);
}

// Dice (WP5c, smoke S22): parsing, roll bounds, and that the Dice class itself keeps a
// negative modifier (K12 is in the Roll Dice dialog, not here).
void SmokeTestRunner::checkDice()
{
    Dice dice(QString::fromLatin1(TEST_DICE_EXPRESSION));
    addResult(QStringLiteral("dice_parse"),
              (dice.getCount() == TEST_DICE_COUNT) && (dice.getType() == TEST_DICE_TYPE) && (dice.getBonus() == TEST_DICE_BONUS),
              dice.toString());

    int low = TEST_DICE_MAX;
    int high = TEST_DICE_MIN;
    bool inBounds = true;
    for(int i = 0; i < TEST_DICE_ROLLS; ++i)
    {
        const int result = dice.roll();
        inBounds = inBounds && (result >= TEST_DICE_MIN) && (result <= TEST_DICE_MAX);
        low = qMin(low, result);
        high = qMax(high, result);
    }
    addResult(QStringLiteral("dice_roll_bounds"), inBounds, QStringLiteral("observed %1..%2").arg(low).arg(high));

    const Dice negative(QString::fromLatin1(TEST_DICE_NEGATIVE));
    addResult(QStringLiteral("dice_negative_modifier_parsed"), negative.getBonus() == TEST_DICE_NEGATIVE_BONUS, negative.toString());
}

// Calendar arithmetic (WP5c, smoke S23) with the shipped calendar file.
void SmokeTestRunner::checkCalendar()
{
    const QString calendarPath = TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_CALENDAR_FILE));
    if(!QFile::exists(calendarPath))
    {
        addResult(QStringLiteral("calendar_file"), false, QStringLiteral("missing: ") + calendarPath);
        return;
    }

    BasicDateServer::Initialize(calendarPath);
    if(!BasicDateServer::Instance())
    {
        addResult(QStringLiteral("calendar_file"), false, QStringLiteral("date server not created"));
        return;
    }
    BasicDateServer::Instance()->setActiveCalendar(QString::fromLatin1(TEST_CALENDAR_NAME));

    BasicDate yearEnd(TEST_LAST_DECEMBER_DAY, TEST_DECEMBER, TEST_COMMON_YEAR);
    yearEnd.addDay();
    addResult(QStringLiteral("calendar_year_rollover"),
              (yearEnd.day() == 1) && (yearEnd.month() == 1) && (yearEnd.year() == TEST_COMMON_YEAR + 1),
              yearEnd.toStringDDMMYYYY());

    BasicDate leap(TEST_LAST_FEBRUARY_DAY, TEST_FEBRUARY, TEST_LEAP_YEAR);
    leap.addDay();
    addResult(QStringLiteral("calendar_leap_day"),
              (leap.day() == TEST_LEAP_DAY) && (leap.month() == TEST_FEBRUARY),
              leap.toStringDDMMYYYY());

    BasicDate common(TEST_LAST_FEBRUARY_DAY, TEST_FEBRUARY, TEST_COMMON_YEAR);
    common.addDay();
    addResult(QStringLiteral("calendar_common_year_march"),
              (common.day() == 1) && (common.month() == TEST_MARCH),
              common.toStringDDMMYYYY());
}

// Smoke fixture pack (WP5b/5c): the files in testdata/smoke parse the way the app reads them,
// and the fixture campaign survives a load / save / load round trip with its tree and its
// private text intact. Skipped unless CTest passes the fixture folder in DMH_SMOKE_DATA.
void SmokeTestRunner::checkSmokeFixtures()
{
    const QString fixtureRoot = qEnvironmentVariable(TEST_FIXTURE_ENV);
    if(fixtureRoot.isEmpty())
    {
        addSkipped(QStringLiteral("smoke_fixture"), QString::fromLatin1(TEST_FIXTURE_ENV) + QStringLiteral(" not set"));
        return;
    }
    const QDir fixtureDir(fixtureRoot);

    // Files present
    QStringList missing;
    QStringList required = { QString::fromLatin1(TEST_FIXTURE_CAMPAIGN), QString::fromLatin1(TEST_FIXTURE_BESTIARY),
                             QString::fromLatin1(TEST_FIXTURE_TABLE), QString::fromLatin1(TEST_FIXTURE_LINKED) };
    for(const char* image : TEST_FIXTURE_IMAGES)
        required.append(QString::fromLatin1(image));
    for(const char* tone : TEST_FIXTURE_TONES)
        required.append(QString::fromLatin1(tone));
    for(const QString& name : std::as_const(required))
    {
        if(!fixtureDir.exists(name))
            missing.append(name);
    }
    addResult(QStringLiteral("smoke_fixture_files"), missing.isEmpty(), missing.join(QStringLiteral(", ")));

    // Images readable
    QStringList badImages;
    for(const char* image : TEST_FIXTURE_IMAGES)
    {
        QImageReader reader(fixtureDir.filePath(QString::fromLatin1(image)));
        if(!reader.canRead() || reader.read().isNull())
            badImages.append(QString::fromLatin1(image));
    }
    addResult(QStringLiteral("smoke_fixture_images"), badImages.isEmpty(), badImages.join(QStringLiteral(", ")));

    // Bestiary: compatible version and the sentinel monster's numbers
    QDomDocument bestiaryDoc;
    QString bestiaryProblem = readXmlFile(fixtureDir.filePath(QString::fromLatin1(TEST_FIXTURE_BESTIARY)), bestiaryDoc);
    if(bestiaryProblem.isEmpty())
    {
        const QDomElement bestiary = bestiaryDoc.documentElement().firstChildElement(QStringLiteral("bestiary"));
        int monsterCount = 0;
        QDomElement sentinel;
        for(QDomElement monster = bestiary.firstChildElement(QStringLiteral("monster")); !monster.isNull(); monster = monster.nextSiblingElement(QStringLiteral("monster")))
        {
            ++monsterCount;
            if(monster.attribute(QStringLiteral("name")) == QString::fromLatin1(TEST_FIXTURE_MONSTER))
                sentinel = monster;
        }
        const Dice hitDice(sentinel.attribute(QStringLiteral("hit_dice")));
        if(bestiary.attribute(QStringLiteral("majorversion")).toInt() != DMHelper::BESTIARY_MAJOR_VERSION)
            bestiaryProblem = QStringLiteral("incompatible major version");
        else if(monsterCount != TEST_FIXTURE_MONSTER_COUNT)
            bestiaryProblem = QStringLiteral("%1 monsters").arg(monsterCount);
        else if((sentinel.attribute(QStringLiteral("armor_class")).toInt() != TEST_FIXTURE_MONSTER_AC) ||
                (sentinel.attribute(QStringLiteral("hit_points")).toInt() != TEST_FIXTURE_MONSTER_HP) ||
                (hitDice.toString() != Dice(QString::fromLatin1(TEST_FIXTURE_MONSTER_HIT_DICE)).toString()))
            bestiaryProblem = QStringLiteral("sentinel monster values differ");
    }
    addResult(QStringLiteral("smoke_fixture_bestiary"), bestiaryProblem.isEmpty(), bestiaryProblem);

    // Random table
    QDomDocument tableDoc;
    QString tableProblem = readXmlFile(fixtureDir.filePath(QString::fromLatin1(TEST_FIXTURE_TABLE)), tableDoc);
    if(tableProblem.isEmpty())
    {
        const QDomElement list = tableDoc.documentElement();
        int entries = 0;
        for(QDomElement entry = list.firstChildElement(QStringLiteral("entry")); !entry.isNull(); entry = entry.nextSiblingElement(QStringLiteral("entry")))
            ++entries;
        if((list.tagName() != QStringLiteral("dmhelperlist")) || (entries != TEST_FIXTURE_TABLE_ENTRIES))
            tableProblem = QStringLiteral("root %1, %2 entries").arg(list.tagName()).arg(entries);
    }
    addResult(QStringLiteral("smoke_fixture_table"), tableProblem.isEmpty(), tableProblem);

    // Campaign: load, save, load again
    QDomDocument campaignDoc;
    const QString campaignProblem = readXmlFile(fixtureDir.filePath(QString::fromLatin1(TEST_FIXTURE_CAMPAIGN)), campaignDoc);
    const QDomElement campaignElement = Campaign::findCampaignElement(campaignDoc.documentElement());
    if((!campaignProblem.isEmpty()) || (campaignElement.isNull()))
    {
        addResult(QStringLiteral("smoke_fixture_campaign_load"), false, campaignProblem.isEmpty() ? QStringLiteral("no campaign element") : campaignProblem);
        return;
    }

    // The campaign loader needs the ruleset registry and the date server, as at app start
    RuleFactory::Initialize(TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_RULESET_FILE)), QString());
    BasicDateServer::Initialize(TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_CALENDAR_FILE)));

    // Relative paths in a campaign resolve against its folder (MainWindow::openCampaign does the same)
    const QString previousDir = QDir::currentPath();
    QDir::setCurrent(fixtureDir.absolutePath());

    Campaign loaded;
    loaded.inputXML(campaignElement, false);
    loaded.postProcessXML(campaignElement, false);
    const QString loadedProblem = checkFixtureTree(loaded);
    addResult(QStringLiteral("smoke_fixture_campaign_load"), loaded.isValid() && loadedProblem.isEmpty(), loadedProblem);

    QHash<QString, CampaignObjectBase*> loadedObjects;
    collectObjects(&loaded, loadedObjects);
    const EncounterTextLinked* linked = dynamic_cast<const EncounterTextLinked*>(loadedObjects.value(QStringLiteral("Linked Lore")));
    addResult(QStringLiteral("smoke_fixture_linked_text"),
              (linked != nullptr) && linked->getText().contains(QString::fromLatin1(TEST_FIXTURE_LINKED_SENTINEL)),
              linked ? linked->getLinkedFile() : QStringLiteral("no linked entry"));

    // Saved in memory only, "as if" next to the fixture, so relative paths stay valid. Nothing is written to disk.
    QDomDocument savedDoc(QStringLiteral("DMHelperXML"));
    QDomElement savedRoot = savedDoc.createElement(QStringLiteral("root"));
    savedDoc.appendChild(savedRoot);
    QDir targetDir(fixtureDir.absolutePath());
    const QDomElement savedCampaign = loaded.outputXML(savedDoc, savedRoot, targetDir, false);

    Campaign reloaded;
    reloaded.inputXML(savedCampaign, false);
    reloaded.postProcessXML(savedCampaign, false);
    const QString reloadedProblem = checkFixtureTree(reloaded);
    addResult(QStringLiteral("smoke_fixture_campaign_roundtrip"),
              reloaded.isValid() && reloadedProblem.isEmpty() &&
              (savedCampaign.attribute(QStringLiteral("majorVersion")).toInt() == DMHelper::CAMPAIGN_MAJOR_VERSION),
              reloadedProblem);

    QDir::setCurrent(previousDir);
}

// Entries are post-processed in file order, so a battle that comes before the battle it takes a layer from used to
// find that battle without its layers: the reference stayed empty (no map picture, no fog). Built in memory with the
// referring battle first, then loaded from its XML, saved and loaded again.
void SmokeTestRunner::checkLayerReferenceOrder()
{
    RuleFactory::Initialize(TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_RULESET_FILE)), QString());
    BasicDateServer::Initialize(TemplateFactory::getAbsoluteTemplateFile(QString::fromLatin1(TEST_CALENDAR_FILE)));

    Campaign source(QString::fromLatin1(TEST_REFERENCE_CAMPAIGN));
    EncounterBattle* referringBattle = new EncounterBattle(QString::fromLatin1(TEST_REFERENCE_BATTLE));
    EncounterBattle* mapBattle = new EncounterBattle(QString::fromLatin1(TEST_REFERENCE_MAP));
    source.addObject(referringBattle);
    source.addObject(mapBattle);

    BattleDialogModel* mapModel = new BattleDialogModel(mapBattle);
    mapBattle->setBattleDialogModel(mapModel);
    LayerBlank* mapLayer = new LayerBlank(QString::fromLatin1(TEST_REFERENCE_LAYER), TEST_REFERENCE_LAYER_COLOR);
    mapLayer->setPosition(TEST_REFERENCE_LAYER_POSITION);
    mapLayer->setSize(TEST_REFERENCE_LAYER_SIZE);
    mapModel->getLayerScene().appendLayer(mapLayer);

    BattleDialogModel* referringModel = new BattleDialogModel(referringBattle);
    referringBattle->setBattleDialogModel(referringModel);
    referringModel->getLayerScene().appendLayer(new LayerReference(mapBattle, mapLayer, mapLayer->getOrder()));

    const QUuid referringId = referringBattle->getID();
    const QUuid mapLayerId = mapLayer->getID();

    // Empty when the referring battle's reference shows the map battle's layer where that layer is
    auto referenceProblem = [&](Campaign& campaign) -> QString
    {
        EncounterBattle* battle = dynamic_cast<EncounterBattle*>(campaign.getObjectById(referringId));
        if((!battle) || (!battle->getBattleDialogModel()))
            return QStringLiteral("no referring battle model");

        LayerScene& scene = battle->getBattleDialogModel()->getLayerScene();
        for(int i = 0; i < scene.layerCount(); ++i)
        {
            LayerReference* reference = dynamic_cast<LayerReference*>(scene.layerAt(i));
            if(!reference)
                continue;
            if(!reference->getReferenceLayer())
                return QStringLiteral("reference not resolved");
            if(reference->getReferenceLayer()->getID() != mapLayerId)
                return QStringLiteral("reference shows another layer");
            if((reference->getPosition() != TEST_REFERENCE_LAYER_POSITION) || (reference->getSize() != TEST_REFERENCE_LAYER_SIZE))
                return QStringLiteral("reference position/size not copied");
            return QString();
        }
        return QStringLiteral("no reference layer");
    };

    auto saveCampaign = [](Campaign& campaign, QDomDocument& doc) -> QDomElement
    {
        QDomElement root = doc.createElement(QStringLiteral("root"));
        doc.appendChild(root);
        QDir targetDir(QDir::currentPath());
        return campaign.outputXML(doc, root, targetDir, false);
    };

    QDomDocument firstDoc(QStringLiteral("DMHelperXML"));
    const QDomElement firstElement = saveCampaign(source, firstDoc);
    const QDomElement firstBattle = firstElement.firstChildElement(QStringLiteral("battle-object"));
    const bool battleFirst = (firstBattle.attribute(QStringLiteral("_baseID")) == referringId.toString());

    Campaign loaded;
    loaded.inputXML(firstElement, false);
    loaded.postProcessXML(firstElement, false);
    const QString loadedProblem = referenceProblem(loaded);
    addResult(QStringLiteral("layer_reference_before_target_load"), battleFirst && loadedProblem.isEmpty(),
              battleFirst ? loadedProblem : QStringLiteral("referring battle not first in the file"));

    QDomDocument secondDoc(QStringLiteral("DMHelperXML"));
    const QDomElement secondElement = saveCampaign(loaded, secondDoc);
    Campaign reloaded;
    reloaded.inputXML(secondElement, false);
    reloaded.postProcessXML(secondElement, false);
    const QString reloadedProblem = referenceProblem(reloaded);
    addResult(QStringLiteral("layer_reference_before_target_roundtrip"), reloadedProblem.isEmpty(), reloadedProblem);
}

// A grabbed Player's Window frame keeps the colours it was drawn with, also after the conversion the transition and
// the still picture make for their textures (Format_RGBA8888). Both grab layouts are checked.
void SmokeTestRunner::checkOpaqueFrame()
{
    struct GrabLayout { QImage::Format grabFormat; QImage::Format straightFormat; const char* name; };
    const GrabLayout layouts[] = { { QImage::Format_RGBA8888_Premultiplied, QImage::Format_RGBA8888, "rgba8888" },
                                   { QImage::Format_ARGB32_Premultiplied, QImage::Format_ARGB32, "argb32" } };
    for(const GrabLayout& layout : layouts)
    {
        // Filled through the straight-alpha twin of the format, so the bytes are the pixel as the framebuffer holds it
        QImage grabbed(TEST_FRAME_SIZE, TEST_FRAME_SIZE, layout.straightFormat);
        grabbed.fill(QColor(TEST_FRAME_RED, TEST_FRAME_GREEN, TEST_FRAME_BLUE, TEST_FRAME_ALPHA));
        grabbed.reinterpretAsFormat(layout.grabFormat);

        const QImage opaque = PublishGLFrame::opaqueFrame(grabbed);
        const QColor uploaded = opaque.convertToFormat(QImage::Format_RGBA8888).pixelColor(0, 0);
        const QColor unfixed = grabbed.convertToFormat(QImage::Format_RGBA8888).pixelColor(0, 0);
        const bool kept = (!opaque.hasAlphaChannel()) &&
                          (uploaded == QColor(TEST_FRAME_RED, TEST_FRAME_GREEN, TEST_FRAME_BLUE));
        addResult(QStringLiteral("player_grab_colours_kept_%1").arg(QString::fromLatin1(layout.name)), kept,
                  QStringLiteral("fixed %1,%2,%3,%4 unfixed %5,%6,%7,%8")
                      .arg(uploaded.red()).arg(uploaded.green()).arg(uploaded.blue()).arg(uploaded.alpha())
                      .arg(unfixed.red()).arg(unfixed.green()).arg(unfixed.blue()).arg(unfixed.alpha()));
    }
}

// Saving the campaign doesn't touch linked files: a missing file isn't recreated as an empty one, and a change made
// in another program while the entry isn't open survives. Edits made in DMHelper are written by setText().
void SmokeTestRunner::checkLinkedTextSave()
{
    QTemporaryDir tempDir;
    if(!tempDir.isValid())
    {
        addResult(QStringLiteral("linked_text_tempdir"), false, tempDir.errorString());
        return;
    }

    QDir root(tempDir.path());
    const QString linkedFile = root.filePath(QString::fromLatin1(TEST_LINKED_FILE));
    const QString missingFile = root.filePath(QString::fromLatin1(TEST_LINKED_MISSING_FILE));
    const QString originalText = QString::fromLatin1(TEST_LINKED_ORIGINAL);
    const QString externalText = QString::fromLatin1(TEST_LINKED_EXTERNAL);
    const QString editedText = QString::fromLatin1(TEST_LINKED_EDITED);

    QDomDocument doc(QStringLiteral("DMHelperXML"));
    QDomElement rootElement = doc.createElement(QStringLiteral("root"));
    doc.appendChild(rootElement);

    EncounterTextLinked missing(QStringLiteral("Missing"));
    missing.setLinkedFile(missingFile);
    const QDomElement missingElement = missing.outputXML(doc, rootElement, root, false);
    addResult(QStringLiteral("linked_text_save_keeps_missing_file_missing"),
              (!QFile::exists(missingFile)) &&
              (missingElement.attribute(QStringLiteral("linkedFile")) == QString::fromLatin1(TEST_LINKED_MISSING_FILE)),
              missingElement.attribute(QStringLiteral("linkedFile")));

    const bool originalWritten = writeTextFile(linkedFile, originalText);
    EncounterTextLinked linked(QStringLiteral("Linked"));
    linked.setLinkedFile(linkedFile);
    const bool originalRead = originalWritten && (linked.getText() == originalText);
    const bool externalWritten = writeTextFile(linkedFile, externalText);
    linked.outputXML(doc, rootElement, root, false);
    addResult(QStringLiteral("linked_text_save_keeps_external_edit"),
              originalRead && externalWritten && (readTextFile(linkedFile) == externalText), readTextFile(linkedFile));

    linked.setText(editedText);
    addResult(QStringLiteral("linked_text_edit_written"), readTextFile(linkedFile) == editedText, readTextFile(linkedFile));
}

// The text editor writes a linked file only after a real edit: opening and leaving an entry, switching the code view
// and rendering for the player's window all leave the file as it is on disk.
void SmokeTestRunner::checkLinkedTextEditor()
{
    QTemporaryDir tempDir;
    EncounterTextEdit editor;
    QTextBrowser* browser = editor.findChild<QTextBrowser*>(QString::fromLatin1(TEST_LINKED_TEXT_BROWSER));
    if((!tempDir.isValid()) || (!browser))
    {
        addResult(QStringLiteral("linked_editor_setup"), false, tempDir.errorString());
        return;
    }

    const QDir root(tempDir.path());
    const QString linkedFile = root.filePath(QString::fromLatin1(TEST_LINKED_FILE));
    const QString missingFile = root.filePath(QString::fromLatin1(TEST_LINKED_MISSING_HTML_FILE));
    const QString markdown = QString::fromLatin1(TEST_LINKED_MARKDOWN);
    const QString externalText = QString::fromLatin1(TEST_LINKED_EXTERNAL);
    const QString editedText = QString::fromLatin1(TEST_LINKED_EDITED);

    if(!writeTextFile(linkedFile, markdown))
    {
        addResult(QStringLiteral("linked_editor_setup"), false, linkedFile);
        return;
    }

    EncounterTextLinked linked(QStringLiteral("Linked"));
    linked.setLinkedFile(linkedFile);

    editor.activateObject(&linked, nullptr);
    const bool shown = !browser->toPlainText().isEmpty();
    editor.deactivateObject();
    addResult(QStringLiteral("linked_editor_view_keeps_file"), shown && (readTextFile(linkedFile) == markdown), readTextFile(linkedFile));

    editor.activateObject(&linked, nullptr);
    editor.setCodeView(true);
    editor.setCodeView(false);
    // As EncounterTextEdit::getDocumentTextImage does while publishing
    QTextFrame* rootFrame = browser->document()->rootFrame();
    const QTextFrameFormat frameFormat = rootFrame->frameFormat();
    QTextFrameFormat renderFormat = frameFormat;
    renderFormat.setLeftMargin(TEST_LINKED_RENDER_MARGIN);
    rootFrame->setFrameFormat(renderFormat);
    rootFrame->setFrameFormat(frameFormat);
    editor.deactivateObject();
    addResult(QStringLiteral("linked_editor_code_view_and_render_keep_file"), readTextFile(linkedFile) == markdown, readTextFile(linkedFile));

    // Left before the file watcher has reported the change. A fresh entry, so its text is exactly what was read from disk.
    const bool markdownWritten = writeTextFile(linkedFile, markdown);
    EncounterTextLinked external(QStringLiteral("External"));
    external.setLinkedFile(linkedFile);
    editor.activateObject(&external, nullptr);
    const bool externalWritten = markdownWritten && writeTextFile(linkedFile, externalText);
    editor.deactivateObject();
    addResult(QStringLiteral("linked_editor_leave_keeps_external_edit"),
              externalWritten && (readTextFile(linkedFile) == externalText), readTextFile(linkedFile));

    // A real edit is written, also when the code view is switched before the store timer has run
    editor.activateObject(&linked, nullptr);
    browser->append(editedText);
    editor.setCodeView(true);
    editor.deactivateObject();
    const QString storedText = readTextFile(linkedFile);
    addResult(QStringLiteral("linked_editor_edit_written"), storedText.contains(externalText) && storedText.contains(editedText), storedText);

    // A missing file stays missing until text is really added
    EncounterTextLinked missing(QStringLiteral("Missing"));
    missing.setLinkedFile(missingFile);
    editor.activateObject(&missing, nullptr);
    editor.deactivateObject();
    addResult(QStringLiteral("linked_editor_view_keeps_missing_file_missing"), !QFile::exists(missingFile));

    editor.activateObject(&missing, nullptr);
    browser->append(editedText);
    editor.deactivateObject();
    addResult(QStringLiteral("linked_editor_edit_creates_missing_file"), readTextFile(missingFile).contains(editedText));
}

namespace
{
    // Fog undo check: a fog image big enough for many backup tiles, strokes across it
    static const QSize FOW_TEST_SIZE(900, 600);
    static constexpr int FOW_TEST_REVEAL_RADIUS = 40;
    static constexpr int FOW_TEST_COVER_RADIUS = 25;
    static constexpr int FOW_TEST_STROKE_STEP = 15;
    static constexpr int FOW_TEST_STROKE_MARGIN = 60;
    static const QRect FOW_TEST_RECT(200, 150, 400, 250);
    // Fog undo tiles are 128 px square, 4 bytes a pixel: what an uncompressed backup of a tile would take
    static constexpr qint64 FOW_TEST_RAW_TILE_BYTES = 128LL * 128 * 4;
    static constexpr int FOW_TEST_TILE_SIZE = 128;
    // Backups must be at least this many times smaller than uncompressed tiles
    static constexpr qint64 FOW_TEST_MIN_SAVING = 8;

    // A stroke for the DM: pushed on the press, points added while dragging (like BattleFrameMapDrawer)
    UndoFowPath* fowTestStroke(LayerFow& layer, int radius, int brushType, bool erase, bool smooth, int y1, int y2)
    {
        const QPoint start(FOW_TEST_STROKE_MARGIN, y1);
        UndoFowPath* path = new UndoFowPath(&layer, MapDrawPath(radius, brushType, erase, smooth, start));
        layer.getUndoStack()->push(path);
        const int width = FOW_TEST_SIZE.width() - (2 * FOW_TEST_STROKE_MARGIN);
        for(int x = 0; x <= width; x += FOW_TEST_STROKE_STEP)
            path->addPoint(QPoint(FOW_TEST_STROKE_MARGIN + x, y1 + ((y2 - y1) * x / width)));
        return path;
    }

    // How many backup tiles a stroke can touch at most: every tile of the image
    qint64 fowTestTileCount()
    {
        const qint64 columns = (FOW_TEST_SIZE.width() + FOW_TEST_TILE_SIZE - 1) / FOW_TEST_TILE_SIZE;
        const qint64 rows = (FOW_TEST_SIZE.height() + FOW_TEST_TILE_SIZE - 1) / FOW_TEST_TILE_SIZE;
        return columns * rows;
    }
}

void SmokeTestRunner::checkFowUndo()
{
    LayerFow layer(QStringLiteral("Fog"), FOW_TEST_SIZE);
    layer.initialize(FOW_TEST_SIZE);
    QUndoStack* stack = layer.getUndoStack();

    const QImage start = layer.getImage();
    UndoFowPath* reveal = fowTestStroke(layer, FOW_TEST_REVEAL_RADIUS, DMHelper::BrushType_Circle, true, true,
                                        FOW_TEST_SIZE.height() / 4, (FOW_TEST_SIZE.height() * 3) / 4);
    const QImage afterReveal = layer.getImage();
    UndoFowPath* cover = fowTestStroke(layer, FOW_TEST_COVER_RADIUS, DMHelper::BrushType_Square, false, false,
                                       (FOW_TEST_SIZE.height() * 3) / 4, FOW_TEST_SIZE.height() / 4);
    const QImage afterCover = layer.getImage();
    stack->push(new UndoFowShape(&layer, MapEditShape(FOW_TEST_RECT, true, true)));
    const QImage afterRect = layer.getImage();

    // Small backups: the reveal stroke over plain fog keeps one colour per tile; the cover stroke crosses soft edges
    const qint64 revealBytes = reveal->getBackupBytes();
    const qint64 coverBytes = cover->getBackupBytes();
    const qint64 rawLimit = (fowTestTileCount() * FOW_TEST_RAW_TILE_BYTES) / FOW_TEST_MIN_SAVING;
    const bool smallOk = reveal->hasBackup() && cover->hasBackup() && (revealBytes < rawLimit) && (coverBytes < rawLimit);

    // Undo pastes the backups back: exactly the image from before each action
    stack->undo();
    const bool undoRect = (layer.getImage() == afterCover);
    stack->undo();
    const bool undoCover = (layer.getImage() == afterReveal);
    stack->undo();
    const bool undoReveal = (layer.getImage() == start);

    // Redo paints again, the same pixels
    stack->redo();
    stack->redo();
    stack->redo();
    const bool redoAll = (layer.getImage() == afterRect);

    // A fill keeps no backup: its undo replays the actions before it
    stack->push(new UndoFowFill(&layer, MapEditFill(QColor(0, 0, 0, 0))));
    const bool filled = (layer.getImage() != afterRect);
    stack->undo();
    const bool undoFill = (layer.getImage() == afterRect);

    // Out of the battle's history: the backup is let go
    const quint64 revealSerial = reveal->getSerial();
    const bool found = (layer.findAction(revealSerial) == reveal);
    layer.releaseBackup(revealSerial);
    const bool released = (!reveal->hasBackup()) && (reveal->getBackupBytes() == 0);

    addResult(QStringLiteral("fow_undo_backups"),
              smallOk && undoRect && undoCover && undoReveal && redoAll && filled && undoFill && found && released,
              QStringLiteral("backup bytes reveal %1, cover %2 (limit %3); undo rect %4, cover %5, reveal %6; redo %7; "
                             "fill changed %8, undo fill %9; found %10, released %11")
                  .arg(revealBytes).arg(coverBytes).arg(rawLimit).arg(undoRect).arg(undoCover).arg(undoReveal)
                  .arg(redoAll).arg(filled).arg(undoFill).arg(found).arg(released));
}

namespace
{
    // Combat undo check: the hit points set by the changes, and the condition given
    static constexpr int TEST_UNDO_HIT_POINTS = 6;
    static constexpr int TEST_UNDO_HIT_POINTS_NEXT = 4;
    static const char* const TEST_UNDO_CONDITION = "poisoned";
}

// Combat state undo (dev/architecture/undo.md): a change of hit points, conditions, done flags, the active combatant
// and the order comes back exactly; quick changes of the same field become one step; a removed initiative event comes
// back at its place; a removed token comes back at its place with its links.
void SmokeTestRunner::checkCombatUndo()
{
    HealthTestFactory scalarFactory(false);
    MonsterClassv2 source(QStringLiteral("Combat undo test"));
    source.setFactory(&scalarFactory);
    source.setIntValue(QStringLiteral("hit_points"), TEST_HEALTH_MAX);

    Campaign campaign;
    campaign.getRuleset().setRuleInitiative(RuleInitiative5e::InitiativeType);
    EncounterBattle encounter(QString(), &campaign);
    BattleDialogModel model(&encounter);
    LayerTokens* layer = new LayerTokens(&model);
    model.getLayerScene().appendLayer(layer);

    BattleDialogModelMonsterClass* high = new BattleDialogModelMonsterClass(&source);
    BattleDialogModelMonsterClass* mid = new BattleDialogModelMonsterClass(&source);
    BattleDialogModelMonsterClass* low = new BattleDialogModelMonsterClass(&source);
    high->setInitiative(TEST_INITIATIVE_HIGH);
    mid->setInitiative(TEST_INITIATIVE_MID);
    low->setInitiative(TEST_INITIATIVE_LOW);
    model.appendCombatant(high, layer);
    model.appendCombatant(mid, layer);
    model.appendCombatant(low, layer);
    model.sortCombatants();
    model.setActiveCombatant(high);

    QUndoStack stack;
    stack.setUndoLimit(UndoSupport::HISTORY_LIMIT);

    // One change of several things
    const int highHitPoints = high->getHitPoints();
    BattleCombatState before = BattleCombatState::capture(&model);
    high->setHitPoints(TEST_UNDO_HIT_POINTS);
    mid->setConditionList(QStringList() << QString::fromLatin1(TEST_UNDO_CONDITION));
    low->setDone(true);
    model.setActiveCombatant(mid);
    model.moveCombatant(0, model.getCombatantCount() - 1);
    BattleCombatState after = BattleCombatState::capture(&model);
    BattleCombatState::reduce(before, after);
    stack.push(new UndoBattleCombat(&model, before, after, QStringLiteral("Combined"), true));

    stack.undo();
    const bool undone = (high->getHitPoints() == highHitPoints) && (mid->getConditionList().isEmpty()) && (!low->getDone()) &&
                        (model.getActiveCombatant() == high) && (model.getCombatant(0) == high) && (model.getCombatant(2) == low);
    stack.redo();
    const bool redone = (high->getHitPoints() == TEST_UNDO_HIT_POINTS) && (mid->getConditionList() == QStringList(QString::fromLatin1(TEST_UNDO_CONDITION))) &&
                        (low->getDone()) && (model.getActiveCombatant() == mid) && (model.getCombatant(2) == high);
    stack.undo();

    // Two quick changes of the same field of the same combatant
    const int lowHitPoints = low->getHitPoints();
    BattleCombatState first = BattleCombatState::capture(&model);
    low->setHitPoints(TEST_UNDO_HIT_POINTS);
    BattleCombatState second = BattleCombatState::capture(&model);
    BattleCombatState firstBefore = first;
    BattleCombatState firstAfter = second;
    BattleCombatState::reduce(firstBefore, firstAfter);
    stack.push(new UndoBattleCombat(&model, firstBefore, firstAfter, QStringLiteral("Hit points"), false));
    low->setHitPoints(TEST_UNDO_HIT_POINTS_NEXT);
    BattleCombatState secondBefore = second;
    BattleCombatState secondAfter = BattleCombatState::capture(&model);
    BattleCombatState::reduce(secondBefore, secondAfter);
    stack.push(new UndoBattleCombat(&model, secondBefore, secondAfter, QStringLiteral("Hit points"), false));
    const bool merged = (stack.count() == 1);
    stack.undo();
    const bool mergedUndone = (low->getHitPoints() == lowHitPoints);

    // A removed initiative event comes back at the top
    BattleDialogModelInitiativeEvent* event = new BattleDialogModelInitiativeEvent(QStringLiteral("Lair"), TEST_EVENT_INITIATIVE);
    model.appendInitiativeEvent(event);
    model.moveCombatant(model.getCombatantIndex(event), 0);
    stack.push(new UndoBattleObjects(&model, {event}, UndoBattleObjects::Mode_Remove));
    const bool eventRemoved = (!model.hasInitiativeEvent(event)) && (model.getCombatantIndex(event) < 0);
    stack.undo();
    const bool eventBack = (model.hasInitiativeEvent(event)) && (model.getCombatantIndex(event) == 0);

    // mid follows high, high follows low: removing high hands mid to low, undoing it puts both links back
    mid->setLinkedObject(high);
    high->setLinkedObject(low);
    const int highIndex = model.getCombatantIndex(high);
    stack.push(new UndoBattleObjects(&model, {high}, UndoBattleObjects::Mode_Remove));
    const bool relinked = (mid->getLinkedObject() == low) && (model.getCombatantIndex(high) < 0);
    stack.undo();
    const bool linksBack = (mid->getLinkedObject() == high) && (high->getLinkedObject() == low) && (model.getCombatantIndex(high) == highIndex);

    addResult(QStringLiteral("combat_undo_state"),
              undone && redone && merged && mergedUndone && eventRemoved && eventBack && relinked && linksBack,
              QStringLiteral("undo %1, redo %2; merged %3, merged undo %4; event removed %5, back %6; relinked %7, links back %8")
                  .arg(undone).arg(redone).arg(merged).arg(mergedUndone).arg(eventRemoved).arg(eventBack).arg(relinked).arg(linksBack));

    // Nothing in the history may still refer to the combatants
    stack.clear();
    mid->setLinkedObject(nullptr);
    high->setLinkedObject(nullptr);
    const QList<BattleDialogModelCombatant*> tokens = { high, mid, low };
    for(BattleDialogModelCombatant* token : tokens)
    {
        layer->removeCombatant(token);
        delete token;
    }
}

namespace
{
    // Layer undo check: the opacities set one after the other, the fog colour and blank colour of the settings
    // changes, and the effect size of the effect settings change
    static constexpr qreal TEST_LAYER_OPACITY = 0.5;
    static constexpr qreal TEST_LAYER_OPACITY_NEXT = 0.25;
    static const QColor TEST_LAYER_FOG_COLOR(Qt::darkBlue);
    static const QColor TEST_LAYER_BLANK_COLOR(Qt::red);
    static const QColor TEST_LAYER_BLANK_COLOR_NEXT(Qt::green);
    static constexpr int TEST_EFFECT_SIZE = 20;
    static constexpr int TEST_EFFECT_SIZE_NEXT = 35;
    static const char* const TEST_LAYER_SETTINGS_COLOR_KEY = "color";
}

// Layer undo (dev/architecture/undo.md): a removed layer comes back, the same layer with its fog, at its place; adding,
// reordering, properties (quick changes merge) and settings (a fog colour change repaints the fog with its actions) are
// undone; a token layer removed with its tokens comes back with them; tokens moved to another layer come back to their
// layer, initiative place and links; an effect's settings come back.
void SmokeTestRunner::checkLayerUndo()
{
    HealthTestFactory scalarFactory(false);
    MonsterClassv2 source(QStringLiteral("Layer undo test"));
    source.setFactory(&scalarFactory);
    source.setIntValue(QStringLiteral("hit_points"), TEST_HEALTH_MAX);

    Campaign campaign;
    campaign.getRuleset().setRuleInitiative(RuleInitiative5e::InitiativeType);
    EncounterBattle encounter(QString(), &campaign);
    BattleDialogModel model(&encounter);
    LayerScene& scene = model.getLayerScene();
    LayerTokens* tokensA = new LayerTokens(&model, QStringLiteral("Tokens A"));
    LayerFow* fog = new LayerFow(QStringLiteral("Fog"), FOW_TEST_SIZE);
    LayerTokens* tokensB = new LayerTokens(&model, QStringLiteral("Tokens B"));
    scene.appendLayer(tokensA);
    scene.appendLayer(fog);
    scene.appendLayer(tokensB);
    fog->initialize(FOW_TEST_SIZE);
    fowTestStroke(*fog, FOW_TEST_REVEAL_RADIUS, DMHelper::BrushType_Circle, true, true,
                  FOW_TEST_SIZE.height() / 4, (FOW_TEST_SIZE.height() * 3) / 4);
    const QImage fogImage = fog->getImage();

    QUndoStack stack;
    stack.setUndoLimit(UndoSupport::HISTORY_LIMIT);

    // Removing the fog layer keeps it; undo puts the same layer back at its place, its fog unchanged
    stack.push(new UndoLayerAttach(&scene, fog, UndoLayerAttach::Mode_Remove));
    const bool removed = (scene.layerCount() == 2) && (scene.getLayerIndex(fog) < 0) && (scene.layerAt(1) == tokensB);
    stack.undo();
    const bool removeUndone = (scene.layerAt(1) == fog) && (fog->getImage() == fogImage);

    // Adding a layer: undo takes it out, redo puts it back on top
    LayerBlank* blank = new LayerBlank(QStringLiteral("Blank"), TEST_LAYER_BLANK_COLOR);
    scene.appendLayer(blank);
    stack.push(new UndoLayerAttach(&scene, blank, UndoLayerAttach::Mode_Add));
    stack.undo();
    const bool addUndone = (scene.layerCount() == 3) && (scene.getLayerIndex(blank) < 0);
    stack.redo();
    const bool addRedone = (scene.layerAt(3) == blank);

    // Moving it to the bottom
    scene.moveLayer(3, 0);
    stack.push(new UndoLayerOrder(&scene, blank, 3, 0));
    stack.undo();
    const bool orderUndone = (scene.layerAt(3) == blank);
    stack.redo();
    const bool orderRedone = (scene.layerAt(0) == blank);
    stack.undo();

    // Two quick opacity changes of the same layer are one step
    const int indexBeforeOpacity = stack.index();
    LayerProperties opacityStart = LayerProperties::capture(*fog);
    fog->setOpacity(TEST_LAYER_OPACITY);
    LayerProperties opacityMid = LayerProperties::capture(*fog);
    stack.push(new UndoLayerProperties(&scene, {{fog, opacityStart, opacityMid}}));
    fog->setOpacity(TEST_LAYER_OPACITY_NEXT);
    stack.push(new UndoLayerProperties(&scene, {{fog, opacityMid, LayerProperties::capture(*fog)}}));
    const bool opacityMerged = (stack.index() == indexBeforeOpacity + 1);
    stack.undo();
    const bool opacityUndone = (fog->getOpacity() == opacityStart.opacity);

    // A fog colour change repaints the fog with its actions; undo gives the exact fog back
    const QVariantMap fogBefore = fog->getSettingsState();
    QVariantMap fogChanged = fogBefore;
    fogChanged.insert(QString::fromLatin1(TEST_LAYER_SETTINGS_COLOR_KEY), TEST_LAYER_FOG_COLOR);
    fog->restoreSettingsState(fogChanged);
    const bool fogRepainted = (fog->getImage() != fogImage);
    stack.push(new UndoLayerSettings(fog, fogBefore, fog->getSettingsState()));
    stack.undo();
    const bool fogSettingsUndone = (fog->getImage() == fogImage) && (fog->getSettingsState() == fogBefore);
    stack.redo();
    const bool fogSettingsRedone = (fog->getImage() != fogImage);
    stack.undo();

    const QVariantMap blankBefore = blank->getSettingsState();
    QVariantMap blankChanged = blankBefore;
    blankChanged.insert(QString::fromLatin1(TEST_LAYER_SETTINGS_COLOR_KEY), TEST_LAYER_BLANK_COLOR_NEXT);
    blank->restoreSettingsState(blankChanged);
    stack.push(new UndoLayerSettings(blank, blankBefore, blank->getSettingsState()));
    stack.undo();
    const bool blankSettingsUndone = (blank->getSettingsState() == blankBefore) && (blankBefore.value(QString::fromLatin1(TEST_LAYER_SETTINGS_COLOR_KEY)).value<QColor>() == TEST_LAYER_BLANK_COLOR);

    // Tokens: first and second on layer A, second follows first
    BattleDialogModelMonsterClass* first = new BattleDialogModelMonsterClass(&source);
    BattleDialogModelMonsterClass* second = new BattleDialogModelMonsterClass(&source);
    model.appendCombatant(first, tokensA);
    model.appendCombatant(second, tokensA);
    second->setLinkedObject(first);

    // Moving the first to layer B puts it last and drops the link; undo brings back all three
    stack.push(new UndoBattleChangeLayer(&model, {first}, tokensB));
    const bool moved = (tokensB->containsObject(first)) && (model.getCombatantIndex(first) == 1) && (second->getLinkedObject() != first);
    stack.undo();
    const bool moveUndone = (tokensA->containsObject(first)) && (model.getCombatantIndex(first) == 0) && (second->getLinkedObject() == first);

    // Removing layer A with its tokens is one step; undo brings the layer and the tokens back
    const int tokensAIndex = scene.getLayerIndex(tokensA);
    QUndoCommand* removal = new QUndoCommand(QStringLiteral("Remove Layer"));
    new UndoBattleObjects(&model, {first, second}, UndoBattleObjects::Mode_Remove, removal);
    new UndoLayerAttach(&scene, tokensA, UndoLayerAttach::Mode_Remove, removal);
    stack.push(removal);
    const bool layerWithTokensRemoved = (scene.getLayerIndex(tokensA) < 0) && (model.getCombatantIndex(first) < 0) && (model.getCombatantIndex(second) < 0);
    stack.undo();
    const bool layerWithTokensBack = (scene.getLayerIndex(tokensA) == tokensAIndex) && (tokensA->containsObject(first)) &&
                                     (tokensA->containsObject(second)) && (model.getCombatantIndex(first) == 0) &&
                                     (second->getLinkedObject() == first);

    // Undoing the addition of a token layer that has a token since (no step of its own) keeps the token, off the map,
    // and redo puts it back on that layer (the battle deletes tokens left on a removed layer)
    LayerTokens* tokensC = new LayerTokens(&model, QStringLiteral("Tokens C"));
    scene.appendLayer(tokensC);
    stack.push(new UndoLayerAttach(&scene, tokensC, UndoLayerAttach::Mode_Add));
    BattleDialogModelMonsterClass* third = new BattleDialogModelMonsterClass(&source);
    model.appendCombatant(third, tokensC);
    QPointer<BattleDialogModelMonsterClass> thirdGuard(third);
    stack.undo();
    const bool addedLayerTokenKept = (thirdGuard) && (scene.getLayerIndex(tokensC) < 0) && (model.getCombatantIndex(third) < 0);
    stack.redo();
    const bool addedLayerTokenBack = (thirdGuard) && (scene.getLayerIndex(tokensC) >= 0) && (tokensC->containsObject(third)) &&
                                     (model.getCombatantIndex(third) >= 0);

    // An effect's settings, as its dialog applies them
    BattleDialogModelEffectRadius* effect = new BattleDialogModelEffectRadius(TEST_EFFECT_SIZE, QPointF(), 0.0, TEST_TOKEN_COLOR, QStringLiteral("Aura"));
    tokensB->addEffect(effect);
    UndoBattleEffectEdit* effectEdit = new UndoBattleEffectEdit();
    effectEdit->captureBefore({effect});
    effect->setSize(TEST_EFFECT_SIZE_NEXT);
    effect->setTip(QString());
    const bool effectChanged = effectEdit->captureAfter();
    stack.push(effectEdit);
    stack.undo();
    const bool effectUndone = (effect->getSize() == TEST_EFFECT_SIZE) && (effect->getTip() == QStringLiteral("Aura"));
    stack.redo();
    const bool effectRedone = (effect->getSize() == TEST_EFFECT_SIZE_NEXT) && (effect->getTip().isEmpty());

    addResult(QStringLiteral("layer_undo"),
              removed && removeUndone && addUndone && addRedone && orderUndone && orderRedone && opacityMerged && opacityUndone &&
              fogRepainted && fogSettingsUndone && fogSettingsRedone && blankSettingsUndone && moved && moveUndone &&
              layerWithTokensRemoved && layerWithTokensBack && addedLayerTokenKept && addedLayerTokenBack &&
              effectChanged && effectUndone && effectRedone,
              QStringLiteral("remove %1, back %2; add undo %3, redo %4; order undo %5, redo %6; opacity merged %7, undo %8; "
                             "fog repainted %9, undo %10, redo %11; blank undo %12; token moved %13, back %14; "
                             "layer with tokens removed %15, back %16; added layer's token kept %17, back %18; "
                             "effect changed %19, undo %20, redo %21")
                  .arg(removed).arg(removeUndone).arg(addUndone).arg(addRedone).arg(orderUndone).arg(orderRedone)
                  .arg(opacityMerged).arg(opacityUndone).arg(fogRepainted).arg(fogSettingsUndone).arg(fogSettingsRedone)
                  .arg(blankSettingsUndone).arg(moved).arg(moveUndone).arg(layerWithTokensRemoved).arg(layerWithTokensBack)
                  .arg(addedLayerTokenKept).arg(addedLayerTokenBack)
                  .arg(effectChanged).arg(effectUndone).arg(effectRedone));

    // Nothing in the history may still refer to the tokens; the layers belong to the scene again
    stack.clear();
    second->setLinkedObject(nullptr);
    QList<BattleDialogModelCombatant*> tokens = { first, second };
    if(thirdGuard)
        tokens.append(third);
    for(BattleDialogModelCombatant* token : tokens)
    {
        if(LayerTokens* tokenLayer = token->getLayer())
            tokenLayer->removeCombatant(token);
        delete token;
    }
    tokensB->removeEffect(effect);
    delete effect;
}

namespace
{
    // Settings undo check: grid sizes set one after the other, a grid angle, a party picture and entry names
    static constexpr int TEST_GRID_SCALE = 60;
    static constexpr int TEST_GRID_SCALE_NEXT = 70;
    static constexpr int TEST_GRID_ANGLE = 15;
    static const char* const TEST_PARTY_ICON = ":/img/data/icon_contentparty.png";
    static const char* const TEST_ENTRY_NAME = "Settings undo";
    static const char* const TEST_ENTRY_NAME_NEXT = "Settings undo 2";
    static const char* const TEST_ENTRY_NAME_LAST = "Settings undo 3";
}

// Settings undo (dev/architecture/undo.md, plan phase 6): ribbon grid changes in quick succession are one step, a
// change of another kind is its own step, and changing back makes the step disappear; the party icon of a token layer
// comes back; a video layer's sound and loop buttons are row properties; entry values (audio volume, party picture,
// campaign transitions) merge when asked to.
void SmokeTestRunner::checkSettingsUndo()
{
    QUndoStack stack;
    stack.setUndoLimit(UndoSupport::HISTORY_LIMIT);

    // Grid: two size changes merge, an angle change doesn't merge with them
    LayerGrid grid(QStringLiteral("Grid"));
    const QVariantMap gridStart = grid.getSettingsState();
    const int startScale = grid.getConfig().getGridScale();
    grid.getConfig().setGridScale(TEST_GRID_SCALE);
    const QVariantMap gridMid = grid.getSettingsState();
    stack.push(new UndoLayerSettings(&grid, gridStart, gridMid, QStringLiteral("Change Grid Size"), true));
    grid.getConfig().setGridScale(TEST_GRID_SCALE_NEXT);
    const QVariantMap gridSized = grid.getSettingsState();
    stack.push(new UndoLayerSettings(&grid, gridMid, gridSized, QStringLiteral("Change Grid Size"), true));
    const bool gridMerged = (stack.count() == 1);
    grid.getConfig().setGridAngle(TEST_GRID_ANGLE);
    stack.push(new UndoLayerSettings(&grid, gridSized, grid.getSettingsState(), QStringLiteral("Change Grid Angle"), true));
    const bool angleOwnStep = (stack.count() == 2);
    stack.undo();
    stack.undo();
    const bool gridUndone = (grid.getConfig().getGridScale() == startScale) && (grid.getConfig().getGridAngle() != TEST_GRID_ANGLE) &&
                            (grid.getSettingsState() == gridStart);
    stack.redo();
    const bool gridRedone = (grid.getConfig().getGridScale() == TEST_GRID_SCALE_NEXT);
    stack.undo();
    stack.clear();

    // Changing back within the merge window: no step is left
    grid.getConfig().setGridScale(TEST_GRID_SCALE);
    stack.push(new UndoLayerSettings(&grid, gridStart, grid.getSettingsState(), QStringLiteral("Change Grid Size"), true));
    const QVariantMap gridChanged = grid.getSettingsState();
    grid.getConfig().setGridScale(startScale);
    stack.push(new UndoLayerSettings(&grid, gridChanged, grid.getSettingsState(), QStringLiteral("Change Grid Size"), true));
    const bool gridBackNoStep = (stack.count() == 0);
    stack.clear();

    // Party icon on a token layer: picture and Show Party come back together
    LayerTokens tokens(nullptr, QStringLiteral("Party"));
    const QVariantMap partyStart = tokens.getSettingsState();
    const bool startShown = tokens.getShowParty();
    tokens.setPartyIcon(QString::fromLatin1(TEST_PARTY_ICON));
    tokens.setShowParty(!startShown);
    stack.push(new UndoLayerSettings(&tokens, partyStart, tokens.getSettingsState(), QStringLiteral("Change Party Icon"), true));
    stack.undo();
    const bool partyUndone = (!tokens.hasPartyIcon()) && (tokens.getShowParty() == startShown);
    stack.redo();
    const bool partyRedone = (tokens.getPartyAltIcon() == QString::fromLatin1(TEST_PARTY_ICON)) && (tokens.getShowParty() != startShown);
    stack.clear();

    // Video sound and loop: a row property of their own
    LayerVideo video(QStringLiteral("Video"), QString());
    const LayerProperties videoStart = LayerProperties::capture(video);
    video.setPlayAudio(!video.getPlayAudio());
    video.setLooping(!video.isLooping());
    const LayerProperties videoChanged = LayerProperties::capture(video);
    const bool audioField = (LayerProperties::changedFields(videoStart, videoChanged) == LayerProperties::Field_Audio);
    videoStart.apply(video);
    const bool audioRestored = (video.getPlayAudio() == videoStart.playAudio) && (video.isLooping() == videoStart.looping);

    // Entry values: mergeable steps of the same entry and text merge (a volume slider), others don't (a picture)
    Campaign campaign(QString::fromLatin1(TEST_ENTRY_NAME));
    const UndoObjectValue::Setter setName = [](CampaignObjectBase* object, const QVariant& value) { object->setName(value.toString()); };
    UndoObjectValue* firstName = new UndoObjectValue(&campaign, campaign.getID(), QStringLiteral("Rename"), setName,
                                                     QString::fromLatin1(TEST_ENTRY_NAME), QString::fromLatin1(TEST_ENTRY_NAME_NEXT));
    firstName->setMergeable(true);
    stack.push(firstName);
    UndoObjectValue* secondName = new UndoObjectValue(&campaign, campaign.getID(), QStringLiteral("Rename"), setName,
                                                      QString::fromLatin1(TEST_ENTRY_NAME_NEXT), QString::fromLatin1(TEST_ENTRY_NAME_LAST));
    secondName->setMergeable(true);
    stack.push(secondName);
    const bool valueMerged = (stack.count() == 1) && (campaign.getName() == QString::fromLatin1(TEST_ENTRY_NAME_LAST));
    stack.push(new UndoObjectValue(&campaign, campaign.getID(), QStringLiteral("Rename"), setName,
                                   QString::fromLatin1(TEST_ENTRY_NAME_LAST), QString::fromLatin1(TEST_ENTRY_NAME)));
    const bool plainOwnStep = (stack.count() == 2);
    stack.undo();
    stack.undo();
    const bool valueUndone = (campaign.getName() == QString::fromLatin1(TEST_ENTRY_NAME));
    stack.clear();

    addResult(QStringLiteral("settings_undo"),
              gridMerged && angleOwnStep && gridUndone && gridRedone && gridBackNoStep && partyUndone && partyRedone &&
              audioField && audioRestored && valueMerged && plainOwnStep && valueUndone,
              QStringLiteral("grid merged %1, angle own step %2, undo %3, redo %4, back no step %5; party undo %6, redo %7; "
                             "audio field %8, restored %9; value merged %10, plain own step %11, undo %12")
                  .arg(gridMerged).arg(angleOwnStep).arg(gridUndone).arg(gridRedone).arg(gridBackNoStep)
                  .arg(partyUndone).arg(partyRedone).arg(audioField).arg(audioRestored)
                  .arg(valueMerged).arg(plainOwnStep).arg(valueUndone));
}