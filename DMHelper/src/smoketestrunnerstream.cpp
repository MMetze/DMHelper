// Share on network smoke checks (dev/plans/mediamtx-network-share.md). Kept apart from
// smoketestrunner.cpp so the streaming checks stay in one place.
#include "smoketestrunner.h"
#include "mediamtxconfig.h"
#include "mediamtxprocess.h"
#include "mediamtxapiclient.h"
#include "streamnetworkaddress.h"
#include "streamencodervlc.h"
#include "streamframepacer.h"
#include "streamcapturegl.h"
#include "shareqrcode.h"
#include "dmh_vlc.h"
#include <condition_variable>
#include <QFileInfo>
#include <QCoreApplication>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <mutex>
#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/resource.h>
#endif
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QUdpSocket>
#include <QEventLoop>
#include <QFile>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimer>

namespace
{
const char* const TEST_LAN_ADDRESS = "192.168.1.20";
constexpr quint16 TEST_API_PORT = 49001;
constexpr quint16 TEST_SOURCE_PORT = 49002;
constexpr quint16 TEST_MTX_HTTP_PORT = 49003;
const char* const TEST_VIEWER_URL = "http://192.168.1.20:8889/table";

constexpr qint64 FAKE_PID = 4242;
constexpr int FAKE_READINESS_INTERVAL_MS = 10;
constexpr int FAKE_READINESS_TIMEOUT_MS = 150;
constexpr int FAKE_STOP_GRACE_MS = 50;
constexpr int FAKE_WAIT_MS = 2000;
constexpr int REAL_WAIT_MS = 20000;
constexpr int FAKE_CRASH_EXIT_CODE = 2;
const char* const OTHER_PROGRAM_PATH = "C:/Somewhere/else/other.exe";

constexpr int TEST_FRAME_WIDTH = 320;
constexpr int TEST_FRAME_HEIGHT = 240;
constexpr int TEST_BITRATE_KBPS = 800;
constexpr int TEST_ENCODE_MS = 3000;
constexpr int TEST_ENCODER_START_MS = 8000;
constexpr int TEST_STOP_LIMIT_MS = 3500;
constexpr int DEFAULT_STRESS_CYCLES = 5;
constexpr int TEST_CYCLE_FRAMES = 15;
constexpr int TEST_PIPELINE_MS = 15000;
constexpr int TEST_PATH_POLL_MS = 250;
constexpr unsigned char TS_SYNC_BYTE = 0x47;
constexpr unsigned char TEST_LUMA_BACKGROUND = 16;
constexpr unsigned char TEST_LUMA_BAR = 235;
constexpr unsigned char TEST_CHROMA_NEUTRAL = 128;
constexpr int TEST_BAR_WIDTH = 32;
constexpr int TEST_BAR_STEP = 4;
const char* const STRESS_CYCLES_ENV = "DMH_STREAM_STRESS_CYCLES";
constexpr int MS_PER_SECOND = 1000;
constexpr int FREE_PORT_ATTEMPTS = 20;

// A port free for both UDP and TCP, as MediaMTX listens on both for ICE.
quint16 findFreeIcePort()
{
    for(int attempt = 0; attempt < FREE_PORT_ATTEMPTS; ++attempt)
    {
        const quint16 port = MediaMtxProcess::findFreeLocalPort(true);
        if((port != 0) && MediaMtxProcess::isPortAvailable(port, false) && MediaMtxProcess::isPortAvailable(port, true))
            return port;
    }
    return 0;
}

StreamEncoderSettings testEncoderSettings()
{
    StreamEncoderSettings settings;
    settings.frameSize = QSize(TEST_FRAME_WIDTH, TEST_FRAME_HEIGHT);
    settings.bitrateKbps = TEST_BITRATE_KBPS;
    settings.inputFormat = StreamPixelFormat_I420;     // the test frames are I420 (Y4M input path)
    return settings;
}

StreamFramePtr makeTestI420Frame(const QSize& size, int index)
{
    std::shared_ptr<StreamFrame> frame = std::make_shared<StreamFrame>();
    frame->size = size;
    frame->stride = size.width();
    frame->format = StreamPixelFormat_I420;
    frame->data = QByteArray(StreamEncoderVlc::i420FrameBytes(size), static_cast<char>(TEST_CHROMA_NEUTRAL));
    char* luma = frame->data.data();
    const int barStart = (index * TEST_BAR_STEP) % size.width();
    for(int y = 0; y < size.height(); ++y)
    {
        for(int x = 0; x < size.width(); ++x)
        {
            const bool inBar = ((x - barStart + size.width()) % size.width()) < TEST_BAR_WIDTH;
            luma[y * size.width() + x] = static_cast<char>(inBar ? TEST_LUMA_BAR : TEST_LUMA_BACKGROUND);
        }
    }
    return frame;
}

// Pushes test frames at the configured rate for durationMs, running the event loop.
void pushTestFrames(StreamEncoderVlc& encoder, const QSize& size, int framesPerSecond, int durationMs,
                    std::function<bool()> done = std::function<bool()>())
{
    QElapsedTimer elapsed;
    elapsed.start();
    int index = 0;
    const int intervalMs = MS_PER_SECOND / framesPerSecond;
    while(elapsed.elapsed() < durationMs)
    {
        encoder.pushFrame(makeTestI420Frame(size, index++));
        QEventLoop loop;
        QTimer::singleShot(intervalMs, &loop, &QEventLoop::quit);
        loop.exec();
        if(done && done())
            return;
    }
}

// Feeds frames of frameSize (the demuxer needs the first one to finish opening)
// until the encoder reports started or failed.
bool waitForEncoderStartSized(StreamEncoderVlc& encoder, const QSize& frameSize, QString* detail)
{
    bool started = false;
    bool finished = false;
    QMetaObject::Connection startedConnection = QObject::connect(&encoder, &IStreamEncoder::started, [&](const QString& description) {
        started = true;
        finished = true;
        *detail = description;
    });
    QMetaObject::Connection failedConnection = QObject::connect(&encoder, &IStreamEncoder::failed, [&](const QString& message) {
        finished = true;
        *detail = message;
    });
    pushTestFrames(encoder, frameSize, StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND, TEST_ENCODER_START_MS, [&]() { return finished; });
    QObject::disconnect(startedConnection);
    QObject::disconnect(failedConnection);
    return started;
}

bool waitForEncoderStart(StreamEncoderVlc& encoder, QString* detail)
{
    return waitForEncoderStartSized(encoder, testEncoderSettings().frameSize, detail);
}

// Process runner that pretends to be MediaMTX.
class FakeMediaMtxRunner : public IMediaMtxProcessRunner
{
public:
    bool running = false;
    bool slowStop = false;      // requestStop finishes later, like a real process
    bool stuck = false;         // ignores stop and kill, like a process stuck in the system
    int startCount = 0;

    virtual void start(const QString&, const QStringList&) override
    {
        ++startCount;
        running = true;
        QTimer::singleShot(0, this, [this]() { emit started(); });
    }
    virtual void requestStop() override
    {
        if(stuck)
            return;
        if(slowStop)
            QTimer::singleShot(FAKE_STOP_GRACE_MS, this, [this]() { finish(0, false); });
        else
            finish(0, false);
    }
    virtual void kill() override { if(!stuck) finish(0, true); }
    virtual bool isRunning() const override { return running; }
    virtual qint64 processId() const override { return running ? FAKE_PID : 0; }
    virtual bool waitForFinished(int) override
    {
        if(stuck)
            return false;
        finish(0, false);
        return true;
    }

    void finish(int exitCode, bool crashed)
    {
        if(!running)
            return;
        running = false;
        emit finished(exitCode, crashed);
    }
};

// Runs the event loop until one of the process signals arrives or the time is up.
void waitForProcess(MediaMtxProcess& process, int timeoutMs)
{
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    QObject::connect(&process, &MediaMtxProcess::ready, &loop, &QEventLoop::quit);
    QObject::connect(&process, &MediaMtxProcess::error, &loop, &QEventLoop::quit);
    QObject::connect(&process, &MediaMtxProcess::stopped, &loop, &QEventLoop::quit);
    timeout.start(timeoutMs);
    loop.exec();
}

MediaMtxProcess* makeFakeProcess(FakeMediaMtxRunner*& runner, const QTemporaryDir& dir, bool probeResult)
{
    runner = new FakeMediaMtxRunner();
    MediaMtxProcess* process = new MediaMtxProcess(runner);
    const QString fakeBinary = dir.filePath(QStringLiteral("mediamtx-fake.exe"));
    QFile binary(fakeBinary);
    if(binary.open(QIODevice::WriteOnly))
        binary.close();
    process->setBinaryPath(fakeBinary);
    process->setRuntimeDirectory(dir.filePath(QStringLiteral("runtime")));
    process->setTimings(FAKE_READINESS_INTERVAL_MS, FAKE_READINESS_TIMEOUT_MS, FAKE_STOP_GRACE_MS);
    process->setPortAvailableFunction([](quint16, bool) { return true; });
    process->setProcessPathFunction([](qint64) { return QString(); });
    process->setReadinessProbeFunction([probeResult](std::function<void(bool)> callback) { callback(probeResult); });
    return process;
}

StreamNetworkCandidate makeCandidate(const QString& name, const QString& humanName, const QString& address,
                                     QNetworkInterface::InterfaceType type = QNetworkInterface::Ethernet)
{
    StreamNetworkCandidate candidate;
    candidate.name = name;
    candidate.humanReadableName = humanName;
    candidate.type = type;
    candidate.isUp = true;
    candidate.isRunning = true;
    candidate.ipv4Addresses.append(QHostAddress(address));
    return candidate;
}
}

void SmokeTestRunner::checkStreamConfig()
{
    // Generated MediaMTX configuration
    MediaMtxConfigSettings settings = MediaMtxConfig::defaultSettings();
    settings.lanAddress = QString::fromLatin1(TEST_LAN_ADDRESS);
    settings.apiPort = TEST_API_PORT;
    settings.sourcePort = TEST_SOURCE_PORT;
    settings.httpPort = TEST_MTX_HTTP_PORT;
    const QString yaml = MediaMtxConfig::generate(settings);
    const QStringList lines = yaml.split(QLatin1Char('\n'));

    const QStringList requiredLines = {
        QStringLiteral("api: true"),
        QStringLiteral("apiAddress: 127.0.0.1:49001"),
        QStringLiteral("rtsp: false"), QStringLiteral("rtmp: false"), QStringLiteral("hls: false"),
        QStringLiteral("srt: false"), QStringLiteral("moq: false"),
        QStringLiteral("metrics: false"), QStringLiteral("pprof: false"), QStringLiteral("playback: false"),
        QStringLiteral("webrtc: true"),
        // WHEP on localhost only: DMHelper's table server owns the share port (viewer-interaction)
        QStringLiteral("webrtcAddress: 127.0.0.1:49003"),
        QStringLiteral("webrtcLocalUDPAddress: :8189"),
        QStringLiteral("webrtcLocalTCPAddress: :8189"),
        QStringLiteral("webrtcIPsFromInterfaces: false"),
        QStringLiteral("webrtcAdditionalHosts: ['192.168.1.20']"),
        QStringLiteral("udpReadBufferSize: 4194304"),
        QStringLiteral("authMethod: internal"),
        QStringLiteral("    source: udp+mpegts://127.0.0.1:49002")
    };
    QStringList missing;
    for(const QString& required : requiredLines)
    {
        if(!lines.contains(required))
            missing.append(required);
    }
    const bool sharePortAbsent = !yaml.contains(QStringLiteral("8889"));
    if(!sharePortAbsent)
        missing.append(QStringLiteral("the share port 8889 must not appear"));
    addResult(QStringLiteral("stream_config_keys"), missing.isEmpty(), missing.join(QStringLiteral("; ")));

    // The default picks MediaMTX's WHEP port at start
    const MediaMtxConfigSettings defaults = MediaMtxConfig::defaultSettings();
    addResult(QStringLiteral("stream_config_http_local"), (defaults.httpPort == 0) && defaults.httpLocalOnly,
              QStringLiteral("httpPort=%1 localOnly=%2").arg(defaults.httpPort).arg(defaults.httpLocalOnly));

    const bool noPublish = !yaml.contains(QStringLiteral("action: publish"));
    const bool apiLocalOnly = yaml.contains(QStringLiteral("ips: ['127.0.0.1', '::1']\n    permissions:\n      - action: api"));
    const bool readTableOnly = yaml.contains(QStringLiteral("ips: []\n    permissions:\n      - action: read\n        path: table"));
    addResult(QStringLiteral("stream_config_auth"), noPublish && apiLocalOnly && readTableOnly,
              QStringLiteral("noPublish=%1 apiLocalOnly=%2 readTableOnly=%3").arg(noPublish).arg(apiLocalOnly).arg(readTableOnly));

    // Interface ranking
    QList<StreamNetworkCandidate> candidates;
    candidates << makeCandidate(QStringLiteral("ethernet_32772"), QStringLiteral("vEthernet (WSL (Hyper-V firewall))"), QStringLiteral("172.20.16.1"))
               << makeCandidate(QStringLiteral("tun0"), QStringLiteral("tun0"), QStringLiteral("10.8.0.2"))
               << makeCandidate(QStringLiteral("ethernet_32769"), QStringLiteral("Ethernet"), QStringLiteral("203.0.113.5"))
               << makeCandidate(QStringLiteral("wireless_32768"), QStringLiteral("Wi-Fi"), QStringLiteral("192.168.1.20"))
               << makeCandidate(QStringLiteral("docker0"), QStringLiteral("docker0"), QStringLiteral("172.17.0.1"))
               << makeCandidate(QStringLiteral("ethernet_32780"), QStringLiteral("Ethernet 3"), QStringLiteral("169.254.12.7"));
    StreamNetworkCandidate loopback = makeCandidate(QStringLiteral("loopback_0"), QStringLiteral("Loopback Pseudo-Interface 1"), QStringLiteral("127.0.0.1"));
    loopback.isLoopback = true;
    candidates << loopback;
    StreamNetworkCandidate down = makeCandidate(QStringLiteral("ethernet_32790"), QStringLiteral("Ethernet 2"), QStringLiteral("192.168.50.2"));
    down.isRunning = false;
    candidates << down;

    const QList<StreamNetworkChoice> ranked = StreamNetworkAddress::rank(candidates);
    QStringList order;
    for(const StreamNetworkChoice& choice : ranked)
        order.append(choice.humanReadableName);

    const bool rankOk = (ranked.count() == 5) &&
                        (ranked.at(0).humanReadableName == QStringLiteral("Wi-Fi")) &&
                        (ranked.at(1).humanReadableName == QStringLiteral("Ethernet")) &&
                        ranked.at(2).isVirtual && ranked.at(3).isVirtual && ranked.at(4).isVirtual;
    addResult(QStringLiteral("stream_interface_rank_order"), rankOk, order.join(QStringLiteral(" > ")));

    addResult(QStringLiteral("stream_interface_rank_excludes"),
              !order.contains(QStringLiteral("Loopback Pseudo-Interface 1")) &&
              !order.contains(QStringLiteral("Ethernet 2")) &&
              !order.contains(QStringLiteral("Ethernet 3")));

    const int remembered = StreamNetworkAddress::pick(ranked, QStringLiteral("ethernet_32769"));
    addResult(QStringLiteral("stream_interface_rank_remembered"),
              (remembered >= 0) && (ranked.at(remembered).interfaceName == QStringLiteral("ethernet_32769")) &&
              (StreamNetworkAddress::pick(ranked, QStringLiteral("gone_0")) == 0));

    addResult(QStringLiteral("stream_interface_rank_choice"),
              StreamNetworkAddress::needsUserChoice(ranked, QString()) &&
              !StreamNetworkAddress::needsUserChoice(ranked, QStringLiteral("wireless_32768")));

    // Viewer URL
    const QString url = StreamNetworkAddress::buildViewerUrl(QString::fromLatin1(TEST_LAN_ADDRESS), MediaMtxConfig::DEFAULT_HTTP_PORT,
                                                             QString::fromLatin1(MediaMtxConfig::DEFAULT_PATH_NAME));
    addResult(QStringLiteral("stream_url"), url == QString::fromLatin1(TEST_VIEWER_URL), url);
}

void SmokeTestRunner::checkStreamSidecar()
{
    QTemporaryDir dir;
    if(!dir.isValid())
    {
        addResult(QStringLiteral("stream_sidecar_tempdir"), false, dir.errorString());
        return;
    }

    // Normal start, ready, PID file, stop
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        const bool started = process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        const bool ready = started && (process->state() == MediaMtxState_Ready);
        const bool pidWritten = QFile::exists(process->pidFilePath());
        const bool configWritten = QFile::exists(process->configFilePath());
        const bool portsChosen = (process->settings().apiPort != 0) && (process->settings().sourcePort != 0);
        process->stop();
        if(process->state() != MediaMtxState_Stopped)
            waitForProcess(*process, FAKE_WAIT_MS);
        const bool stopped = (process->state() == MediaMtxState_Stopped) && !QFile::exists(process->pidFilePath());
        addResult(QStringLiteral("stream_sidecar_start_stop"), ready && pidWritten && configWritten && portsChosen && stopped,
                  QStringLiteral("ready=%1 pid=%2 config=%3 ports=%4 stopped=%5").arg(ready).arg(pidWritten).arg(configWritten).arg(portsChosen).arg(stopped));
        delete process;
    }

    // Readiness timeout
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, false);
        process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        addResult(QStringLiteral("stream_sidecar_ready_timeout"),
                  (process->state() == MediaMtxState_Error) && process->errorMessage().contains(QStringLiteral("did not become ready")) && !runner->running,
                  process->errorMessage());
        delete process;
    }

    // Port in use: names the port and the setting, never starts the process
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        // The ICE port is the one the DM chooses for MediaMTX (the share port belongs to the table server)
        process->setPortAvailableFunction([](quint16 port, bool) { return port != MediaMtxConfig::DEFAULT_ICE_PORT; });
        const bool started = process->start(MediaMtxConfig::defaultSettings());
        const QString message = process->errorMessage();
        addResult(QStringLiteral("stream_sidecar_port_in_use"),
                  !started && (process->state() == MediaMtxState_Error) && (runner->startCount == 0) &&
                  message.contains(QStringLiteral("8189")) && message.contains(QStringLiteral("Network sharing")),
                  message);
        delete process;
    }

    // Unexpected exit while live
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        runner->finish(FAKE_CRASH_EXIT_CODE, true);
        const bool crashed = (process->state() == MediaMtxState_Error) && process->errorMessage().contains(QStringLiteral("unexpectedly"));
        // Restart after the crash
        const bool restarted = process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        addResult(QStringLiteral("stream_sidecar_crash_restart"), crashed && restarted && (process->state() == MediaMtxState_Ready),
                  process->errorMessage());
        delete process;
    }

    // Quick off/on: start while the previous instance is still stopping
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        runner->slowStop = true;
        process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        process->stop();
        const bool wasStopping = (process->state() == MediaMtxState_Stopping);
        const bool restarted = process->start(MediaMtxConfig::defaultSettings());
        if(process->state() != MediaMtxState_Ready)
            waitForProcess(*process, FAKE_WAIT_MS);
        addResult(QStringLiteral("stream_sidecar_quick_restart"),
                  wasStopping && restarted && (process->state() == MediaMtxState_Ready) && (runner->startCount == 2),
                  QStringLiteral("wasStopping=%1 restarted=%2 state=%3 starts=%4").arg(wasStopping).arg(restarted).arg(process->state()).arg(runner->startCount));
        delete process;
    }

    // A process that survives the kill is reported, not called stopped, and keeps its PID file for the next start
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        process->start(MediaMtxConfig::defaultSettings());
        waitForProcess(*process, FAKE_WAIT_MS);
        runner->stuck = true;
        process->stopBlocking();
        const bool reported = (process->state() == MediaMtxState_Error) &&
                              process->errorMessage().contains(QStringLiteral("did not stop"));
        const bool pidKept = QFile::exists(process->pidFilePath());
        runner->stuck = false;
        delete process;
        addResult(QStringLiteral("stream_sidecar_stuck_stop"), reported && pidKept,
                  QStringLiteral("reported=%1 pidKept=%2").arg(reported).arg(pidKept));
    }

    // Stale PID file: only our own binary is killed
    {
        FakeMediaMtxRunner* runner = nullptr;
        MediaMtxProcess* process = makeFakeProcess(runner, dir, true);
        QDir().mkpath(dir.filePath(QStringLiteral("runtime")));
        int killCount = 0;
        process->setProcessKillFunction([&killCount](qint64) { ++killCount; return true; });

        auto writeStalePid = [process]() {
            QFile pidFile(process->pidFilePath());
            if(pidFile.open(QIODevice::WriteOnly | QIODevice::Text))
                pidFile.write(QByteArray::number(FAKE_PID) + '\n');
        };

        writeStalePid();
        process->setProcessPathFunction([](qint64) { return QString::fromLatin1(OTHER_PROGRAM_PATH); });
        const bool otherKilled = process->cleanupStaleInstance();
        const bool otherPidRemoved = !QFile::exists(process->pidFilePath());

        writeStalePid();
        const QString ownBinary = process->binaryPath();
        process->setProcessPathFunction([ownBinary](qint64) { return ownBinary; });
        const bool ownKilled = process->cleanupStaleInstance();

        addResult(QStringLiteral("stream_sidecar_stale_pid"), !otherKilled && otherPidRemoved && ownKilled && (killCount == 1),
                  QStringLiteral("otherKilled=%1 ownKilled=%2 kills=%3").arg(otherKilled).arg(ownKilled).arg(killCount));
        delete process;
    }

    // The real bundled MediaMTX accepts the generated configuration (localhost only)
    const QString binary = MediaMtxProcess::defaultBinaryPath();
    if(!QFile::exists(binary))
    {
        addSkipped(QStringLiteral("stream_sidecar_real"), QStringLiteral("MediaMTX not deployed at ") + binary);
        return;
    }

    MediaMtxProcess process;
    process.setRuntimeDirectory(dir.filePath(QStringLiteral("real")));
    MediaMtxConfigSettings settings = MediaMtxConfig::defaultSettings();
    settings.bindAddress = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    settings.lanAddress = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    settings.httpPort = MediaMtxProcess::findFreeLocalPort(false);
    settings.icePort = findFreeIcePort();
    process.start(settings);
    waitForProcess(process, REAL_WAIT_MS);
    const bool realReady = (process.state() == MediaMtxState_Ready);

    bool pathOk = false;
    QString pathDetail;
    if(realReady)
    {
        QEventLoop loop;
        process.apiClient()->getPath(settings.pathName, [&](bool ok, const QJsonObject& path) {
            pathOk = ok && (path.value(QStringLiteral("name")).toString() == settings.pathName);
            pathDetail = QStringLiteral("source=%1 ready=%2")
                             .arg(path.value(QStringLiteral("source")).toObject().value(QStringLiteral("type")).toString())
                             .arg(path.value(QStringLiteral("ready")).toBool());
            loop.quit();
        });
        QTimer::singleShot(FAKE_WAIT_MS, &loop, &QEventLoop::quit);
        loop.exec();
    }

    process.stopBlocking();
    const bool cleanStop = (process.state() == MediaMtxState_Stopped) && !QFile::exists(process.pidFilePath());
    addResult(QStringLiteral("stream_sidecar_real"), realReady && pathOk && cleanStop,
              QStringLiteral("ready=%1 path=%2 (%3) cleanStop=%4 %5").arg(realReady).arg(pathOk).arg(pathDetail).arg(cleanStop).arg(process.errorMessage()));
}

void SmokeTestRunner::checkStreamEncoder()
{
    const StreamEncoderSettings settings = testEncoderSettings();

    // libvlc loads transcode + x264 + udp + ts and sends H.264 in MPEG-TS
    {
        QUdpSocket receiver;
        if(!receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0))
        {
            addResult(QStringLiteral("stream_vlc_modules"), false, QStringLiteral("cannot bind a UDP socket"));
            return;
        }

        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = receiver.localPort();

        StreamEncoderVlc encoder;
        QString detail;
        encoder.start(settings, target);
        const bool started = waitForEncoderStart(encoder, &detail);

        QByteArray received;
        int datagrams = 0;
        bool allSynced = true;
        if(started)
        {
            pushTestFrames(encoder, settings.frameSize, settings.framesPerSecond, TEST_ENCODE_MS, [&]() {
                while(receiver.hasPendingDatagrams())
                {
                    QByteArray datagram(static_cast<int>(receiver.pendingDatagramSize()), '\0');
                    receiver.readDatagram(datagram.data(), datagram.size());
                    if(datagram.isEmpty() || (static_cast<unsigned char>(datagram.at(0)) != TS_SYNC_BYTE))
                        allSynced = false;
                    received.append(datagram);
                    ++datagrams;
                }
                return false;
            });
        }

        QElapsedTimer stopTimer;
        stopTimer.start();
        encoder.stopBlocking();
        const qint64 stopMs = stopTimer.elapsed();

        // Annex B SPS (nal_unit_type 7) and IDR slice (type 5) start codes inside the PES payload
        const bool hasSps = received.contains(QByteArray::fromHex("0000000167")) || received.contains(QByteArray::fromHex("00000167"));
        const bool hasIdr = received.contains(QByteArray::fromHex("0000000165")) || received.contains(QByteArray::fromHex("00000165"));
        addResult(QStringLiteral("stream_vlc_modules"),
                  started && (datagrams > 0) && allSynced && hasSps && hasIdr && (stopMs < TEST_STOP_LIMIT_MS),
                  QStringLiteral("started=%1 datagrams=%2 bytes=%3 tsSync=%4 sps=%5 idr=%6 stopMs=%7 (%8)")
                      .arg(started).arg(datagrams).arg(received.size()).arg(allSynced).arg(hasSps).arg(hasIdr).arg(stopMs).arg(detail));
        if(!started)
            return;
    }

    // Repeated start/stop on one encoder object
    {
        bool ok = true;
        int cycles = qEnvironmentVariableIsSet(STRESS_CYCLES_ENV) ? qEnvironmentVariableIntValue(STRESS_CYCLES_ENV) : DEFAULT_STRESS_CYCLES;
        cycles = qMax(1, cycles);
        qint64 slowestStopMs = 0;
        QString detail;
        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = MediaMtxProcess::findFreeLocalPort(true);
        StreamEncoderVlc encoder;
        int completed = 0;
        for(int i = 0; (i < cycles) && ok; ++i)
        {
            ok = encoder.start(settings, target) && waitForEncoderStart(encoder, &detail);
            if(ok)
                pushTestFrames(encoder, settings.frameSize, settings.framesPerSecond, TEST_CYCLE_FRAMES * (MS_PER_SECOND / settings.framesPerSecond));
            // The late "stopped" message of the previous cycle must not mark this one as stopped:
            // stopBlocking would then free the session while libvlc still reads from it.
            if(ok && !encoder.isRunning())
            {
                ok = false;
                detail = QStringLiteral("cycle %1 was marked as stopped while encoding").arg(i + 1);
            }
            QElapsedTimer stopTimer;
            stopTimer.start();
            encoder.stopBlocking();
            slowestStopMs = qMax(slowestStopMs, stopTimer.elapsed());
            ok = ok && !encoder.isRunning() && (stopTimer.elapsed() < TEST_STOP_LIMIT_MS);
            if(ok)
                ++completed;
        }
        addResult(QStringLiteral("stream_encoder_cycles"), ok,
                  QStringLiteral("%1/%2 cycles, slowest stop %3 ms %4").arg(completed).arg(cycles).arg(slowestStopMs).arg(ok ? QString() : detail));
    }

    // Whole pipeline into the real MediaMTX (localhost only)
    const QString binary = MediaMtxProcess::defaultBinaryPath();
    if(!QFile::exists(binary))
    {
        addSkipped(QStringLiteral("stream_pipeline_real"), QStringLiteral("MediaMTX not deployed at ") + binary);
        return;
    }

    QTemporaryDir dir;
    MediaMtxProcess process;
    process.setRuntimeDirectory(dir.filePath(QStringLiteral("pipeline")));
    MediaMtxConfigSettings mtxSettings = MediaMtxConfig::defaultSettings();
    mtxSettings.bindAddress = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    mtxSettings.lanAddress = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    mtxSettings.httpPort = MediaMtxProcess::findFreeLocalPort(false);
    mtxSettings.icePort = findFreeIcePort();
    process.start(mtxSettings);
    waitForProcess(process, REAL_WAIT_MS);
    if(process.state() != MediaMtxState_Ready)
    {
        addResult(QStringLiteral("stream_pipeline_real"), false, QStringLiteral("MediaMTX not ready: ") + process.errorMessage());
        return;
    }

    StreamPublishTarget target;
    target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    target.port = process.settings().sourcePort;
    StreamEncoderVlc encoder;
    QString detail;
    encoder.start(settings, target);
    const bool started = waitForEncoderStart(encoder, &detail);

    bool pathReady = false;
    QString tracks;
    QElapsedTimer pathTimer;
    pathTimer.start();
    qint64 readyMs = -1;
    bool pollPending = false;
    if(started)
    {
        pushTestFrames(encoder, settings.frameSize, settings.framesPerSecond, TEST_PIPELINE_MS, [&]() {
            if(!pollPending)
            {
                pollPending = true;
                process.apiClient()->getPath(mtxSettings.pathName, [&](bool ok, const QJsonObject& path) {
                    pollPending = false;
                    const QJsonArray trackList = path.value(QStringLiteral("tracks")).toArray();
                    QStringList names;
                    for(const QJsonValue& track : trackList)
                        names.append(track.isString() ? track.toString() : track.toObject().value(QStringLiteral("codec")).toString());
                    tracks = names.join(QLatin1Char(','));
                    if(ok && path.value(QStringLiteral("ready")).toBool() && tracks.contains(QStringLiteral("H264")) && (readyMs < 0))
                    {
                        pathReady = true;
                        readyMs = pathTimer.elapsed();
                    }
                });
            }
            return pathReady;
        });
    }

    // Viewer interaction: a real WHEP offer through DMHelper's proxy while the path is live
    if(started && pathReady)
        checkWhepProxyReal(process.settings().httpPort, process.apiClient(), mtxSettings.pathName);
    else
        addSkipped(QStringLiteral("stream_whep_proxy_real"), QStringLiteral("no live MediaMTX path"));

    encoder.stopBlocking();
    addResult(QStringLiteral("stream_pipeline_real"), started && pathReady,
              QStringLiteral("encoder=%1 pathReady=%2 tracks=%3 readyAfterMs=%4 (%5)").arg(started).arg(pathReady).arg(tracks).arg(readyMs).arg(detail));

    // Restart at another shape into the same MediaMTX source (player window resized)
    if(started && pathReady)
    {
        auto pathBytes = [&](qint64* bytes, bool* ready) {
            bool done = false;
            QEventLoop loop;
            process.apiClient()->getPath(mtxSettings.pathName, [&](bool ok, const QJsonObject& path) {
                *bytes = ok ? path.value(QStringLiteral("inboundBytes")).toVariant().toLongLong() : -1;
                if(*bytes <= 0)
                    *bytes = ok ? path.value(QStringLiteral("bytesReceived")).toVariant().toLongLong() : -1;
                *ready = ok && path.value(QStringLiteral("ready")).toBool();
                done = true;
                loop.quit();
            });
            QTimer::singleShot(FAKE_WAIT_MS, &loop, &QEventLoop::quit);
            if(!done)
                loop.exec();
        };

        qint64 bytesBefore = 0;
        bool readyBefore = false;
        pathBytes(&bytesBefore, &readyBefore);

        StreamEncoderSettings squareSettings = settings;
        squareSettings.frameSize = QSize(TEST_FRAME_HEIGHT, TEST_FRAME_HEIGHT);
        StreamEncoderVlc restarted;
        restarted.start(squareSettings, target);
        QString restartDetail;
        const bool restartedOk = waitForEncoderStartSized(restarted, squareSettings.frameSize, &restartDetail);
        if(restartedOk)
            pushTestFrames(restarted, squareSettings.frameSize, squareSettings.framesPerSecond, TEST_ENCODE_MS);

        qint64 bytesAfter = 0;
        bool readyAfter = false;
        pathBytes(&bytesAfter, &readyAfter);
        restarted.stopBlocking();
        addResult(QStringLiteral("stream_pipeline_restart"), restartedOk && readyAfter && (bytesAfter > bytesBefore),
                  QStringLiteral("encoder=%1 ready=%2 bytes %3 -> %4").arg(restartedOk).arg(readyAfter).arg(bytesBefore).arg(bytesAfter));
    }

    process.stopBlocking();
}

namespace
{
constexpr int PACER_TEST_MS = 1000;
constexpr int PACER_FPS = 30;
constexpr int PACER_RATE_TOLERANCE = 5;
constexpr int PACER_TEST_WIDTH = 64;
constexpr int PACER_TEST_HEIGHT = 32;
constexpr int I420_WHITE_Y = 235;
constexpr int I420_BLACK_Y = 16;
constexpr int I420_NEUTRAL_UV = 128;
constexpr int I420_RED_Y = 82;
constexpr int I420_RED_U = 90;
constexpr int I420_RED_V = 240;
constexpr int I420_TOLERANCE = 2;
constexpr int RGBA_BYTES = 4;
constexpr unsigned char RGB_FULL = 255;

// Counts frames and remembers distinct frame objects. The pacer's thread can tick before the
// test pushes its frame, and then sends its black "until the first capture" frame first: that
// leading placeholder is counted apart, so it doesn't make the check flaky.
class CountingSink : public IStreamFrameSink
{
public:
    virtual void pushFrame(StreamFramePtr frame) override
    {
        std::lock_guard<std::mutex> lock(mutex);
        ++count;
        if((frame) && (frame.get() != last))
        {
            if((distinct == 0) && isBlackPlaceholder(*frame))
                ++placeholders;
            else
                ++distinct;
        }
        last = frame.get();
    }
    std::mutex mutex;
    int count = 0;
    int distinct = 0;       // captured frames, after any leading placeholder
    int placeholders = 0;
    const StreamFrame* last = nullptr;

private:
    static bool isBlackPlaceholder(const StreamFrame& frame)
    {
        const StreamFramePtr black = StreamFramePacer::makeBlackFrame(frame.size, frame.format);
        return (black) && (black->data == frame.data);
    }
};

StreamFrame solidRgba(const QSize& size, unsigned char r, unsigned char g, unsigned char b)
{
    StreamFrame frame;
    frame.size = size;
    frame.stride = size.width() * RGBA_BYTES;
    frame.format = StreamPixelFormat_RGBA8;
    frame.data.resize(static_cast<qsizetype>(frame.stride) * size.height());
    for(qsizetype i = 0; i < frame.data.size(); i += RGBA_BYTES)
    {
        frame.data[i] = static_cast<char>(r);
        frame.data[i + 1] = static_cast<char>(g);
        frame.data[i + 2] = static_cast<char>(b);
        frame.data[i + 3] = static_cast<char>(RGB_FULL);
    }
    return frame;
}

bool isNear(int value, int expected)
{
    return qAbs(value - expected) <= I420_TOLERANCE;
}

void runEventLoop(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}
}

void SmokeTestRunner::checkStreamPacer()
{
    const QSize size(PACER_TEST_WIDTH, PACER_TEST_HEIGHT);
    const qsizetype lumaBytes = static_cast<qsizetype>(size.width()) * size.height();
    const qsizetype chromaBytes = lumaBytes / RGBA_BYTES;

    auto sample = [&](unsigned char r, unsigned char g, unsigned char b, int* y, int* u, int* v) {
        StreamFramePtr i420 = StreamFramePacer::convertToI420(solidRgba(size, r, g, b), size);
        if(!i420 || (i420->data.size() != lumaBytes + 2 * chromaBytes))
            return false;
        *y = static_cast<unsigned char>(i420->data.at(0));
        *u = static_cast<unsigned char>(i420->data.at(lumaBytes));
        *v = static_cast<unsigned char>(i420->data.at(lumaBytes + chromaBytes));
        return true;
    };

    int y = 0, u = 0, v = 0;
    const bool white = sample(RGB_FULL, RGB_FULL, RGB_FULL, &y, &u, &v) && isNear(y, I420_WHITE_Y) && isNear(u, I420_NEUTRAL_UV) && isNear(v, I420_NEUTRAL_UV);
    const QString whiteDetail = QStringLiteral("white %1/%2/%3").arg(y).arg(u).arg(v);
    const bool black = sample(0, 0, 0, &y, &u, &v) && isNear(y, I420_BLACK_Y) && isNear(u, I420_NEUTRAL_UV) && isNear(v, I420_NEUTRAL_UV);
    const QString blackDetail = QStringLiteral("black %1/%2/%3").arg(y).arg(u).arg(v);
    const bool red = sample(RGB_FULL, 0, 0, &y, &u, &v) && isNear(y, I420_RED_Y) && isNear(u, I420_RED_U) && isNear(v, I420_RED_V);
    const QString redDetail = QStringLiteral("red %1/%2/%3").arg(y).arg(u).arg(v);
    addResult(QStringLiteral("stream_pacer_convert"), white && black && red, whiteDetail + QStringLiteral(", ") + blackDetail + QStringLiteral(", ") + redDetail);

    // Steady rate, repeating one captured frame
    CountingSink sink;
    StreamFramePacer pacer;
    pacer.start(size, PACER_FPS, &sink, false);
    pacer.pushFrame(std::make_shared<StreamFrame>(solidRgba(size, RGB_FULL, 0, 0)));
    runEventLoop(PACER_TEST_MS);
    pacer.stop();

    int count = 0;
    int distinct = 0;
    int placeholders = 0;
    {
        std::lock_guard<std::mutex> lock(sink.mutex);
        count = sink.count;
        distinct = sink.distinct;
        placeholders = sink.placeholders;
    }
    addResult(QStringLiteral("stream_pacer_rate"), qAbs(count - PACER_FPS) <= PACER_RATE_TOLERANCE,
              QStringLiteral("%1 frames in %2 ms").arg(count).arg(PACER_TEST_MS));
    // One captured frame, repeated; at most one black placeholder before it (a race with the pacer's first tick)
    addResult(QStringLiteral("stream_pacer_repeat"), (distinct == 1) && (placeholders <= 1) && (pacer.framesRepeated() > 0),
              QStringLiteral("distinct=%1 placeholders=%2 repeated=%3").arg(distinct).arg(placeholders).arg(pacer.framesRepeated()));
}

namespace
{
constexpr int CAPTURE_SOURCE_WIDTH = 64;
constexpr int CAPTURE_SOURCE_HEIGHT = 32;
constexpr int CAPTURE_DOWNSCALE = 2;
constexpr int CAPTURE_TEST_FPS = 30;
constexpr int CAPTURE_CHANNEL_HIGH = 200;
constexpr int CAPTURE_CHANNEL_LOW = 50;

// Keeps the last frame pushed.
class LastFrameSink : public IStreamFrameSink
{
public:
    virtual void pushFrame(StreamFramePtr frame) override { last = frame; ++count; }
    StreamFramePtr last;
    int count = 0;
};

bool isRed(const uchar* p) { return (p[0] > CAPTURE_CHANNEL_HIGH) && (p[1] < CAPTURE_CHANNEL_LOW) && (p[2] < CAPTURE_CHANNEL_LOW); }
bool isBlue(const uchar* p) { return (p[0] < CAPTURE_CHANNEL_LOW) && (p[1] < CAPTURE_CHANNEL_LOW) && (p[2] > CAPTURE_CHANNEL_HIGH); }
}

// GPU capture path of the player window (blit, PBO readback, fence) on an offscreen context.
void SmokeTestRunner::checkStreamCapture()
{
    if(_skipOpenGL)
    {
        addSkipped(QStringLiteral("stream_capture_gl"), QStringLiteral("OpenGL checks skipped"));
        return;
    }

    QOpenGLContext context;
    if(!context.create())
    {
        addSkipped(QStringLiteral("stream_capture_gl"), QStringLiteral("no OpenGL context available"));
        return;
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if(!context.makeCurrent(&surface))
    {
        addSkipped(QStringLiteral("stream_capture_gl"), QStringLiteral("cannot make the OpenGL context current"));
        return;
    }

    const QSize sourceSize(CAPTURE_SOURCE_WIDTH, CAPTURE_SOURCE_HEIGHT);
    QOpenGLFramebufferObject source(sourceSize);
    QOpenGLFunctions* gl = context.functions();
    source.bind();
    gl->glViewport(0, 0, sourceSize.width(), sourceSize.height());
    gl->glEnable(GL_SCISSOR_TEST);
    // OpenGL rows start at the bottom: the top half of the picture is y >= height/2.
    gl->glScissor(0, sourceSize.height() / 2, sourceSize.width(), sourceSize.height() / 2);
    gl->glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    gl->glScissor(0, 0, sourceSize.width(), sourceSize.height() / 2);
    gl->glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    gl->glClear(GL_COLOR_BUFFER_BIT);

    auto runCapture = [&](const QSize& outputSize, QString* detail) {
        LastFrameSink sink;
        StreamCaptureGL capture;
        capture.configure(outputSize, CAPTURE_TEST_FPS, &sink);
        capture.setActive(true);
        const StreamCaptureGL::CaptureResult result = capture.captureGL(source.handle(), sourceSize);
        const bool scissorKept = gl->glIsEnabled(GL_SCISSOR_TEST);
        gl->glFinish();
        capture.collectGL();
        capture.cleanupGL();

        if(result == StreamCaptureGL::CaptureResult_Unsupported)
        {
            *detail = capture.errorMessage();
            return -1;
        }

        bool ok = (result == StreamCaptureGL::CaptureResult_Captured) && scissorKept && (sink.count == 1) && sink.last &&
                  (sink.last->size == outputSize) && (sink.last->format == StreamPixelFormat_RGBA8);
        if(ok)
        {
            const uchar* pixels = reinterpret_cast<const uchar*>(sink.last->data.constData());
            const uchar* topRow = pixels;
            const uchar* bottomRow = pixels + static_cast<qsizetype>(outputSize.height() - 1) * sink.last->stride;
            ok = isRed(topRow) && isBlue(bottomRow);
            *detail = QStringLiteral("%1x%2 top=%3,%4,%5 bottom=%6,%7,%8").arg(outputSize.width()).arg(outputSize.height())
                          .arg(topRow[0]).arg(topRow[1]).arg(topRow[2]).arg(bottomRow[0]).arg(bottomRow[1]).arg(bottomRow[2]);
        }
        else
        {
            *detail = QStringLiteral("result=%1 frames=%2 scissorKept=%3").arg(result).arg(sink.count).arg(scissorKept);
        }
        return ok ? 1 : 0;
    };

    QString fullDetail;
    QString scaledDetail;
    const int full = runCapture(sourceSize, &fullDetail);
    const int scaled = (full < 0) ? -1 : runCapture(sourceSize / CAPTURE_DOWNSCALE, &scaledDetail);
    gl->glDisable(GL_SCISSOR_TEST);
    source.release();
    context.doneCurrent();

    if(full < 0)
        addSkipped(QStringLiteral("stream_capture_gl"), fullDetail);
    else
        addResult(QStringLiteral("stream_capture_gl"), (full == 1) && (scaled == 1), fullDetail + QStringLiteral("; ") + scaledDetail);
}

// QR code of the viewer address
void SmokeTestRunner::checkStreamQrCode()
{
    const int moduleSize = 4;
    const QString url = QString::fromLatin1(TEST_VIEWER_URL);
    const int modules = ShareQrCode::moduleCount(url);
    const QImage image = ShareQrCode::render(url, moduleSize);
    const int quiet = ShareQrCode::QUIET_ZONE_MODULES * moduleSize;
    const int expectedSide = (modules + 2 * ShareQrCode::QUIET_ZONE_MODULES) * moduleSize;

    bool ok = (modules > 0) && !image.isNull() && (image.width() == expectedSide) && (image.height() == expectedSide);
    if(ok)
    {
        const QRgb white = qRgb(255, 255, 255);
        const QRgb black = qRgb(0, 0, 0);
        const int last = quiet + (modules - 1) * moduleSize;
        // Quiet zone is light; the three finder patterns' outer corners are dark.
        ok = (image.pixel(0, 0) == white) && (image.pixel(quiet - 1, quiet - 1) == white) &&
             (image.pixel(quiet, quiet) == black) && (image.pixel(last, quiet) == black) && (image.pixel(quiet, last) == black);
    }
    addResult(QStringLiteral("stream_qr_code"), ok, QStringLiteral("%1 modules, %2 px").arg(modules).arg(image.width()));
}

namespace
{
const char* const DIAG_ENV = "DMH_STREAM_DIAG";
const char* const DIAG_PACER_ONLY = "pacer";       // DMH_STREAM_DIAG=pacer runs only the pacer load test
constexpr int DIAG_WIDTH = 1920;
constexpr int DIAG_HEIGHT = 1080;
constexpr int DIAG_BITRATE_KBPS = StreamEncoderSettings::DEFAULT_BITRATE_1080P_KBPS;
constexpr int DIAG_SECONDS = 10;
constexpr int DIAG_FRAME_CYCLE = 30;
constexpr int DIAG_NOISE_SIZE = 480;
constexpr int DIAG_BIG_BUFFER_BYTES = 8 * 1024 * 1024;
constexpr int DIAG_RECEIVER_BUFFER_BYTES = 32 * 1024 * 1024;

const char* const DIAG_PRESETS[] = { "ultrafast", "superfast", "veryfast", "faster", "fast", "medium" };

// CPU time used by this process so far (all threads), in milliseconds.
qint64 processCpuMs()
{
#if defined(Q_OS_WIN)
    FILETIME creation, exitTime, kernel, user;
    if(!GetProcessTimes(GetCurrentProcess(), &creation, &exitTime, &kernel, &user))
        return 0;
    const auto toMs = [](const FILETIME& time) {
        return static_cast<qint64>((static_cast<quint64>(time.dwHighDateTime) << 32) | time.dwLowDateTime) / 10000;
    };
    return toMs(kernel) + toMs(user);
#else
    struct rusage usage;
    if(getrusage(RUSAGE_SELF, &usage) != 0)
        return 0;
    return (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000 + (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1000;
#endif
}

QStringList* g_diagLines = nullptr;
QStringList* g_diagEncoderLines = nullptr;
QtMessageHandler g_previousHandler = nullptr;

void diagMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if(g_diagLines && message.contains(QStringLiteral("[MediaMTX]")) &&
       (message.contains(QStringLiteral(" WAR ")) || message.contains(QStringLiteral(" ERR "))))
        g_diagLines->append(message);
    if(g_diagEncoderLines && message.contains(QStringLiteral("[x264]")) &&
       (message.contains(QStringLiteral("PSNR Mean")) || message.contains(QStringLiteral("SSIM Mean"))))
        g_diagEncoderLines->append(message);
    if(g_previousHandler)
        g_previousHandler(type, context, message);
}

// Moving bar, clock text and a moving block of noise: motion and detail like an animated map.
QList<StreamFramePtr> makeDiagFrames(const QSize& size)
{
    QList<StreamFramePtr> frames;
    for(int i = 0; i < DIAG_FRAME_CYCLE; ++i)
    {
        StreamFramePtr base = StreamFramePacer::makeTestPattern(size, static_cast<quint64>(i) * 4, i * 33);
        std::shared_ptr<StreamFrame> frame = std::make_shared<StreamFrame>(*base);
        char* luma = frame->data.data();
        const int left = (i * 40) % (size.width() - DIAG_NOISE_SIZE);
        for(int y = 0; y < DIAG_NOISE_SIZE; ++y)
            for(int x = 0; x < DIAG_NOISE_SIZE; ++x)
                luma[(y + 100) * size.width() + left + x] = static_cast<char>(16 + ((x * 7919 + y * 104729 + i * 31337) % 219));
        frames.append(frame);
    }
    return frames;
}

void pushFrameCycle(StreamEncoderVlc& encoder, const QList<StreamFramePtr>& frames, int seconds, std::function<void()> poll)
{
    QElapsedTimer elapsed;
    elapsed.start();
    int index = 0;
    const int intervalMs = MS_PER_SECOND / StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND;
    while(elapsed.elapsed() < seconds * MS_PER_SECOND)
    {
        encoder.pushFrame(frames.at(index++ % frames.count()));
        QEventLoop loop;
        QTimer::singleShot(intervalMs, &loop, &QEventLoop::quit);
        loop.exec();
        if(poll)
            poll();
    }
}
}

// Optional diagnostics (DMH_STREAM_DIAG=1): keyframe rate and MediaMTX input losses at 1080p.
void SmokeTestRunner::checkStreamDiagnostics()
{
    if((!qEnvironmentVariableIsSet(DIAG_ENV)) || (qEnvironmentVariable(DIAG_ENV) == QLatin1String(DIAG_PACER_ONLY)))
        return;

    const QSize size(DIAG_WIDTH, DIAG_HEIGHT);
    const QList<StreamFramePtr> frames = makeDiagFrames(size);
    StreamEncoderSettings settings;
    settings.frameSize = size;
    settings.bitrateKbps = DIAG_BITRATE_KBPS;
    settings.inputFormat = StreamPixelFormat_I420;

    // A) Keyframes and burst sizes, received directly with a large socket buffer
    {
        QUdpSocket receiver;
        receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0);
        receiver.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, DIAG_RECEIVER_BUFFER_BYTES);
        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = receiver.localPort();

        StreamEncoderVlc encoder;
        encoder.start(settings, target);
        QByteArray received;
        int datagrams = 0;
        pushFrameCycle(encoder, frames, DIAG_SECONDS, [&]() {
            while(receiver.hasPendingDatagrams())
            {
                QByteArray datagram(static_cast<int>(receiver.pendingDatagramSize()), '\0');
                receiver.readDatagram(datagram.data(), datagram.size());
                received.append(datagram);
                ++datagrams;
            }
        });
        encoder.stopBlocking();

        const int sps = received.count(QByteArray::fromHex("00000167")) ;
        addResult(QStringLiteral("stream_diag_keyframes"), true,
                  QStringLiteral("%1 s at 1080p: %2 SPS/keyframes, %3 datagrams, %4 kbit/s, dropped by encoder %5")
                      .arg(DIAG_SECONDS).arg(sps).arg(datagrams).arg(received.size() * 8 / 1000 / DIAG_SECONDS).arg(encoder.droppedFrameCount()));
    }

    // C) Quality and CPU per x264 speed preset at the default 1080p rate
    for(const char* preset : DIAG_PRESETS)
    {
        QUdpSocket receiver;
        receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0);
        receiver.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, DIAG_RECEIVER_BUFFER_BYTES);
        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = receiver.localPort();

        StreamEncoderSettings presetSettings = settings;
        presetSettings.speedPreset = QString::fromLatin1(preset);
        presetSettings.reportQuality = true;

        QStringList qualityLines;
        g_diagEncoderLines = &qualityLines;
        g_previousHandler = qInstallMessageHandler(diagMessageHandler);

        const qint64 cpuBefore = processCpuMs();
        StreamEncoderVlc encoder;
        encoder.start(presetSettings, target);
        pushFrameCycle(encoder, frames, DIAG_SECONDS, [&]() {
            while(receiver.hasPendingDatagrams())
                receiver.readDatagram(nullptr, 0);
        });
        const quint64 dropped = encoder.droppedFrameCount();
        encoder.stopBlocking();
        const qint64 cpuMs = processCpuMs() - cpuBefore;

        qInstallMessageHandler(g_previousHandler);
        g_diagEncoderLines = nullptr;

        QStringList quality;
        for(const QString& line : qualityLines)
            quality.append(line.section(QStringLiteral("[x264] "), 1).trimmed());
        addResult(QStringLiteral("stream_diag_preset_%1").arg(QString::fromLatin1(preset)), true,
                  QStringLiteral("CPU %1 %% of one core, dropped %2; %3")
                      .arg(cpuMs / (DIAG_SECONDS * MS_PER_SECOND / 100)).arg(dropped).arg(quality.join(QStringLiteral("; "))));
    }

    // B) Into MediaMTX with the default and with a large UDP buffer
    const QString binary = MediaMtxProcess::defaultBinaryPath();
    if(!QFile::exists(binary))
        return;

    for(int bufferBytes : { 0, MediaMtxConfig::DEFAULT_UDP_READ_BUFFER_BYTES, DIAG_BIG_BUFFER_BYTES })
    {
        QStringList warnings;
        g_diagLines = &warnings;
        g_previousHandler = qInstallMessageHandler(diagMessageHandler);

        QTemporaryDir dir;
        MediaMtxProcess process;
        process.setRuntimeDirectory(dir.filePath(QStringLiteral("diag")));
        MediaMtxConfigSettings mtx = MediaMtxConfig::defaultSettings();
        mtx.bindAddress = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        mtx.lanAddress = mtx.bindAddress;
        mtx.httpPort = MediaMtxProcess::findFreeLocalPort(false);
        mtx.icePort = findFreeIcePort();
        mtx.udpReadBufferBytes = bufferBytes;
        process.start(mtx);
        waitForProcess(process, REAL_WAIT_MS);

        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = process.settings().sourcePort;
        StreamEncoderVlc encoder;
        encoder.start(settings, target);
        pushFrameCycle(encoder, frames, DIAG_SECONDS, std::function<void()>());

        QJsonObject pathInfo;
        QEventLoop loop;
        process.apiClient()->getPath(mtx.pathName, [&](bool, const QJsonObject& path) { pathInfo = path; loop.quit(); });
        QTimer::singleShot(FAKE_WAIT_MS, &loop, &QEventLoop::quit);
        loop.exec();

        encoder.stopBlocking();
        process.stopBlocking();
        qInstallMessageHandler(g_previousHandler);
        g_diagLines = nullptr;

        QStringList counters;
        for(auto it = pathInfo.constBegin(); it != pathInfo.constEnd(); ++it)
        {
            if(it.value().isDouble())
                counters.append(it.key() + QLatin1Char('=') + QString::number(it.value().toDouble(), 'f', 0));
        }
        addResult(QStringLiteral("stream_diag_mediamtx_buffer_%1").arg(bufferBytes), true,
                  QStringLiteral("warnings=%1 [%2] counters: %3").arg(warnings.count())
                      .arg(warnings.mid(0, 3).join(QStringLiteral(" | "))).arg(counters.join(QLatin1Char(' '))));
    }
}

namespace
{
const char* const DIAG_VIDEO_ENV = "DMH_STREAM_DIAG_VIDEO";
constexpr int DIAG_CONVERT_ROUNDS = 30;
constexpr int DIAG_VIDEO_SECONDS = 20;
constexpr int DIAG_VIDEO_TIMEOUT_MS = 120000;
constexpr int READ_WAIT_MS_DIAG = 50;
const char* const DIAG_VIDEO_PRESETS[] = { "veryfast", "faster" };

struct DiagVideoRun
{
    std::mutex mutex;
    std::condition_variable condition;
    bool finished = false;
};

void diagVideoStateChanged(void* opaque, libvlc_state_t state)
{
    DiagVideoRun* run = static_cast<DiagVideoRun*>(opaque);
    if((state == libvlc_Stopped) || (state == libvlc_Error))
    {
        std::lock_guard<std::mutex> lock(run->mutex);
        run->finished = true;
        run->condition.notify_all();
    }
}
}

// Optional diagnostics: Debug/Release cost of the CPU colour conversion, and
// whether x264 keeps up with real animated-map content (DMH_STREAM_DIAG_VIDEO=<file>).
void SmokeTestRunner::checkStreamThroughput()
{
    if((!qEnvironmentVariableIsSet(DIAG_ENV)) || (qEnvironmentVariable(DIAG_ENV) == QLatin1String(DIAG_PACER_ONLY)))
        return;

    // D) RGBA -> I420 at 1080p on the pacer's code path
    {
        const QSize size(DIAG_WIDTH, DIAG_HEIGHT);
        const StreamFrame rgba = solidRgba(size, RGB_FULL / 2, RGB_FULL / 3, RGB_FULL / 4);
        QElapsedTimer timer;
        timer.start();
        for(int i = 0; i < DIAG_CONVERT_ROUNDS; ++i)
            StreamFramePacer::convertToI420(rgba, size);
        const double msPerFrame = static_cast<double>(timer.elapsed()) / DIAG_CONVERT_ROUNDS;
#ifdef QT_DEBUG
        const QString build = QStringLiteral("Debug");
#else
        const QString build = QStringLiteral("Release");
#endif
        addResult(QStringLiteral("stream_diag_convert_1080p"), true,
                  QStringLiteral("%1 build: %2 ms per frame (budget at 30 fps: 33 ms)").arg(build).arg(msPerFrame, 0, 'f', 1));
    }

    // E) Real content: transcode a video file with the stream's encoder settings, as fast as possible
    const QString video = qEnvironmentVariable(DIAG_VIDEO_ENV);
    if(video.isEmpty() || !QFile::exists(video))
        return;

    const char* args[] = { "--no-reset-plugins-cache", "--plugins-cache", "--ignore-config", "--no-audio", "--verbose=1" };
    libvlc_instance_t* instance = libvlc_new(sizeof(args) / sizeof(*args), args);
    if(!instance)
    {
        addResult(QStringLiteral("stream_diag_video"), false, QStringLiteral("libvlc_new failed"));
        return;
    }

    for(const char* preset : DIAG_VIDEO_PRESETS)
    {
        QUdpSocket receiver;
        receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0);
        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = receiver.localPort();
        StreamEncoderSettings settings;
        settings.frameSize = QSize(DIAG_WIDTH, DIAG_HEIGHT);
        settings.speedPreset = QString::fromLatin1(preset);
        const QByteArray sout = QByteArray(":sout=") + StreamEncoderVlc::buildSoutChain(settings, target, QStringLiteral("x264")).toUtf8();
        const QByteArray stop = QByteArray(":stop-time=") + QByteArray::number(DIAG_VIDEO_SECONDS);

        libvlc_media_t* media = libvlc_media_new_path(QDir::toNativeSeparators(video).toUtf8().constData());
        libvlc_media_add_option(media, sout.constData());
        libvlc_media_add_option(media, stop.constData());
        libvlc_media_add_option(media, ":no-sout-all");
        libvlc_media_add_option(media, ":sout-keep");

        DiagVideoRun run;
        libvlc_media_player_cbs callbacks{};
        callbacks.on_state_changed = &diagVideoStateChanged;
        libvlc_media_player_t* player = libvlc_media_player_new_from_media(instance, media, &callbacks, &run);
        libvlc_media_release(media);

        const qint64 cpuBefore = processCpuMs();
        QElapsedTimer wall;
        wall.start();
        libvlc_media_player_play(player);
        while(wall.elapsed() < DIAG_VIDEO_TIMEOUT_MS)
        {
            {
                std::unique_lock<std::mutex> lock(run.mutex);
                if(run.condition.wait_for(lock, std::chrono::milliseconds(READ_WAIT_MS_DIAG), [&]() { return run.finished; }))
                    break;
            }
            while(receiver.hasPendingDatagrams())
                receiver.readDatagram(nullptr, 0);
            QCoreApplication::processEvents();
        }
        const qint64 wallMs = wall.elapsed();
        const qint64 cpuMs = processCpuMs() - cpuBefore;
        libvlc_media_player_stop_async(player);
        libvlc_media_player_release(player);

        // 20 s of 30 fps content: faster than real time means wall time below 20 s.
        addResult(QStringLiteral("stream_diag_video_%1").arg(QString::fromLatin1(preset)), true,
                  QStringLiteral("%1 s of %2 at 1080p took %3 s wall (%4x real time), CPU %5 cores on average")
                      .arg(DIAG_VIDEO_SECONDS).arg(QFileInfo(video).fileName())
                      .arg(wallMs / 1000.0, 0, 'f', 1).arg(DIAG_VIDEO_SECONDS * 1000.0 / qMax<qint64>(1, wallMs), 0, 'f', 2)
                      .arg(static_cast<double>(cpuMs) / qMax<qint64>(1, wallMs), 0, 'f', 1));
    }

    libvlc_release(instance);
}

namespace
{
constexpr int DIAG_PACER_SECONDS = 4;

// Records when each frame arrives and whether it is new.
class TimingSink : public IStreamFrameSink
{
public:
    virtual void pushFrame(StreamFramePtr frame) override
    {
        std::lock_guard<std::mutex> lock(mutex);
        const qint64 now = clock.elapsed();
        if(frame.get() != last)
        {
            ++distinct;
            if(lastNewMs >= 0)
                maxGapMs = qMax(maxGapMs, now - lastNewMs);
            lastNewMs = now;
        }
        last = frame.get();
        ++count;
    }
    std::mutex mutex;
    QElapsedTimer clock;
    const StreamFrame* last = nullptr;
    int count = 0;
    int distinct = 0;
    qint64 lastNewMs = -1;
    qint64 maxGapMs = 0;
};
}

// Optional: the pacer fed like the player window during a video map (a new 1080p RGBA frame every frame).
void SmokeTestRunner::checkStreamPacerLoad()
{
    if(!qEnvironmentVariableIsSet(DIAG_ENV))
        return;

    const QSize size(DIAG_WIDTH, DIAG_HEIGHT);
    QList<StreamFramePtr> inputs;
    for(int i = 0; i < 2; ++i)
        inputs.append(std::make_shared<StreamFrame>(solidRgba(size, static_cast<unsigned char>(i * RGB_FULL), 0, 0)));

    TimingSink sink;
    sink.clock.start();
    StreamFramePacer pacer;
    pacer.start(size, StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND, &sink, false);
    QElapsedTimer elapsed;
    elapsed.start();
    int index = 0;
    while(elapsed.elapsed() < DIAG_PACER_SECONDS * MS_PER_SECOND)
    {
        // A fresh frame object each time, as the capture produces.
        pacer.pushFrame(std::make_shared<StreamFrame>(*inputs.at(index++ % inputs.count())));
        runEventLoop(MS_PER_SECOND / StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND);
    }
    pacer.stop();


    // Pacer -> encoder at 1080p RGBA with moving content, as in production
    {
        QList<StreamFramePtr> moving;
        for(int i = 0; i < DIAG_FRAME_CYCLE; ++i)
            moving.append(StreamFramePacer::makeTestPattern(size, static_cast<quint64>(i) * 4, i * 33, StreamPixelFormat_RGBA8));

        QUdpSocket receiver;
        receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0);
        receiver.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption, DIAG_RECEIVER_BUFFER_BYTES);
        StreamPublishTarget target;
        target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
        target.port = receiver.localPort();
        StreamEncoderSettings encoderSettings;
        encoderSettings.frameSize = size;

        StreamEncoderVlc encoder;
        StreamFramePacer encoderPacer;
        encoder.start(encoderSettings, target);
        encoderPacer.start(size, encoderSettings.framesPerSecond, encoder.frameSink(), false, StreamPixelFormat_RGBA8);
        const qint64 cpuBefore = processCpuMs();
        qint64 bytes = 0;
        QElapsedTimer run;
        run.start();
        int index = 0;
        while(run.elapsed() < DIAG_SECONDS * MS_PER_SECOND)
        {
            encoderPacer.pushFrame(moving.at(index++ % moving.count()));
            runEventLoop(MS_PER_SECOND / encoderSettings.framesPerSecond);
            while(receiver.hasPendingDatagrams())
            {
                bytes += receiver.pendingDatagramSize();
                receiver.readDatagram(nullptr, 0);
            }
        }
        const qint64 cpuMs = processCpuMs() - cpuBefore;
        encoderPacer.stop();
        const quint64 dropped = encoder.droppedFrameCount();
        encoder.stopBlocking();
        addResult(QStringLiteral("stream_diag_rgba_1080p"), true,
                  QStringLiteral("%1 s: %2 kbit/s out, encoder dropped %3 frames, pacer sent %4, CPU %5 cores")
                      .arg(DIAG_SECONDS).arg(bytes * 8 / 1000 / DIAG_SECONDS).arg(dropped).arg(encoderPacer.framesSent())
                      .arg(static_cast<double>(cpuMs) / (DIAG_SECONDS * MS_PER_SECOND), 0, 'f', 1));
    }
    std::lock_guard<std::mutex> lock(sink.mutex);
    addResult(QStringLiteral("stream_diag_pacer_1080p"), true,
              QStringLiteral("%1 new frames/s pushed: %2 frames/s out, %3 distinct/s, longest gap between new frames %4 ms")
                  .arg(StreamEncoderSettings::DEFAULT_FRAMES_PER_SECOND)
                  .arg(sink.count / DIAG_PACER_SECONDS).arg(sink.distinct / DIAG_PACER_SECONDS).arg(sink.maxGapMs));
}

// The production input path: raw RGBA frames, converted to I420 by libvlc's swscale.
void SmokeTestRunner::checkStreamRgbaInput()
{
    QUdpSocket receiver;
    receiver.bind(QHostAddress(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS)), 0);
    StreamPublishTarget target;
    target.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    target.port = receiver.localPort();

    StreamEncoderSettings settings;
    settings.frameSize = QSize(TEST_FRAME_WIDTH, TEST_FRAME_HEIGHT);
    settings.bitrateKbps = TEST_BITRATE_KBPS;
    settings.inputFormat = StreamPixelFormat_RGBA8;
    settings.framesPerSecond = StreamEncoderSettings::HIGH_FRAMES_PER_SECOND;     // production default
    settings.keyframeIntervalFrames = settings.framesPerSecond * StreamEncoderSettings::DEFAULT_KEYFRAME_SECONDS;

    StreamEncoderVlc encoder;
    encoder.start(settings, target);
    bool started = false;
    bool finished = false;
    QString detail;
    QMetaObject::Connection startedConnection = QObject::connect(&encoder, &IStreamEncoder::started, [&](const QString& description) { started = true; finished = true; detail = description; });
    QMetaObject::Connection failedConnection = QObject::connect(&encoder, &IStreamEncoder::failed, [&](const QString& message) { finished = true; detail = message; });

    QByteArray received;
    QElapsedTimer elapsed;
    elapsed.start();
    quint64 index = 0;
    while(elapsed.elapsed() < TEST_ENCODER_START_MS + TEST_ENCODE_MS)
    {
        encoder.pushFrame(StreamFramePacer::makeTestPattern(settings.frameSize, index++, elapsed.elapsed(), StreamPixelFormat_RGBA8));
        runEventLoop(MS_PER_SECOND / settings.framesPerSecond);
        while(receiver.hasPendingDatagrams())
        {
            QByteArray datagram(static_cast<int>(receiver.pendingDatagramSize()), '\0');
            receiver.readDatagram(datagram.data(), datagram.size());
            received.append(datagram);
        }
        if((finished && !started) || (started && received.contains(QByteArray::fromHex("00000165")) && (elapsed.elapsed() > TEST_ENCODE_MS)))
            break;
    }
    QObject::disconnect(startedConnection);
    QObject::disconnect(failedConnection);
    encoder.stopBlocking();

    const bool hasSps = received.contains(QByteArray::fromHex("00000167"));
    const bool hasIdr = received.contains(QByteArray::fromHex("00000165"));
    addResult(QStringLiteral("stream_vlc_rgba_input"), started && hasSps && hasIdr,
              QStringLiteral("started=%1 bytes=%2 sps=%3 idr=%4 (%5)").arg(started).arg(received.size()).arg(hasSps).arg(hasIdr).arg(detail));
}