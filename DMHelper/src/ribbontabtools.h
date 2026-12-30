#ifndef RIBBONTABTOOLS_H
#define RIBBONTABTOOLS_H

#include "ribbonframe.h"
#include <QList>

namespace Ui {
class RibbonTabTools;
}

// The table display controls (Lock Ratio, Lock Grid, Configure). No longer a tab of its own: ControlGroupManager places
// its controls with the other map controls. The general tools are on the DMHelper tab.
class RibbonTabTools : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabTools(QWidget *parent = nullptr);
    ~RibbonTabTools();

    // The controls of the "Table Display" group
    QList<QWidget*> getTableDisplayControls() const;

public slots:
    void setRatioLocked(bool locked);
    void setGridLocked(bool locked);

signals:
    void lockRatioClicked(bool checked);
    void lockGridClicked(bool checked);
    void configureGridClicked();

private:
    Ui::RibbonTabTools *ui;
};

#endif // RIBBONTABTOOLS_H
