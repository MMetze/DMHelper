#ifndef DMHCRASHHANDLER_H
#define DMHCRASHHANDLER_H

class QString;

// Installs a process-wide handler that writes a minidump (.dmp) when the
// application crashes with an otherwise-unhandled exception (e.g. an access
// violation raised from libVLC's decode/render threads). The dump is written
// to the supplied directory using the same naming convention as the log files
// (DMHelper-yyyy-MM-dd-hh-mm-ss.dmp).
//
// writeFatalDump() writes a dump on demand from the calling thread's current
// state; the logger calls it for a Qt fatal message before abort(), because
// abort() exits without raising an exception the handler would see. At most
// one dump is written per process, so the abort that follows does not
// overwrite it.
//
// On non-Windows platforms both are currently no-ops.
namespace DMHCrashHandler
{
    void install(const QString& dumpDirPath);
    void writeFatalDump();
}

#endif // DMHCRASHHANDLER_H
