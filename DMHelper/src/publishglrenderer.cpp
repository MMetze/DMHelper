#include "publishglrenderer.h"
#include "publishglimage.h"
#include "campaignobjectbase.h"
#include "dmconstants.h"
#include "dmh_opengl.h"
#include "pinggraphicsitem.h"
#include <QOpenGLWidget>
#include <QOpenGLContext>
#include <QImage>
#include <QTimer>
#include <QUuid>
#include <QDebug>

namespace
{
constexpr int PING_REPAINT_MS = 33;     // about 30 frames a second while a ping shows
constexpr int POINTER_VISIBLE_ALPHA = 128;    // a pointer pixel at least this opaque counts as part of the picture
constexpr int HALF_TURN_DEGREES = 180;
constexpr float SCREEN_NEAR_PLANE = 0.1f;
constexpr float SCREEN_FAR_PLANE = 1000.f;
}

PublishGLRenderer::PublishGLRenderer(QObject *parent) :
    QObject(parent),
    _pings(),
    _pingClock(),
    _pingTimer(new QTimer(this)),
    _targetWidget(nullptr),
    _rotation(0),
    _pointerImage(nullptr),
    _pointerActive(false),
    _pointerPos(),
    _pointerFile(),
    _pointerScaleFactor(1.0),
    _pointerHotspot()
{
    _pingClock.start();
    _pingTimer->setInterval(PING_REPAINT_MS);
    connect(_pingTimer, &QTimer::timeout, this, &PublishGLRenderer::expirePings);
}

PublishGLRenderer::~PublishGLRenderer()
{
}

CampaignObjectBase* PublishGLRenderer::getObject()
{
    return nullptr;
}

QUuid PublishGLRenderer::getObjectId()
{
    CampaignObjectBase* obj = getObject();
    if(obj)
        return obj->getID();
    else
        return QUuid();
}

QColor PublishGLRenderer::getBackgroundColor()
{
    return QColor();
}

void PublishGLRenderer::rendererActivated(QOpenGLWidget* glWidget)
{
    _targetWidget = glWidget;

    if((_targetWidget) && (_targetWidget->context()))
        connect(_targetWidget->context(), &QOpenGLContext::aboutToBeDestroyed, this, &PublishGLRenderer::cleanupGL);
}

void PublishGLRenderer::rendererDeactivated()
{
    qDebug() << "[PublishGLRenderer] Renderer deactivated: " << this;
    if((_targetWidget) && (_targetWidget->context()))
        disconnect(_targetWidget->context(), &QOpenGLContext::aboutToBeDestroyed, this, &PublishGLRenderer::cleanupGL);

    emit deactivated();
    _targetWidget = nullptr;
}

bool PublishGLRenderer::deleteOnDeactivation()
{
    return false;
}

QRect PublishGLRenderer::getScissorRect()
{
    return QRect();
}

QOpenGLWidget* PublishGLRenderer::getTargetWidget()
{
    return _targetWidget;
}

void PublishGLRenderer::updateRender()
{
    emit updateWidget();
}

void PublishGLRenderer::cleanupGL()
{
    delete _pointerImage;
    _pointerImage = nullptr;
}

void PublishGLRenderer::setBackgroundColor(const QColor& color)
{
    Q_UNUSED(color);
}

void PublishGLRenderer::setRotation(int rotation)
{
    if(rotation == _rotation)
        return;

    _rotation = rotation;
    updateProjectionMatrix();
    emit updateWidget();
}

void PublishGLRenderer::pointerToggled(bool enabled)
{
    if(_pointerActive == enabled)
        return;

    _pointerActive = enabled;
    emit updateWidget();
}

void PublishGLRenderer::setPointerPosition(const QPointF& pos)
{
    if(_pointerPos == pos)
        return;

    _pointerPos = pos;
    emit updateWidget();
}

void PublishGLRenderer::setPointerFileName(const QString& filename)
{
    if(_pointerFile == filename)
        return;

    _pointerFile = filename;
    delete _pointerImage;
    _pointerImage = nullptr;
    emit updateWidget();
}

void PublishGLRenderer::addPing(const QPointF& scenePos, const QColor& colour, const QString& name)
{
    // A viewer has at most a few pings showing: the oldest of their colour goes first
    int sameColour = 0;
    for(const PingEntry& ping : std::as_const(_pings))
    {
        if(ping.colour == colour)
            ++sameColour;
    }
    for(int i = 0; (i < _pings.count()) && (sameColour >= PingGraphicsItem::MAX_PER_COLOUR); )
    {
        if(_pings.at(i).colour == colour)
        {
            _pings.removeAt(i);
            --sameColour;
        }
        else
        {
            ++i;
        }
    }

    _pings.append({scenePos, colour, _pingClock.elapsed(), name});
    if(!_pingTimer->isActive())
        _pingTimer->start();

    emit updateWidget();
}

void PublishGLRenderer::expirePings()
{
    const qint64 now = _pingClock.elapsed();
    for(int i = _pings.count() - 1; i >= 0; --i)
    {
        if(now - _pings.at(i).startMs >= PingGraphicsItem::LIFETIME_MS)
            _pings.removeAt(i);
    }

    if(_pings.isEmpty())
        _pingTimer->stop();

    // One more paint after the last ping ends clears it and frees its textures
    emit updateWidget();
}

qreal PublishGLRenderer::pingProgress(const PingEntry& ping) const
{
    return qBound(0.0, static_cast<qreal>(_pingClock.elapsed() - ping.startMs) / static_cast<qreal>(PingGraphicsItem::LIFETIME_MS), 1.0);
}

QPoint PublishGLRenderer::pointerHotspot(const QImage& pointerImage)
{
    QPoint result;
    int nearest = pointerImage.width() + pointerImage.height();

    for(int y = 0; y < pointerImage.height(); ++y)
    {
        for(int x = 0; (x < pointerImage.width()) && (x + y < nearest); ++x)
        {
            if(pointerImage.pixelColor(x, y).alpha() >= POINTER_VISIBLE_ALPHA)
            {
                result = QPoint(x, y);
                nearest = x + y;
            }
        }
    }

    return result;
}

QPointF PublishGLRenderer::pointerImagePosition(const QPointF& scenePos, const QSizeF& sceneSize, const QPointF& hotspot, int imageHeight, qreal scale)
{
    // GL's origin is the middle of the scene with y pointing up, and the image is placed by its bottom left corner.
    // The hotspot is in image pixels, so it needs the same scale as the image to stay on the scene position at any zoom.
    return QPointF(scenePos.x() - (sceneSize.width() / 2.0) - (hotspot.x() * scale),
                   (sceneSize.height() / 2.0) - scenePos.y() - ((imageHeight - hotspot.y()) * scale));
}

QSizeF PublishGLRenderer::rotatedSize(const QSizeF& targetSize, int rotation)
{
    return (rotation % HALF_TURN_DEGREES == 0) ? targetSize : targetSize.transposed();
}

QMatrix4x4 PublishGLRenderer::rotatedScreenProjection(const QSizeF& targetSize, int rotation)
{
    // The same turn as the map's projection (PublishGLBattleRenderer::updateProjectionMatrix), so both turn together
    const QSizeF rotated = rotatedSize(targetSize, rotation);
    QMatrix4x4 result;
    result.rotate(static_cast<float>(rotation), 0.f, 0.f, -1.f);
    result.ortho(0.f, static_cast<float>(rotated.width()), 0.f, static_cast<float>(rotated.height()), SCREEN_NEAR_PLANE, SCREEN_FAR_PLANE);
    return result;
}

int PublishGLRenderer::getRotation() const
{
    return _rotation;
}

void PublishGLRenderer::paintPointer(QOpenGLFunctions* functions, const QSizeF& sceneSize, int shaderModelMatrix)
{
    if((!_pointerImage) || (!functions))
        return;

    _pointerImage->setPosition(pointerImagePosition(_pointerPos, sceneSize, _pointerHotspot, _pointerImage->getImageSize().height(), _pointerScaleFactor));
    DMH_DEBUG_OPENGL_glUniformMatrix4fv(shaderModelMatrix, 1, GL_FALSE, _pointerImage->getMatrixData(), _pointerImage->getMatrix());
    functions->glUniformMatrix4fv(shaderModelMatrix, 1, GL_FALSE, _pointerImage->getMatrixData());
    _pointerImage->paintGL(functions, nullptr);
}

void PublishGLRenderer::setPointerScale(qreal pointerScale)
{
    _pointerScaleFactor = pointerScale;

    if(!_pointerImage)
        return;

    _pointerImage->setScale(_pointerScaleFactor);
}

void PublishGLRenderer::evaluatePointer()
{
    if(_pointerActive)
    {
        if(!_pointerImage)
        {
            const QImage pointerImage = getPointerPixmap().scaled(DMHelper::CURSOR_SIZE, DMHelper::CURSOR_SIZE, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).toImage();
            _pointerHotspot = pointerHotspot(pointerImage);
            _pointerImage = new PublishGLImage(pointerImage, false);
            _pointerImage->setScale(_pointerScaleFactor);
        }
    }
    else if(_pointerImage)
    {
        delete _pointerImage;
        _pointerImage = nullptr;
    }
}

QPixmap PublishGLRenderer::getPointerPixmap()
{
    if(!_pointerFile.isEmpty())
    {
        QPixmap result;
        if(result.load(_pointerFile))
            return result;
    }

    return QPixmap(":/img/data/arrow.png");
}

