#include "mediamtxprocess.h"
#include "mediamtxapiclient.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QProcess>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTimer>
#include <QUdpSocket>
#include <QDebug>

#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(Q_OS_MAC)
#include <libproc.h>
#include <signal.h>
#else
#include <signal.h>
#endif

namespace
{
constexpr int DEFAULT_READINESS_INTERVAL_MS = 200;
constexpr int DEFAULT_READINESS_TIMEOUT_MS = 10000;
constexpr int DEFAULT_STOP_GRACE_MS = 2000;
constexpr int MS_PER_SECOND = 1000;
constexpr int LOCAL_PORT_ATTEMPTS = 5;

const char* const RUNTIME_SUBDIRECTORY = "mediamtx";
const char* const CONFIG_FILE_NAME = "mediamtx.yml";
const char* const PID_FILE_NAME = "mediamtx.pid";
const char* const OPTIONS_LOCATION = "Options › Network sharing";

bool samePath(const QString& a, const QString& b)
{
    if(a.isEmpty() || b.isEmpty())
        return false;

    const QString canonicalA = QFileInfo(a).canonicalFilePath();
    const QString canonicalB = QFileInfo(b).canonicalFilePath();
    if(canonicalA.isEmpty() || canonicalB.isEmpty())
        return false;

#if defined(Q_OS_WIN) || defined(Q_OS_MAC)
    return canonicalA.compare(canonicalB, Qt::CaseInsensitive) == 0;
#else
    return canonicalA == canonicalB;
#endif
}

// QProcess on Windows starts the child with handle inheritance on, so the child would also get copies of this
// program's own standard handles. A MediaMTX that outlives DMHelper (a kill that doesn't take) then keeps those open:
// when DMHelper runs under ctest they are ctest's pipes, and ctest waits for them to close. MediaMTX's own output
// goes through the separate pipes QProcess makes for it, so it never needs ours. While this object lives, this
// program's standard handles are not inheritable; they are set back as they were afterwards, so a child started later
// for another purpose still gets them.
class StandardHandleInheritanceBlock
{
public:
    StandardHandleInheritanceBlock()
    {
#if defined(Q_OS_WIN)
        const DWORD standardHandles[STANDARD_HANDLE_COUNT] = { STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE };
        for(int i = 0; i < STANDARD_HANDLE_COUNT; ++i)
        {
            HANDLE handle = GetStdHandle(standardHandles[i]);
            DWORD flags = 0;
            if((handle != nullptr) && (handle != INVALID_HANDLE_VALUE) && (GetHandleInformation(handle, &flags)) &&
               ((flags & HANDLE_FLAG_INHERIT) != 0) && (SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0)))
                _inheritedHandles[i] = handle;
        }
#endif
    }

    ~StandardHandleInheritanceBlock()
    {
#if defined(Q_OS_WIN)
        for(HANDLE handle : _inheritedHandles)
        {
            if(handle != nullptr)
                SetHandleInformation(handle, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        }
#endif
    }

    StandardHandleInheritanceBlock(const StandardHandleInheritanceBlock&) = delete;
    StandardHandleInheritanceBlock& operator=(const StandardHandleInheritanceBlock&) = delete;

private:
#if defined(Q_OS_WIN)
    static constexpr int STANDARD_HANDLE_COUNT = 3;     // input, output, error
    HANDLE _inheritedHandles[STANDARD_HANDLE_COUNT] = { nullptr, nullptr, nullptr };    // the ones that were inheritable
#endif
};
}

// ---------------------------------------------------------------------------
// MediaMtxQProcessRunner
// ---------------------------------------------------------------------------

MediaMtxQProcessRunner::MediaMtxQProcessRunner(QObject* parent) :
    IMediaMtxProcessRunner(parent),
    _process(new QProcess(this)),
    _pending()
{
    _process->setProcessChannelMode(QProcess::MergedChannels);
    connect(_process, &QProcess::started, this, &MediaMtxQProcessRunner::started);
    connect(_process, &QProcess::readyReadStandardOutput, this, &MediaMtxQProcessRunner::readOutput);
    connect(_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        readOutput();
        if(!_pending.isEmpty())
        {
            emit outputLine(QString::fromUtf8(_pending).trimmed());
            _pending.clear();
        }
        emit finished(exitCode, status == QProcess::CrashExit);
    });
    connect(_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError processError) {
        if(processError == QProcess::FailedToStart)
            emit failedToStart(_process->errorString());
    });
}

MediaMtxQProcessRunner::~MediaMtxQProcessRunner()
{
    if(_process->state() != QProcess::NotRunning)
    {
        _process->kill();
        if(!_process->waitForFinished(DEFAULT_STOP_GRACE_MS))
        {
            // Stuck in the system (see MediaMtxProcess::reportSurvivedStop): QProcess's own destructor would wait for
            // it again, a long time. It is left to the system instead, with the process.
            qWarning() << "[MediaMtxQProcessRunner] MediaMTX did not end; leaving it to the system";
            _process->setParent(nullptr);
        }
    }
}

void MediaMtxQProcessRunner::start(const QString& program, const QStringList& arguments)
{
    _pending.clear();
    _process->setWorkingDirectory(QFileInfo(arguments.isEmpty() ? program : arguments.constFirst()).absolutePath());

    // QProcess creates the child process within start()
    StandardHandleInheritanceBlock inheritanceBlock;
    _process->start(program, arguments);
}

void MediaMtxQProcessRunner::requestStop()
{
#if defined(Q_OS_WIN)
    // A console program has no window to receive WM_CLOSE, so terminate() would not stop it.
    _process->kill();
#else
    _process->terminate();
#endif
}

void MediaMtxQProcessRunner::kill()
{
    _process->kill();
}

bool MediaMtxQProcessRunner::isRunning() const
{
    return _process->state() != QProcess::NotRunning;
}

qint64 MediaMtxQProcessRunner::processId() const
{
    return _process->processId();
}

bool MediaMtxQProcessRunner::waitForFinished(int msecs)
{
    if(_process->state() == QProcess::NotRunning)
        return true;
    return _process->waitForFinished(msecs);
}

void MediaMtxQProcessRunner::readOutput()
{
    _pending.append(_process->readAllStandardOutput());
    int newline = _pending.indexOf('\n');
    while(newline >= 0)
    {
        const QString line = QString::fromUtf8(_pending.left(newline)).trimmed();
        _pending.remove(0, newline + 1);
        if(!line.isEmpty())
            emit outputLine(line);
        newline = _pending.indexOf('\n');
    }
}

// ---------------------------------------------------------------------------
// MediaMtxProcess
// ---------------------------------------------------------------------------

MediaMtxProcess::MediaMtxProcess(IMediaMtxProcessRunner* runner, QObject* parent) :
    QObject(parent),
    _runner(runner ? runner : new MediaMtxQProcessRunner()),
    _apiClient(new MediaMtxApiClient(this)),
    _readinessTimer(new QTimer(this)),
    _stopTimer(new QTimer(this)),
    _state(MediaMtxState_Stopped),
    _settings(MediaMtxConfig::defaultSettings()),
    _binaryPath(defaultBinaryPath()),
    _runtimeDirectory(defaultRuntimeDirectory()),
    _errorMessage(),
    _readinessStartMs(0),
    _probeInFlight(false),
    _readinessIntervalMs(DEFAULT_READINESS_INTERVAL_MS),
    _readinessTimeoutMs(DEFAULT_READINESS_TIMEOUT_MS),
    _stopGraceMs(DEFAULT_STOP_GRACE_MS),
    _stopKilled(false),
    _survivedStop(false),
    _portAvailable(&MediaMtxProcess::isPortAvailable),
    _processPath(&MediaMtxProcess::processExecutablePath),
    _processKill(&MediaMtxProcess::killProcess),
    _readinessProbe()
{
    _runner->setParent(this);
    connect(_runner, &IMediaMtxProcessRunner::started, this, &MediaMtxProcess::handleStarted);
    connect(_runner, &IMediaMtxProcessRunner::finished, this, &MediaMtxProcess::handleFinished);
    connect(_runner, &IMediaMtxProcessRunner::failedToStart, this, &MediaMtxProcess::handleFailedToStart);
    connect(_runner, &IMediaMtxProcessRunner::outputLine, this, &MediaMtxProcess::handleOutputLine);

    _readinessTimer->setInterval(_readinessIntervalMs);
    connect(_readinessTimer, &QTimer::timeout, this, &MediaMtxProcess::pollReadiness);

    _stopTimer->setSingleShot(true);
    // Stopping: after the grace time a kill, after another one the report. Without waiting on the GUI thread: the
    // process's finished signal stops the timer (handleFinished).
    connect(_stopTimer, &QTimer::timeout, this, [this]() {
        if(!_runner->isRunning())
            return;

        if(!_stopKilled)
        {
            qWarning() << "[MediaMtxProcess] MediaMTX did not stop in time; killing it";
            _stopKilled = true;
            _runner->kill();
            if(_runner->isRunning())
                _stopTimer->start(_stopGraceMs);
            return;
        }

        reportSurvivedStop();
    });

    _readinessProbe = [this](std::function<void(bool)> callback) {
        _apiClient->probe(callback);
    };
}

MediaMtxProcess::~MediaMtxProcess()
{
    stopBlocking();
}

QString MediaMtxProcess::defaultBinaryPath()
{
    const QString appDir = QCoreApplication::applicationDirPath();
#if defined(Q_OS_WIN)
    return appDir + QStringLiteral("/mediamtx/mediamtx.exe");
#elif defined(Q_OS_MAC)
    return QDir::cleanPath(appDir + QStringLiteral("/../Helpers/mediamtx"));
#else
    // Same layout as Windows: <app>/mediamtx/mediamtx (AppImage: usr/bin/mediamtx/mediamtx)
    return appDir + QStringLiteral("/mediamtx/mediamtx");
#endif
}

QString MediaMtxProcess::defaultRuntimeDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QLatin1Char('/') + QString::fromLatin1(RUNTIME_SUBDIRECTORY);
}

void MediaMtxProcess::setBinaryPath(const QString& binaryPath)
{
    _binaryPath = binaryPath;
}

QString MediaMtxProcess::binaryPath() const
{
    return _binaryPath;
}

void MediaMtxProcess::setRuntimeDirectory(const QString& directory)
{
    _runtimeDirectory = directory;
}

QString MediaMtxProcess::configFilePath() const
{
    return _runtimeDirectory + QLatin1Char('/') + QString::fromLatin1(CONFIG_FILE_NAME);
}

QString MediaMtxProcess::pidFilePath() const
{
    return _runtimeDirectory + QLatin1Char('/') + QString::fromLatin1(PID_FILE_NAME);
}

void MediaMtxProcess::setPortAvailableFunction(PortAvailableFunction function)
{
    _portAvailable = function;
}

void MediaMtxProcess::setProcessPathFunction(ProcessPathFunction function)
{
    _processPath = function;
}

void MediaMtxProcess::setProcessKillFunction(ProcessKillFunction function)
{
    _processKill = function;
}

void MediaMtxProcess::setReadinessProbeFunction(ReadinessProbeFunction function)
{
    _readinessProbe = function;
}

void MediaMtxProcess::setTimings(int readinessIntervalMs, int readinessTimeoutMs, int stopGraceMs)
{
    _readinessIntervalMs = readinessIntervalMs;
    _readinessTimeoutMs = readinessTimeoutMs;
    _stopGraceMs = stopGraceMs;
    _readinessTimer->setInterval(_readinessIntervalMs);
}

bool MediaMtxProcess::start(const MediaMtxConfigSettings& settings)
{
    // A quick off/on: let the previous instance finish stopping first (bounded).
    if(_state == MediaMtxState_Stopping)
        stopBlocking();

    if((_state != MediaMtxState_Stopped) && (_state != MediaMtxState_Error))
    {
        qWarning() << "[MediaMtxProcess] start ignored: already running";
        emit error(QStringLiteral("The stream server is already running."));
        return false;
    }

    _errorMessage.clear();
    _settings = settings;

    if(!QFileInfo::exists(_binaryPath))
    {
        fail(QStringLiteral("The MediaMTX program is missing from this installation (%1).").arg(QDir::toNativeSeparators(_binaryPath)));
        return false;
    }

    if(!QDir().mkpath(_runtimeDirectory))
    {
        fail(QStringLiteral("Cannot create the folder %1.").arg(QDir::toNativeSeparators(_runtimeDirectory)));
        return false;
    }

    cleanupStaleInstance();

    // Ports chosen by the DM must be free; tell the DM which one and where to change it.
    // A local-only HTTP port of 0 is picked below instead.
    struct PortCheck { quint16 port; bool udp; const char* label; };
    const PortCheck checks[] = {
        { _settings.httpPort, false, "HTTP, TCP" },
        { _settings.icePort, true, "ICE, UDP" },
        { _settings.icePort, false, "ICE, TCP" }
    };
    for(const PortCheck& check : checks)
    {
        if(check.port == 0)
            continue;
        if(!_portAvailable(check.port, check.udp))
        {
            fail(QStringLiteral("Port %1 (%2) is already in use by another program. Choose another port in %3.")
                     .arg(check.port).arg(QString::fromLatin1(check.label)).arg(QString::fromUtf8(OPTIONS_LOCATION)));
            return false;
        }
    }

    if(_settings.apiPort == 0)
        _settings.apiPort = findFreeLocalPort(false);
    if(_settings.sourcePort == 0)
        _settings.sourcePort = findFreeLocalPort(true);
    // Two free-port probes can return the same port; the API and WHEP ports must differ.
    for(int attempt = 0; (attempt < LOCAL_PORT_ATTEMPTS) && ((_settings.httpPort == 0) || (_settings.httpPort == _settings.apiPort)); ++attempt)
        _settings.httpPort = findFreeLocalPort(false);
    if((_settings.apiPort == 0) || (_settings.sourcePort == 0) || (_settings.httpPort == 0) ||
       (_settings.httpPort == _settings.apiPort))
    {
        fail(QStringLiteral("No free local port is available for MediaMTX."));
        return false;
    }

    QString writeError;
    if(!MediaMtxConfig::writeToFile(configFilePath(), _settings, &writeError))
    {
        fail(QStringLiteral("Cannot write the MediaMTX configuration: %1").arg(writeError));
        return false;
    }

    _apiClient->setPort(_settings.apiPort);
    _stopKilled = false;
    _survivedStop = false;
    setState(MediaMtxState_Starting);
    qInfo() << "[MediaMtxProcess] Starting" << _binaryPath << "HTTP port" << _settings.httpPort << "ICE port" << _settings.icePort
            << "API port" << _settings.apiPort << "source port" << _settings.sourcePort;
    _runner->start(_binaryPath, QStringList() << configFilePath());
    return true;
}

void MediaMtxProcess::stop()
{
    _readinessTimer->stop();
    if(!_runner->isRunning())
    {
        removePidFile();
        if(_state != MediaMtxState_Stopped)
        {
            setState(MediaMtxState_Stopped);
            emit stopped();
        }
        return;
    }

    setState(MediaMtxState_Stopping);
    _stopKilled = false;
    _runner->requestStop();
    _stopTimer->start(_stopGraceMs);
}

void MediaMtxProcess::stopBlocking()
{
    _readinessTimer->stop();
    _stopTimer->stop();

    // Reported stuck already (it did not end when waited for): one more kill, no more waiting on the GUI thread
    // (DMHelper closing)
    if((_survivedStop) && (_runner->isRunning()))
    {
        _runner->kill();
        if(_runner->isRunning())
            return;
    }

    if(_runner->isRunning())
    {
        setState(MediaMtxState_Stopping);
        _runner->requestStop();
        if(!_runner->waitForFinished(_stopGraceMs))
        {
            _runner->kill();
            if(!_runner->waitForFinished(_stopGraceMs))
            {
                reportSurvivedStop();
                return;
            }
        }
    }

    removePidFile();
    if(_state != MediaMtxState_Stopped)
    {
        setState(MediaMtxState_Stopped);
        emit stopped();
    }
}

MediaMtxState MediaMtxProcess::state() const
{
    return _state;
}

QString MediaMtxProcess::errorMessage() const
{
    return _errorMessage;
}

const MediaMtxConfigSettings& MediaMtxProcess::settings() const
{
    return _settings;
}

MediaMtxApiClient* MediaMtxProcess::apiClient() const
{
    return _apiClient;
}

bool MediaMtxProcess::cleanupStaleInstance()
{
    QFile pidFile(pidFilePath());
    if(!pidFile.exists())
        return false;

    qint64 pid = 0;
    if(pidFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        pid = QString::fromUtf8(pidFile.readLine()).trimmed().toLongLong();
        pidFile.close();
    }

    bool killed = false;
    if(pid > 0)
    {
        const QString runningPath = _processPath(pid);
        if(samePath(runningPath, _binaryPath))
        {
            qWarning() << "[MediaMtxProcess] Stopping a MediaMTX left over from a previous session, PID" << pid;
            killed = _processKill(pid);
        }
        else if(!runningPath.isEmpty())
        {
            qInfo() << "[MediaMtxProcess] Stale PID" << pid << "now belongs to" << runningPath << "; not touching it";
        }
    }

    pidFile.remove();
    return killed;
}

quint16 MediaMtxProcess::findFreeLocalPort(bool udp)
{
    const QHostAddress localhost(QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS));
    if(udp)
    {
        QUdpSocket socket;
        if(!socket.bind(localhost, 0))
            return 0;
        return socket.localPort();
    }

    QTcpServer server;
    if(!server.listen(localhost, 0))
        return 0;
    return server.serverPort();
}

bool MediaMtxProcess::isPortAvailable(quint16 port, bool udp)
{
    if(udp)
    {
        QUdpSocket socket;
        return socket.bind(QHostAddress::Any, port, QAbstractSocket::DontShareAddress);
    }

    QTcpServer server;
    return server.listen(QHostAddress::Any, port);
}

QString MediaMtxProcess::processExecutablePath(qint64 pid)
{
    if(pid <= 0)
        return QString();

#if defined(Q_OS_WIN)
    HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if(!handle)
        return QString();

    wchar_t buffer[MAX_PATH * 4];
    DWORD size = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
    QString result;
    DWORD exitCode = 0;
    if(GetExitCodeProcess(handle, &exitCode) && (exitCode == STILL_ACTIVE) &&
       QueryFullProcessImageNameW(handle, 0, buffer, &size))
        result = QString::fromWCharArray(buffer, static_cast<int>(size));
    CloseHandle(handle);
    return result;
#elif defined(Q_OS_MAC)
    char buffer[PROC_PIDPATHINFO_MAXSIZE];
    if(proc_pidpath(static_cast<int>(pid), buffer, sizeof(buffer)) <= 0)
        return QString();
    return QString::fromUtf8(buffer);
#else
    return QFile::symLinkTarget(QStringLiteral("/proc/%1/exe").arg(pid));
#endif
}

bool MediaMtxProcess::killProcess(qint64 pid)
{
    if(pid <= 0)
        return false;

#if defined(Q_OS_WIN)
    HANDLE handle = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
    if(!handle)
        return false;
    const bool result = TerminateProcess(handle, 1) != 0;
    CloseHandle(handle);
    return result;
#else
    return ::kill(static_cast<pid_t>(pid), SIGKILL) == 0;
#endif
}

void MediaMtxProcess::handleStarted()
{
    writePidFile();
    _readinessStartMs = QDateTime::currentMSecsSinceEpoch();
    _probeInFlight = false;
    _readinessTimer->start();
}

void MediaMtxProcess::handleFinished(int exitCode, bool crashed)
{
    _readinessTimer->stop();
    _stopTimer->stop();
    _stopKilled = false;
    _survivedStop = false;      // it ended after all
    removePidFile();

    if(_state == MediaMtxState_Stopping)
    {
        qInfo() << "[MediaMtxProcess] MediaMTX stopped";
        setState(MediaMtxState_Stopped);
        emit stopped();
        return;
    }

    if((_state == MediaMtxState_Starting) || (_state == MediaMtxState_Ready))
        fail(QStringLiteral("MediaMTX stopped unexpectedly (%1, exit code %2).")
                 .arg(crashed ? QStringLiteral("crashed") : QStringLiteral("exited")).arg(exitCode));
}

void MediaMtxProcess::handleFailedToStart(const QString& message)
{
    fail(QStringLiteral("MediaMTX could not be started: %1").arg(message));
}

void MediaMtxProcess::handleOutputLine(const QString& line)
{
    qInfo().noquote() << "[MediaMTX]" << line;
}

void MediaMtxProcess::pollReadiness()
{
    if(_state != MediaMtxState_Starting)
    {
        _readinessTimer->stop();
        return;
    }

    if(QDateTime::currentMSecsSinceEpoch() - _readinessStartMs > _readinessTimeoutMs)
    {
        fail(QStringLiteral("MediaMTX did not become ready within %1 seconds.").arg(_readinessTimeoutMs / MS_PER_SECOND));
        return;
    }

    if(_probeInFlight)
        return;

    _probeInFlight = true;
    _readinessProbe([this](bool ok) {
        _probeInFlight = false;
        if(ok && (_state == MediaMtxState_Starting))
        {
            _readinessTimer->stop();
            qInfo() << "[MediaMtxProcess] MediaMTX is ready";
            setState(MediaMtxState_Ready);
            emit ready();
        }
    });
}

void MediaMtxProcess::setState(MediaMtxState state)
{
    if(_state == state)
        return;

    _state = state;
    emit stateChanged(_state);
}

void MediaMtxProcess::fail(const QString& message)
{
    _readinessTimer->stop();
    _stopTimer->stop();
    _errorMessage = message;
    qCritical() << "[MediaMtxProcess]" << message;

    // Enter the error state before killing, so the resulting finished() is not
    // reported as a second, unexpected exit.
    setState(MediaMtxState_Error);
    if(_runner->isRunning())
        _runner->kill();
    removePidFile();

    emit error(message);
}

void MediaMtxProcess::reportSurvivedStop()
{
    // Seen on Windows on ARM: the x64 MediaMTX ignores the kill with one thread stuck in the system, and only a
    // restart ends it. Say so rather than report a clean stop; its ports stay in use while it lives. The PID file
    // stays, so the next start tries to end it again (cleanupStaleInstance).
    _readinessTimer->stop();
    _stopTimer->stop();
    _survivedStop = true;
    _errorMessage = QStringLiteral("MediaMTX (process %1) did not stop when told to. Its ports stay in use until it ends; "
                                   "restarting the computer ends it.").arg(_runner->processId());
    qCritical() << "[MediaMtxProcess]" << _errorMessage;
    setState(MediaMtxState_Error);
    emit error(_errorMessage);
}

void MediaMtxProcess::writePidFile()
{
    QFile pidFile(pidFilePath());
    if(pidFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
        pidFile.write(QByteArray::number(_runner->processId()) + '\n');
        pidFile.write(QFileInfo(_binaryPath).absoluteFilePath().toUtf8() + '\n');
    }
    else
    {
        qWarning() << "[MediaMtxProcess] Cannot write PID file" << pidFilePath() << pidFile.errorString();
    }
}

void MediaMtxProcess::removePidFile()
{
    QFile::remove(pidFilePath());
}
