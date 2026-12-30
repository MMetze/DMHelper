#include "toolboxgroupframe.h"
#include "ui_toolboxgroupframe.h"
#include "flowlayout.h"

// Gap between the controls of a group
static constexpr int TOOLBOX_ITEM_SPACING = 2;

ToolboxGroupFrame::ToolboxGroupFrame(const QString& title, QWidget* parent) :
    QFrame(parent),
    ui(new Ui::ToolboxGroupFrame),
    _itemLayout(nullptr)
{
    ui->setupUi(this);
    ui->lblTitle->setText(title);

    // The controls depend on the mode and the entry, so their layout is made here: Designer has no wrapping layout
    _itemLayout = new FlowLayout(ui->frameItems, 0, TOOLBOX_ITEM_SPACING, TOOLBOX_ITEM_SPACING);
}

ToolboxGroupFrame::~ToolboxGroupFrame()
{
    delete ui;
}

QWidget* ToolboxGroupFrame::getItemArea() const
{
    return ui->frameItems;
}

FlowLayout* ToolboxGroupFrame::getItemLayout() const
{
    return _itemLayout;
}
