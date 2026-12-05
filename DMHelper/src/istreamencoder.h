#ifndef ISTREAMENCODER_H
#define ISTREAMENCODER_H

#include "istreamframesource.h"
#include "istreampublisher.h"
#include <QObject>
#include <QSize>
#include <QString>

enum StreamQualityPreset
{
    StreamQualityPreset_720p = 0,
    StreamQualityPreset_1080p
};

enum StreamAudioCodec
{
    StreamAudioCodec_None = 0
    // Later: StreamAudioCodec_Opus with the master mix (see the encoder's audio hook)
};

struct StreamEncoderSettings
{
    static constexpr int DEFAULT_FRAMES_PER_SECOND = 30;
    static constexpr int HIGH_FRAMES_PER_SECOND = 60;   // smoother motion; about the encoder cost of 1080p30 at 720p
    static constexpr int DEFAULT_KEYFRAME_SECONDS = 2;
    // LAN defaults, raised after device tests (4 Mbps at 1080p was blocky with moving tokens
    // and animated maps). Every viewer receives the full rate: 4 viewers at 10 Mbps = 40 Mbit/s.
    static constexpr int DEFAULT_BITRATE_720P_KBPS = 6000;
    static constexpr int DEFAULT_BITRATE_1080P_KBPS = 10000;
    static constexpr int BOX_720P_WIDTH = 1280;
    static constexpr int BOX_720P_HEIGHT = 720;
    static constexpr int BOX_1080P_WIDTH = 1920;
    static constexpr int BOX_1080P_HEIGHT = 1080;

    // x264 speed/quality trade-off. Measured at 1080p, 10 Mbps (stream_diag_preset_*, Windows ARM64):
    // veryfast 51.1 dB PSNR at 30 % of a core; faster 54.0 dB at 56 %; fast/medium add < 1 dB at 66-68 %.
    static constexpr const char* DEFAULT_SPEED_PRESET = "faster";

    QSize frameSize;                // even width and height
    // Format of the frames pushed to the encoder. RGBA lets libvlc's swscale do the colour
    // conversion (our CPU conversion took 65 ms per 1080p frame in Debug builds, halving the rate).
    StreamPixelFormat inputFormat = StreamPixelFormat_RGBA8;
    QString speedPreset = QString::fromLatin1(DEFAULT_SPEED_PRESET);   // x264 preset: ultrafast ... medium
    bool reportQuality = false;     // diagnostics: encoder logs PSNR/SSIM at the end
    int framesPerSecond = DEFAULT_FRAMES_PER_SECOND;
    int bitrateKbps = DEFAULT_BITRATE_1080P_KBPS;
    int keyframeIntervalFrames = DEFAULT_FRAMES_PER_SECOND * DEFAULT_KEYFRAME_SECONDS;
    bool allowHardware = true;
    StreamAudioCodec audioCodec = StreamAudioCodec_None;

    static QSize presetBox(StreamQualityPreset preset)
    {
        return (preset == StreamQualityPreset_720p) ? QSize(BOX_720P_WIDTH, BOX_720P_HEIGHT)
                                                    : QSize(BOX_1080P_WIDTH, BOX_1080P_HEIGHT);
    }

    static int presetBitrateKbps(StreamQualityPreset preset)
    {
        return (preset == StreamQualityPreset_720p) ? DEFAULT_BITRATE_720P_KBPS : DEFAULT_BITRATE_1080P_KBPS;
    }

    // Largest size with the source's aspect ratio that fits in box, never larger
    // than the source, with even width and height.
    static QSize fitStreamSize(const QSize& sourceSize, const QSize& box)
    {
        if(sourceSize.isEmpty() || box.isEmpty())
            return QSize(box.width() & ~1, box.height() & ~1);

        QSize fitted = sourceSize.scaled(box, Qt::KeepAspectRatio);
        if((fitted.width() > sourceSize.width()) || (fitted.height() > sourceSize.height()))
            fitted = sourceSize;
        fitted.setWidth(qMax(2, fitted.width() & ~1));
        fitted.setHeight(qMax(2, fitted.height() & ~1));
        return fitted;
    }
};

// Encodes frames and sends them to a publish target. Implementations hide the
// media library; nothing here depends on libvlc.
class IStreamEncoder : public QObject
{
    Q_OBJECT
public:
    explicit IStreamEncoder(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~IStreamEncoder() = default;

    // Starts encoding; frames are then accepted by frameSink(). Returns false if it cannot start.
    virtual bool start(const StreamEncoderSettings& settings, const StreamPublishTarget& target) = 0;
    // Asynchronous; never blocks the caller. Emits stopped() when finished.
    virtual void stop() = 0;
    // Bounded synchronous stop for application exit.
    virtual void stopBlocking() = 0;
    virtual bool isRunning() const = 0;
    virtual IStreamFrameSink* frameSink() = 0;

signals:
    void started(const QString& encoderDescription);
    void failed(const QString& message);
    void stopped();
};

#endif // ISTREAMENCODER_H
