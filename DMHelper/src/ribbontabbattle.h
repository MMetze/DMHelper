#ifndef RIBBONTABBATTLE_H
#define RIBBONTABBATTLE_H

#include "ribbonframe.h"

class QActionGroup;
#include <QList>

namespace Ui {
class RibbonTabBattle;
}

class RibbonTabBattle : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabBattle(QWidget *parent = nullptr);
    ~RibbonTabBattle();

    // Add PC, monsters, NPC, object and event
    QList<QWidget*> getAddControls() const;
    // Cast spell, effects and duplicate
    QList<QWidget*> getActionControls() const;
    // Show living, dead, effects and movement
    QList<QWidget*> getDisplayControls() const;
    // Initiative display, lair actions, sort and clear done
    QList<QWidget*> getCombatControls() const;

public slots:
    void setShowLiving(bool checked);
    void setShowDead(bool checked);
    void setShowEffects(bool checked);
    void setShowMovement(bool checked);
    void setLairActionsVisible(bool visible);
    void setLairActionsChecked(bool checked);
    void setInitiativeType(int initiativeType);
    // Sort is only available while the initiative order is in use
    void setSortEnabled(bool enabled);
    void setSortVisible(bool visible);
    // Clear Done is only shown when the ruleset has a Done checkbox for combatants
    void setClearDoneVisible(bool visible);

signals:
    void addCharacterClicked();
    void addMonsterClicked();
    void addNPCClicked();
    void addObjectClicked();
    void castSpellClicked();
    void addEffectRadiusClicked();
    void addEffectCubeClicked();
    void addEffectConeClicked();
    void addEffectLineClicked();
    void addEffectSmokeClicked();
    void addEffectFireClicked();
    void addEffectSparksClicked();
    void addEffectLightClicked();
    void duplicateClicked();
    void showLivingClicked(bool checked);
    void showDeadClicked(bool checked);
    void showEffectsClicked(bool checked);
    void showMovementClicked(bool checked);
    void lairActionsClicked(bool checked);
    void addEventClicked();
    void initiativeTypeSelected(int initiativeType);
    void sortClicked();
    void clearDoneClicked();

protected slots:
    void selectEffectAction(QAction* action);

private:
    Ui::RibbonTabBattle *ui;
    QActionGroup* _initiativeTypeGroup;
};

#endif // RIBBONTABBATTLE_H
