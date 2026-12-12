#ifndef COMBATANTWIDGETBASE_H
#define COMBATANTWIDGETBASE_H

#include <QFrame>

class QLabel;
class QAbstractButton;
class QFrame;

namespace Ui {
class CombatantWidgetBase;
}

// Shared shell for in-battle combatant rows. Provides the common chrome
// (icon, visible/known/done toggle buttons) plus a host frame into which the
// per-combatant template content is loaded. Pure container - no behaviour.
class CombatantWidgetBase : public QFrame
{
    Q_OBJECT
public:
    explicit CombatantWidgetBase(QWidget* parent = nullptr);
    ~CombatantWidgetBase() override;

    QFrame* contentFrame() const;
    QLabel* iconLabel() const;
    QAbstractButton* knownCheckbox() const;
    QAbstractButton* visibleCheckbox() const;
    QAbstractButton* doneCheckbox() const;

private:
    Ui::CombatantWidgetBase* ui;
};

#endif // COMBATANTWIDGETBASE_H
