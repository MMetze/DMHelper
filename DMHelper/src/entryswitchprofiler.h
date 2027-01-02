#ifndef ENTRYSWITCHPROFILER_H
#define ENTRYSWITCHPROFILER_H

#include <QObject>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QPersistentModelIndex>
#include <QString>

class QMainWindow;
class QTimer;
class QTreeView;

// Developer tool for "--profile-entries <campaign file>": opens the campaign, selects every entry of the campaign
// tree in turn for a few passes, as a click would, and logs how long each switch took, split into phases. It never
// saves anything: open-time questions are answered automatically (never "save"), and the run ends by leaving the
// process directly, without the close path that writes the campaign, bestiary and settings.
class EntrySwitchProfiler : public QObject
{
    Q_OBJECT

public:
    EntrySwitchProfiler(QMainWindow* mainWindow, const QString& campaignFile, const QString& reportFile, QObject* parent = nullptr);
    virtual ~EntrySwitchProfiler() override;

    void start();

    // Whether a profiling run is active; phase scopes are free otherwise
    static bool isActive();
    // Records that a frame of the named stream (for example "swap overlay: move") was painted now
    static void markFrame(const char* stream);

    // Times a phase of an entry switch, for example "battle: combatant widgets". Nested and repeated phases add up.
    class Scope
    {
    public:
        explicit Scope(const char* phase);
        ~Scope();

    private:
        const char* _phase;
        QElapsedTimer _timer;
        bool _active;
    };

protected:
    // Times paint events during the paint breakdown
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void answerModalDialogs();

private:
    struct Entry
    {
        QPersistentModelIndex index;
        QString name;
        QString typeName;
    };

    struct Sample
    {
        qint64 baselineNs = 0; // repainting the window before the switch, for comparison with settle
        qint64 selectNs = 0;
        qint64 settleNs = 0;
        QHash<QString, qint64> phaseNs;
    };

    void run();
    void collectEntries(const QModelIndex& parent);
    void profileSplitterResize(const QString& entryName);
    void profilePublishSwap(const QString& entryNames);
    const Entry* findEntry(const QString& name) const;
    bool clickStagingPublish();
    void waitEvents(int durationMs);
    Sample switchTo(const Entry& entry);
    void report(const QList<QList<Sample>>& passes, qint64 loadNs, bool truncated);
    void reportPaintBreakdown(const QList<QList<Sample>>& passes);
    void writeLine(const QString& line);
    [[noreturn]] void finish(int exitCode);

    static void addPhase(const char* phase, qint64 ns);

    QMainWindow* _mainWindow;
    QTreeView* _treeView;
    QString _campaignFile;
    QString _reportFile;
    QStringList _reportLines;
    QList<Entry> _entries;
    QTimer* _modalTimer;
    QElapsedTimer _runTimer;
    QObject* _paintTiming = nullptr;
    // Resize profiling: also time resize, layout and style events (exclusive times, keyed "<event> <class>")
    bool _timeLayoutEvents = false;
    QList<qint64> _childNs;
    QHash<QString, qint64> _paintTimes;
    QHash<QString, int> _paintCounts;
};

#endif // ENTRYSWITCHPROFILER_H
