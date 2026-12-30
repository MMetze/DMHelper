#ifndef TOOLBOXGROUPFRAME_H
#define TOOLBOXGROUPFRAME_H

#include <QFrame>

namespace Ui {
class ToolboxGroupFrame;
}

class FlowLayout;
class QBoxLayout;

// One titled group of controls in the toolbox. The controls are added at run time and wrap to the toolbox width. An
// optional lead (shown with setLeadVisible) stands on their left, separated by a line.
class ToolboxGroupFrame : public QFrame
{
    Q_OBJECT

public:
    explicit ToolboxGroupFrame(const QString& title, QWidget* parent = nullptr);
    virtual ~ToolboxGroupFrame() override;

    // The area the group's wrapping controls go into
    QWidget* getItemArea() const;
    FlowLayout* getItemLayout() const;

    // The lead area, left of the wrapping controls
    QWidget* getLeadArea() const;
    QBoxLayout* getLeadLayout() const;
    void setLeadVisible(bool visible);

private:
    Ui::ToolboxGroupFrame* ui;
    QWidget* _leadArea;
    QBoxLayout* _leadLayout;
    QFrame* _leadLine;
    QWidget* _flowArea;
    FlowLayout* _itemLayout;
};

#endif // TOOLBOXGROUPFRAME_H
