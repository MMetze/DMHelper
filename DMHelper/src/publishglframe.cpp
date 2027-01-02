#include "publishglframe.h"
#include "publishglrenderer.h"
#include "publishglimagerenderer.h"
#include "dmh_opengl.h"
#include "streamcapturegl.h"
#include "entryswitchprofiler.h"
#include <QMouseEvent>
#include <QTimer>
#include <QDateTime>
#include <QPainter>
#include <QDebug>

namespace
{
// Debug millisecond clock (Share on network delay measurement)
constexpr int DEBUG_CLOCK_INTERVAL_MS = 33;
constexpr int DEBUG_CLOCK_MARGIN = 16;
constexpr int DEBUG_CLOCK_FONT_DIVISOR = 12;     // font pixel height = window height / divisor
constexpr int DEBUG_CLOCK_MIN_FONT = 24;
constexpr int DEBUG_CLOCK_DIGITS = 5;
constexpr qint64 DEBUG_CLOCK_WRAP_MS = 100000;
const QColor DEBUG_CLOCK_BACKGROUND(0, 0, 0, 220);
const QColor DEBUG_CLOCK_TEXT(255, 255, 0);
}

PublishGLFrame::PublishGLFrame(QWidget *parent) :
    QOpenGLWidget(parent),
    _initialized(false),
    _targetSize(),
    _renderer(nullptr),
    _overlayRenderer(new OverlayRenderer(nullptr, this)),
    _streamCapture(nullptr),
    _debugClockTimer(nullptr),
    _showOverlays(true),
    _transition()
{
    connect(_overlayRenderer, &OverlayRenderer::updateWindow, this, &PublishGLFrame::updateWidget);
    connect(this, &QOpenGLWidget::frameSwapped, this, &PublishGLFrame::handleFrameSwapped);
}

void PublishGLFrame::setDebugClockVisible(bool visible)
{
    if(visible == (_debugClockTimer != nullptr))
        return;

    if(visible)
    {
        _debugClockTimer = new QTimer(this);
        _debugClockTimer->setTimerType(Qt::PreciseTimer);
        connect(_debugClockTimer, &QTimer::timeout, this, &PublishGLFrame::updateWidget);
        _debugClockTimer->start(DEBUG_CLOCK_INTERVAL_MS);
    }
    else
    {
        delete _debugClockTimer;
        _debugClockTimer = nullptr;
    }
    update();
}

void PublishGLFrame::paintDebugClockGL()
{
    // QPainter on the widget's framebuffer; drawn last so the renderers' GL state is not affected.
    const QString text = QString::number(QDateTime::currentMSecsSinceEpoch() % DEBUG_CLOCK_WRAP_MS).rightJustified(DEBUG_CLOCK_DIGITS, QLatin1Char('0'));
    QPainter painter(this);
    QFont font = painter.font();
    font.setPixelSize(qMax(DEBUG_CLOCK_MIN_FONT, height() / DEBUG_CLOCK_FONT_DIVISOR));
    font.setBold(true);
    painter.setFont(font);
    QRect box = painter.fontMetrics().boundingRect(text).marginsAdded(QMargins(DEBUG_CLOCK_MARGIN, DEBUG_CLOCK_MARGIN, DEBUG_CLOCK_MARGIN, DEBUG_CLOCK_MARGIN));
    box.moveTopLeft(QPoint(DEBUG_CLOCK_MARGIN, DEBUG_CLOCK_MARGIN));
    painter.fillRect(box, DEBUG_CLOCK_BACKGROUND);
    painter.setPen(DEBUG_CLOCK_TEXT);
    painter.drawText(box, Qt::AlignCenter, text);
    painter.end();
}

PublishGLFrame::~PublishGLFrame()
{
    cleanup();
    setRenderer(nullptr);
}

bool PublishGLFrame::isInitialized() const
{
    return _initialized;
}

PublishGLRenderer* PublishGLFrame::getRenderer() const
{
    return _renderer;
}

OverlayRenderer* PublishGLFrame::getOverlayRenderer() const
{
    return _overlayRenderer;
}

void PublishGLFrame::cleanup()
{
    qDebug() << "[PublishGLFrame] Cleaning up the publish frame...";
    _initialized = false;

    if(_renderer)
        _renderer->cleanupGL();

    if(_overlayRenderer)
        _overlayRenderer->cleanupGL();

    _transition.cleanupGL();

    if(_streamCapture)
        _streamCapture->cleanupGL();
}

void PublishGLFrame::updateWidget()
{
    update();
}

void PublishGLFrame::setStreamCapture(StreamCaptureGL* capture)
{
    _streamCapture = capture;
}

StreamCaptureGL* PublishGLFrame::getStreamCapture() const
{
    return _streamCapture;
}

QSize PublishGLFrame::deviceFrameSize() const
{
    const qreal ratio = devicePixelRatioF();
    return QSize(qRound(width() * ratio), qRound(height() * ratio));
}

void PublishGLFrame::collectStreamCaptureGL()
{
    if((!_streamCapture) || (!_initialized))
        return;

    makeCurrent();
    _streamCapture->collectGL();
    doneCurrent();
}

void PublishGLFrame::releaseStreamCaptureGL()
{
    if(!_streamCapture)
        return;

    if(_initialized)
    {
        makeCurrent();
        _streamCapture->cleanupGL();
        doneCurrent();
    }
    else
    {
        _streamCapture->cleanupGL();
    }
    _streamCapture = nullptr;
}

void PublishGLFrame::setRenderer(PublishGLRenderer* renderer)
{
    if(renderer == _renderer)
    {
        updateWidget();
        return;
    }

    if(_renderer)
    {
        if(!renderer)
        {
            // Unpublished: the last frame stays on screen, already turned, so the overlays keep the same turn
            _transition.stop();
            renderer = new PublishGLImageRenderer(nullptr, grabContentFrame(), _renderer->getBackgroundColor(), _renderer->getRotation());
        }
        else if((_initialized) && (isVisible()) && (_transition.isEnabled()))
        {
            // The outgoing frame, including any transition still running, is taken away over the new one
            _transition.start(grabContentFrame());
        }

        makeCurrent();
        _renderer->cleanupGL();
        _renderer->rendererDeactivated();
        disconnect(_renderer, &PublishGLRenderer::updateWidget, this, &PublishGLFrame::updateWidget);
        disconnect(_renderer, &PublishGLRenderer::destroyed, this, &PublishGLFrame::clearRenderer);
        if(_renderer->deleteOnDeactivation())
            _renderer->deleteLater();
        doneCurrent();
    }

    _renderer = renderer;
    if(_renderer)
    {
        connect(_renderer, &PublishGLRenderer::updateWidget, this, &PublishGLFrame::updateWidget);
        connect(_renderer, &PublishGLRenderer::destroyed, this, &PublishGLFrame::clearRenderer);
        _renderer->rendererActivated(this);
        if(isInitialized())
        {
            makeCurrent();
            _renderer->initializeGL();
            _renderer->resizeGL(_targetSize.width(), _targetSize.height());
            doneCurrent();
            updateWidget();
        }
    }

    emit rendererChanged();
}

void PublishGLFrame::clearRenderer()
{
    _renderer = nullptr;
    emit rendererChanged();
}

void PublishGLFrame::setBackgroundColor(const QColor& color)
{
    if(_renderer)
        _renderer->setBackgroundColor(color);
}

void PublishGLFrame::setTransition(int type, int durationMs)
{
    const bool wasActive = _transition.isActive();
    _transition.setType(type);
    _transition.setDuration(durationMs);
    if((wasActive) && (!_transition.isActive()))
        update();
}

QImage PublishGLFrame::grabContentFrame()
{
    EntrySwitchProfiler::Scope profileScope("player: content grab");
    _showOverlays = false;
    QImage result = grabFramebuffer();
    _showOverlays = true;

    static bool formatLogged = false;
    if(!formatLogged)
    {
        qDebug() << "[PublishGLFrame] Grabbed frame format: " << result.format();
        formatLogged = true;
    }

    return opaqueFrame(result);
}

QImage PublishGLFrame::opaqueFrame(QImage frame)
{
    // reinterpretAsFormat keeps the bytes; converting straight alpha to the opaque format of the same layout only sets
    // the alpha byte, it doesn't touch the colours
    switch(frame.format())
    {
        case QImage::Format_RGBA8888_Premultiplied:
        case QImage::Format_RGBA8888:
            frame.reinterpretAsFormat(QImage::Format_RGBA8888);
            frame.convertTo(QImage::Format_RGBX8888);
            break;
        case QImage::Format_ARGB32_Premultiplied:
        case QImage::Format_ARGB32:
            frame.reinterpretAsFormat(QImage::Format_ARGB32);
            frame.convertTo(QImage::Format_RGB32);
            break;
        default:
            // Already opaque (RGBX8888, RGB32), or a format grabFramebuffer() doesn't return: left as it is
            break;
    }

    return frame;
}

void PublishGLFrame::handleFrameSwapped()
{
    // A running transition is drawn at the display's frame rate
    if(_transition.isActive())
        update();
}

void PublishGLFrame::mousePressEvent(QMouseEvent* event)
{
    if((_renderer) && (event))
    {
        QPointF result;
        if(convertMousePosition(*event, _renderer->getScissorRect(), result))
            emit publishMouseDown(result);
    }

    QWidget::mousePressEvent(event);
}

void PublishGLFrame::mouseMoveEvent(QMouseEvent* event)
{
    if((_renderer) && (event))
    {
        QPointF result;
        if(convertMousePosition(*event, _renderer->getScissorRect(), result))
            emit publishMouseMove(result);
    }

    QWidget::mouseMoveEvent(event);
}

void PublishGLFrame::mouseReleaseEvent(QMouseEvent* event)
{
    if((_renderer) && (event))
    {
        QPointF result;
        if(convertMousePosition(*event, _renderer->getScissorRect(), result))
            emit publishMouseRelease(result);
    }

    QWidget::mouseReleaseEvent(event);
}

void PublishGLFrame::initializeGL()
{
    if(!QOpenGLContext::currentContext())
        return;

    connect(QOpenGLContext::currentContext(), &QOpenGLContext::aboutToBeDestroyed, this, &PublishGLFrame::cleanup);

    // Set up the rendering context, load shaders and other resources, etc.:
    QOpenGLFunctions *f = QOpenGLContext::currentContext()->functions();
    if(f)
    {
        f->glActiveTexture(GL_TEXTURE0); // activate the texture unit first before binding texture
        f->glEnable(GL_TEXTURE_2D); // Enable texturing
        f->glEnable(GL_BLEND);// you enable blending function
        f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Output basic OpenGL data
        qDebug() << "[PublishGLFrame] OpenGL publish frame initialized. OpenGL Data:";
        qDebug() << "[PublishGLFrame]     OpenGL Version:" << reinterpret_cast<const char*>(f->glGetString(GL_VERSION));
        qDebug() << "[PublishGLFrame]     GLSL Version Supported:" << reinterpret_cast<const char*>(f->glGetString(GL_SHADING_LANGUAGE_VERSION));
        qDebug() << "[PublishGLFrame]     Vendor:" << reinterpret_cast<const char*>(f->glGetString(GL_VENDOR));
        qDebug() << "[PublishGLFrame]     Renderer:" << reinterpret_cast<const char*>(f->glGetString(GL_RENDERER));
        GLint maxTextureSize;
        f->glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
        qDebug() << "[PublishGLFrame]     Max Texture Size:" << maxTextureSize;
    }

    _overlayRenderer->initializeGL();

    QTimer::singleShot(0, this, &PublishGLFrame::initializeRenderer);

    _initialized = true;

}

void PublishGLFrame::resizeGL(int w, int h)
{
    if(_targetSize == QSize(w, h))
        return;

    qDebug() << "[PublishGLFrame] Resize w: " << w << ", h: " << h;
    _targetSize = QSize(w, h);

    if(_renderer)
        _renderer->resizeGL(w, h);

    _overlayRenderer->resizeGL(w, h);

    emit labelResized(_targetSize);
    emit frameResized(_targetSize);
}

void PublishGLFrame::paintGL()
{
    if(_showOverlays)
        EntrySwitchProfiler::markFrame(_transition.isActive() ? "player: transition" : "player: frame");
    EntrySwitchProfiler::Scope profileScope(_showOverlays ? "player: paintGL" : "player: content grab paintGL");

    if(_renderer)
    {
        DMH_DEBUG_OPENGL_FRAME_START();
        _renderer->paintGL();
    }

    // The previous entry is drawn over the new one until the transition ends; overlays stay on top of both
    if((_transition.isActive()) && (context()))
    {
        EntrySwitchProfiler::Scope transitionScope("player: transition draw");
        _transition.paintGL(context()->functions(), context()->extraFunctions(), deviceFrameSize());
    }

    // A content grab (unpublish freeze, transition snapshot) leaves out everything drawn over the content
    if(!_showOverlays)
        return;

    if(_overlayRenderer)
    {
        // The overlays turn with the entry on show
        _overlayRenderer->setRotation(_renderer ? _renderer->getRotation() : 0);
        _overlayRenderer->paintGL();
    }

    if(_debugClockTimer)
        paintDebugClockGL();

    // Share on network: copy the finished frame, overlays included.
    if(_streamCapture)
        emit streamCaptureResult(_streamCapture->captureGL(defaultFramebufferObject(), deviceFrameSize()));
}

bool PublishGLFrame::convertMousePosition(QMouseEvent& event, const QRect& scissorRect, QPointF& result)
{
    return convertWindowPosition(QPointF(event.pos()), scissorRect, result);
}

bool PublishGLFrame::convertWindowPosition(const QPointF& position, const QRect& scissorRect, QPointF& result)
{
    if((scissorRect.width() <= 0) || (scissorRect.height() <= 0))
        return false;

    if((position.x() < scissorRect.left()) || (position.x() > scissorRect.right()) ||
       (position.y() < scissorRect.top()) || (position.y() > scissorRect.bottom()))
        return false;

    result.setX((position.x() - static_cast<qreal>(scissorRect.left())) / static_cast<qreal>(scissorRect.width()));
    result.setY((position.y() - static_cast<qreal>(scissorRect.top())) / static_cast<qreal>(scissorRect.height()));
    return true;
}

void PublishGLFrame::requestPing(const QPointF& logicalPos, const QColor& colour, const QString& name)
{
    if(!_renderer)
        return;

    QPointF result;
    if(convertWindowPosition(logicalPos, _renderer->getScissorRect(), result))
        emit publishPing(result, colour, name);
}

void PublishGLFrame::initializeRenderer()
{
    if(_renderer)
    {
        makeCurrent();
        _renderer->initializeGL();
        _renderer->resizeGL(_targetSize.width(), _targetSize.height());
        doneCurrent();
        updateWidget();
    }
}
