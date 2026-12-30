#ifndef RIBBONTABMAP_H
#define RIBBONTABMAP_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabMap;
}

class QBoxLayout;

// The one ribbon tab for maps and battles. It has no controls of its own: ControlGroupManager puts the control groups
// that belong in the ribbon for the current mode into it.
class RibbonTabMap : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabMap(QWidget* parent = nullptr);
    virtual ~RibbonTabMap() override;

    // The row the groups go into; the last item is the spacer that keeps them to the left
    QBoxLayout* getGroupLayout() const;

private:
    Ui::RibbonTabMap* ui;
};

#endif // RIBBONTABMAP_H
