#ifndef RULESET_H
#define RULESET_H

#include "campaignobjectbase.h"
#include "rulefactory.h"
#include "dmconstants.h"

class Conditions;
class RuleInitiative;
class RuleHealth;

class Ruleset : public CampaignObjectBase
{
    Q_OBJECT
public:
    explicit Ruleset(const QString& name = QString(), QObject *parent = nullptr);
    explicit Ruleset(const RuleFactory::RulesetTemplate& rulesetTemplate, QObject *parent = nullptr);
    virtual ~Ruleset() override;

    // From CampaignObjectBase
    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual int getObjectType() const override;
    virtual bool isTreeVisible() const override;

    // Local interface
    void setValues(const RuleFactory::RulesetTemplate& rulesetTemplate);
    void startBatchProcessing();
    void endBatchProcessing();

    // Local accessors
    bool isInitialized() const;
    RuleInitiative* getRuleInitiative();
    QString getRuleInitiativeType();
    RuleHealth* getRuleHealth();
    QString getRuleHealthType();
    Conditions* getConditions();
    Conditions* getRulesetDefaultConditions() const;
    QString getConditionsFile() const;
    // The ruleset's quick reference file; empty if the ruleset has none
    QString getQuickRefFile() const;
    QString getCharacterDataFile() const;
    QString getCharacterUIFile() const;
    QString getBestiaryFile() const;
    QString getMonsterDataFile() const;
    QString getMonsterUIFile() const;
    QString getSpellbookFile() const;
    QString getSpellDataFile() const;
    QString getSpellUIFile() const;
    QString getCombatantUIFile() const;
    QString getCombatantFrameUIFile() const;
    QString getCombatantFrameDataFile() const;
    QString getLairActionUIFile() const;
    // The ruleset's DM Screen data file; empty if the ruleset has no DM Screen
    QString getDMScreenFile() const;
    bool getCombatantDoneCheckbox() const;
    bool getHitPointsCoundDown() const;
    QString getMovementString() const;
    DMHelper::MovementType getMovementType() const;
    QList<int> getMovementRanges() const;
    QString getCharacterCurrentHpKey() const;
    QString getCharacterMaxHpKey() const;
    QString getMonsterCurrentHpKey() const;
    QString getMonsterMaxHpKey() const;

    static DMHelper::MovementType movementTypeFromString(const QString& movementStr, QList<int>* movementRanges = nullptr);
    static QString movementStringFromType(DMHelper::MovementType movementType, const QList<int>* movementRanges = nullptr);

signals:
    void rulesetChanged();

public slots:
    void setRuleInitiative(const QString& initiativeType);
    void setRuleHealth(const QString& healthType);
    void setConditionsFile(const QString& conditionsFile);
    void setCharacterDataFile(const QString& characterDataFile);
    void setCharacterUIFile(const QString& characterUIFile);
    void setBestiaryFile(const QString& bestiaryFile);
    void setMonsterDataFile(const QString& monsterDataFile);
    void setMonsterUIFile(const QString& monsterUIFile);
    void setSpellbookFile(const QString& spellbookFile);
    void setSpellDataFile(const QString& spellDataFile);
    void setSpellUIFile(const QString& spellUIFile);
    void setCombatantUIFile(const QString& combatantUIFile);
    void setCombatantFrameUIFile(const QString& combatantFrameUIFile);
    void setCombatantFrameDataFile(const QString& combatantFrameDataFile);
    void setLairActionUIFile(const QString& lairActionUIFile);
    void setDMScreenFile(const QString& dmScreenFile);
    void setCombatantDoneCheckbox(bool checked);
    void setHitPointsCountDown(bool countDown);
    void setMovementString(const QString& movement);
    void setMovementType(DMHelper::MovementType type);
    void setMovementRanges(QList<int> ranges);
    void setCharacterCurrentHpKey(const QString& key);
    void setCharacterMaxHpKey(const QString& key);
    void setMonsterCurrentHpKey(const QString& key);
    void setMonsterMaxHpKey(const QString& key);

protected slots:

protected:
    // From CampaignObjectBase
    virtual QDomElement createOutputXML(QDomDocument &doc) override;
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;

    bool areSameFile(const QString& file1, const QString& file2) const;

    void registerChange();

    RuleInitiative* _ruleInitiative;
    RuleHealth* _ruleHealth;
    Conditions* _conditions;
    Conditions* _rulesetDefaultConditions;
    QString _conditionsFile;
    QString _quickRefFile;
    QString _characterDataFile;
    QString _characterUIFile;
    QString _bestiaryFile;
    QString _monsterDataFile;
    QString _monsterUIFile;
    QString _spellbookFile;
    QString _spellDataFile;
    QString _spellUIFile;
    QString _combatantUIFile;
    QString _combatantFrameUIFile;
    QString _combatantFrameDataFile;
    QString _lairActionUIFile;
    QString _dmScreenFile;
    bool _combatantDoneCheckbox;
    bool _hitPointsCountDown;
    DMHelper::MovementType _movementType;
    QList<int> _movementRanges;
    QString _characterCurrentHpKey;
    QString _characterMaxHpKey;
    QString _monsterCurrentHpKey;
    QString _monsterMaxHpKey;

    bool _batchProcessing;
    bool _changed;
};

#endif // RULESET_H
