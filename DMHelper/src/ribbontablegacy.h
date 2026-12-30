#ifndef RIBBONTABLEGACY_H
#define RIBBONTABLEGACY_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabLegacy;
}

// Older or rarely used tools, collected on the last ribbon tab
class RibbonTabLegacy : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabLegacy(QWidget *parent = nullptr);
    ~RibbonTabLegacy();

    // Statistics is shown with the other combat controls, not on this (hidden) tab
    QWidget* getStatisticsButton() const;


public slots:
    void setCampaignEnabled(bool enabled);
    // Battle statistics need a battle editor: enabled while one is bound to the controls
    void setStatisticsEnabled(bool enabled);

signals:
    void statisticsClicked();
    void newYoutubeClicked();
    void rollDiceClicked();
    void randomMarketClicked();
    void calendarClicked();
    void countdownClicked();

protected:
    virtual void showEvent(QShowEvent *event) override;

private:
    Ui::RibbonTabLegacy *ui;
};

#endif // RIBBONTABLEGACY_H
