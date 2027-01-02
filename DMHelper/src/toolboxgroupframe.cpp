#include "toolboxgroupframe.h"
#include "ui_toolboxgroupframe.h"
#include "flowlayout.h"
#include <QHBoxLayout>

// Gap between the controls of a group
static constexpr int TOOLBOX_ITEM_SPACING = 2;

ToolboxGroupFrame::ToolboxGroupFrame(const QString& title, QWidget* parent) :
    QFrame(parent),
    ui(new Ui::ToolboxGroupFrame),
    _leadArea(nullptr),
    _leadLayout(nullptr),
    _leadLine(nullptr),
    _flowArea(nullptr),
    _itemLayout(nullptr)
{
    ui->setupUi(this);
    ui->lblTitle->setText(title);

    // The controls depend on the mode and the entry, so their layout is made here: Designer has no wrapping layout.
    // An optional lead (for example a group's on/off button) stands on the left, after it a line, then the other
    // controls wrap to the toolbox width.
    QHBoxLayout* itemsLayout = new QHBoxLayout(ui->frameItems);
    itemsLayout->setContentsMargins(0, 0, 0, 0);
    itemsLayout->setSpacing(TOOLBOX_ITEM_SPACING);

    _leadArea = new QWidget(ui->frameItems);
    _leadLayout = new QHBoxLayout(_leadArea);
    _leadLayout->setContentsMargins(0, 0, 0, 0);
    _leadLayout->setSpacing(TOOLBOX_ITEM_SPACING);
    itemsLayout->addWidget(_leadArea, 0, Qt::AlignTop);

    _leadLine = new QFrame(ui->frameItems);
    _leadLine->setFrameShape(QFrame::VLine);
    _leadLine->setFrameShadow(QFrame::Sunken);
    itemsLayout->addWidget(_leadLine);

    _flowArea = new QWidget(ui->frameItems);
    _itemLayout = new FlowLayout(_flowArea, 0, TOOLBOX_ITEM_SPACING, TOOLBOX_ITEM_SPACING);
    itemsLayout->addWidget(_flowArea, 1);

    setLeadVisible(false);
}

ToolboxGroupFrame::~ToolboxGroupFrame()
{
    delete ui;
}

QWidget* ToolboxGroupFrame::getItemArea() const
{
    return _flowArea;
}

FlowLayout* ToolboxGroupFrame::getItemLayout() const
{
    return _itemLayout;
}

QWidget* ToolboxGroupFrame::getLeadArea() const
{
    return _leadArea;
}

QBoxLayout* ToolboxGroupFrame::getLeadLayout() const
{
    return _leadLayout;
}

void ToolboxGroupFrame::setLeadVisible(bool visible)
{
    _leadArea->setVisible(visible);
    _leadLine->setVisible(visible);
}
