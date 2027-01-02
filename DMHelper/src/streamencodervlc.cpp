#include "streamencodervlc.h"
#include <QCoreApplication>
#include <QPointer>
#include <QDebug>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <future>
#include <mutex>

#ifdef Q_OS_WIN
    #include <BaseTsd.h>
    typedef SSIZE_T ssize_t;
#endif
#include <vlc/vlc.h>

namespace
{
constexpr int QUEUE_CAPACITY_FRAMES = 2;
constexpr int READ_WAIT_MS = 100;
constexpr int START_TIMEOUT_MS = 5000;
constexpr int STOP_TIMEOUT_MS = 2000;
constexpr int STOP_BLOCKING_TIMEOUT_MS = 3000;
constexpr int SOUT_MUX_CACHING_MS = 0;
constexpr int VBV_BUFFER_DIVISOR = 2;       // VBV buffer of half a second of bitrate
const char* const Y4M_FRAME_MARKER = "FRAME\n";
constexpr int RGBA_BYTES_PER_PIXEL = 4;
const char* const DEFAULT_ENCODER_MODULE = "x264";
const char* const LOG_PREFIX = "[StreamEncoderVlc]";
// libvlc debug messages are very chatty during transcoding; enable when diagnosing.
constexpr bool FORWARD_LIBVLC_DEBUG = false;
}

// Everything libvlc and the worker threads touch. Shared so that a worker that
// outlives the encoder (an abandoned stop at exit) never uses freed memory.
struct StreamEncoderVlcSession
{
    // Identifies the session in queued worker messages. Never use the session's address for this:
    // a new session can get the address of the one just freed, and would then receive its late messages.
    const quint64 id = nextId();

    QPointer<StreamEncoderVlc> owner;
    StreamEncoderSettings settings;
    StreamPublishTarget target;
    QString encoderModule;
    QString soutChain;
    QByteArray y4mHeader;
    qsizetype frameBytes = 0;

    // Frame queue (pacer thread -> VLC input thread)
    std::mutex queueMutex;
    std::condition_variable queueCondition;
    std::deque<StreamFramePtr> queue;
    bool stopRequested = false;
    std::atomic<quint64> droppedFrames{0};
    std::atomic<bool> loggedWrongFrame{false};

    // Player state (VLC event thread -> workers)
    std::mutex stateMutex;
    std::condition_variable stateCondition;
    libvlc_state_t playerState = libvlc_NothingSpecial;
    std::atomic<bool> failureReported{false};

    // Reader position (VLC input thread only)
    bool headerSent = false;
    QByteArray prefix;
    StreamFramePtr current;
    qsizetype offset = 0;

    // libvlc objects (worker threads only)
    libvlc_instance_t* instance = nullptr;
    libvlc_media_t* media = nullptr;
    libvlc_media_player_t* player = nullptr;

    std::promise<void> stopDone;
    std::shared_future<void> stopDoneFuture = stopDone.get_future().share();
    std::atomic<bool> stopLaunched{false};

    static quint64 nextId()
    {
        static std::atomic<quint64> lastId{0};
        return ++lastId;
    }

    // Posts work to the owner's thread; dropped if the owner is gone.
    void post(std::function<void(StreamEncoderVlc*)> function)
    {
        QPointer<StreamEncoderVlc> target = owner;
        QCoreApplication* app = QCoreApplication::instance();
        if(!app)
            return;
        QMetaObject::invokeMethod(app, [target, function]() {
            if(target)
                function(target.data());
        }, Qt::QueuedConnection);
    }

    void reportFailure(const QString& message)
    {
        if(failureReported.exchange(true))
            return;
        const quint64 key = id;
        post([key, message](StreamEncoderVlc* encoder) { encoder->onWorkerFailed(key, message); });
    }

    void reportStarted(const QString& description)
    {
        const quint64 key = id;
        post([key, description](StreamEncoderVlc* encoder) { encoder->onWorkerStarted(key, description); });
    }

    void reportStopped()
    {
        const quint64 key = id;
        post([key](StreamEncoderVlc* encoder) { encoder->onWorkerStopped(key); });
    }

    bool isStopRequested()
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        return stopRequested;
    }

    // ---- libvlc callbacks (VLC threads) ----

    static int mediaOpen(void* opaque, void** datap, uint64_t* sizep)
    {
        // libvlc may open the same media more than once (probing); every open
        // must start with the Y4M header again.
        StreamEncoderVlcSession* session = static_cast<StreamEncoderVlcSession*>(opaque);
        if(session)
        {
            session->headerSent = false;
            session->prefix.clear();
            session->current.reset();
            session->offset = 0;
            qDebug() << "[StreamEncoderVlc] Input opened";
        }
        *datap = opaque;
        *sizep = UINT64_MAX;
        return 0;
    }

    static ptrdiff_t mediaRead(void* data, unsigned char* buffer, size_t length)
    {
        StreamEncoderVlcSession* session = static_cast<StreamEncoderVlcSession*>(data);
        return session ? session->read(buffer, length) : -1;
    }

    static void mediaClose(void* data)
    {
        Q_UNUSED(data);
    }

    static void onStateChanged(void* opaque, libvlc_state_t state)
    {
        StreamEncoderVlcSession* session = static_cast<StreamEncoderVlcSession*>(opaque);
        if(!session)
            return;

        {
            std::lock_guard<std::mutex> lock(session->stateMutex);
            session->playerState = state;
        }
        session->stateCondition.notify_all();

        if(session->isStopRequested())
            return;

        if(state == libvlc_Error)
            session->reportFailure(QStringLiteral("The stream encoder reported an error (see the log for libvlc messages)."));
        else if(state == libvlc_Stopped)
            session->reportFailure(QStringLiteral("The stream encoder stopped unexpectedly."));
    }

    static void logCallback(void* data, int level, const libvlc_log_t* context, const char* format, va_list args)
    {
        Q_UNUSED(data);
        if((!format) || ((level == LIBVLC_DEBUG) && !FORWARD_LIBVLC_DEBUG))
            return;

        va_list argsCopy;
        va_copy(argsCopy, args);
        const int required = vsnprintf(nullptr, 0, format, argsCopy);
        va_end(argsCopy);
        if(required <= 0)
            return;

        QByteArray buffer(required + 1, '\0');
        va_copy(argsCopy, args);
        vsnprintf(buffer.data(), static_cast<size_t>(buffer.size()), format, argsCopy);
        va_end(argsCopy);

        const char* module = nullptr;
        const char* file = nullptr;
        unsigned line = 0;
        libvlc_log_get_context(context, &module, &file, &line);
        const QString message = QStringLiteral("%1 [%2] %3").arg(QString::fromLatin1(LOG_PREFIX),
                                                                   QString::fromUtf8(module ? module : "vlc"),
                                                                   QString::fromUtf8(buffer.constData()).trimmed());
        switch(level)
        {
            case LIBVLC_ERROR:
                qCritical().noquote() << message;
                break;
            case LIBVLC_WARNING:
                qWarning().noquote() << message;
                break;
            case LIBVLC_NOTICE:
                qInfo().noquote() << message;
                break;
            default:
                qDebug().noquote() << message;
                break;
        }
    }

    // Serves the Y4M header once, then "FRAME\n" + I420 data for each queued frame.
    // Blocks until data is available; returns 0 (end of stream) once stop is requested.
    ptrdiff_t read(unsigned char* buffer, size_t length)
    {
        while(true)
        {
            const qsizetype prefixSize = prefix.size();
            const qsizetype totalSize = prefixSize + (current ? current->data.size() : 0);
            if(offset < totalSize)
            {
                qsizetype copied = 0;
                while((offset < totalSize) && (copied < static_cast<qsizetype>(length)))
                {
                    const char* source;
                    qsizetype available;
                    if(offset < prefixSize)
                    {
                        source = prefix.constData() + offset;
                        available = prefixSize - offset;
                    }
                    else
                    {
                        source = current->data.constData() + (offset - prefixSize);
                        available = totalSize - offset;
                    }
                    const qsizetype chunk = qMin(available, static_cast<qsizetype>(length) - copied);
                    memcpy(buffer + copied, source, static_cast<size_t>(chunk));
                    copied += chunk;
                    offset += chunk;
                }
                return static_cast<ptrdiff_t>(copied);
            }

            // Current chunk finished: move to the next one.
            current.reset();
            offset = 0;
            if(!headerSent)
            {
                prefix = y4mHeader;
                headerSent = true;
                continue;
            }

            StreamFramePtr next;
            {
                std::unique_lock<std::mutex> lock(queueMutex);
                queueCondition.wait_for(lock, std::chrono::milliseconds(READ_WAIT_MS), [this]() {
                    return stopRequested || !queue.empty();
                });
                if(stopRequested)
                    return 0;
                if(queue.empty())
                    continue;
                next = queue.front();
                queue.pop_front();
            }

            // Y4M frames carry a marker; raw RGBA frames are plain pixel data.
            prefix = (settings.inputFormat == StreamPixelFormat_I420) ? QByteArray(Y4M_FRAME_MARKER) : QByteArray();
            current = next;
        }
    }
};

namespace
{
const libvlc_media_open_cbs MEDIA_CALLBACKS = []() {
    libvlc_media_open_cbs callbacks{};
    callbacks.open = &StreamEncoderVlcSession::mediaOpen;
    callbacks.read = &StreamEncoderVlcSession::mediaRead;
    callbacks.seek = nullptr;
    callbacks.close = &StreamEncoderVlcSession::mediaClose;
    return callbacks;
}();

const libvlc_media_player_cbs PLAYER_CALLBACKS = []() {
    libvlc_media_player_cbs callbacks{};
    callbacks.on_state_changed = &StreamEncoderVlcSession::onStateChanged;
    return callbacks;
}();

// One libvlc instance for all streaming sessions of this process, separate from
// DMH_VLC's. Creating and releasing an instance per session unloads libvlc's
// plugins while a stream-filter thread (prefetch) can still be finishing, which
// crashed in testing. The instance lives until releaseSharedInstance().
std::mutex g_instanceMutex;
libvlc_instance_t* g_sharedInstance = nullptr;

// Returns a reference of the caller's own (libvlc_release it), or null. A start or stop that is
// abandoned at exit can still be running when releaseSharedInstance drops the shared reference.
libvlc_instance_t* acquireSharedInstance()
{
    std::lock_guard<std::mutex> lock(g_instanceMutex);
    if(g_sharedInstance)
        return libvlc_retain(g_sharedInstance);

    const QByteArray muxCaching = QByteArray("--sout-mux-caching=") + QByteArray::number(SOUT_MUX_CACHING_MS);
    const char* args[] = {
        "--no-reset-plugins-cache",
        "--plugins-cache",
        "--ignore-config",
        "--no-audio",
        "--no-spu",
        "--no-osd",
        "--no-stats",
        "--no-video-title-show",
        "--verbose=1",
        muxCaching.constData()
    };

    g_sharedInstance = libvlc_new(sizeof(args) / sizeof(*args), args);
    if(g_sharedInstance)
    {
        libvlc_log_set(g_sharedInstance, &StreamEncoderVlcSession::logCallback, nullptr);
        qInfo() << LOG_PREFIX << "Streaming libvlc instance created";
        return libvlc_retain(g_sharedInstance);
    }
    return nullptr;
}

bool waitForState(StreamEncoderVlcSession& session, int timeoutMs, std::function<bool(libvlc_state_t)> accept, libvlc_state_t* finalState)
{
    std::unique_lock<std::mutex> lock(session.stateMutex);
    const bool reached = session.stateCondition.wait_for(lock, std::chrono::milliseconds(timeoutMs), [&]() {
        return accept(session.playerState);
    });
    if(finalState)
        *finalState = session.playerState;
    return reached;
}

void runStart(std::shared_ptr<StreamEncoderVlcSession> session)
{
    session->instance = acquireSharedInstance();
    if(!session->instance)
    {
        session->reportFailure(QStringLiteral("libvlc could not be started for the stream encoder."));
        return;
    }

    // Loading libvlc's plugins can take seconds the first time: the share may be over already
    if(session->isStopRequested())
        return;

    session->media = libvlc_media_new_callbacks(&MEDIA_CALLBACKS, session.get());
    if(!session->media)
    {
        session->reportFailure(QStringLiteral("libvlc could not create the stream input."));
        return;
    }

    const QByteArray sout = QByteArray(":sout=") + session->soutChain.toUtf8();
    libvlc_media_add_option(session->media, ":demux=rawvid");
    // RGBA input has no header, so rawvid takes size, chroma and rate from these options (the
    // transcode chain's swscale converts to I420 for the encoder). For I420 input they are a
    // fallback in case the Y4M header is not recognised.
    const QByteArray rawFps = QByteArray(":rawvid-fps=") + QByteArray::number(session->settings.framesPerSecond);
    const QByteArray rawWidth = QByteArray(":rawvid-width=") + QByteArray::number(session->settings.frameSize.width());
    const QByteArray rawHeight = QByteArray(":rawvid-height=") + QByteArray::number(session->settings.frameSize.height());
    libvlc_media_add_option(session->media, rawFps.constData());
    libvlc_media_add_option(session->media, rawWidth.constData());
    libvlc_media_add_option(session->media, rawHeight.constData());
    libvlc_media_add_option(session->media, (session->settings.inputFormat == StreamPixelFormat_I420) ? ":rawvid-chroma=I420" : ":rawvid-chroma=RGBA");
    libvlc_media_add_option(session->media, sout.constData());
    libvlc_media_add_option(session->media, ":no-sout-all");
    libvlc_media_add_option(session->media, ":file-caching=0");
    libvlc_media_add_option(session->media, ":live-caching=0");
    libvlc_media_add_option(session->media, ":network-caching=0");
    // Audio hook: when the master mix exists, add an audio input slave here and
    // acodec=opus to the transcode chain (StreamAudioCodec_Opus).

    session->player = libvlc_media_player_new_from_media(session->instance, session->media, &PLAYER_CALLBACKS, session.get());
    if(!session->player)
    {
        session->reportFailure(QStringLiteral("libvlc could not create the stream encoder player."));
        return;
    }

    if(libvlc_media_player_play(session->player) != 0)
    {
        session->reportFailure(QStringLiteral("libvlc could not start the stream encoder."));
        return;
    }

    libvlc_state_t state = libvlc_NothingSpecial;
    const bool playing = waitForState(*session, START_TIMEOUT_MS, [](libvlc_state_t s) {
        return (s == libvlc_Playing) || (s == libvlc_Error) || (s == libvlc_Stopped);
    }, &state);

    if(session->isStopRequested())
        return;

    if((!playing) || (state != libvlc_Playing))
    {
        session->reportFailure(QStringLiteral("The stream encoder did not start (state %1).").arg(static_cast<int>(state)));
        return;
    }

    const QString description = QStringLiteral("%1, %2x%3 at %4 fps, %5 kbps, libvlc %6")
                                    .arg(session->encoderModule)
                                    .arg(session->settings.frameSize.width())
                                    .arg(session->settings.frameSize.height())
                                    .arg(session->settings.framesPerSecond)
                                    .arg(session->settings.bitrateKbps)
                                    .arg(QString::fromLatin1(libvlc_get_version()));
    session->reportStarted(description);
}

void runStop(std::shared_ptr<StreamEncoderVlcSession> session, std::thread startThread)
{
    {
        std::lock_guard<std::mutex> lock(session->queueMutex);
        session->stopRequested = true;
        session->queue.clear();
    }
    session->queueCondition.notify_all();

    if(startThread.joinable())
        startThread.join();

    if(session->player)
    {
        if(libvlc_media_player_stop_async(session->player) == 0)
        {
            const bool stopped = waitForState(*session, STOP_TIMEOUT_MS, [](libvlc_state_t s) {
                return (s == libvlc_Stopped) || (s == libvlc_Error) || (s == libvlc_NothingSpecial);
            }, nullptr);
            if(!stopped)
                qWarning() << LOG_PREFIX << "Player did not report stopped within" << STOP_TIMEOUT_MS << "ms; releasing anyway";
        }
        libvlc_media_player_release(session->player);
        session->player = nullptr;
    }

    if(session->media)
    {
        libvlc_media_release(session->media);
        session->media = nullptr;
    }

    // Only this session's reference: the shared instance stays alive (see acquireSharedInstance).
    if(session->instance)
    {
        libvlc_release(session->instance);
        session->instance = nullptr;
    }

    qInfo() << LOG_PREFIX << "Stopped; frames dropped:" << session->droppedFrames.load();
    session->reportStopped();
    session->stopDone.set_value();
}
}

StreamEncoderVlc::StreamEncoderVlc(QObject* parent) :
    IStreamEncoder(parent),
    _session(),
    _startThread(),
    _stopThread(),
    _running(false)
{
}

StreamEncoderVlc::~StreamEncoderVlc()
{
    stopBlocking();
}

QString StreamEncoderVlc::buildSoutChain(const StreamEncoderSettings& settings, const StreamPublishTarget& target, const QString& encoderModule)
{
    QString encoderOptions;
    if(encoderModule == QLatin1String(DEFAULT_ENCODER_MODULE))
    {
        // Baseline, no B-frames, zero-latency tuning, fixed keyframe interval,
        // bitrate capped by the VBV for a near-constant rate.
        encoderOptions = QStringLiteral("{profile=baseline,preset=%4,tune=zerolatency,keyint=%1,min-keyint=%1,bframes=0,vbv-maxrate=%2,vbv-bufsize=%3%5}")
                             .arg(settings.keyframeIntervalFrames)
                             .arg(settings.bitrateKbps)
                             .arg(settings.bitrateKbps / VBV_BUFFER_DIVISOR)
                             .arg(settings.speedPreset.isEmpty() ? QString::fromLatin1(StreamEncoderSettings::DEFAULT_SPEED_PRESET) : settings.speedPreset)
                             .arg(settings.reportQuality ? QStringLiteral(",psnr,ssim") : QString());
    }

    const QString transcode = QStringLiteral("#transcode{vcodec=h264,venc=%1%2,vb=%3,fps=%4,width=%5,height=%6,acodec=none,scodec=none}")
                                  .arg(encoderModule, encoderOptions)
                                  .arg(settings.bitrateKbps)
                                  .arg(settings.framesPerSecond)
                                  .arg(settings.frameSize.width())
                                  .arg(settings.frameSize.height());

    QString output;
    if(target.transport == StreamTransport_UdpRtp)
        output = QStringLiteral(":rtp{dst=%1,port=%2,mux=ts}").arg(target.host).arg(target.port);
    else
        output = QStringLiteral(":udp{dst=%1:%2}").arg(target.host).arg(target.port);

    return transcode + output;
}

QByteArray StreamEncoderVlc::buildY4mHeader(const QSize& frameSize, int framesPerSecond)
{
    return QStringLiteral("YUV4MPEG2 W%1 H%2 F%3:1 Ip A1:1 C420jpeg\n")
        .arg(frameSize.width()).arg(frameSize.height()).arg(framesPerSecond).toLatin1();
}

qsizetype StreamEncoderVlc::i420FrameBytes(const QSize& frameSize)
{
    const qsizetype lumaBytes = static_cast<qsizetype>(frameSize.width()) * frameSize.height();
    const qsizetype chromaBytes = static_cast<qsizetype>(frameSize.width() / 2) * (frameSize.height() / 2);
    return lumaBytes + (2 * chromaBytes);
}

bool StreamEncoderVlc::start(const StreamEncoderSettings& settings, const StreamPublishTarget& target)
{
    if(_running)
    {
        qWarning() << LOG_PREFIX << "start ignored: already running";
        return false;
    }

    if(settings.frameSize.isEmpty() || (settings.frameSize.width() % 2) || (settings.frameSize.height() % 2) ||
       (settings.framesPerSecond <= 0) || (target.port == 0))
    {
        qCritical() << LOG_PREFIX << "Invalid settings" << settings.frameSize << settings.framesPerSecond << target.port;
        return false;
    }

    // A previous stop may still be finishing on its worker.
    joinWorkers(STOP_BLOCKING_TIMEOUT_MS);

    std::shared_ptr<StreamEncoderVlcSession> session = std::make_shared<StreamEncoderVlcSession>();
    session->owner = this;
    session->settings = settings;
    session->target = target;
    session->encoderModule = QString::fromLatin1(DEFAULT_ENCODER_MODULE);
    session->soutChain = buildSoutChain(settings, target, session->encoderModule);
    if(settings.inputFormat == StreamPixelFormat_I420)
    {
        session->y4mHeader = buildY4mHeader(settings.frameSize, settings.framesPerSecond);
        session->frameBytes = i420FrameBytes(settings.frameSize);
    }
    else
    {
        session->frameBytes = static_cast<qsizetype>(settings.frameSize.width()) * settings.frameSize.height() * RGBA_BYTES_PER_PIXEL;
    }

    qInfo() << LOG_PREFIX << "Starting:" << session->soutChain;

    std::atomic_store(&_session, session);
    _running = true;
    _startThread = std::thread(runStart, session);
    return true;
}

void StreamEncoderVlc::stop()
{
    if(!_running)
        return;

    launchStop();
}

void StreamEncoderVlc::launchStop()
{
    std::shared_ptr<StreamEncoderVlcSession> session = std::atomic_load(&_session);
    if((!session) || (session->stopLaunched.exchange(true)))
        return;

    if(_stopThread.joinable())
        _stopThread.join();     // a finished stop of an earlier session
    _stopThread = std::thread(runStop, session, std::move(_startThread));
}

void StreamEncoderVlc::stopBlocking()
{
    if(_running)
        launchStop();
    joinWorkers(STOP_BLOCKING_TIMEOUT_MS);
    _running = false;
    std::atomic_store(&_session, std::shared_ptr<StreamEncoderVlcSession>());
}

void StreamEncoderVlc::joinWorkers(int timeoutMs)
{
    std::shared_ptr<StreamEncoderVlcSession> session = std::atomic_load(&_session);
    if(_stopThread.joinable())
    {
        bool finished = true;
        if(session && session->stopLaunched.load())
            finished = (session->stopDoneFuture.wait_for(std::chrono::milliseconds(timeoutMs)) == std::future_status::ready);

        if(finished)
        {
            _stopThread.join();
        }
        else
        {
            qCritical() << LOG_PREFIX << "libvlc did not stop within" << timeoutMs << "ms; abandoning the encoder thread";
            _stopThread.detach();
        }
    }

    if(_startThread.joinable())
        _startThread.join();
}

bool StreamEncoderVlc::isRunning() const
{
    return _running;
}

IStreamFrameSink* StreamEncoderVlc::frameSink()
{
    return this;
}

void StreamEncoderVlc::pushFrame(StreamFramePtr frame)
{
    std::shared_ptr<StreamEncoderVlcSession> session = std::atomic_load(&_session);
    if((!session) || (!frame))
        return;

    if((frame->format != session->settings.inputFormat) || (frame->size != session->settings.frameSize) ||
       (frame->data.size() != session->frameBytes))
    {
        if(!session->loggedWrongFrame.exchange(true))
            qWarning() << LOG_PREFIX << "Dropping frames not in format" << session->settings.inputFormat << "at" << session->settings.frameSize
                       << ": got" << frame->size << frame->format << frame->data.size() << "bytes";
        return;
    }

    {
        std::lock_guard<std::mutex> lock(session->queueMutex);
        if(session->stopRequested)
            return;
        if(session->queue.size() >= static_cast<size_t>(QUEUE_CAPACITY_FRAMES))
        {
            session->queue.pop_front();
            ++session->droppedFrames;
        }
        session->queue.push_back(frame);
    }
    session->queueCondition.notify_one();
}

void StreamEncoderVlc::releaseSharedInstance()
{
    std::lock_guard<std::mutex> lock(g_instanceMutex);
    if(!g_sharedInstance)
        return;

    libvlc_log_unset(g_sharedInstance);
    libvlc_release(g_sharedInstance);
    g_sharedInstance = nullptr;
    qInfo() << LOG_PREFIX << "Streaming libvlc instance released";
}

quint64 StreamEncoderVlc::droppedFrameCount() const
{
    std::shared_ptr<StreamEncoderVlcSession> session = std::atomic_load(&_session);
    return session ? session->droppedFrames.load() : 0;
}

bool StreamEncoderVlc::isCurrentSession(quint64 sessionId) const
{
    std::shared_ptr<StreamEncoderVlcSession> session = std::atomic_load(&_session);
    return session && (session->id == sessionId);
}

void StreamEncoderVlc::onWorkerStarted(quint64 sessionId, const QString& description)
{
    if(!isCurrentSession(sessionId))
        return;

    qInfo() << LOG_PREFIX << "Encoding:" << description;
    emit started(description);
}

void StreamEncoderVlc::onWorkerFailed(quint64 sessionId, const QString& message)
{
    if(!isCurrentSession(sessionId))
        return;

    qCritical() << LOG_PREFIX << message;
    emit failed(message);
    // Release libvlc in the background; stopped() follows.
    launchStop();
}

void StreamEncoderVlc::onWorkerStopped(quint64 sessionId)
{
    if(!isCurrentSession(sessionId))
        return;

    if(_stopThread.joinable())
        _stopThread.join();
    _running = false;
    emit stopped();
}
