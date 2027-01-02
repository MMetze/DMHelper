#ifndef MEDIAMTXPROCESS_H
#define MEDIAMTXPROCESS_H

#include "mediamtxconfig.h"
#include <QObject>
#include <QStringList>
#include <functional>

class QProcess;
class QTimer;
class MediaMtxApiClient;

// Seam around the operating-system process so the state machine can be tested
// with a fake. Implementations emit the signals on the owning thread.
class IMediaMtxProcessRunner : public QObject
{
    Q_OBJECT
public:
    explicit IMediaMtxProcessRunner(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~IMediaMtxProcessRunner() = default;

    virtual void start(const QString& program, const QStringList& arguments) = 0;
    virtual void requestStop() = 0;        // polite stop (SIGTERM; a hard kill on Windows)
    virtual void kill() = 0;
    virtual bool isRunning() const = 0;
    virtual qint64 processId() const = 0;
    virtual bool waitForFinished(int msecs) = 0;   // shutdown path only

signals:
    void started();
    void finished(int exitCode, bool crashed);
    void failedToStart(const QString& message);
    void outputLine(const QString& line);
};

// QProcess-backed runner.
class MediaMtxQProcessRunner : public IMediaMtxProcessRunner
{
    Q_OBJECT
public:
    explicit MediaMtxQProcessRunner(QObject* parent = nullptr);
    virtual ~MediaMtxQProcessRunner() override;

    virtual void start(const QString& program, const QStringList& arguments) override;
    virtual void requestStop() override;
    virtual void kill() override;
    virtual bool isRunning() const override;
    virtual qint64 processId() const override;
    virtual bool waitForFinished(int msecs) override;

private:
    void readOutput();

    QProcess* _process;
    QByteArray _pending;
};

enum MediaMtxState
{
    MediaMtxState_Stopped = 0,
    MediaMtxState_Starting,
    MediaMtxState_Ready,
    MediaMtxState_Stopping,
    MediaMtxState_Error
};

// Manages the MediaMTX sidecar: stale-instance cleanup, port checks, config,
// start, readiness, crash detection and stop.
class MediaMtxProcess : public QObject
{
    Q_OBJECT
public:
    using PortAvailableFunction = std::function<bool(quint16 port, bool udp)>;
    using ProcessPathFunction = std::function<QString(qint64 pid)>;
    using ProcessKillFunction = std::function<bool(qint64 pid)>;
    using ReadinessProbeFunction = std::function<void(std::function<void(bool ok)>)>;

    // Takes ownership of runner; nullptr creates a QProcess runner.
    explicit MediaMtxProcess(IMediaMtxProcessRunner* runner = nullptr, QObject* parent = nullptr);
    virtual ~MediaMtxProcess() override;

    // Platform location of the bundled binary next to the application.
    static QString defaultBinaryPath();
    // AppDataLocation/mediamtx
    static QString defaultRuntimeDirectory();

    void setBinaryPath(const QString& binaryPath);
    QString binaryPath() const;
    void setRuntimeDirectory(const QString& directory);
    QString configFilePath() const;
    QString pidFilePath() const;

    // Test seams; defaults use the real system.
    void setPortAvailableFunction(PortAvailableFunction function);
    void setProcessPathFunction(ProcessPathFunction function);
    void setProcessKillFunction(ProcessKillFunction function);
    void setReadinessProbeFunction(ReadinessProbeFunction function);
    void setTimings(int readinessIntervalMs, int readinessTimeoutMs, int stopGraceMs);

    // Starts MediaMTX. apiPort and sourcePort of settings are filled in with free
    // local ports when zero. Returns false (and emits error) if it could not start.
    bool start(const MediaMtxConfigSettings& settings);
    // Asynchronous stop; emits stopped().
    void stop();
    // Bounded synchronous stop for application exit. Ends Stopped only if the process really ended; a process that
    // survives the kill leaves the Error state (and its PID file, so the next start tries again). Once reported stuck,
    // it is only killed again, without waiting.
    void stopBlocking();

    MediaMtxState state() const;
    QString errorMessage() const;
    const MediaMtxConfigSettings& settings() const;
    MediaMtxApiClient* apiClient() const;

    // Kills a leftover MediaMTX from a previous crash, but only when the recorded
    // PID still belongs to our binary. Returns true if one was killed.
    bool cleanupStaleInstance();

    static quint16 findFreeLocalPort(bool udp);
    static bool isPortAvailable(quint16 port, bool udp);
    static QString processExecutablePath(qint64 pid);
    static bool killProcess(qint64 pid);

signals:
    void stateChanged(MediaMtxState state);
    void ready();
    void error(const QString& message);
    void stopped();

private slots:
    void handleStarted();
    void handleFinished(int exitCode, bool crashed);
    void handleFailedToStart(const QString& message);
    void handleOutputLine(const QString& line);
    void pollReadiness();

private:
    void setState(MediaMtxState state);
    void fail(const QString& message);
    void reportSurvivedStop();
    void writePidFile();
    void removePidFile();

    IMediaMtxProcessRunner* _runner;
    MediaMtxApiClient* _apiClient;
    QTimer* _readinessTimer;
    QTimer* _stopTimer;
    MediaMtxState _state;
    MediaMtxConfigSettings _settings;
    QString _binaryPath;
    QString _runtimeDirectory;
    QString _errorMessage;
    qint64 _readinessStartMs;
    bool _probeInFlight;
    int _readinessIntervalMs;
    int _readinessTimeoutMs;
    int _stopGraceMs;
    bool _stopKilled;       // stop(): the grace time ran out and the process was killed
    bool _survivedStop;     // reported as stuck (reportSurvivedStop) and not ended since
    PortAvailableFunction _portAvailable;
    ProcessPathFunction _processPath;
    ProcessKillFunction _processKill;
    ReadinessProbeFunction _readinessProbe;
};

#endif // MEDIAMTXPROCESS_H
