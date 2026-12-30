#ifndef CONTROLGROUPMANAGER_H
#define CONTROLGROUPMANAGER_H

#include <QObject>
#include <QList>
#include <QPointer>
#include <QSet>

class QBoxLayout;
class QFrame;
class QWidget;
class RibbonTabMap;
class ToolboxGroupFrame;

// Places the map and Player's Window controls in the ribbon or the toolbox, depending on the workspace mode.
// Each group belongs to one category:
// - Always: in the Map ribbon tab, on its left, in both modes
// - Prep: in the Map ribbon tab in PREP, in the toolbox in PLAY
// - Play: in the Map ribbon tab in PLAY, in the toolbox in PREP
// - Never: in the toolbox (at the top) in both modes, while a map or battle is open
// - Global: in the toolbox, at the very top, always (the Player's Window controls)
// The controls themselves stay owned by their ribbon tab classes, which keep all their signals and slots; only the
// widgets move.
class ControlGroupManager : public QObject
{
    Q_OBJECT

public:
    enum Category
    {
        Category_Always = 0,
        Category_Prep,
        Category_Play,
        Category_Never,
        Category_Global
    };

    ControlGroupManager(RibbonTabMap* mapTab, QBoxLayout* toolboxLayout, QObject* parent = nullptr);
    virtual ~ControlGroupManager() override;

    // Adds a group and returns its id. Groups keep the order they are added in within the ribbon, and within the
    // toolbox unless setToolboxOrder gives another one. A nullptr in items is a separator line. The first leadCount
    // items are the group's lead: in the toolbox they stand on the left with a line after them and the other items
    // wrap to their right; in the ribbon a line follows them.
    int addGroup(const QString& title, int category, const QList<QWidget*>& items, int leadCount = 0);

    // The order of the groups in the toolbox in PREP (play = false) or PLAY, by id. Groups not listed follow, the
    // Global and Never ones first.
    void setToolboxOrder(bool play, const QList<int>& groupIds);

    // Number fields in label/field clusters that are narrower than the others (three quarters); call before initialize
    void setCompactFields(const QList<QWidget*>& fields);

    // Lays the groups out; call once after adding them
    void initialize();

public slots:
    void setPlay(bool play);
    // A map or battle is open in the pane the controls work on
    void setMapControlsActive(bool active);

private:
    enum Location
    {
        Location_None = 0,
        Location_Ribbon,
        Location_Toolbox
    };

    struct Group
    {
        QString title;
        int category;
        QList<QWidget*> items;
        int leadCount;
        QWidget* leadSeparator;
        int location;
        ToolboxGroupFrame* toolboxFrame;
        QFrame* ribbonSeparator;
    };

    void place();
    QList<int> toolboxOrder() const;
    int targetLocation(const Group& group) const;
    void moveToRibbon(Group& group);
    void moveToToolbox(Group& group);
    void ensureToolboxFrame(Group& group);
    QWidget* createSeparator();
    bool isItemShown(const Group& group, QWidget* item, bool ribbon) const;
    void sizeItem(QWidget* item, bool ribbon) const;
    void sizeClusterChild(QWidget* child, int rowHeight, int labelWidth) const;

    QPointer<RibbonTabMap> _mapTab;
    QPointer<QBoxLayout> _toolboxLayout;
    QList<Group> _groups;
    QSet<QWidget*> _separators;
    QSet<QWidget*> _compactFields;
    QList<int> _toolboxOrderPrep;
    QList<int> _toolboxOrderPlay;
    bool _play;
    bool _mapActive;
    bool _initialized;
};

#endif // CONTROLGROUPMANAGER_H
