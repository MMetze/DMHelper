#include "dmhlogger.h"
#include "dmhcrashhandler.h"
#include <QTextStream>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QStandardPaths>
#include <QMutexLocker>
#include <QDebug>
#include <cstdio>

#if defined(Q_OS_WIN) && defined(QT_DEBUG)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Every build writes a log file. Debug builds also echo each line to the debugger
// (VS Code's Debug Console, Qt Creator's Application Output) and to stderr.
#define DMH_LOG_TO_FILE
#ifdef QT_DEBUG
#define DMH_LOG_ECHO_TO_DEBUGGER
#endif

DMHLogger* DMHLogger::_instance = nullptr;

const int MAX_NUMBER_OF_LOGFILES = 25;

void logOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    if(DMHLogger::instance())
        DMHLogger::instance()->writeOutput(type, context, msg);
}

DMHLogger::DMHLogger() :
    _out(nullptr),
    _log(nullptr)
{
#ifdef DMH_LOG_TO_FILE
    if(!_instance)
    {
        initialize();
        _instance = this;
        qDebug() << "[DMHLogger] Logger initialized";
    }
#endif
}

DMHLogger::~DMHLogger()
{
#ifdef DMH_LOG_TO_FILE
    if(_instance)
    {
        qDebug() << "[DMHLogger] Logger shutting down";
        _instance = nullptr;
        shutdown();
    }
#endif
}

DMHLogger* DMHLogger::instance()
{
    return _instance;
}

QString DMHLogger::getLogDirPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QString("/log");
}

void DMHLogger::initialize()
{
    if(_instance)
        return;

    QString logDirPath = getLogDirPath();
    QDir logDir(logDirPath);
    if(!logDir.exists())
    {
        QDir().mkpath(logDirPath);
        if(!logDir.exists())
        {
            qDebug() << "Log directory not found '" << logDirPath << "'. All debug output directed to console.";
            return;
        }
    }

    QStringList logFileList = logDir.entryList(QStringList(QString("*.log")),
                                               QDir::NoFilter,
                                               QDir::Time);

    if(logFileList.count() >= MAX_NUMBER_OF_LOGFILES)
    {
        QString removeLogFile =logFileList.last();
        if(logDir.exists(removeLogFile))
            logDir.remove(removeLogFile);
    }

    QString logFileName = QString("DMHelper-") + QDateTime::currentDateTime().toString("yyyy-MM-dd-hh-mm-ss") + QString(".log");
    QString fullLogFile = logDir.filePath(logFileName);

    _log = new QFile(fullLogFile);
    if(_log->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        _out = new QTextStream(_log);
        qInstallMessageHandler(logOutput);
    }
    else
    {
        qCritical() << "Error opening log file '" << fullLogFile << "'.  All debug output directed to console.";
        qCritical() << "Error: " << _log->error() << ", " << _log->errorString();
        delete _log;
        _log = nullptr;
    }
}

void DMHLogger::shutdown()
{
    qInstallMessageHandler(0);

    // The Qt message handler can be invoked concurrently from libVLC worker
    // threads; take the same lock writeOutput() uses before tearing the
    // stream down so an in-flight log write can't touch freed objects.
    QMutexLocker locker(&_mutex);

    if(_out)
    {
        QTextStream* tempOut = _out;
        _out = nullptr;
        delete tempOut;
    }

    if(_log)
    {
        QFile* tempLog = _log;
        _log = nullptr;
        delete tempLog;
    }
}

void DMHLogger::writeOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    // qInstallMessageHandler() callbacks arrive from any thread with no
    // serialisation from Qt. libVLC logs heavily from its own worker threads,
    // so without this lock concurrent writes corrupt the shared QTextStream
    // (heap corruption / crash). Serialise every write.
    QMutexLocker locker(&_mutex);

    if(!_out)
        return;

    QByteArray localMsg = msg.toLocal8Bit();
    QString debugdate = QDateTime::currentDateTime().toString("yyyy.MM.dd hh:mm:ss");
    QString msgContext;
    switch (type) {
        case QtDebugMsg:
            msgContext = QString("Debug: [%1:%2, %3] ").arg(context.file).arg(context.line).arg(context.function);
            break;
        case QtInfoMsg:
            msgContext = QString("Info: [%1:%2, %3] ").arg(context.file).arg(context.line).arg(context.function);
            break;
        case QtWarningMsg:
            msgContext = QString("Warning: [%1:%2, %3] ").arg(context.file).arg(context.line).arg(context.function);
            break;
        case QtCriticalMsg:
            msgContext = QString("Critical: [%1:%2, %3] ").arg(context.file).arg(context.line).arg(context.function);
            break;
        case QtFatalMsg:
            msgContext = QString("Fatal: [%1:%2, %3] ").arg(context.file).arg(context.line).arg(context.function);
            break;
    }
    (*_out) << debugdate << " " << msgContext << msg << Qt::endl;

#ifdef DMH_LOG_ECHO_TO_DEBUGGER
    // Short form for the debugger console: time and message, without file/function context.
    const QString echoLine = debugdate + QStringLiteral(" ") + msg + QStringLiteral("\n");
#ifdef Q_OS_WIN
    OutputDebugStringW(reinterpret_cast<const wchar_t*>(echoLine.utf16()));
#endif
    std::fputs(echoLine.toLocal8Bit().constData(), stderr);
    std::fflush(stderr);
#endif

    if (QtFatalMsg == type)
    {
        // abort() exits without raising an exception, so the crash handler's
        // filter never sees it: write the dump explicitly first.
        DMHCrashHandler::writeFatalDump();
        abort();
    }
}
