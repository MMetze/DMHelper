#ifndef RIBBONTABBATTLE_H
#define RIBBONTABBATTLE_H

#include "ribbonframe.h"

class QActionGroup;

namespace Ui {
class RibbonTabBattle;
}

class RibbonTabBattle : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabBattle(QWidget *parent = nullptr);
    ~RibbonTabBattle();

    virtual PublishButtonRibbon* getPublishRibbon() override;

public slots:
    void setShowLiving(bool checked);
    void setShowDead(bool checked);
    void setShowEffects(bool checked);
    void setShowMovement(bool checked);
    void setLairActionsVisible(bool visible);
    void setLairActionsChecked(bool checked);
    void setInitiativeType(int initiativeType);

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
    void statisticsClicked();
    void initiativeTypeSelected(int initiativeType);

protected:
    virtual void showEvent(QShowEvent *event) override;

protected slots:
    void selectEffectAction(QAction* action);

private:
    Ui::RibbonTabBattle *ui;
    QActionGroup* _initiativeTypeGroup;
};

#endif // RIBBONTABBATTLE_H
