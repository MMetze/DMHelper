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

void ControlGroupManager::addGroup(const QString& title, int category, const QList<QWidget*>& items, const QList<QWidget*>& toolboxItems)
{
    Group group;
    group.title = title;
    group.category = category;
    for(QWidget* item : items)
    {
        if(item)
            group.items.append(item);
    }
    for(QWidget* item : toolboxItems)
    {
        if(item)
            group.toolboxItems.append(item);
    }
    group.location = Location_None;
    group.toolboxFrame = nullptr;
    group.ribbonSeparator = nullptr;
    _groups.append(group);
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

    // Ribbon: the groups in their order, each after a separator (the first one has none), before the end spacer
    QBoxLayout* ribbonLayout = _mapTab->getGroupLayout();
    bool firstInRibbon = true;
    int toolboxIndex = 0;

    // The Global and Never groups come first in the toolbox, then the groups of the other mode
    QList<int> order;
    for(int pass = 0; pass < 2; ++pass)
    {
        for(int i = 0; i < _groups.count(); ++i)
        {
            const bool top = (_groups.at(i).category == Category_Global) || (_groups.at(i).category == Category_Never);
            if(top == (pass == 0))
                order.append(i);
        }
    }

    for(int index : std::as_const(order))
    {
        Group& group = _groups[index];
        const int target = targetLocation(group);
        if(target == Location_Ribbon)
        {
            if(group.location != Location_Ribbon)
                moveToRibbon(group);

            // Re-insert in order: the order of the groups in the ribbon depends on the mode
            if(group.ribbonSeparator)
            {
                ribbonLayout->removeWidget(group.ribbonSeparator);
                ribbonLayout->insertWidget(ribbonLayout->count() - 1, group.ribbonSeparator);
                group.ribbonSeparator->setVisible(!firstInRibbon);
            }
            for(QWidget* item : std::as_const(group.items))
            {
                const bool visible = !item->isHidden();
                ribbonLayout->removeWidget(item);
                ribbonLayout->insertWidget(ribbonLayout->count() - 1, item);
                item->setVisible(visible);
            }
            firstInRibbon = false;

            // The toolbox-only items stay in the toolbox under the group's title
            if(group.toolboxFrame)
            {
                if(group.toolboxItems.isEmpty())
                {
                    group.toolboxFrame->hide();
                }
                else
                {
                    _toolboxLayout->removeWidget(group.toolboxFrame);
                    _toolboxLayout->insertWidget(toolboxIndex++, group.toolboxFrame);
                    group.toolboxFrame->setVisible(_mapActive);
                }
            }
        }
        else
        {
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
        group.ribbonSeparator = new QFrame(_mapTab);
        group.ribbonSeparator->setFrameShape(QFrame::VLine);
        group.ribbonSeparator->setFrameShadow(QFrame::Sunken);
        const int lineHeight = RibbonFrame::getCompactRibbonHeight() * RIBBON_SEPARATOR_NUMERATOR / RIBBON_SEPARATOR_DENOMINATOR;
        group.ribbonSeparator->setFixedHeight(lineHeight);
    }

    for(QWidget* item : std::as_const(group.items))
    {
        const bool visible = !item->isHidden();
        item->setParent(_mapTab);
        sizeItem(item, true);
        item->setVisible(visible);
    }

    if(!group.toolboxItems.isEmpty())
        ensureToolboxFrame(group);

    group.location = Location_Ribbon;
}

void ControlGroupManager::moveToToolbox(Group& group)
{
    ensureToolboxFrame(group);

    FlowLayout* itemLayout = group.toolboxFrame->getItemLayout();
    for(QWidget* item : std::as_const(group.items))
    {
        const bool visible = !item->isHidden();
        if(_mapTab)
            _mapTab->getGroupLayout()->removeWidget(item);
        item->setParent(group.toolboxFrame->getItemArea());
        itemLayout->addWidget(item);
        sizeItem(item, false);
        item->setVisible(visible);
    }

    // The toolbox-only items come after the items
    for(QWidget* item : std::as_const(group.toolboxItems))
    {
        itemLayout->removeWidget(item);
        itemLayout->addWidget(item);
    }

    group.location = Location_Toolbox;
}

void ControlGroupManager::ensureToolboxFrame(Group& group)
{
    if(group.toolboxFrame)
        return;

    QWidget* toolboxParent = _toolboxLayout->parentWidget();
    group.toolboxFrame = new ToolboxGroupFrame(group.title, toolboxParent);

    // The toolbox-only items never move again
    FlowLayout* itemLayout = group.toolboxFrame->getItemLayout();
    for(QWidget* item : std::as_const(group.toolboxItems))
    {
        const bool visible = !item->isHidden();
        item->setParent(group.toolboxFrame->getItemArea());
        itemLayout->addWidget(item);
        sizeItem(item, false);
        item->setVisible(visible);
    }
}

void ControlGroupManager::sizeItem(QWidget* item, bool ribbon)
{
    if(!item)
        return;

    const int buttonSize = ribbon ? RibbonFrame::getCompactRibbonHeight() : TOOLBOX_BUTTON_SIZE;
    const int rowHeight = ribbon ? (buttonSize / 2) : TOOLBOX_ROW_HEIGHT;

    if(item->objectName().startsWith(QString::fromLatin1(CLUSTER_NAME_PREFIX)))
    {
        const QList<QWidget*> children = item->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
        for(QWidget* child : children)
            sizeClusterChild(child, rowHeight);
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

void ControlGroupManager::sizeClusterChild(QWidget* child, int rowHeight)
{
    if(!child)
        return;

    QLabel* label = qobject_cast<QLabel*>(child);
    if(label)
    {
        RibbonFrame::setWidgetSize(*label, label->fontMetrics().horizontalAdvance(label->text()), rowHeight);
        return;
    }

    if((qobject_cast<QAbstractSpinBox*>(child)) || (qobject_cast<QSlider*>(child)))
    {
        RibbonFrame::setWidgetSize(*child, CLUSTER_FIELD_WIDTH, rowHeight);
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
