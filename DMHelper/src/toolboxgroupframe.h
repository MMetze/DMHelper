#ifndef TOOLBOXGROUPFRAME_H
#define TOOLBOXGROUPFRAME_H

#include <QFrame>

namespace Ui {
class ToolboxGroupFrame;
}

class FlowLayout;

// One titled group of controls in the toolbox. The controls are added at run time and wrap to the toolbox width.
class ToolboxGroupFrame : public QFrame
{
    Q_OBJECT

public:
    explicit ToolboxGroupFrame(const QString& title, QWidget* parent = nullptr);
    virtual ~ToolboxGroupFrame() override;

    // The area the group's controls go into
    QWidget* getItemArea() const;
    FlowLayout* getItemLayout() const;

private:
    Ui::ToolboxGroupFrame* ui;
    FlowLayout* _itemLayout;
};

#endif // TOOLBOXGROUPFRAME_H
