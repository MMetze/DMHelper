#include "pinggraphicsitem.h"
#include <QGraphicsScene>
#include <QPainter>
#include <QVariantAnimation>
#include <QtMath>

namespace
{
constexpr int PULSE_COUNT = 3;                  // rings that grow and fade over one ping
constexpr qreal RING_MIN_DIAMETER = 16.0;       // screen pixels
constexpr qreal RING_WIDTH_FRACTION = 0.08;     // of the ring's diameter
constexpr qreal OUTLINE_EXTRA_FRACTION = 0.5;   // dark edge, as a part of the ring width
constexpr qreal DOT_FADE_START = 0.8;           // the dot fades over the last fifth of the ping
constexpr qreal ITEM_Z_VALUE = 1.0e6;           // above every map layer
const QColor OUTLINE_COLOUR(0, 0, 0, 160);
}

PingGraphicsItem::PingGraphicsItem(const QPointF& scenePos, const QColor& colour, QGraphicsItem* parent) :
    QGraphicsObject(parent),
    _colour(colour),
    _animation(new QVariantAnimation(this)),
    _progress(0.0)
{
    setPos(scenePos);
    setZValue(ITEM_Z_VALUE);
    setFlag(QGraphicsItem::ItemIgnoresTransformations, true);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setAcceptedMouseButtons(Qt::NoButton);
    setAcceptHoverEvents(false);

    _animation->setStartValue(0.0);
    _animation->setEndValue(1.0);
    _animation->setDuration(LIFETIME_MS);
    connect(_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        _progress = value.toReal();
        update();
    });
    connect(_animation, &QVariantAnimation::finished, this, &PingGraphicsItem::finish);
    _animation->start();
}

PingGraphicsItem::~PingGraphicsItem()
{
}

int PingGraphicsItem::type() const
{
    return Type;
}

QRectF PingGraphicsItem::boundingRect() const
{
    const qreal half = ringImageExtent(RING_MAX_DIAMETER) / 2.0;
    return QRectF(-half, -half, 2.0 * half, 2.0 * half);
}

void PingGraphicsItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    if(!painter)
        return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    qreal diameter = 0.0;
    qreal opacity = 0.0;
    ringAt(_progress, diameter, opacity);
    painter->setOpacity(opacity);
    paintRing(*painter, _colour, QPointF(), diameter);

    painter->setOpacity(dotOpacityAt(_progress));
    paintDot(*painter, _colour, QPointF(), DOT_DIAMETER);

    painter->restore();
}

QColor PingGraphicsItem::colour() const
{
    return _colour;
}

void PingGraphicsItem::finish()
{
    _animation->stop();
    if(scene())
        scene()->removeItem(this);
    deleteLater();
}

void PingGraphicsItem::ringAt(qreal progress, qreal& diameter, qreal& opacity)
{
    const qreal clamped = qBound(0.0, progress, 1.0);
    qreal phase = (clamped * PULSE_COUNT) - qFloor(clamped * PULSE_COUNT);
    if(clamped >= 1.0)
        phase = 1.0;

    diameter = RING_MIN_DIAMETER + ((RING_MAX_DIAMETER - RING_MIN_DIAMETER) * phase);
    opacity = 1.0 - phase;
}

qreal PingGraphicsItem::dotOpacityAt(qreal progress)
{
    const qreal clamped = qBound(0.0, progress, 1.0);
    if(clamped <= DOT_FADE_START)
        return 1.0;

    return (1.0 - clamped) / (1.0 - DOT_FADE_START);
}

QImage PingGraphicsItem::ringImage(const QColor& colour, int size)
{
    QImage result(size, size, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);

    // Fit the ring and its outline inside the image
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing, true);
    paintRing(painter, colour, QPointF(size / 2.0, size / 2.0), static_cast<qreal>(size) * static_cast<qreal>(size) / ringImageExtent(size));
    painter.end();

    return result;
}

QImage PingGraphicsItem::dotImage(const QColor& colour, int size)
{
    QImage result(size, size, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing, true);
    paintDot(painter, colour, QPointF(size / 2.0, size / 2.0), static_cast<qreal>(size) * static_cast<qreal>(size) / dotImageExtent(size));
    painter.end();

    return result;
}

qreal PingGraphicsItem::ringImageExtent(qreal diameter)
{
    // The ring's pen, half of it outside the diameter, plus the outline's extra width
    return diameter * (1.0 + RING_WIDTH_FRACTION + (OUTLINE_EXTRA_FRACTION * RING_WIDTH_FRACTION));
}

qreal PingGraphicsItem::dotImageExtent(qreal diameter)
{
    // The outline pen, half of it outside the dot
    return diameter * (1.0 + RING_WIDTH_FRACTION);
}

void PingGraphicsItem::paintRing(QPainter& painter, const QColor& colour, const QPointF& centre, qreal diameter)
{
    const qreal width = diameter * RING_WIDTH_FRACTION;
    const qreal radius = diameter / 2.0;

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(OUTLINE_COLOUR, width * (1.0 + OUTLINE_EXTRA_FRACTION)));
    painter.drawEllipse(centre, radius, radius);
    painter.setPen(QPen(colour, width));
    painter.drawEllipse(centre, radius, radius);
}

void PingGraphicsItem::paintDot(QPainter& painter, const QColor& colour, const QPointF& centre, qreal diameter)
{
    const qreal radius = diameter / 2.0;
    painter.setPen(QPen(OUTLINE_COLOUR, diameter * RING_WIDTH_FRACTION));
    painter.setBrush(colour);
    painter.drawEllipse(centre, radius, radius);
}
