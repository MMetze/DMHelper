#ifndef STREAMENCODERVLC_H
#define STREAMENCODERVLC_H

#include "istreamencoder.h"
#include <QByteArray>
#include <memory>
#include <thread>

struct StreamEncoderVlcSession;

// IStreamEncoder on libvlc: a separate libvlc instance (never DMH_VLC's) reads a
// YUV4MPEG2 stream from memory callbacks, transcodes it to H.264 and sends
// MPEG-TS over UDP. Control work runs on short-lived worker threads so the GUI
// never waits on libvlc; results come back as queued signals.
class StreamEncoderVlc : public IStreamEncoder, public IStreamFrameSink
{
    Q_OBJECT
public:
    explicit StreamEncoderVlc(QObject* parent = nullptr);
    virtual ~StreamEncoderVlc() override;

    virtual bool start(const StreamEncoderSettings& settings, const StreamPublishTarget& target) override;
    virtual void stop() override;
    virtual void stopBlocking() override;
    virtual bool isRunning() const override;
    virtual IStreamFrameSink* frameSink() override;

    // IStreamFrameSink: I420 frames of settings.frameSize only; thread-safe, never blocks.
    virtual void pushFrame(StreamFramePtr frame) override;

    // Frames dropped because the encoder fell behind, since start.
    quint64 droppedFrameCount() const;

    // Releases the process-wide streaming libvlc instance. Call once at application
    // exit, after every StreamEncoderVlc has stopped (stopBlocking).
    static void releaseSharedInstance();

    static QString buildSoutChain(const StreamEncoderSettings& settings, const StreamPublishTarget& target, const QString& encoderModule);
    static QByteArray buildY4mHeader(const QSize& frameSize, int framesPerSecond);
    static qsizetype i420FrameBytes(const QSize& frameSize);

private:
    friend struct StreamEncoderVlcSession;

    // Called on the owner's thread (queued) by the worker threads.
    void onWorkerStarted(quint64 sessionId, const QString& description);
    void onWorkerFailed(quint64 sessionId, const QString& message);
    void onWorkerStopped(quint64 sessionId);
    bool isCurrentSession(quint64 sessionId) const;

    void launchStop();
    void joinWorkers(int timeoutMs);

    std::shared_ptr<StreamEncoderVlcSession> _session;
    std::thread _startThread;
    std::thread _stopThread;
    bool _running;
};

#endif // STREAMENCODERVLC_H
