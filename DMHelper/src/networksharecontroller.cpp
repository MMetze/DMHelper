#include "networksharecontroller.h"
#include "istreamframesource.h"
#include "localmediamtxpublisher.h"
#include "mediamtxapiclient.h"
#include "mediamtxprocess.h"
#include "streamencodervlc.h"
#include "streamframepacer.h"
#include "streamnetworkaddress.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QTimer>
#include <QDebug>

namespace
{
constexpr int PATH_POLL_INTERVAL_MS = 250;
constexpr int PATH_READY_TIMEOUT_MS = 10000;
const char* const H264_TRACK = "H264";
}

NetworkShareController::NetworkShareController(QObject* parent) :
    QObject(parent),
    _mediaMtx(new MediaMtxProcess(nullptr, this)),
    _encoder(new StreamEncoderVlc(this)),
    _pacer(new StreamFramePacer(this)),
    _source(nullptr),
    _publisher(),
    _pathTimer(new QTimer(this)),
    _settings(),
    _state(NetworkShareState_Off),
    _viewerUrl(),
    _statusMessage(),
    _encoderDescription(),
    _lanAddress(),
    _interfaceName(),
    _streamSize(),
    _pathWaitStartMs(0),
    _pathPollPending(false),
    _reconnectViewersWhenLive(false)
{
    connect(_mediaMtx, &MediaMtxProcess::ready, this, &NetworkShareController::handleMediaMtxReady);
    connect(_mediaMtx, &MediaMtxProcess::error, this, &NetworkShareController::handleMediaMtxError);
    connect(_encoder, &IStreamEncoder::started, this, &NetworkShareController::handleEncoderStarted);
    connect(_encoder, &IStreamEncoder::failed, this, &NetworkShareController::handleEncoderFailed);

    _pathTimer->setInterval(PATH_POLL_INTERVAL_MS);
    connect(_pathTimer, &QTimer::timeout, this, &NetworkShareController::pollPathReady);
}

NetworkShareController::~NetworkShareController()
{
    shutdown();
}

void NetworkShareController::setFrameSource(IStreamFrameSource* source)
{
    _source = source;
}

void NetworkShareController::setSettings(const NetworkShareSettings& settings)
{
    _settings = settings;
}

NetworkShareSettings NetworkShareController::settings() const
{
    return _settings;
}

NetworkShareState NetworkShareController::state() const
{
    return _state;
}

QString NetworkShareController::viewerUrl() const
{
    return _viewerUrl;
}

QString NetworkShareController::statusMessage() const
{
    return _statusMessage;
}

QString NetworkShareController::encoderDescription() const
{
    return _encoderDescription;
}

QString NetworkShareController::interfaceName() const
{
    return _interfaceName;
}

MediaMtxApiClient* NetworkShareController::apiClient() const
{
    return _mediaMtx->apiClient();
}

QString NetworkShareController::pathName() const
{
    const QString path = _mediaMtx->settings().pathName;
    return path.isEmpty() ? MediaMtxConfig::defaultSettings().pathName : path;
}

void NetworkShareController::toggle()
{
    if((_state == NetworkShareState_Off) || (_state == NetworkShareState_Error))
        start();
    else
        stop();
}

void NetworkShareController::start()
{
    if((_state == NetworkShareState_Starting) || (_state == NetworkShareState_Live))
        return;

    _encoderDescription.clear();
    const QList<StreamNetworkChoice> ranked = StreamNetworkAddress::rank(StreamNetworkAddress::systemCandidates());
    const int chosen = StreamNetworkAddress::pick(ranked, _settings.interfaceName);
    if(chosen < 0)
    {
        fail(QStringLiteral("No network connection was found. Connect this PC to the same network as the viewers and try again."));
        return;
    }

    _lanAddress = ranked.at(chosen).address.toString();
    _interfaceName = ranked.at(chosen).interfaceName;
    qInfo() << "[NetworkShare] Starting on" << ranked.at(chosen).humanReadableName << _lanAddress;
    setState(NetworkShareState_Starting, QStringLiteral("Starting the stream server..."));

    MediaMtxConfigSettings config = MediaMtxConfig::defaultSettings();
    config.lanAddress = _lanAddress;
    config.httpPort = _settings.httpPort;
    config.icePort = _settings.icePort;
    _mediaMtx->start(config);  // reports failure through error()
}

void NetworkShareController::handleMediaMtxReady()
{
    if(_state != NetworkShareState_Starting)
        return;

    const MediaMtxConfigSettings& config = _mediaMtx->settings();
    _publisher = std::make_unique<LocalMediaMtxPublisher>(_lanAddress, config.httpPort, config.sourcePort, config.pathName);

    // Size the stream from the source (fits the preset box, keeps the aspect).
    const QSize box = StreamEncoderSettings::presetBox(_settings.preset);
    const int framesPerSecond = (_settings.framesPerSecond == StreamEncoderSettings::HIGH_FRAMES_PER_SECOND)
                                    ? StreamEncoderSettings::HIGH_FRAMES_PER_SECOND : StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND;
    const bool useSource = (_source) && (!_settings.testPattern);
    _streamSize = StreamEncoderSettings::fitStreamSize(QSize(), box);
    if(useSource)
    {
        if(!_source->startCapture(box, framesPerSecond))
        {
            fail(QStringLiteral("The player window cannot be captured (it needs OpenGL 3.2 or later)."));
            return;
        }
        _streamSize = _source->streamSize();
    }

    StreamEncoderSettings encoderSettings;
    encoderSettings.frameSize = _streamSize;
    encoderSettings.framesPerSecond = framesPerSecond;
    encoderSettings.keyframeIntervalFrames = framesPerSecond * StreamEncoderSettings::DEFAULT_KEYFRAME_SECONDS;
    encoderSettings.bitrateKbps = (_settings.bitrateKbps > 0) ? _settings.bitrateKbps : StreamEncoderSettings::presetBitrateKbps(_settings.preset);

    if(!_encoder->start(encoderSettings, _publisher->target()))
    {
        fail(QStringLiteral("The stream encoder could not be started."));
        return;
    }

    // Frames must flow while the encoder opens its input.
    _pacer->start(_streamSize, encoderSettings.framesPerSecond, _encoder->frameSink(), !useSource, encoderSettings.inputFormat);
    if(useSource)
        _source->setFrameSink(_pacer);

    setState(NetworkShareState_Starting, QStringLiteral("Starting the encoder..."));
}

void NetworkShareController::handleEncoderStarted(const QString& description)
{
    if(_state != NetworkShareState_Starting)
        return;

    _encoderDescription = description;
    _pathWaitStartMs = QDateTime::currentMSecsSinceEpoch();
    _pathPollPending = false;
    _pathTimer->start();
}

void NetworkShareController::pollPathReady()
{
    if(_state != NetworkShareState_Starting)
    {
        _pathTimer->stop();
        return;
    }

    if(QDateTime::currentMSecsSinceEpoch() - _pathWaitStartMs > PATH_READY_TIMEOUT_MS)
    {
        fail(QStringLiteral("The stream server received no picture from DMHelper."));
        return;
    }

    if(_pathPollPending)
        return;

    _pathPollPending = true;
    const QString pathName = _mediaMtx->settings().pathName;
    _mediaMtx->apiClient()->getPath(pathName, [this](bool ok, const QJsonObject& path) {
        _pathPollPending = false;
        if((!ok) || (_state != NetworkShareState_Starting) || (!path.value(QStringLiteral("ready")).toBool()))
            return;

        bool hasVideo = false;
        const QJsonArray tracks = path.value(QStringLiteral("tracks")).toArray();
        for(const QJsonValue& track : tracks)
        {
            const QString codec = track.isString() ? track.toString() : track.toObject().value(QStringLiteral("codec")).toString();
            hasVideo = hasVideo || codec.contains(QLatin1String(H264_TRACK));
        }
        if(!hasVideo)
            return;

        _pathTimer->stop();
        const QString sourceError = ((_source) && (!_settings.testPattern)) ? _source->lastError() : QString();
        if(!sourceError.isEmpty())
        {
            fail(sourceError);
            return;
        }

        _viewerUrl = _publisher ? _publisher->viewerUrl() : QString();
        qInfo() << "[NetworkShare] Live at" << _viewerUrl << "-" << _encoderDescription;
        emit viewerUrlChanged(_viewerUrl);
        setState(NetworkShareState_Live, QStringLiteral("Live"));

        if(_reconnectViewersWhenLive)
        {
            _reconnectViewersWhenLive = false;
            reconnectViewers();
        }
    });
}

void NetworkShareController::restartStream()
{
    if(((_state != NetworkShareState_Live) && (_state != NetworkShareState_Starting)) ||
       (_mediaMtx->state() != MediaMtxState_Ready))
        return;

    qInfo() << "[NetworkShare] Restarting the stream";
    _pathTimer->stop();
    if(_source)
    {
        _source->setFrameSink(nullptr);
        _source->stopCapture();
    }
    _pacer->stop();
    _encoder->stopBlocking();   // bounded; a libvlc stop takes tens of milliseconds

    // The new stream's timestamps start again from zero, which freezes browsers that keep
    // playing; once it is live, disconnect them so the MediaMTX player reconnects (after 2 s).
    _reconnectViewersWhenLive = true;
    setState(NetworkShareState_Starting, QStringLiteral("Adjusting the stream to the player window..."));
    handleMediaMtxReady();
}

void NetworkShareController::reconnectViewers()
{
    const QString pathName = _mediaMtx->settings().pathName;
    QPointer<MediaMtxApiClient> api = _mediaMtx->apiClient();
    api->listWebRtcSessions([api, pathName](bool ok, const QList<MediaMtxWebRtcSession>& sessions) {
        if((!ok) || (!api))
            return;

        int count = 0;
        for(const MediaMtxWebRtcSession& session : sessions)
        {
            if((session.state != QLatin1String("read")) || (session.path != pathName))
                continue;
            api->kickWebRtcSession(session.id, [](bool) {});
            ++count;
        }
        qInfo() << "[NetworkShare] Asked" << count << "viewer(s) to reconnect to the restarted stream";
    });
}

void NetworkShareController::handleMediaMtxError(const QString& message)
{
    if((_state == NetworkShareState_Starting) || (_state == NetworkShareState_Live))
        fail(message);
}

void NetworkShareController::handleEncoderFailed(const QString& message)
{
    if((_state != NetworkShareState_Starting) && (_state != NetworkShareState_Live))
        return;

    const QString sourceError = _source ? _source->lastError() : QString();
    fail(sourceError.isEmpty() ? message : sourceError);
}

void NetworkShareController::stop()
{
    if(_state == NetworkShareState_Off)
        return;

    teardown(false);
    setState(NetworkShareState_Off, QString());
}

void NetworkShareController::shutdown()
{
    teardown(true);
    StreamEncoderVlc::releaseSharedInstance();
    if(_state != NetworkShareState_Off)
        setState(NetworkShareState_Off, QString());
}

void NetworkShareController::fail(const QString& message)
{
    qCritical() << "[NetworkShare]" << message;
    teardown(false);
    setState(NetworkShareState_Error, message);
}

void NetworkShareController::teardown(bool blocking)
{
    _pathTimer->stop();
    _reconnectViewersWhenLive = false;

    if(_source)
    {
        _source->setFrameSink(nullptr);
        _source->stopCapture();
    }

    _pacer->stop();

    if(blocking)
    {
        _encoder->stopBlocking();
        _mediaMtx->stopBlocking();
    }
    else
    {
        _encoder->stop();
        if((_mediaMtx->state() == MediaMtxState_Starting) || (_mediaMtx->state() == MediaMtxState_Ready))
            _mediaMtx->stop();
    }

    if(!_viewerUrl.isEmpty())
    {
        _viewerUrl.clear();
        emit viewerUrlChanged(_viewerUrl);
    }
}

void NetworkShareController::setState(NetworkShareState state, const QString& message)
{
    const bool messageChanged = (_statusMessage != message);
    _statusMessage = message;
    if(_state != state)
    {
        _state = state;
        emit stateChanged(_state);
    }
    if(messageChanged)
        emit statusMessageChanged(_statusMessage);
}
