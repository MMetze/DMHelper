#ifndef STREAMFRAMEPACER_H
#define STREAMFRAMEPACER_H

#include "istreamframesource.h"
#include <QObject>
#include <QSize>
#include <atomic>
#include <mutex>

class QThread;
class StreamFramePacerWorker;

// Sends frames to an encoder at a steady rate on its own thread. Takes the newest
// captured frame (RGBA or I420), converts it to I420 once, and repeats the last
// frame when nothing new arrived, so viewers who join late see a picture at once
// and the encoder's timestamps stay regular. Can also generate a test pattern.
class StreamFramePacer : public QObject, public IStreamFrameSink
{
    Q_OBJECT
public:
    explicit StreamFramePacer(QObject* parent = nullptr);
    virtual ~StreamFramePacer() override;

    // GUI thread. output must stay valid until stop() returns. Frames already in outputFormat
    // and outputSize pass through untouched; others are converted or letterboxed.
    bool start(const QSize& outputSize, int framesPerSecond, IStreamFrameSink* output, bool testPattern,
               StreamPixelFormat outputFormat = StreamPixelFormat_RGBA8);
    // GUI thread; returns once the worker has finished (bounded).
    void stop();
    bool isRunning() const;
    QSize outputSize() const;

    // IStreamFrameSink: newest captured frame, any thread, never blocks.
    virtual void pushFrame(StreamFramePtr frame) override;

    quint64 framesSent() const;
    quint64 framesRepeated() const;

    // RGBA8 (top row first) to I420 (BT.601 limited range). A source of another
    // size is scaled to fit outputSize, keeping its aspect, with black borders.
    static StreamFramePtr convertToI420(const StreamFrame& source, const QSize& outputSize);
    // RGBA8 of any size to RGBA8 at outputSize (letterboxed); a matching frame is returned as is.
    static StreamFramePtr fitRgba(const StreamFramePtr& source, const QSize& outputSize);
    // Converts or fits source to format/outputSize; returns source itself when it already matches.
    static StreamFramePtr prepare(const StreamFramePtr& source, const QSize& outputSize, StreamPixelFormat format);
    // Black frame (I420 limited range, or opaque black RGBA).
    static StreamFramePtr makeBlackFrame(const QSize& size, StreamPixelFormat format = StreamPixelFormat_I420);
    // A moving bar and a millisecond clock, for latency tests without the player window.
    static StreamFramePtr makeTestPattern(const QSize& size, quint64 frameIndex, qint64 clockMs,
                                          StreamPixelFormat format = StreamPixelFormat_I420);

private:
    friend class StreamFramePacerWorker;
    StreamFramePtr takeNewFrame();

    QThread* _thread;
    StreamFramePacerWorker* _worker;
    QSize _outputSize;
    StreamPixelFormat _outputFormat;
    std::mutex _latestMutex;
    StreamFramePtr _latest;
    std::atomic<quint64> _framesSent;
    std::atomic<quint64> _framesRepeated;
};

#endif // STREAMFRAMEPACER_H
