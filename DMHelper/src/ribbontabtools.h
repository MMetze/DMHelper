#ifndef RIBBONTABTOOLS_H
#define RIBBONTABTOOLS_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabTools;
}

class RibbonTabTools : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabTools(QWidget *parent = nullptr);
    ~RibbonTabTools();

    virtual PublishButtonRibbon* getPublishRibbon() override;

public slots:
    void setRatioLocked(bool locked);
    void setGridLocked(bool locked);
    // Reference is only shown when the campaign's ruleset has a quick reference
    void setReferenceVisible(bool visible);
    // DM Screen is only shown when the campaign's ruleset has a DM Screen
    void setScreenVisible(bool visible);

signals:
    void bestiaryClicked();

    void screenClicked();
    void tablesClicked();
    void referenceClicked();
    void soundboardClicked();
    void spellbookClicked();
    void searchClicked();

    void mapManagerClicked();

    void lockRatioClicked(bool checked);
    void lockGridClicked(bool checked);
    void configureGridClicked();

protected:
    virtual void showEvent(QShowEvent *event) override;

private:
    Ui::RibbonTabTools *ui;
};

#endif // RIBBONTABTOOLS_H
