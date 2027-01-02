#ifndef STAGINGPANELFRAME_H
#define STAGINGPANELFRAME_H

#include <QFrame>

namespace Ui {
class StagingPanelFrame;
}

class CampaignObjectFrameStack;
class LayerMenuButton;
class QVariantAnimation;

// The PLAY mode staging panel: an overlay over the central pane, on its left or right side, holding the second editor
// pane. Its width is set with the drag handle on its inner edge, from fully hidden to almost covering the central
// pane. The content never gets narrower than a minimum share of the central pane: below that it keeps its width
// against the inner edge and is clipped at the outer edge.
class StagingPanelFrame : public QFrame
{
    Q_OBJECT

public:
    explicit StagingPanelFrame(QWidget *parent = nullptr);
    virtual ~StagingPanelFrame() override;

    CampaignObjectFrameStack* getStack() const;
    // Puts another editor stack into the panel (publish swap) and returns the one it held. The returned stack is no
    // longer in the panel's layout; the caller gives it a new parent.
    CampaignObjectFrameStack* replaceStack(CampaignObjectFrameStack* stack);

    // The central pane's area, in the parent's coordinates; the panel places itself over it
    void setCentralRect(const QRect& centralRect);

    int getSide() const; // Qt::LeftEdge or Qt::RightEdge
    void setSide(int side);
    qreal getOpenFraction() const; // width when opened, as a fraction of the central pane
    void setOpenFraction(qreal fraction);
    bool isMinimized() const;

    void setTitle(const QString& title);
    // Whether the staged entry can be published
    void setPublishEnabled(bool enabled);
    // Whether the header shows the button that reopens the staged battle's hidden initiative list
    void setInitiativeButtonVisible(bool visible);
    // The header's layer button, for the staged entry's layers (bound by the host in staging). Shown while it has
    // layers to choose from.
    LayerMenuButton* getLayerButton() const;
    // Highlights the panel's border while its editor pane has the ribbon
    void setActiveHighlight(bool active);

public slots:
    void openPanel();
    void minimizePanel();
    void swapSide();
    void setAnimationEnabled(bool enabled);

signals:
    // The side or the open width changed (to be stored in the options)
    void layoutChanged();
    // The DM closed the panel (minimise button, or dragged it shut)
    void minimized();
    void publishClicked();
    void initiativeClicked();

protected:
    virtual bool eventFilter(QObject* watched, QEvent* event) override;
    virtual void paintEvent(QPaintEvent* event) override;

private:
    void animateTo(qreal fraction);
    void setWidthFraction(qreal fraction);
    void updatePlacement();
    QRect borderRect() const;
    // How far the grip tab sticks out past the handle, over the central pane
    int gripOverhang() const;
    Qt::Edge outerSide() const;
    void placeGrip();
    void paintGrip();
    void updateMinimizeIcon();
    void updateHeaderDirection();

    Ui::StagingPanelFrame *ui;
    CampaignObjectFrameStack* _stack;
    QVariantAnimation* _animation;
    QRect _centralRect;
    int _side;
    qreal _openFraction;
    qreal _widthFraction;
    int _handleWidth;
    QRect _gripRect; // as designed: the size of the grip tab
    bool _animationEnabled;
    bool _dragging;
    bool _activeHighlight;
};

#endif // STAGINGPANELFRAME_H
