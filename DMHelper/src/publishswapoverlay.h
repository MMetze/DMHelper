#ifndef PUBLISHSWAPOVERLAY_H
#define PUBLISHSWAPOVERLAY_H

#include <QWidget>
#include <QPixmap>

class QVariantAnimation;

// PLAY mode publish from staging: snapshots of the staged and the live pane swap places over the workspace.
// The overlay covers the real panes while they are swapped and the new entry is published (which blocks the GUI
// thread), then fades away to show them. It deletes itself when done.
class PublishSwapOverlay : public QWidget
{
    Q_OBJECT

public:
    // stagedRect: the visible staged editor; liveRect: the central pane; panelRect: the whole staging panel, all in
    // the parent's coordinates. panelShot is the staging panel (its editor included), liveShot the central pane.
    // liveMovesToStaging is false when the central pane has nothing to show: it fades out instead, with the panel.
    PublishSwapOverlay(QWidget* parent, const QPixmap& panelShot, const QRect& panelRect, const QRect& stagedRect,
                       const QPixmap& liveShot, const QRect& liveRect, bool liveMovesToStaging);
    virtual ~PublishSwapOverlay() override;

    void start();
    // The real panes are in place: fade the overlay out, then delete it
    void reveal();

signals:
    // The snapshots reached their places and that frame is on screen: swap and publish now
    void swapReached();

protected:
    virtual void paintEvent(QPaintEvent* event) override;

private:
    void handleMoveFinished();
    void paintCard(QPainter& painter, const QPixmap& pixmap, const QRectF& rect, qreal opacity, bool highlighted, qreal highlightStrength);

    QPixmap _panelShot;
    QRect _panelRect;
    QPixmap _stagedShot;
    QRect _stagedRect;
    QPixmap _liveShot;
    QRect _liveRect;
    bool _liveMovesToStaging;
    QRectF _liveTargetRect;   // where the live card ends: fitted into the staged editor's place
    QRectF _stagedTargetRect; // where the staged card ends: fitted into the central pane
    QPixmap _revealShot; // the real panes after the swap, under the fading overlay
    bool _revealing;

    QVariantAnimation* _moveAnimation;
    QVariantAnimation* _fadeAnimation;
    qreal _progress;
    qreal _opacity;
};

#endif // PUBLISHSWAPOVERLAY_H
