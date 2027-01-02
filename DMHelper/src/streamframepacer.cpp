#include "streamframepacer.h"
#include <QDateTime>
#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QThread>
#include <QTimer>
#include <QDebug>

namespace
{
constexpr qint64 MICROSECONDS_PER_SECOND = 1000000;
constexpr qint64 MICROSECONDS_PER_MILLISECOND = 1000;
constexpr int MAX_FRAMES_PER_TICK = 2;          // catch up at most this many frames at once
constexpr int MAX_FRAMES_BEHIND = 15;           // beyond this, skip ahead instead of bursting
constexpr int STATS_INTERVAL_SECONDS = 10;
constexpr int STOP_WAIT_MS = 2000;

// BT.601 limited-range RGB to YUV coefficients (8-bit fixed point, scale 256)
constexpr int Y_R = 66, Y_G = 129, Y_B = 25, Y_OFFSET = 16;
constexpr int U_R = -38, U_G = -74, U_B = 112;
constexpr int V_R = 112, V_G = -94, V_B = -18;
constexpr int UV_OFFSET = 128;
constexpr int FIXED_ROUND = 128;
constexpr int FIXED_SHIFT = 8;
constexpr int BYTES_PER_RGBA_PIXEL = 4;
constexpr int CHROMA_BLOCK_PIXELS = 4;          // 2x2 block averaged into one U and one V

// Test pattern
const QColor PATTERN_BACKGROUND(32, 32, 48);
const QColor PATTERN_BAR(240, 200, 40);
const QColor PATTERN_TEXT(255, 255, 255);
constexpr int PATTERN_BAR_DIVISOR = 12;         // bar width = width / divisor
constexpr int PATTERN_BAR_SPEED = 8;            // pixels per frame
constexpr int PATTERN_FONT_DIVISOR = 6;         // font pixel size = height / divisor
constexpr qint64 PATTERN_CLOCK_WRAP_MS = 100000;

unsigned char clampByte(int value)
{
    return static_cast<unsigned char>(qBound(0, value, 255));
}
}

// Lives on the pacer thread; owns the timer.
class StreamFramePacerWorker : public QObject
{
public:
    StreamFramePacerWorker(StreamFramePacer* pacer, int framesPerSecond, IStreamFrameSink* output, bool testPattern) :
        QObject(nullptr),
        _pacer(pacer),
        _framesPerSecond(framesPerSecond),
        _output(output),
        _testPattern(testPattern),
        _timer(nullptr),
        _clock(),
        _framesDue(0),
        _lastOutput(),
        _lastStatsSecond(0),
        _lastStatsSent(0)
    {
    }

    void begin()
    {
        _timer = new QTimer(this);
        _timer->setSingleShot(true);
        _timer->setTimerType(Qt::PreciseTimer);
        connect(_timer, &QTimer::timeout, this, [this]() { tick(); });
        _clock.start();
        tick();
    }

    void end()
    {
        if(_timer)
            _timer->stop();
        _lastOutput.reset();
    }

private:
    void tick()
    {
        const qint64 nowUs = _clock.nsecsElapsed() / MICROSECONDS_PER_MILLISECOND;
        const qint64 due = (nowUs * _framesPerSecond) / MICROSECONDS_PER_SECOND + 1;

        if(due - _framesDue > MAX_FRAMES_BEHIND)
        {
            qWarning() << "[StreamFramePacer] Fell behind by" << (due - _framesDue) << "frames; skipping ahead";
            _framesDue = due - 1;
        }

        int produced = 0;
        while((_framesDue < due) && (produced < MAX_FRAMES_PER_TICK))
        {
            produceFrame();
            ++_framesDue;
            ++produced;
        }

        logStats(nowUs);

        const qint64 nextDueUs = (_framesDue * MICROSECONDS_PER_SECOND) / _framesPerSecond;
        const qint64 waitMs = qMax<qint64>(1, (nextDueUs - nowUs) / MICROSECONDS_PER_MILLISECOND);
        _timer->start(static_cast<int>(waitMs));
    }

    void produceFrame()
    {
        const StreamPixelFormat format = _pacer->_outputFormat;
        if(_testPattern)
        {
            _lastOutput = StreamFramePacer::makeTestPattern(_pacer->outputSize(), static_cast<quint64>(_framesDue),
                                                            QDateTime::currentMSecsSinceEpoch(), format);
        }
        else
        {
            StreamFramePtr input = _pacer->takeNewFrame();
            if(input)
            {
                StreamFramePtr prepared = StreamFramePacer::prepare(input, _pacer->outputSize(), format);
                if(prepared)
                    _lastOutput = prepared;
            }
            else if(!_lastOutput)
            {
                _lastOutput = StreamFramePacer::makeBlackFrame(_pacer->outputSize(), format);  // until the first capture
            }
            else
            {
                ++_pacer->_framesRepeated;
            }
        }

        if((_lastOutput) && (_output))
        {
            _output->pushFrame(_lastOutput);
            ++_pacer->_framesSent;
        }
    }

    void logStats(qint64 nowUs)
    {
        const qint64 second = nowUs / MICROSECONDS_PER_SECOND;
        if(second - _lastStatsSecond < STATS_INTERVAL_SECONDS)
            return;

        const quint64 sent = _pacer->_framesSent.load();
        qInfo() << "[StreamFramePacer]" << (sent - _lastStatsSent) << "frames in" << (second - _lastStatsSecond)
                << "s; repeated so far:" << _pacer->_framesRepeated.load();
        _lastStatsSecond = second;
        _lastStatsSent = sent;
    }

    StreamFramePacer* _pacer;
    int _framesPerSecond;
    IStreamFrameSink* _output;
    bool _testPattern;
    QTimer* _timer;
    QElapsedTimer _clock;
    qint64 _framesDue;
    StreamFramePtr _lastOutput;
    qint64 _lastStatsSecond;
    quint64 _lastStatsSent;
};

StreamFramePacer::StreamFramePacer(QObject* parent) :
    QObject(parent),
    _thread(nullptr),
    _worker(nullptr),
    _outputSize(),
    _outputFormat(StreamPixelFormat_RGBA8),
    _latestMutex(),
    _latest(),
    _framesSent(0),
    _framesRepeated(0)
{
}

StreamFramePacer::~StreamFramePacer()
{
    stop();
}

bool StreamFramePacer::start(const QSize& outputSize, int framesPerSecond, IStreamFrameSink* output, bool testPattern,
                             StreamPixelFormat outputFormat)
{
    if(_thread)
        return false;

    if(outputSize.isEmpty() || (framesPerSecond <= 0) || (!output))
        return false;

    _outputSize = outputSize;
    _outputFormat = outputFormat;
    _framesSent = 0;
    _framesRepeated = 0;
    {
        std::lock_guard<std::mutex> lock(_latestMutex);
        _latest.reset();
    }

    _thread = new QThread();
    _thread->setObjectName(QStringLiteral("StreamFramePacer"));
    _worker = new StreamFramePacerWorker(this, framesPerSecond, output, testPattern);
    _worker->moveToThread(_thread);
    connect(_thread, &QThread::finished, _worker, &QObject::deleteLater);
    _thread->start();
    QMetaObject::invokeMethod(_worker, [worker = _worker]() { worker->begin(); }, Qt::QueuedConnection);

    qInfo() << "[StreamFramePacer] Started" << outputSize << "at" << framesPerSecond << "fps" << (testPattern ? "(test pattern)" : "");
    return true;
}

void StreamFramePacer::stop()
{
    if(!_thread)
        return;

    QMetaObject::invokeMethod(_worker, [worker = _worker]() { worker->end(); }, Qt::BlockingQueuedConnection);
    _thread->quit();
    if(!_thread->wait(STOP_WAIT_MS))
        qCritical() << "[StreamFramePacer] Worker thread did not stop in time";
    delete _thread;
    _thread = nullptr;
    _worker = nullptr;

    std::lock_guard<std::mutex> lock(_latestMutex);
    _latest.reset();
    qInfo() << "[StreamFramePacer] Stopped; sent" << _framesSent.load() << "repeated" << _framesRepeated.load();
}

bool StreamFramePacer::isRunning() const
{
    return _thread != nullptr;
}

QSize StreamFramePacer::outputSize() const
{
    return _outputSize;
}

void StreamFramePacer::pushFrame(StreamFramePtr frame)
{
    std::lock_guard<std::mutex> lock(_latestMutex);
    _latest = frame;
}

StreamFramePtr StreamFramePacer::takeNewFrame()
{
    std::lock_guard<std::mutex> lock(_latestMutex);
    StreamFramePtr frame = _latest;
    _latest.reset();
    return frame;
}

quint64 StreamFramePacer::framesSent() const
{
    return _framesSent.load();
}

quint64 StreamFramePacer::framesRepeated() const
{
    return _framesRepeated.load();
}

StreamFramePtr StreamFramePacer::convertToI420(const StreamFrame& source, const QSize& outputSize)
{
    if((source.format == StreamPixelFormat_I420) && (source.size == outputSize))
        return std::make_shared<StreamFrame>(source);

    if(source.format != StreamPixelFormat_RGBA8)
        return StreamFramePtr();

    // Bring the picture to the output size first if needed (letterboxed).
    QImage rgba(reinterpret_cast<const uchar*>(source.data.constData()), source.size.width(), source.size.height(),
                source.stride, QImage::Format_RGBA8888);
    if(source.size != outputSize)
    {
        QImage fitted(outputSize, QImage::Format_RGBA8888);
        fitted.fill(Qt::black);
        const QSize scaledSize = source.size.scaled(outputSize, Qt::KeepAspectRatio);
        QPainter painter(&fitted);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QRect(QPoint((outputSize.width() - scaledSize.width()) / 2, (outputSize.height() - scaledSize.height()) / 2), scaledSize), rgba);
        painter.end();
        rgba = fitted;
    }

    const int width = outputSize.width();
    const int height = outputSize.height();
    const int chromaWidth = width / 2;
    const int chromaHeight = height / 2;

    std::shared_ptr<StreamFrame> result = std::make_shared<StreamFrame>();
    result->size = outputSize;
    result->stride = width;
    result->format = StreamPixelFormat_I420;
    result->captureTimeUs = source.captureTimeUs;
    result->data.resize(static_cast<qsizetype>(width) * height + 2 * static_cast<qsizetype>(chromaWidth) * chromaHeight);

    unsigned char* yPlane = reinterpret_cast<unsigned char*>(result->data.data());
    unsigned char* uPlane = yPlane + static_cast<qsizetype>(width) * height;
    unsigned char* vPlane = uPlane + static_cast<qsizetype>(chromaWidth) * chromaHeight;

    for(int cy = 0; cy < chromaHeight; ++cy)
    {
        const uchar* row0 = rgba.constScanLine(cy * 2);
        const uchar* row1 = rgba.constScanLine(cy * 2 + 1);
        unsigned char* yRow0 = yPlane + static_cast<qsizetype>(cy * 2) * width;
        unsigned char* yRow1 = yRow0 + width;
        for(int cx = 0; cx < chromaWidth; ++cx)
        {
            int sumR = 0, sumG = 0, sumB = 0;
            const uchar* pixels[CHROMA_BLOCK_PIXELS] = {
                row0 + (cx * 2) * BYTES_PER_RGBA_PIXEL, row0 + (cx * 2 + 1) * BYTES_PER_RGBA_PIXEL,
                row1 + (cx * 2) * BYTES_PER_RGBA_PIXEL, row1 + (cx * 2 + 1) * BYTES_PER_RGBA_PIXEL
            };
            unsigned char* lumaTargets[CHROMA_BLOCK_PIXELS] = {
                yRow0 + cx * 2, yRow0 + cx * 2 + 1, yRow1 + cx * 2, yRow1 + cx * 2 + 1
            };
            for(int i = 0; i < CHROMA_BLOCK_PIXELS; ++i)
            {
                const int r = pixels[i][0];
                const int g = pixels[i][1];
                const int b = pixels[i][2];
                *lumaTargets[i] = clampByte(((Y_R * r + Y_G * g + Y_B * b + FIXED_ROUND) >> FIXED_SHIFT) + Y_OFFSET);
                sumR += r;
                sumG += g;
                sumB += b;
            }
            const int r = sumR / CHROMA_BLOCK_PIXELS;
            const int g = sumG / CHROMA_BLOCK_PIXELS;
            const int b = sumB / CHROMA_BLOCK_PIXELS;
            uPlane[cy * chromaWidth + cx] = clampByte(((U_R * r + U_G * g + U_B * b + FIXED_ROUND) >> FIXED_SHIFT) + UV_OFFSET);
            vPlane[cy * chromaWidth + cx] = clampByte(((V_R * r + V_G * g + V_B * b + FIXED_ROUND) >> FIXED_SHIFT) + UV_OFFSET);
        }
    }

    return result;
}

StreamFramePtr StreamFramePacer::fitRgba(const StreamFramePtr& source, const QSize& outputSize)
{
    if((!source) || (source->format != StreamPixelFormat_RGBA8))
        return StreamFramePtr();
    if(source->size == outputSize)
        return source;

    const QImage input(reinterpret_cast<const uchar*>(source->data.constData()), source->size.width(), source->size.height(),
                       source->stride, QImage::Format_RGBA8888);
    QImage fitted(outputSize, QImage::Format_RGBA8888);
    fitted.fill(Qt::black);
    const QSize scaledSize = source->size.scaled(outputSize, Qt::KeepAspectRatio);
    QPainter painter(&fitted);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(QRect(QPoint((outputSize.width() - scaledSize.width()) / 2, (outputSize.height() - scaledSize.height()) / 2), scaledSize), input);
    painter.end();

    std::shared_ptr<StreamFrame> result = std::make_shared<StreamFrame>();
    result->size = outputSize;
    result->stride = static_cast<int>(fitted.bytesPerLine());
    result->format = StreamPixelFormat_RGBA8;
    result->captureTimeUs = source->captureTimeUs;
    result->data = QByteArray(reinterpret_cast<const char*>(fitted.constBits()), fitted.sizeInBytes());
    return result;
}

StreamFramePtr StreamFramePacer::prepare(const StreamFramePtr& source, const QSize& outputSize, StreamPixelFormat format)
{
    if(!source)
        return StreamFramePtr();
    if((source->format == format) && (source->size == outputSize))
        return source;
    if(format == StreamPixelFormat_I420)
        return convertToI420(*source, outputSize);
    return fitRgba(source, outputSize);
}

StreamFramePtr StreamFramePacer::makeBlackFrame(const QSize& size, StreamPixelFormat format)
{
    if(format == StreamPixelFormat_RGBA8)
    {
        std::shared_ptr<StreamFrame> rgba = std::make_shared<StreamFrame>();
        rgba->size = size;
        rgba->stride = size.width() * BYTES_PER_RGBA_PIXEL;
        rgba->format = StreamPixelFormat_RGBA8;
        rgba->data = QByteArray(static_cast<qsizetype>(rgba->stride) * size.height(), '\0');
        for(qsizetype i = BYTES_PER_RGBA_PIXEL - 1; i < rgba->data.size(); i += BYTES_PER_RGBA_PIXEL)
            rgba->data[i] = static_cast<char>(0xFF);    // opaque
        return rgba;
    }

    const qsizetype lumaBytes = static_cast<qsizetype>(size.width()) * size.height();
    const qsizetype chromaBytes = static_cast<qsizetype>(size.width() / 2) * (size.height() / 2);
    std::shared_ptr<StreamFrame> frame = std::make_shared<StreamFrame>();
    frame->size = size;
    frame->stride = size.width();
    frame->format = StreamPixelFormat_I420;
    frame->data = QByteArray(lumaBytes, static_cast<char>(Y_OFFSET)) + QByteArray(2 * chromaBytes, static_cast<char>(UV_OFFSET));
    return frame;
}

StreamFramePtr StreamFramePacer::makeTestPattern(const QSize& size, quint64 frameIndex, qint64 clockMs, StreamPixelFormat format)
{
    QImage image(size, QImage::Format_RGBA8888);
    image.fill(PATTERN_BACKGROUND);

    QPainter painter(&image);
    const int barWidth = qMax(1, size.width() / PATTERN_BAR_DIVISOR);
    const int barX = static_cast<int>((frameIndex * PATTERN_BAR_SPEED) % static_cast<quint64>(size.width()));
    painter.fillRect(QRect(barX, 0, barWidth, size.height()), PATTERN_BAR);

    QFont font;
    font.setPixelSize(qMax(1, size.height() / PATTERN_FONT_DIVISOR));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(PATTERN_TEXT);
    painter.drawText(image.rect(), Qt::AlignCenter, QString::number(clockMs % PATTERN_CLOCK_WRAP_MS).rightJustified(5, QLatin1Char('0')));
    painter.end();

    StreamFrame rgba;
    rgba.size = size;
    rgba.stride = static_cast<int>(image.bytesPerLine());
    rgba.format = StreamPixelFormat_RGBA8;
    rgba.data = QByteArray(reinterpret_cast<const char*>(image.constBits()), image.sizeInBytes());
    if(format == StreamPixelFormat_RGBA8)
        return std::make_shared<StreamFrame>(rgba);
    return convertToI420(rgba, size);
}
