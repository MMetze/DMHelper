#ifndef PINGGRAPHICSITEM_H
#define PINGGRAPHICSITEM_H

#include <QGraphicsObject>
#include <QColor>
#include <QImage>

class QVariantAnimation;

// A viewer ping on the DM's map (dev/specs/viewer-interaction.md): pulsing rings in the
// viewer's colour around a dot, a fixed size on screen whatever the zoom. It removes and
// deletes itself when it ends. Never selectable, never saved. The player window draws the
// same look with PingGraphicsItem's static helpers (PublishGLBattleRenderer).
class PingGraphicsItem : public QGraphicsObject
{
    Q_OBJECT
public:
    enum { Type = UserType + 2 };   // UserType + 1 is MapMarkerGraphicsItem

    static constexpr int LIFETIME_MS = 3000;
    static constexpr int MAX_PER_COLOUR = 3;
    static constexpr qreal RING_MAX_DIAMETER = 96.0;    // screen pixels
    static constexpr qreal DOT_DIAMETER = 14.0;         // screen pixels

    // name: the player's name (dev/specs/viewer-identity.md), empty for an anonymous viewer
    PingGraphicsItem(const QPointF& scenePos, const QColor& colour, const QString& name = QString(), QGraphicsItem* parent = nullptr);
    virtual ~PingGraphicsItem() override;

    virtual int type() const override;
    virtual QRectF boundingRect() const override;
    virtual void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

    QColor colour() const;
    QString name() const;
    // Ends the ping now (an older ping of a viewer with too many on the map)
    void finish();

    // The look over the ping's life, progress 0-1: ring diameter (screen pixels) and opacity
    static void ringAt(qreal progress, qreal& diameter, qreal& opacity);
    static qreal dotOpacityAt(qreal progress);
    // A ring or dot filling a square image of the given size, for the player window's textures
    static QImage ringImage(const QColor& colour, int size);
    static QImage dotImage(const QColor& colour, int size);
    // The on-screen size of a ringImage / dotImage drawn so its ring or dot has this diameter
    static qreal ringImageExtent(qreal diameter);
    static qreal dotImageExtent(qreal diameter);
    // The player's name above the rings (dev/specs/viewer-identity.md), faded like the dot.
    // labelRect: screen pixels around the ping's centre (empty for no name). labelImage: the
    // label rendered at scale image pixels per screen pixel, for the player window's texture.
    static QRectF labelRect(const QString& name);
    static QImage labelImage(const QString& name, qreal scale);

private:
    static void paintRing(QPainter& painter, const QColor& colour, const QPointF& centre, qreal diameter);
    static void paintDot(QPainter& painter, const QColor& colour, const QPointF& centre, qreal diameter);
    static void paintLabel(QPainter& painter, const QString& name, const QPointF& centre);

    QColor _colour;
    QString _name;
    QRectF _labelRect;
    QVariantAnimation* _animation;
    qreal _progress;
};

#endif // PINGGRAPHICSITEM_H
