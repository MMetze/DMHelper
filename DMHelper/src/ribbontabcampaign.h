#ifndef RIBBONTABCAMPAIGN_H
#define RIBBONTABCAMPAIGN_H

#include "ribbonframe.h"

namespace Ui {
class RibbonTabCampaign;
}

class RibbonTabCampaign : public RibbonFrame
{
    Q_OBJECT

public:
    explicit RibbonTabCampaign(QWidget *parent = nullptr);
    ~RibbonTabCampaign();


public slots:
    void setCampaignEnabled(bool enabled);
    void setAddPCButton(bool isPC);

signals:
    void newPartyClicked();
    void newCharacterClicked();
    void newMapClicked();
    void newMediaClicked();
    void newTextClicked();
    void newLinkedClicked();
    void newBattleClicked();
    void newSoundClicked();
    void newSyrinscapeClicked();
    void newSyrinscapeOnlineClicked();
    void removeItemClicked();
    void showNotesClicked();
    void importCharacterClicked();
    void exportItemClicked();
    void importItemClicked();
    void importBestiaryClicked();
    void exportBestiaryClicked();

    void searchClicked();

protected:
    virtual void showEvent(QShowEvent *event) override;

private:
    Ui::RibbonTabCampaign *ui;
};

#endif // RIBBONTABCAMPAIGN_H
