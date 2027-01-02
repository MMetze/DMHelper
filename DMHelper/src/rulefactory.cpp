#include "rulefactory.h"
#include "ruleinitiative2e.h"
#include "ruleinitiative5e.h"
#include "ruleinitiativegroup.h"
#include "ruleinitiativegroupmonsters.h"
#include "ruleinitiativenone.h"
#include "rulehealth5e.h"
#include "rulehealthdaggerheart.h"
#include <QDomDocument>
#include <QDomElement>
#include <QFile>
#include <QFileInfo>
#include <QDebug>

const char* RuleFactory::DEFAULT_RULESET_NAME = "DnD 5e 2014";
const char* DEFAULT_CHARACTER_DATA = "character5e.xml";
const char* DEFAULT_CHARACTER_UI = "./ui/character5e.ui";
const char* DEFAULT_MONSTER_DATA = "monster5e.xml";
const char* DEFAULT_MONSTER_UI = "./ui/monster5e.ui";
const char* DEFAULT_BESTIARY = "DMHelperBestiary.xml";
bool DEFAULT_CHARACTER_DONE = true;
const char* DEFAULT_MOVEMENT = "distance";

RuleFactory* RuleFactory::_instance = nullptr;

RuleFactory::RuleFactory(const QString& defaultRulesetFile, const QString& userRulesetFile, QObject *parent) :
    QObject{parent},
    _defaultBestiary(),
    _rulesetTemplates(),
    _rulesetOrder()
{
    _rulesetTemplates.clear();
    _rulesetOrder.clear();
    readRuleset(defaultRulesetFile);
    readRuleset(userRulesetFile);
}

RuleFactory* RuleFactory::Instance()
{
    return _instance;
}

void RuleFactory::Initialize(const QString& defaultRulesetFile, const QString& userRulesetFile)
{
    if(_instance)
        return;

    qDebug() << "[RuleFactory] Initializing RuleFactory with default ruleset file: " << defaultRulesetFile << " and user ruleset file: " << userRulesetFile;
    _instance = new RuleFactory(defaultRulesetFile, userRulesetFile);
}

void RuleFactory::Shutdown()
{
    delete _instance;
    _instance = nullptr;
}

RuleInitiative* RuleFactory::createRuleInitiative(const QString& ruleInitiativeType, QObject *parent)
{
    if(ruleInitiativeType == RuleInitiative5e::InitiativeType)
        return new RuleInitiative5e(parent);

    if(ruleInitiativeType == RuleInitiativeGroup::InitiativeType)
        return new RuleInitiativeGroup(parent);

    if(ruleInitiativeType == RuleInitiativeGroupMonsters::InitiativeType)
        return new RuleInitiativeGroupMonsters(parent);

    if(ruleInitiativeType == RuleInitiative2e::InitiativeType)
        return new RuleInitiative2e(parent);

    if(ruleInitiativeType == RuleInitiativeNone::InitiativeType)
        return new RuleInitiativeNone(parent);

    return nullptr;
}

QString RuleFactory::getRuleInitiativeDefault()
{
    return RuleInitiative5e::InitiativeType;
}

QStringList RuleFactory::getRuleInitiativeNames()
{
    QStringList result;

    result << RuleInitiative5e::InitiativeType << RuleInitiative5e::InitiativeDescription
           << RuleInitiative2e::InitiativeType << RuleInitiative2e::InitiativeDescription
           << RuleInitiativeGroup::InitiativeType << RuleInitiativeGroup::InitiativeDescription
           << RuleInitiativeGroupMonsters::InitiativeType << RuleInitiativeGroupMonsters::InitiativeDescription
           << RuleInitiativeNone::InitiativeType << RuleInitiativeNone::InitiativeDescription;

    return result;
}

RuleHealth* RuleFactory::createRuleHealth(const QString& ruleHealthType, QObject* parent)
{
    if(ruleHealthType == RuleHealth5e::HealthType)
        return new RuleHealth5e(parent);

    if(ruleHealthType == RuleHealthDaggerheart::HealthType)
        return new RuleHealthDaggerheart(parent);

    return nullptr;
}

QString RuleFactory::getRuleHealthDefault()
{
    return RuleHealth5e::HealthType;
}

QStringList RuleFactory::getRuleHealthNames()
{
    QStringList result;

    result << RuleHealth5e::HealthType << RuleHealth5e::HealthDescription
           << RuleHealthDaggerheart::HealthType << RuleHealthDaggerheart::HealthDescription;

    return result;
}

QList<QString> RuleFactory::getRulesetNames() const
{
    return _rulesetOrder;
}

QList<RuleFactory::RulesetTemplate> RuleFactory::getRulesetTemplates() const
{
    QList<RulesetTemplate> result;
    for(const QString& rulesetName : _rulesetOrder)
        result.append(_rulesetTemplates.value(rulesetName));

    return result;
}

bool RuleFactory::rulesetExists(const QString& rulesetName) const
{
    return ((!rulesetName.isEmpty()) && (_rulesetTemplates.contains(rulesetName)));
}

RuleFactory::RulesetTemplate RuleFactory::getRulesetTemplate(const QString& rulesetName) const
{
    if(rulesetExists(rulesetName))
    {
        return _rulesetTemplates.value(rulesetName);
    }
    else
    {
        qDebug() << "[RuleFactory] WARNING: Requested ruleset " << rulesetName << " does not exist, returning a default ruleset template.";
        return RulesetTemplate(RuleFactory::DEFAULT_RULESET_NAME,
                               RuleInitiative5e::InitiativeType,
                               DEFAULT_CHARACTER_DATA,
                               DEFAULT_CHARACTER_UI,
                               DEFAULT_MONSTER_DATA,
                               DEFAULT_MONSTER_UI,
                               getDefaultBestiary(),
                               QDir(),
                               QString(),
                               DEFAULT_CHARACTER_DONE);
    }
}

void RuleFactory::setDefaultBestiary(const QString& bestiaryFile)
{
    if(_defaultBestiary == bestiaryFile)
        return;

    _defaultBestiary = bestiaryFile;

    if(_rulesetTemplates.contains(DEFAULT_RULESET_NAME))
    {
        RulesetTemplate defaultTemplate = _rulesetTemplates.value(DEFAULT_RULESET_NAME);
        if((defaultTemplate._bestiary == DEFAULT_BESTIARY) && (!_defaultBestiary.isEmpty()))
            defaultTemplate._bestiary = _defaultBestiary;

        _rulesetTemplates.insert(DEFAULT_RULESET_NAME, defaultTemplate);
    }
}

QString RuleFactory::getDefaultBestiary() const
{
    return _defaultBestiary;
}

void RuleFactory::readRuleset(const QString& rulesetFile)
{
    if(rulesetFile.isEmpty())
        return;

    qDebug() << "[RuleFactory] Reading ruleset from " << rulesetFile;

    QDomDocument doc("DMHelperDataXML");
    QFile file(rulesetFile);
    qDebug() << "[RuleFactory] Ruleset file: " << QFileInfo(file).filePath();
    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "[RuleFactory] ERROR: Unable to read ruleset file: " << rulesetFile << ", error: " << file.error() << ", " << file.errorString();
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QDomDocument::ParseResult contentResult = doc.setContent(in.readAll());

    file.close();

    if(!contentResult)
    {
        qDebug() << "[RuleFactory] ERROR: Unable to parse the ruleset file at line " << contentResult.errorLine << ", column " << contentResult.errorColumn << ": " << contentResult.errorMessage;
        return;
    }

    QDomElement root = doc.documentElement();
    if((root.isNull()) || (root.tagName() != "root"))
    {
        qDebug() << "[RuleFactory] ERROR: Unable to find the root element in the ruleset file.";
        return;
    }

    QDomElement rulesetElement = root.firstChildElement(QString("ruleset"));
    while(!rulesetElement.isNull())
    {
        RulesetTemplate newRuleset;
        newRuleset._name = rulesetElement.attribute(QString("name"));
        if(!newRuleset._name.isEmpty())
        {
            newRuleset._initiative = rulesetElement.attribute(QString("initiative"));
            newRuleset._health = rulesetElement.attribute(QString("health"));
            newRuleset._characterData = rulesetElement.attribute(QString("characterdata"));
            newRuleset._characterUI = rulesetElement.attribute(QString("characterui"));
            newRuleset._monsterData = rulesetElement.attribute(QString("monsterdata"));
            newRuleset._monsterUI = rulesetElement.attribute(QString("monsterui"));
            newRuleset._bestiary = rulesetElement.attribute(QString("bestiary"));
            newRuleset._spellbook = rulesetElement.attribute(QString("spellbook"));
            newRuleset._spellData = rulesetElement.attribute(QString("spelldata"));
            newRuleset._spellUI = rulesetElement.attribute(QString("spellui"));
            newRuleset._combatantUI = rulesetElement.attribute(QString("combatantui"));
            newRuleset._combatantFrameUI = rulesetElement.attribute(QString("combatantframeui"));
            newRuleset._combatantFrameData = rulesetElement.attribute(QString("combatantframedata"));
            newRuleset._lairActionUI = rulesetElement.attribute(QString("lairactionui"));
            newRuleset._conditionsFile = rulesetElement.attribute(QString("conditions"));
            newRuleset._quickRef = rulesetElement.attribute(QString("quickref"));
            newRuleset._dmScreen = rulesetElement.attribute(QString("dmscreen"));
            newRuleset._rulesetDir = QFileInfo(rulesetFile).absolutePath();
            // "combatantDone" is the documented name (ruleset.xml, Ruleset::outputXML); "combatantdone" was read before K23 was fixed
            newRuleset._combatantDone = static_cast<bool>(rulesetElement.attribute(QString("combatantDone"),
                                                                                   rulesetElement.attribute(QString("combatantdone"))).toInt());
            newRuleset._hitPointsCountDown = rulesetElement.hasAttribute("hitPointsCountDown") ? static_cast<bool>(rulesetElement.attribute("hitPointsCountDown").toInt()) : true;
            newRuleset._movement = rulesetElement.attribute(QString("movement"));

            if((newRuleset._name == DEFAULT_RULESET_NAME) && (newRuleset._bestiary == DEFAULT_BESTIARY) && (!getDefaultBestiary().isEmpty()))
                newRuleset._bestiary = getDefaultBestiary();

            if(_rulesetTemplates.contains(newRuleset._name))
                qDebug() << "[RuleFactory] WARNING: Duplicate ruleset name found: " << newRuleset._name << " in ruleset file: " << rulesetFile;
            else
            {
                _rulesetTemplates.insert(newRuleset._name, newRuleset);
                _rulesetOrder.append(newRuleset._name);
            }
        }

        rulesetElement = rulesetElement.nextSiblingElement(QString("ruleset"));
    }

    qDebug() << "[RuleFactory] Completed reading ruleset. Read " << _rulesetTemplates.size() << " rulesets.";
}
