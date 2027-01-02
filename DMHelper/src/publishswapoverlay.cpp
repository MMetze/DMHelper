#include "publishswapoverlay.h"
#include "dmhstyle.h"
#include "entryswitchprofiler.h"
#include <QPainter>
#include <QVariantAnimation>
#include <QTimer>
#include <QtMath>

namespace
{
// The cards swap quickly; the reveal is shorter still so the real panes appear right after the publish
constexpr int MOVE_DURATION_MS = 260;
constexpr int REVEAL_DURATION_MS = 140;
constexpr qreal HALFWAY = 0.5;

// Card look: a soft shadow under each moving snapshot and a flame outline on the entry going live
constexpr int SHADOW_STEPS = 6;
constexpr qreal SHADOW_SPREAD = 2.0;    // pixels per step
constexpr int SHADOW_ALPHA_PER_STEP = 10;
constexpr qreal OUTLINE_WIDTH = 2.0;
constexpr qreal CARD_CORNER_RADIUS = 4.0;
// The outline fades out over the last part of the move
constexpr qreal OUTLINE_FADE_START = 0.6;

QRectF lerpRect(const QRectF& from, const QRectF& to, qreal t)
{
    return QRectF(from.left() + ((to.left() - from.left()) * t),
                  from.top() + ((to.top() - from.top()) * t),
                  from.width() + ((to.width() - from.width()) * t),
                  from.height() + ((to.height() - from.height()) * t));
}

// The largest rect with the snapshot's proportions that fits in the pane, centred: a card scales without stretching
QRectF fitRect(const QPixmap& pixmap, const QRectF& bounds)
{
    const QSizeF pixmapSize = pixmap.deviceIndependentSize();
    if((pixmapSize.isEmpty()) || (bounds.isEmpty()))
        return bounds;

    QRectF result(QPointF(), pixmapSize.scaled(bounds.size(), Qt::KeepAspectRatio));
    result.moveCenter(bounds.center());
    return result;
}
}

PublishSwapOverlay::PublishSwapOverlay(QWidget* parent, const QPixmap& panelShot, const QRect& panelRect, const QRect& stagedRect,
                                       const QPixmap& liveShot, const QRect& liveRect, bool liveMovesToStaging) :
    QWidget(parent),
    _panelShot(panelShot),
    _panelRect(panelRect),
    _stagedShot(),
    _stagedRect(stagedRect.intersected(panelRect)),
    _liveShot(liveShot),
    _liveRect(liveRect),
    _liveMovesToStaging(liveMovesToStaging),
    _liveTargetRect(),
    _stagedTargetRect(),
    _revealShot(),
    _revealing(false),
    _moveAnimation(new QVariantAnimation(this)),
    _fadeAnimation(new QVariantAnimation(this)),
    _progress(0.0),
    _opacity(1.0)
{
    // The staged editor as seen in the panel: cut out of the panel snapshot, in device pixels
    if((!_panelShot.isNull()) && (_stagedRect.isValid()))
    {
        const qreal ratio = _panelShot.devicePixelRatio();
        const QRectF sourceRect(QPointF(_stagedRect.topLeft() - _panelRect.topLeft()) * ratio, QSizeF(_stagedRect.size()) * ratio);
        _stagedShot = _panelShot.copy(sourceRect.toRect());
        _stagedShot.setDevicePixelRatio(ratio);
    }

    // Each card starts exactly over its pane and ends fitted into the other one, keeping its proportions
    _liveTargetRect = fitRect(_liveShot, _stagedRect);
    _stagedTargetRect = fitRect(_stagedShot, _liveRect);

    // Only the two panes are covered. The overlay paints every pixel, so the editors under it are not repainted each
    // frame.
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setGeometry(_liveRect.united(_panelRect));

    _moveAnimation->setDuration(MOVE_DURATION_MS);
    _moveAnimation->setStartValue(0.0);
    _moveAnimation->setEndValue(1.0);
    _moveAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(_moveAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        _progress = value.toReal();
        update();
    });
    connect(_moveAnimation, &QVariantAnimation::finished, this, &PublishSwapOverlay::handleMoveFinished);

    _fadeAnimation->setDuration(REVEAL_DURATION_MS);
    _fadeAnimation->setStartValue(1.0);
    _fadeAnimation->setEndValue(0.0);
    _fadeAnimation->setEasingCurve(QEasingCurve::OutQuad);
    connect(_fadeAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        _opacity = value.toReal();
        update();
    });
    connect(_fadeAnimation, &QVariantAnimation::finished, this, &QObject::deleteLater);
}

PublishSwapOverlay::~PublishSwapOverlay()
{
}

void PublishSwapOverlay::start()
{
    raise();
    show();
    _moveAnimation->start();
}

void PublishSwapOverlay::reveal()
{
    if(_revealing)
        return;

    _revealing = true;
    _moveAnimation->stop();
    _progress = 1.0;

    // Once the swapped panes are laid out, one snapshot of them: the overlay then fades into it while staying opaque,
    // so the editors are painted once instead of on every frame of the fade
    QTimer::singleShot(0, this, [this]() {
        QWidget* parent = parentWidget();
        if(parent)
        {
            EntrySwitchProfiler::Scope profileScope("swap overlay: reveal grab");
            hide();
            _revealShot = parent->grab(geometry());
            show();
        }
        _fadeAnimation->start();
    });
}

void PublishSwapOverlay::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    if(_moveAnimation->state() == QAbstractAnimation::Running)
        EntrySwitchProfiler::markFrame("swap overlay: move");
    else if(_fadeAnimation->state() == QAbstractAnimation::Running)
        EntrySwitchProfiler::markFrame("swap overlay: fade");
    else
        EntrySwitchProfiler::markFrame("swap overlay: hold");
    EntrySwitchProfiler::Scope profileScope("swap overlay: paint");

    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::Antialiasing);

    // Everything is placed in the parent's coordinates
    painter.translate(-pos());

    // Always opaque: the swapped panes' snapshot during the reveal, the background before it
    if(!_revealShot.isNull())
        painter.drawPixmap(pos(), _revealShot);
    else
        painter.fillRect(geometry(), palette().window());
    painter.setOpacity(_opacity);
    painter.fillRect(_liveRect, palette().window());

    const QRectF liveCardRect = lerpRect(_liveRect, _liveTargetRect, _progress);
    const qreal liveCardOpacity = _liveMovesToStaging ? 1.0 : 1.0 - _progress;
    const QRectF stagedCardRect = lerpRect(_stagedRect, _stagedTargetRect, _progress);
    const qreal outlineStrength = (_progress < OUTLINE_FADE_START) ? 1.0 : (1.0 - _progress) / (1.0 - OUTLINE_FADE_START);

    // The panel is above the live pane, so the card going to the panel passes over the other one halfway; the panel
    // frame dips out around that point so the change of order does not show
    const bool stagedOnTop = _progress < HALFWAY;
    const qreal panelOpacity = _liveMovesToStaging ? qAbs(1.0 - (2.0 * _progress)) : 1.0 - _progress;

    if(stagedOnTop)
        paintCard(painter, _liveShot, liveCardRect, liveCardOpacity, false, 0.0);
    else
        paintCard(painter, _stagedShot, stagedCardRect, 1.0, true, outlineStrength);

    // The staging panel's frame and header, without its editor
    if((!_panelShot.isNull()) && (panelOpacity > 0.0))
    {
        painter.save();
        painter.setOpacity(_opacity * panelOpacity);
        QRegion frameRegion = QRegion(_panelRect).subtracted(QRegion(_stagedRect));
        painter.setClipRegion(frameRegion);
        painter.drawPixmap(_panelRect.topLeft(), _panelShot);
        painter.restore();
    }

    if(stagedOnTop)
        paintCard(painter, _stagedShot, stagedCardRect, 1.0, true, outlineStrength);
    else
        paintCard(painter, _liveShot, liveCardRect, liveCardOpacity, false, 0.0);
}

void PublishSwapOverlay::handleMoveFinished()
{
    // Put the final frame on screen before the swap and publish block the GUI thread
    _progress = 1.0;
    repaint();
    QTimer::singleShot(0, this, &PublishSwapOverlay::swapReached);
}

void PublishSwapOverlay::paintCard(QPainter& painter, const QPixmap& pixmap, const QRectF& rect, qreal opacity, bool highlighted, qreal highlightStrength)
{
    if((pixmap.isNull()) || (rect.isEmpty()) || (opacity <= 0.0))
        return;

    painter.save();
    painter.setOpacity(_opacity * opacity);

    // Soft shadow: rings around the card, darkest nearest to it. Only the rings are drawn, never the area under the
    // card, so the cost does not grow with the card's size.
    painter.setBrush(Qt::NoBrush);
    for(int step = 1; step <= SHADOW_STEPS; ++step)
    {
        const qreal ringMiddle = SHADOW_SPREAD * (step - HALFWAY);
        painter.setPen(QPen(QColor(0, 0, 0, SHADOW_ALPHA_PER_STEP * (SHADOW_STEPS - step + 1)), SHADOW_SPREAD));
        painter.drawRoundedRect(rect.adjusted(-ringMiddle, -ringMiddle, ringMiddle, ringMiddle),
                                CARD_CORNER_RADIUS + ringMiddle, CARD_CORNER_RADIUS + ringMiddle);
    }

    painter.drawPixmap(rect, pixmap, QRectF(QPointF(0.0, 0.0), QSizeF(pixmap.size())));

    if((highlighted) && (highlightStrength > 0.0))
    {
        QColor outlineColor = DMHStyle::flameOrange();
        outlineColor.setAlphaF(highlightStrength);
        painter.setPen(QPen(outlineColor, OUTLINE_WIDTH));
        painter.setBrush(Qt::NoBrush);
        const qreal inset = OUTLINE_WIDTH / 2.0;
        painter.drawRoundedRect(rect.adjusted(inset, inset, -inset, -inset), CARD_CORNER_RADIUS, CARD_CORNER_RADIUS);
    }

    painter.restore();
}
