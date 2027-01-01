#ifndef PARTYFRAME_H
#define PARTYFRAME_H

#include "campaignobjectframe.h"
#include "partycharactergridframe.h"
#include <QList>

namespace Ui {
class PartyFrame;
}

class Party;
class Characterv2;
class QGridLayout;
class PartyCharacterGridFrame;

class PartyFrame : public CampaignObjectFrame
{
    Q_OBJECT

public:
    explicit PartyFrame(QWidget *parent = nullptr);
    ~PartyFrame();

    virtual void activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer) override;
    virtual void deactivateObject() override;

    void setParty(Party* party);

signals:
    // rotation: how far img is already turned, so the Player's Window can turn its overlays to match
    void publishPartyImage(QImage img, int rotation);
    void partyChanged();
    void characterSelected(const QUuid& characterId);

public slots:
    // Publish slots from CampaignObjectFrame
    virtual void publishClicked(bool checked) override;
    virtual void setRotation(int rotation) override;

    void handleCharacterChanged(QUuid id);

protected:
    virtual void mousePressEvent(QMouseEvent * event) override;
    virtual void mouseReleaseEvent(QMouseEvent * event) override;
    virtual void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateAll();
    bool hasDndBeyondCharacters() const;

private:
    void clearGrid();
    void clearList();
    void readPartyData();
    void loadPartyImage();
    void loadCharacters();
    void updateLayout();
    int getColumnCount();

    void handlePublishClicked();

    Ui::PartyFrame *ui;
    QGridLayout* _characterGrid;
    QList<PartyCharacterGridFrame* > _characterFrames;

    Party* _party;
    bool _mouseDown;
    int _rotation;
    int _layoutColumns;
    QMetaObject::Connection _undoIndexConnection;
};

#endif // PARTYFRAME_H
