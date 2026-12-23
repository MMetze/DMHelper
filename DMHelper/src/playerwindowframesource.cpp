#include "playerwindowframesource.h"
#include "istreamencoder.h"
#include "publishglframe.h"
#include "streamcapturegl.h"
#include <QTimer>
#include <QDebug>

namespace
{
constexpr int COLLECT_DELAY_MS = 20;    // a GPU read is normally done well within this
constexpr int RESIZE_SETTLE_MS = 1000;  // restart only once resizing has stopped
constexpr qreal ASPECT_CHANGE_THRESHOLD = 0.02;

qreal aspectOf(const QSize& size)
{
    return size.height() > 0 ? static_cast<qreal>(size.width()) / static_cast<qreal>(size.height()) : 0.0;
}
}

PlayerWindowFrameSource::PlayerWindowFrameSource(PublishGLFrame* frame, QObject* parent) :
    QObject(parent),
    _frame(frame),
    _capture(new StreamCaptureGL()),
    _collectTimer(new QTimer(this)),
    _deferredTimer(new QTimer(this)),
    _resizeTimer(new QTimer(this)),
    _sink(nullptr),
    _maxStreamSize(),
    _streamSize(),
    _framesPerSecond(StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND),
    _capturing(false),
    _windowVisible(true)
{
    _collectTimer->setSingleShot(true);
    connect(_collectTimer, &QTimer::timeout, this, [this]() {
        if((_capturing) && (_frame))
            _frame->collectStreamCaptureGL();
        if((_capturing) && (_capture->hasPendingRead()))
            _collectTimer->start(COLLECT_DELAY_MS);
    });

    _deferredTimer->setSingleShot(true);
    connect(_deferredTimer, &QTimer::timeout, this, [this]() {
        if((_capturing) && (_frame))
            _frame->update();
    });

    _resizeTimer->setSingleShot(true);
    _resizeTimer->setInterval(RESIZE_SETTLE_MS);
    connect(_resizeTimer, &QTimer::timeout, this, &PlayerWindowFrameSource::checkStreamSize);

    if(_frame)
    {
        connect(_frame, &PublishGLFrame::streamCaptureResult, this, &PlayerWindowFrameSource::handleCaptureResult);
        connect(_frame, &PublishGLFrame::frameResized, this, &PlayerWindowFrameSource::handleFrameResized);
    }
}

PlayerWindowFrameSource::~PlayerWindowFrameSource()
{
    stopCapture();
}

bool PlayerWindowFrameSource::startCapture(const QSize& maxStreamSize, int framesPerSecond)
{
    if(!_frame)
        return false;

    if(_capturing)
        stopCapture();

    // A hidden window has no meaningful size yet; size the stream from the preset.
    const QSize windowSize = _frame->isVisible() ? _frame->deviceFrameSize() : maxStreamSize;
    _maxStreamSize = maxStreamSize;
    _framesPerSecond = (framesPerSecond > 0) ? framesPerSecond : StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND;
    _streamSize = StreamEncoderSettings::fitStreamSize(windowSize, maxStreamSize);
    _capture->configure(_streamSize, _framesPerSecond, _sink);
    _capture->setActive(true);
    _frame->setStreamCapture(_capture.get());
    _capturing = true;
    _frame->update();

    qInfo() << "[PlayerWindowFrameSource] Capturing the player window" << windowSize << "as" << _streamSize;
    return true;
}

void PlayerWindowFrameSource::stopCapture()
{
    if(!_capturing)
        return;

    _capturing = false;
    _collectTimer->stop();
    _deferredTimer->stop();
    _resizeTimer->stop();
    _capture->setActive(false);
    if(_frame)
        _frame->releaseStreamCaptureGL();
    else
        _capture->cleanupGL();
    qInfo() << "[PlayerWindowFrameSource] Capture stopped";
}

bool PlayerWindowFrameSource::isCapturing() const
{
    return _capturing;
}

QSize PlayerWindowFrameSource::streamSize() const
{
    return _streamSize;
}

void PlayerWindowFrameSource::setFrameSink(IStreamFrameSink* sink)
{
    _sink = sink;
    _capture->configure(_streamSize, _framesPerSecond, _sink);
}

QString PlayerWindowFrameSource::lastError() const
{
    return _capture->errorMessage();
}

bool PlayerWindowFrameSource::isWindowVisible() const
{
    return _windowVisible;
}

bool PlayerWindowFrameSource::streamToWindow(const QPointF& normalized, QPointF& logicalPos) const
{
    if((!_capturing) || (!_frame))
        return false;

    return mapStreamToWindow(normalized, _streamSize, _frame->deviceFrameSize(), _frame->devicePixelRatioF(), logicalPos);
}

bool PlayerWindowFrameSource::mapStreamToWindow(const QPointF& normalized, const QSize& streamSize, const QSize& windowDeviceSize,
                                                qreal devicePixelRatio, QPointF& logicalPos)
{
    if((streamSize.isEmpty()) || (windowDeviceSize.isEmpty()) || (devicePixelRatio <= 0.0))
        return false;

    // Integer maths as in StreamCaptureGL::captureGL; the flip there puts the window's top at row "top"
    const QSize fitted = windowDeviceSize.scaled(streamSize, Qt::KeepAspectRatio);
    if(fitted.isEmpty())
        return false;
    const int left = (streamSize.width() - fitted.width()) / 2;
    const int top = (streamSize.height() - fitted.height()) / 2;

    const qreal streamX = normalized.x() * streamSize.width();
    const qreal streamY = normalized.y() * streamSize.height();
    if((streamX < left) || (streamX > left + fitted.width()) || (streamY < top) || (streamY > top + fitted.height()))
        return false;

    const qreal deviceX = (streamX - left) * windowDeviceSize.width() / fitted.width();
    const qreal deviceY = (streamY - top) * windowDeviceSize.height() / fitted.height();
    logicalPos = QPointF(deviceX / devicePixelRatio, deviceY / devicePixelRatio);
    return true;
}

void PlayerWindowFrameSource::setWindowVisible(bool visible)
{
    if(_windowVisible == visible)
        return;

    _windowVisible = visible;
    if(_capturing)
        qInfo() << "[PlayerWindowFrameSource] Player window" << (visible ? "shown" : "hidden: viewers see the last picture");
    emit windowVisibilityChanged(visible);
}

void PlayerWindowFrameSource::handleFrameResized()
{
    // Until the restart, the capture letterboxes the new shape into the current stream size.
    if(_capturing)
        _resizeTimer->start();
}

void PlayerWindowFrameSource::checkStreamSize()
{
    if((!_capturing) || (!_frame) || (!_frame->isVisible()))
        return;

    const QSize wanted = StreamEncoderSettings::fitStreamSize(_frame->deviceFrameSize(), _maxStreamSize);
    const qreal currentAspect = aspectOf(_streamSize);
    const qreal wantedAspect = aspectOf(wanted);
    if((currentAspect <= 0.0) || (qAbs(wantedAspect - currentAspect) / currentAspect <= ASPECT_CHANGE_THRESHOLD))
        return;

    qInfo() << "[PlayerWindowFrameSource] Player window shape changed:" << _streamSize << "->" << wanted << "; requesting a stream restart";
    emit streamSizeChangeRequested();
}

void PlayerWindowFrameSource::handleCaptureResult(int result)
{
    if(!_capturing)
        return;

    switch(result)
    {
        case StreamCaptureGL::CaptureResult_Captured:
            _deferredTimer->stop();
            _collectTimer->start(COLLECT_DELAY_MS);
            break;
        case StreamCaptureGL::CaptureResult_RateLimited:
            // Make sure the last picture of a burst of paints is captured too.
            if(!_deferredTimer->isActive())
                _deferredTimer->start(_capture->msUntilNextCapture() + 1);
            break;
        default:
            break;
    }
}
