#ifndef ISTREAMFRAMESOURCE_H
#define ISTREAMFRAMESOURCE_H

#include <QByteArray>
#include <QSize>
#include <QString>
#include <memory>

enum StreamPixelFormat
{
    StreamPixelFormat_RGBA8 = 0,    // 4 bytes per pixel, top row first
    StreamPixelFormat_I420          // planar Y, then U, then V (half size each way)
};

// One captured picture. Immutable once handed to a sink.
struct StreamFrame
{
    QSize size;
    int stride = 0;                 // bytes per row of the first plane
    StreamPixelFormat format = StreamPixelFormat_RGBA8;
    qint64 captureTimeUs = 0;       // steady clock
    QByteArray data;
};

using StreamFramePtr = std::shared_ptr<const StreamFrame>;

// Receives frames. pushFrame is thread-safe and never blocks.
class IStreamFrameSink
{
public:
    virtual ~IStreamFrameSink() = default;
    virtual void pushFrame(StreamFramePtr frame) = 0;
};

// Produces the finished picture to stream (the player window today; the
// Program compositor later). Called on the GUI thread.
class IStreamFrameSource
{
public:
    virtual ~IStreamFrameSource() = default;

    // Starts capturing frames that fit in maxStreamSize, at up to framesPerSecond; returns
    // false if capture is impossible.
    virtual bool startCapture(const QSize& maxStreamSize, int framesPerSecond) = 0;
    virtual void stopCapture() = 0;
    virtual bool isCapturing() const = 0;
    // Size of the frames delivered (even width and height).
    virtual QSize streamSize() const = 0;
    virtual void setFrameSink(IStreamFrameSink* sink) = 0;
    // Why capture is not delivering frames, if known (empty otherwise).
    virtual QString lastError() const = 0;
};

#endif // ISTREAMFRAMESOURCE_H
