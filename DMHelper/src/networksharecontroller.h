#ifndef NETWORKSHARECONTROLLER_H
#define NETWORKSHARECONTROLLER_H

#include "istreamencoder.h"
#include "mediamtxconfig.h"
#include <QDateTime>
#include <QObject>
#include <memory>

class IStreamFrameSource;
class MediaMtxApiClient;
class MediaMtxProcess;
class StreamEncoderVlc;
class StreamFramePacer;
class LocalMediaMtxPublisher;
class TableServer;
class WhepProxy;
class QTimer;

enum NetworkShareState
{
    NetworkShareState_Off = 0,
    NetworkShareState_Starting,
    NetworkShareState_Live,
    NetworkShareState_Error
};

struct NetworkShareSettings
{
    // The share port viewers open, served by DMHelper's table server (MediaMTX's WHEP stays on localhost)
    quint16 httpPort = MediaMtxConfig::DEFAULT_HTTP_PORT;
    quint16 icePort = MediaMtxConfig::DEFAULT_ICE_PORT;
    QString interfaceName;                  // remembered adapter; empty = automatic
    // Default 1080p at 60 fps (user decision 2026-12-05); 720p and 30 fps are settings for weaker PCs or busy Wi-Fi.
    StreamQualityPreset preset = StreamQualityPreset_1080p;
    int framesPerSecond = StreamEncoderSettings::HIGH_FRAMES_PER_SECOND;   // 30 or 60
    int bitrateKbps = 0;                    // 0 = the preset's default
    bool testPattern = false;               // stream a test pattern instead of the frame source
};

// Share on network: starts the table server (viewer page, WebSockets, WHEP forwarding),
// MediaMTX, the encoder, the pacer and the frame source in order, reports
// Off / Starting / Live / Error, and stops them all.
class NetworkShareController : public QObject
{
    Q_OBJECT
public:
    explicit NetworkShareController(QObject* parent = nullptr);
    virtual ~NetworkShareController() override;

    // Optional; without a source (or with testPattern) a test pattern is streamed.
    void setFrameSource(IStreamFrameSource* source);
    void setSettings(const NetworkShareSettings& settings);
    NetworkShareSettings settings() const;

    NetworkShareState state() const;
    QString viewerUrl() const;
    QString statusMessage() const;
    QString encoderDescription() const;
    QString interfaceName() const;
    MediaMtxApiClient* apiClient() const;
    // The MediaMTX path viewers watch (sessions on other paths are not viewers)
    QString pathName() const;
    // Viewers, their input and Remove (dev/specs/viewer-interaction.md)
    TableServer* tableServer() const;
    WhepProxy* whepProxy() const;

public slots:
    void start();
    void stop();
    void toggle();
    // Restarts capture and encoding (e.g. at a new size); MediaMTX and the address stay.
    void restartStream();
    // Bounded, synchronous stop for application exit.
    void shutdown();

signals:
    void stateChanged(NetworkShareState state);
    void viewerUrlChanged(const QString& url);
    void statusMessageChanged(const QString& message);

private slots:
    void handleMediaMtxReady();
    void handleMediaMtxError(const QString& message);
    void handleEncoderStarted(const QString& description);
    void handleEncoderFailed(const QString& message);
    void pollPathReady();

private:
    void setState(NetworkShareState state, const QString& message = QString());
    void fail(const QString& message);
    void teardown(bool blocking);
    void reconnectViewers();
    void kickSessionsOlderThan(const QDateTime& restartTime);

    TableServer* _tableServer;
    WhepProxy* _whepProxy;
    MediaMtxProcess* _mediaMtx;
    StreamEncoderVlc* _encoder;
    StreamFramePacer* _pacer;
    IStreamFrameSource* _source;
    std::unique_ptr<LocalMediaMtxPublisher> _publisher;
    QTimer* _pathTimer;
    NetworkShareSettings _settings;
    NetworkShareState _state;
    QString _viewerUrl;
    QString _statusMessage;
    QString _encoderDescription;
    QString _lanAddress;
    QString _interfaceName;
    QSize _streamSize;
    qint64 _pathWaitStartMs;
    bool _pathPollPending;
    bool _reconnectViewersWhenLive;
    QDateTime _restartTime;
};

#endif // NETWORKSHARECONTROLLER_H
