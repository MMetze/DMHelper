#ifndef CONTROLGROUPMANAGER_H
#define CONTROLGROUPMANAGER_H

#include <QObject>
#include <QList>
#include <QPointer>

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

    // Groups keep the order they are added in, within the ribbon and within the toolbox. toolboxItems are always in
    // the toolbox, under the group's title: after the items when the whole group is in the toolbox, on their own when
    // the items are in the ribbon.
    void addGroup(const QString& title, int category, const QList<QWidget*>& items, const QList<QWidget*>& toolboxItems = QList<QWidget*>());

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
        QList<QWidget*> toolboxItems;
        int location;
        ToolboxGroupFrame* toolboxFrame;
        QFrame* ribbonSeparator;
    };

    void place();
    int targetLocation(const Group& group) const;
    void moveToRibbon(Group& group);
    void moveToToolbox(Group& group);
    void ensureToolboxFrame(Group& group);
    static void sizeItem(QWidget* item, bool ribbon);
    static void sizeClusterChild(QWidget* child, int rowHeight);

    QPointer<RibbonTabMap> _mapTab;
    QPointer<QBoxLayout> _toolboxLayout;
    QList<Group> _groups;
    bool _play;
    bool _mapActive;
    bool _initialized;
};

#endif // CONTROLGROUPMANAGER_H
