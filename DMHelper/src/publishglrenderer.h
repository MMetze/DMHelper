#ifndef PUBLISHGLRENDERER_H
#define PUBLISHGLRENDERER_H

#include <QObject>
#include <QPointF>
#include <QSizeF>
#include <QColor>
#include <QElapsedTimer>
#include <QList>
#include <QMatrix4x4>

class CampaignObjectBase;
class PublishGLImage;
class QOpenGLWidget;
class QOpenGLFunctions;
class QImage;
class QTimer;

class PublishGLRenderer : public QObject
{
    Q_OBJECT

public:
    PublishGLRenderer(QObject *parent = nullptr);
    virtual ~PublishGLRenderer();

    virtual CampaignObjectBase* getObject();
    virtual QUuid getObjectId();
    virtual QColor getBackgroundColor();

    // DMH OpenGL renderer calls
    virtual void rendererActivated(QOpenGLWidget* glWidget);
    virtual void rendererDeactivated();
    virtual bool deleteOnDeactivation();

    virtual QRect getScissorRect();
    virtual QOpenGLWidget* getTargetWidget();

    virtual void updateRender();

    // The pixel of a pointer picture that marks the spot: the visible pixel nearest its top left corner, so a transparent
    // margin doesn't count. The DM's cursor and the player's pointer both use it, so both tips mark the same map position.
    static QPoint pointerHotspot(const QImage& pointerImage);
    // GL position of the pointer image (its bottom left corner) that puts its hotspot on a scene position.
    // scale: scene units per image pixel.
    static QPointF pointerImagePosition(const QPointF& scenePos, const QSizeF& sceneSize, const QPointF& hotspot, int imageHeight, qreal scale);

    // The Player's Window turns as a whole: the map and everything drawn over it in screen pixels (initiative, overlays).
    // rotatedSize: the window as the players see it, width and height swapped when it is turned a quarter.
    // rotatedScreenProjection: screen pixels of that turned window (origin bottom left, y up) to GL coordinates.
    static QSizeF rotatedSize(const QSizeF& targetSize, int rotation);
    static QMatrix4x4 rotatedScreenProjection(const QSizeF& targetSize, int rotation);
    int getRotation() const;

    // Standard OpenGL calls
    virtual void initializeGL() = 0;
    virtual void cleanupGL();
    virtual void resizeGL(int w, int h) = 0;
    virtual void paintGL() = 0;

signals:
    void initializationComplete();
    void updateWidget();
    void deactivated();

public slots:
    // DMH OpenGL renderer calls
    virtual void updateProjectionMatrix() = 0;
    virtual void setBackgroundColor(const QColor& color);
    virtual void setRotation(int rotation);

    // Public pointer slots
    virtual void pointerToggled(bool enabled);
    virtual void setPointerPosition(const QPointF& pos);
    virtual void setPointerFileName(const QString& filename);

    // A viewer ping at a scene position (dev/specs/viewer-interaction.md). Visual only:
    // never saved. Renderers that anchor on a scene draw it (PublishGLBattleRenderer).
    // name: the player's name (dev/specs/viewer-identity.md), empty for an anonymous viewer.
    void addPing(const QPointF& scenePos, const QColor& colour, const QString& name = QString());

protected slots:
    void expirePings();

protected:
    struct PingEntry
    {
        QPointF position;
        QColor colour;
        qint64 startMs;
        QString name;
    };
    // Progress 0-1 of a ping through its life
    qreal pingProgress(const PingEntry& ping) const;

    QList<PingEntry> _pings;
    QElapsedTimer _pingClock;
    QTimer* _pingTimer;

protected:

    // Protected pointer functions
    virtual void paintPointer(QOpenGLFunctions* functions, const QSizeF& sceneSize, int shaderModelMatrix);
    virtual void setPointerScale(qreal pointerScale);
    virtual void evaluatePointer();
    virtual QPixmap getPointerPixmap();

    QOpenGLWidget* _targetWidget;
    int _rotation;

    PublishGLImage* _pointerImage;
    bool _pointerActive;
    QPointF _pointerPos;
    QString _pointerFile;
    qreal _pointerScaleFactor;
    QPoint _pointerHotspot;
};

#endif // PUBLISHGLRENDERER_H
