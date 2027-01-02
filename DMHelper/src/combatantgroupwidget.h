#ifndef COMBATANTGROUPWIDGET_H
#define COMBATANTGROUPWIDGET_H

#include <QFrame>
#include <QUuid>
#include <QList>
#include <QPointer>

namespace Ui {
class CombatantGroupWidget;
}

class BattleDialogModelCombatantGroup;
class CombatantWidget;

class CombatantGroupWidget : public QFrame
{
    Q_OBJECT

public:
    explicit CombatantGroupWidget(BattleDialogModelCombatantGroup* group, QWidget *parent = nullptr);
    virtual ~CombatantGroupWidget() override;

    BattleDialogModelCombatantGroup* getGroup() const;
    QUuid getGroupId() const;

    void addMemberWidget(CombatantWidget* widget);
    void removeMemberWidget(CombatantWidget* widget);
    QList<CombatantWidget*> getMemberWidgets() const;

    void setCollapsed(bool collapsed);
    bool isCollapsed() const;

    // Visually mark this group as the active initiative holder. The header
    // row is tinted and (when expanded) the connector lines drawn between the
    // header and member widgets are switched to the highlight colour. Calling
    // with the same value is a no-op; toggling triggers a repaint.
    void setActive(bool active);
    bool isActive() const { return _active; }

    // Rule sets without initiative (e.g. Daggerheart) don't show the group's initiative
    void setInitiativeVisible(bool visible);

    void updateMasterCheckboxes();

signals:
    void clicked(CombatantGroupWidget* groupWidget);
    void contextMenu(BattleDialogModelCombatantGroup* group, const QPoint& position);

protected:
    void contextMenuEvent(QContextMenuEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void handleCollapseToggled(bool checked);
    void handleNameChanged(const QString& name);
    void handleInitiativeChanged(const QString& text);
    void handleVisibleClicked(bool checked);
    void handleKnownClicked(bool checked);
    void handleMemberVisibilityChanged();

private:
    Ui::CombatantGroupWidget *ui;
    BattleDialogModelCombatantGroup* _group;
    QList<QPointer<CombatantWidget>> _memberWidgets;
    bool _updatingCheckboxes;
    bool _active = false;
};

#endif // COMBATANTGROUPWIDGET_H
