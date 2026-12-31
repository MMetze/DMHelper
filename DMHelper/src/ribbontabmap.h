#ifndef RIBBONTABMAP_H
#define RIBBONTABMAP_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabMap;
}

class QBoxLayout;

// A ribbon tab with no controls of its own: ControlGroupManager puts the control groups that belong in the ribbon for
// the current mode into it. One is the Map tab (maps and battles), another the Entry tab (text entries).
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
