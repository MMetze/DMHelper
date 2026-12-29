#ifndef PUBLISHGLRENDERER_H
#define PUBLISHGLRENDERER_H

#include <QObject>
#include <QPointF>
#include <QColor>
#include <QElapsedTimer>
#include <QList>

class CampaignObjectBase;
class PublishGLImage;
class QOpenGLWidget;
class QOpenGLFunctions;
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
    virtual void paintPointer(QOpenGLFunctions* functions, const QSize& sceneSize, int shaderModelMatrix);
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
};

#endif // PUBLISHGLRENDERER_H
