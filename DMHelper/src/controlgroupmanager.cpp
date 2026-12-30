#include "controlgroupmanager.h"
#include "ribbontabmap.h"
#include "ribbonframe.h"
#include "toolboxgroupframe.h"
#include "flowlayout.h"
#include "colorpushbutton.h"
#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QSlider>

// Toolbox controls are the size of the side panels' pin button (20 px icon)
static constexpr int TOOLBOX_BUTTON_SIZE = 26;
static constexpr int TOOLBOX_ROW_HEIGHT = 24;
// Number fields and sliders in the paired label/field clusters, and stand-alone number fields
static constexpr int CLUSTER_FIELD_WIDTH = 66;
static constexpr int SPIN_FIELD_WIDTH = 48;
// Compact cluster number fields are this fraction of the cluster field width (numerator/denominator)
static constexpr int COMPACT_FIELD_NUMERATOR = 3;
static constexpr int COMPACT_FIELD_DENOMINATOR = 4;
// Drop-down lists (the drawing font) in the clusters
static constexpr int CLUSTER_COMBO_WIDTH = 120;
// Colour buttons in the ribbon are a little smaller than the ribbon height (numerator/denominator)
static constexpr int RIBBON_COLOR_BUTTON_NUMERATOR = 3;
static constexpr int RIBBON_COLOR_BUTTON_DENOMINATOR = 4;
// Ribbon separators between groups: this fraction of the ribbon height (numerator/denominator)
static constexpr int RIBBON_SEPARATOR_NUMERATOR = 9;
static constexpr int RIBBON_SEPARATOR_DENOMINATOR = 10;
// Paired label/field clusters are QWidgets named with this prefix in the ribbon .ui files
static const char* const CLUSTER_NAME_PREFIX = "cluster";

ControlGroupManager::ControlGroupManager(RibbonTabMap* mapTab, QBoxLayout* toolboxLayout, QObject* parent) :
    QObject(parent),
    _mapTab(mapTab),
    _toolboxLayout(toolboxLayout),
    _groups(),
    _play(false),
    _mapActive(false),
    _initialized(false)
{
}

ControlGroupManager::~ControlGroupManager()
{
}

int ControlGroupManager::addGroup(const QString& title, int category, const QList<QWidget*>& items, int leadCount)
{
    Group group;
    group.title = title;
    group.category = category;
    for(QWidget* item : items)
        group.items.append(item ? item : createSeparator());

    // The line after the lead, in the ribbon (the toolbox frame has its own)
    group.leadCount = qBound(0, leadCount, static_cast<int>(group.items.count()));
    group.leadSeparator = nullptr;
    if((group.leadCount > 0) && (group.leadCount < group.items.count()))
    {
        group.leadSeparator = createSeparator();
        group.items.insert(group.leadCount, group.leadSeparator);
    }

    group.location = Location_None;
    group.toolboxFrame = nullptr;
    group.ribbonSeparator = nullptr;
    _groups.append(group);
    return static_cast<int>(_groups.count()) - 1;
}

void ControlGroupManager::setToolboxOrder(bool play, const QList<int>& groupIds)
{
    if(play)
        _toolboxOrderPlay = groupIds;
    else
        _toolboxOrderPrep = groupIds;

    place();
}

void ControlGroupManager::setCompactFields(const QList<QWidget*>& fields)
{
    for(QWidget* field : fields)
    {
        if(field)
            _compactFields.insert(field);
    }
}

void ControlGroupManager::initialize()
{
    _initialized = true;
    place();
}

void ControlGroupManager::setPlay(bool play)
{
    if(_play == play)
        return;

    _play = play;
    place();
}

void ControlGroupManager::setMapControlsActive(bool active)
{
    if(_mapActive == active)
        return;

    _mapActive = active;
    place();
}

void ControlGroupManager::place()
{
    if((!_initialized) || (!_mapTab) || (!_toolboxLayout))
        return;

    // Ribbon: the groups in the order they were added, each after a separator (the first one has none), before the
    // end spacer
    QBoxLayout* ribbonLayout = _mapTab->getGroupLayout();
    bool firstInRibbon = true;
    for(Group& group : _groups)
    {
        if(targetLocation(group) != Location_Ribbon)
            continue;

        if(group.location != Location_Ribbon)
            moveToRibbon(group);

        // Re-insert in order: which groups are in the ribbon depends on the mode
        if(group.ribbonSeparator)
        {
            ribbonLayout->removeWidget(group.ribbonSeparator);
            ribbonLayout->insertWidget(ribbonLayout->count() - 1, group.ribbonSeparator);
            group.ribbonSeparator->setVisible(!firstInRibbon);
        }
        for(QWidget* item : std::as_const(group.items))
        {
            const bool visible = isItemShown(group, item, true);
            ribbonLayout->removeWidget(item);
            ribbonLayout->insertWidget(ribbonLayout->count() - 1, item);
            item->setVisible(visible);
        }
        firstInRibbon = false;

        if(group.toolboxFrame)
            group.toolboxFrame->hide();
    }

    // Toolbox: the groups in the order of the mode
    int toolboxIndex = 0;
    const QList<int> order = toolboxOrder();
    for(int index : order)
    {
        Group& group = _groups[index];
        if(targetLocation(group) != Location_Toolbox)
            continue;

        if(group.location != Location_Toolbox)
            moveToToolbox(group);

        if(group.ribbonSeparator)
            group.ribbonSeparator->hide();

        if(group.toolboxFrame)
        {
            _toolboxLayout->removeWidget(group.toolboxFrame);
            _toolboxLayout->insertWidget(toolboxIndex++, group.toolboxFrame);
            const bool shown = (group.category == Category_Global) || (_mapActive);
            group.toolboxFrame->setVisible(shown);
        }
    }
}

QList<int> ControlGroupManager::toolboxOrder() const
{
    QList<int> order;
    const QList<int>& preferred = _play ? _toolboxOrderPlay : _toolboxOrderPrep;
    for(int index : preferred)
    {
        if((index >= 0) && (index < _groups.count()) && (!order.contains(index)))
            order.append(index);
    }

    // The groups without a place: the Global and Never groups first, then the others
    for(int pass = 0; pass < 2; ++pass)
    {
        for(int i = 0; i < _groups.count(); ++i)
        {
            const bool top = (_groups.at(i).category == Category_Global) || (_groups.at(i).category == Category_Never);
            if((top == (pass == 0)) && (!order.contains(i)))
                order.append(i);
        }
    }

    return order;
}

int ControlGroupManager::targetLocation(const Group& group) const
{
    switch(group.category)
    {
        case Category_Always:
            return Location_Ribbon;
        case Category_Prep:
            return _play ? Location_Toolbox : Location_Ribbon;
        case Category_Play:
            return _play ? Location_Ribbon : Location_Toolbox;
        case Category_Never:
        case Category_Global:
        default:
            return Location_Toolbox;
    }
}

void ControlGroupManager::moveToRibbon(Group& group)
{
    if(!group.ribbonSeparator)
    {
        group.ribbonSeparator = qobject_cast<QFrame*>(createSeparator());
        sizeItem(group.ribbonSeparator, true);
    }

    for(QWidget* item : std::as_const(group.items))
    {
        const bool visible = isItemShown(group, item, true);
        item->setParent(_mapTab);
        sizeItem(item, true);
        item->setVisible(visible);
    }

    group.location = Location_Ribbon;
}

void ControlGroupManager::moveToToolbox(Group& group)
{
    ensureToolboxFrame(group);

    // The lead goes on the left, the other items wrap to its right; the ribbon's lead line is not needed
    FlowLayout* itemLayout = group.toolboxFrame->getItemLayout();
    QBoxLayout* leadLayout = group.toolboxFrame->getLeadLayout();
    for(int i = 0; i < group.items.count(); ++i)
    {
        QWidget* item = group.items.at(i);
        const bool visible = isItemShown(group, item, false);
        if(_mapTab)
            _mapTab->getGroupLayout()->removeWidget(item);

        if(item == group.leadSeparator)
        {
            item->setParent(group.toolboxFrame);
        }
        else if(i < group.leadCount)
        {
            item->setParent(group.toolboxFrame->getLeadArea());
            leadLayout->addWidget(item);
        }
        else
        {
            item->setParent(group.toolboxFrame->getItemArea());
            itemLayout->addWidget(item);
        }

        sizeItem(item, false);
        item->setVisible(visible);
    }

    group.toolboxFrame->setLeadVisible(group.leadCount > 0);
    group.location = Location_Toolbox;
}

void ControlGroupManager::ensureToolboxFrame(Group& group)
{
    if(group.toolboxFrame)
        return;

    QWidget* toolboxParent = _toolboxLayout->parentWidget();
    group.toolboxFrame = new ToolboxGroupFrame(group.title, toolboxParent);
}

QWidget* ControlGroupManager::createSeparator()
{
    QFrame* separator = new QFrame(_mapTab);
    separator->setFrameShape(QFrame::VLine);
    separator->setFrameShadow(QFrame::Sunken);
    separator->hide();
    _separators.insert(separator);
    return separator;
}

bool ControlGroupManager::isItemShown(const Group& group, QWidget* item, bool ribbon) const
{
    if(!item)
        return false;

    // Separators are always shown, except the lead line in the toolbox (the frame draws its own there)
    if(_separators.contains(item))
        return (ribbon) || (item != group.leadSeparator);

    return !item->isHidden();
}

void ControlGroupManager::sizeItem(QWidget* item, bool ribbon) const
{
    if(!item)
        return;

    const int buttonSize = ribbon ? RibbonFrame::getCompactRibbonHeight() : TOOLBOX_BUTTON_SIZE;
    const int rowHeight = ribbon ? (buttonSize / 2) : TOOLBOX_ROW_HEIGHT;

    // Separator lines: most of the ribbon's height, a button's height in the toolbox
    if(_separators.contains(item))
    {
        const int lineHeight = ribbon ? (buttonSize * RIBBON_SEPARATOR_NUMERATOR / RIBBON_SEPARATOR_DENOMINATOR) : buttonSize;
        item->setFixedHeight(lineHeight);
        return;
    }

    if(item->objectName().startsWith(QString::fromLatin1(CLUSTER_NAME_PREFIX)))
    {
        // The labels of a cluster form a column: all as wide as the widest text, so their fields line up
        const QList<QWidget*> children = item->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
        int labelWidth = 0;
        for(QWidget* child : children)
        {
            QLabel* label = qobject_cast<QLabel*>(child);
            if(label)
                labelWidth = qMax(labelWidth, label->fontMetrics().horizontalAdvance(label->text()));
        }

        for(QWidget* child : children)
            sizeClusterChild(child, rowHeight, labelWidth);
        return;
    }

    // Check boxes keep the width of their text
    if(qobject_cast<QCheckBox*>(item))
    {
        RibbonFrame::setWidgetSize(*item, item->sizeHint().width(), rowHeight);
        return;
    }

    ColorPushButton* colorButton = qobject_cast<ColorPushButton*>(item);
    if(colorButton)
    {
        const int colorSize = ribbon ? (buttonSize * RIBBON_COLOR_BUTTON_NUMERATOR / RIBBON_COLOR_BUTTON_DENOMINATOR) : buttonSize;
        RibbonFrame::setWidgetSize(*colorButton, colorSize, colorSize);
        return;
    }

    QAbstractButton* button = qobject_cast<QAbstractButton*>(item);
    if(button)
    {
        RibbonFrame::setStandardButtonSize(*button, buttonSize);
        return;
    }

    if(qobject_cast<QAbstractSpinBox*>(item))
    {
        RibbonFrame::setWidgetSize(*item, SPIN_FIELD_WIDTH, rowHeight);
        return;
    }
}

void ControlGroupManager::sizeClusterChild(QWidget* child, int rowHeight, int labelWidth) const
{
    if(!child)
        return;

    if(qobject_cast<QLabel*>(child))
    {
        RibbonFrame::setWidgetSize(*child, labelWidth, rowHeight);
        return;
    }

    if((qobject_cast<QAbstractSpinBox*>(child)) || (qobject_cast<QSlider*>(child)))
    {
        const int fieldWidth = _compactFields.contains(child) ? (CLUSTER_FIELD_WIDTH * COMPACT_FIELD_NUMERATOR / COMPACT_FIELD_DENOMINATOR) : CLUSTER_FIELD_WIDTH;
        RibbonFrame::setWidgetSize(*child, fieldWidth, rowHeight);
        return;
    }

    if(qobject_cast<QComboBox*>(child))
    {
        RibbonFrame::setWidgetSize(*child, CLUSTER_COMBO_WIDTH, rowHeight);
        return;
    }

    // Check boxes keep the width of their text
    if(qobject_cast<QCheckBox*>(child))
    {
        RibbonFrame::setWidgetSize(*child, child->sizeHint().width(), rowHeight);
        return;
    }

    QAbstractButton* button = qobject_cast<QAbstractButton*>(child);
    if(button)
        RibbonFrame::setButtonSize(*button, rowHeight, rowHeight);
}
