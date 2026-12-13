#include "entryswitchprofiler.h"
#include "campaigntreemodel.h"
#include "campaigntreeitem.h"
#include "campaignobjectbase.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QImage>
#include <QPixmap>
#include <QMainWindow>
#include <QMessageBox>
#include <QMetaObject>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextStream>
#include <QTimer>
#include <QTreeView>
#include <QDebug>
#include <algorithm>
#include <cstdlib>

namespace
{
    constexpr int PROFILE_PASSES = 2;              // the first pass shows first-visit costs, the second repeat visits
    constexpr int PAINT_BREAKDOWN_DEPTH = 16;      // widget tree levels below the main window to time
    constexpr int PAINT_BREAKDOWN_LINES = 40;
    constexpr int MODAL_POLL_INTERVAL_MS = 50;
    constexpr qint64 RUN_BUDGET_MS = 40000;        // stay well inside the 60 s autosave interval of an open campaign
    constexpr double NS_PER_MS = 1000000.0;
    constexpr int REPORT_NAME_WIDTH = 32;
    constexpr int REPORT_TYPE_WIDTH = 24;
    const char* const LOG_PREFIX = "[EntryProfiler]";
    const char* const TREE_VIEW_NAME = "treeView";
    const char* const NO_PARCHMENT_VARIABLE = "DMH_PROFILE_NO_PARCHMENT";
    const char* const NO_STYLESHEETS_VARIABLE = "DMH_PROFILE_NO_STYLESHEETS";
    const char* const SCOPED_PARCHMENT_VARIABLE = "DMH_PROFILE_SCOPED_PARCHMENT";
    const char* const RESIZE_ENTRY_VARIABLE = "DMH_PROFILE_RESIZE_ENTRY";
    const char* const RESIZE_SPLITTER_NAME = "splitter";
    constexpr int RESIZE_STEPS = 40;           // splitter moves, half widening the list and half narrowing it back
    constexpr int RESIZE_STEP_PIXELS = 8;      // about one mouse move while dragging

    bool s_active = false;
    QHash<QString, qint64>* s_phases = nullptr;

    QString formatMs(qint64 ns)
    {
        return QString::number(static_cast<double>(ns) / NS_PER_MS, 'f', 1);
    }
}

EntrySwitchProfiler::EntrySwitchProfiler(QMainWindow* mainWindow, const QString& campaignFile, const QString& reportFile, QObject* parent) :
    QObject(parent),
    _mainWindow(mainWindow),
    _treeView(nullptr),
    _campaignFile(campaignFile),
    _reportFile(reportFile),
    _reportLines(),
    _entries(),
    _modalTimer(new QTimer(this)),
    _runTimer()
{
    _modalTimer->setInterval(MODAL_POLL_INTERVAL_MS);
    connect(_modalTimer, &QTimer::timeout, this, &EntrySwitchProfiler::answerModalDialogs);
}

EntrySwitchProfiler::~EntrySwitchProfiler()
{
}

void EntrySwitchProfiler::start()
{
    _modalTimer->start();
    QTimer::singleShot(0, this, &EntrySwitchProfiler::run);
}

bool EntrySwitchProfiler::isActive()
{
    return s_active;
}

EntrySwitchProfiler::Scope::Scope(const char* phase) :
    _phase(phase),
    _timer(),
    _active(s_active)
{
    if(_active)
        _timer.start();
}

EntrySwitchProfiler::Scope::~Scope()
{
    if(_active)
        EntrySwitchProfiler::addPhase(_phase, _timer.nsecsElapsed());
}

void EntrySwitchProfiler::addPhase(const char* phase, qint64 ns)
{
    if((s_active) && (s_phases))
        (*s_phases)[QString::fromLatin1(phase)] += ns;
}

void EntrySwitchProfiler::answerModalDialogs()
{
    // Questions while opening: version upgrades and similar get "Yes"/"OK"; anything about saving gets "No", so the
    // run can never write the campaign
    QWidget* modal = QApplication::activeModalWidget();
    if(!modal)
        return;

    QMessageBox* box = qobject_cast<QMessageBox*>(modal);
    if(box)
    {
        const bool aboutSaving = box->windowTitle().contains(QStringLiteral("save"), Qt::CaseInsensitive) ||
                                 box->text().contains(QStringLiteral("save the current"), Qt::CaseInsensitive);
        QAbstractButton* button = nullptr;
        if(aboutSaving)
            button = box->button(QMessageBox::No);
        else if(box->button(QMessageBox::Yes))
            button = box->button(QMessageBox::Yes);
        else if(box->button(QMessageBox::Ok))
            button = box->button(QMessageBox::Ok);

        qInfo() << LOG_PREFIX << "Answering dialog" << box->windowTitle() << "with" << (button ? button->text() : QStringLiteral("escape"));
        if(button)
            button->click();
        else
            box->reject();
        return;
    }

    QDialog* dialog = qobject_cast<QDialog*>(modal);
    if(dialog)
    {
        qInfo() << LOG_PREFIX << "Closing dialog" << dialog->windowTitle();
        dialog->reject();
    }
}

void EntrySwitchProfiler::run()
{
    if(!_mainWindow)
        finish(EXIT_FAILURE);

    _treeView = _mainWindow->findChild<QTreeView*>(QString::fromLatin1(TREE_VIEW_NAME));
    if(!_treeView)
    {
        writeLine(QStringLiteral("ERROR: campaign tree not found"));
        finish(EXIT_FAILURE);
    }

    writeLine(QStringLiteral("Opening %1").arg(_campaignFile));
    _runTimer.start();
    QElapsedTimer loadTimer;
    loadTimer.start();
    QMetaObject::invokeMethod(_mainWindow, "openCampaign", Qt::DirectConnection, Q_ARG(QString, _campaignFile));
    QCoreApplication::processEvents();
    const qint64 loadNs = loadTimer.nsecsElapsed();

    _entries.clear();
    collectEntries(QModelIndex());
    if(_entries.isEmpty())
    {
        writeLine(QStringLiteral("ERROR: the campaign did not open, or it has no entries"));
        finish(EXIT_FAILURE);
    }

    QHash<QString, qint64> phases;
    s_phases = &phases;
    s_active = true;

    // Experiment (DMH_PROFILE_RESIZE_ENTRY=<entry name>): time dragging that battle's initiative list splitter instead
    if(qEnvironmentVariableIsSet(RESIZE_ENTRY_VARIABLE))
    {
        writeLine(QStringLiteral("Campaign load: %1 ms, %2 entries").arg(formatMs(loadNs)).arg(_entries.count()));
        profileSplitterResize(qEnvironmentVariable(RESIZE_ENTRY_VARIABLE));
        s_active = false;
        s_phases = nullptr;
        finish(EXIT_SUCCESS);
    }

    QList<QList<Sample>> passes;
    bool truncated = false;
    for(int pass = 0; (pass < PROFILE_PASSES) && (!truncated); ++pass)
    {
        QList<Sample> samples;
        for(const Entry& entry : std::as_const(_entries))
        {
            if(_runTimer.elapsed() > RUN_BUDGET_MS)
            {
                truncated = true;
                break;
            }
            samples.append(switchTo(entry));
        }
        passes.append(samples);
    }

    report(passes, loadNs, truncated);
    reportPaintBreakdown(passes);

    s_active = false;
    s_phases = nullptr;

    finish(EXIT_SUCCESS);
}

void EntrySwitchProfiler::profileSplitterResize(const QString& entryName)
{
    const Entry* target = nullptr;
    for(const Entry& entry : std::as_const(_entries))
    {
        if(entry.name == entryName)
        {
            target = &entry;
            break;
        }
    }

    if(!target)
    {
        writeLine(QStringLiteral("ERROR: entry \"%1\" not found").arg(entryName));
        return;
    }

    switchTo(*target);

    QSplitter* splitter = nullptr;
    const QList<QSplitter*> splitters = _mainWindow->findChildren<QSplitter*>(QString::fromLatin1(RESIZE_SPLITTER_NAME));
    for(QSplitter* candidate : splitters)
    {
        if((candidate->isVisible()) && (candidate->count() == 2) && (candidate->parentWidget()) && (candidate->parentWidget()->inherits("BattleFrame")))
        {
            splitter = candidate;
            break;
        }
    }

    if(!splitter)
    {
        writeLine(QStringLiteral("ERROR: no visible battle splitter for \"%1\"").arg(entryName));
        return;
    }

    const QList<int> startSizes = splitter->sizes();
    const int total = startSizes.at(0) + startSizes.at(1);
    writeLine(QStringLiteral("--- Resizing the initiative list of \"%1\": %2 steps of %3 px, list starts at %4 of %5 px ---")
                  .arg(entryName).arg(RESIZE_STEPS).arg(RESIZE_STEP_PIXELS).arg(startSizes.at(1)).arg(total));

    _paintTimes.clear();
    _paintCounts.clear();
    QHash<QString, qint64> phaseTotals;
    qint64 layoutTotal = 0;
    qint64 paintTotal = 0;
    qint64 worstStep = 0;

    for(int step = 0; step < RESIZE_STEPS; ++step)
    {
        const int offset = (step < RESIZE_STEPS / 2) ? (step + 1) : (RESIZE_STEPS - step - 1);
        const int listWidth = startSizes.at(1) + (offset * RESIZE_STEP_PIXELS);
        s_phases->clear();

        // One drag step: the splitter moves, then layouts and posted events run, then the splitter repaints
        QElapsedTimer timer;
        timer.start();
        splitter->setSizes({total - listWidth, listWidth});
        QCoreApplication::processEvents();
        const qint64 layoutNs = timer.nsecsElapsed();

        qApp->installEventFilter(this);
        timer.restart();
        splitter->repaint();
        const qint64 paintNs = timer.nsecsElapsed();
        qApp->removeEventFilter(this);

        layoutTotal += layoutNs;
        paintTotal += paintNs;
        worstStep = qMax(worstStep, layoutNs + paintNs);
        for(auto it = s_phases->constBegin(); it != s_phases->constEnd(); ++it)
            phaseTotals[it.key()] += it.value();
    }

    writeLine(QStringLiteral("Per step: layout and events %1 ms, paint %2 ms, total %3 ms, worst %4 ms")
                  .arg(formatMs(layoutTotal / RESIZE_STEPS), formatMs(paintTotal / RESIZE_STEPS),
                       formatMs((layoutTotal + paintTotal) / RESIZE_STEPS), formatMs(worstStep)));

    for(auto it = phaseTotals.constBegin(); it != phaseTotals.constEnd(); ++it)
        writeLine(QStringLiteral("  phase %1: %2 ms per step").arg(it.key(), formatMs(it.value() / RESIZE_STEPS)));

    QList<QPair<qint64, QString>> classTimes;
    for(auto it = _paintTimes.constBegin(); it != _paintTimes.constEnd(); ++it)
        classTimes.append({it.value(), it.key()});
    std::sort(classTimes.begin(), classTimes.end(), [](const QPair<qint64, QString>& a, const QPair<qint64, QString>& b) { return a.first > b.first; });
    writeLine(QStringLiteral("--- Exclusive paintEvent time by class, per step ---"));
    for(int i = 0; (i < classTimes.count()) && (i < PAINT_BREAKDOWN_LINES); ++i)
        writeLine(QStringLiteral("%1 ms  x%2  %3").arg(formatMs(classTimes.at(i).first / RESIZE_STEPS), -8)
                      .arg(_paintCounts.value(classTimes.at(i).second) / RESIZE_STEPS).arg(classTimes.at(i).second));
}

void EntrySwitchProfiler::collectEntries(const QModelIndex& parent)
{
    QAbstractItemModel* model = _treeView->model();
    CampaignTreeModel* treeModel = dynamic_cast<CampaignTreeModel*>(model);
    if(!treeModel)
        return;

    for(int row = 0; row < treeModel->rowCount(parent); ++row)
    {
        const QModelIndex index = treeModel->index(row, 0, parent);
        CampaignTreeItem* item = treeModel->campaignItemFromIndex(index);
        CampaignObjectBase* object = item ? item->getCampaignItemObject() : nullptr;
        if(object)
            _entries.append({QPersistentModelIndex(index), index.data(Qt::DisplayRole).toString(), QString::fromLatin1(object->metaObject()->className())});
        collectEntries(index);
    }
}

EntrySwitchProfiler::Sample EntrySwitchProfiler::switchTo(const Entry& entry)
{
    Sample sample;
    s_phases->clear();

    // Baseline: painting the window as it is, before the switch
    QElapsedTimer timer;
    timer.start();
    _mainWindow->repaint();
    sample.baselineNs = timer.nsecsElapsed();

    // The click: the selection change runs the whole deactivate/activate path synchronously
    timer.restart();
    _treeView->setCurrentIndex(entry.index);
    sample.selectNs = timer.nsecsElapsed();

    // Experiment (DMH_PROFILE_NO_PARCHMENT=1): drop the inherited parchment background to measure what it costs
    if((qEnvironmentVariableIsSet(NO_PARCHMENT_VARIABLE)) || (qEnvironmentVariableIsSet(NO_STYLESHEETS_VARIABLE)) || (qEnvironmentVariableIsSet(SCOPED_PARCHMENT_VARIABLE)))
        stripParchment();

    // Until the entry is on screen: queued work and layouts, then one full paint
    timer.restart();
    // deleteLater() only runs when control returns to the event loop, which processEvents() inside this callback
    // does not count as; deliver deferred deletes like the event loop would after a click
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
    const qint64 eventsNs = timer.nsecsElapsed();
    _mainWindow->repaint();
    QCoreApplication::processEvents();
    sample.settleNs = timer.nsecsElapsed();

    sample.phaseNs = *s_phases;
    sample.phaseNs.insert(QStringLiteral("(settle events)"), eventsNs);
    sample.phaseNs.insert(QStringLiteral("(settle paint)"), sample.settleNs - eventsNs);
    return sample;
}

void EntrySwitchProfiler::stripParchment()
{
    const bool stripAll = qEnvironmentVariableIsSet(NO_STYLESHEETS_VARIABLE);
    QList<QWidget*> widgets = _mainWindow->findChildren<QWidget*>();
    widgets.prepend(_mainWindow); // its own sheet cascades to every child
    for(QWidget* widget : widgets)
    {
        const QString sheet = widget->styleSheet();
        if(stripAll)
        {
            if(!sheet.isEmpty())
                widget->setStyleSheet(QString());
            continue;
        }

        if(sheet.contains(QStringLiteral("parchment")))
        {
            static const QRegularExpression parchmentRule(QStringLiteral("background-image:\\s*url\\([^)]*parchment[^)]*\\);?"));
            const QRegularExpressionMatch match = parchmentRule.match(sheet);
            if(!match.hasMatch())
                continue;

            QString stripped = sheet;
            stripped.remove(match.capturedStart(), match.capturedLength());

            // Experiment (DMH_PROFILE_SCOPED_PARCHMENT=1): keep the parchment, but only on the widget that declares it
            // instead of letting the selector-less rule cascade to (and be painted again by) every child
            if(qEnvironmentVariableIsSet(SCOPED_PARCHMENT_VARIABLE))
            {
                const bool bareRule = !sheet.left(match.capturedStart()).contains(QChar('{'));
                if((!bareRule) || (widget->objectName().isEmpty()))
                    continue;

                const QString rule = match.captured().endsWith(QChar(';')) ? match.captured() : match.captured() + QChar(';');
                stripped += QStringLiteral("\n#%1 { %2 }").arg(widget->objectName(), rule);
            }

            widget->setStyleSheet(stripped);
        }
    }
}

void EntrySwitchProfiler::reportPaintBreakdown(const QList<QList<Sample>>& passes)
{
    if(passes.isEmpty())
        return;

    // The slowest entry of each type in the last pass
    const QList<Sample>& samples = passes.last();
    QHash<QString, int> slowest;
    for(int i = 0; i < samples.count(); ++i)
    {
        const QString& typeName = _entries.at(i).typeName;
        const qint64 total = samples.at(i).selectNs + samples.at(i).settleNs;
        if((!slowest.contains(typeName)) || (total > samples.at(slowest.value(typeName)).selectNs + samples.at(slowest.value(typeName)).settleNs))
            slowest.insert(typeName, i);
    }

    for(auto it = slowest.constBegin(); it != slowest.constEnd(); ++it)
    {
        if(_runTimer.elapsed() > RUN_BUDGET_MS)
            break;

        const Entry& entry = _entries.at(it.value());
        switchTo(entry);

        // A screenshot next to the report, to compare the look between experiments
        _mainWindow->grab().save(QStringLiteral("%1-%2.png").arg(_reportFile, entry.typeName));

        // Inclusive paint time of each visible widget near the top of the tree (a parent includes its children)
        QList<QPair<qint64, QString>> paints;
        QList<QPair<QWidget*, int>> pending;
        pending.append({_mainWindow, 0});
        while(!pending.isEmpty())
        {
            const QPair<QWidget*, int> current = pending.takeFirst();
            QWidget* widget = current.first;
            if((!widget) || (!widget->isVisible()) || (widget->width() <= 0) || (widget->height() <= 0))
                continue;

            QElapsedTimer timer;
            timer.start();
            widget->repaint();
            paints.append({timer.nsecsElapsed(), QStringLiteral("%1 \"%2\" depth %3")
                                                     .arg(QString::fromLatin1(widget->metaObject()->className()), widget->objectName())
                                                     .arg(current.second)});

            if(current.second < PAINT_BREAKDOWN_DEPTH)
            {
                const QList<QWidget*> children = widget->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
                for(QWidget* child : children)
                    pending.append({child, current.second + 1});
            }
        }

        std::sort(paints.begin(), paints.end(), [](const QPair<qint64, QString>& a, const QPair<qint64, QString>& b) { return a.first > b.first; });
        writeLine(QStringLiteral("--- Paint breakdown: %1 \"%2\" ---").arg(entry.typeName, entry.name));
        for(int i = 0; (i < paints.count()) && (i < PAINT_BREAKDOWN_LINES); ++i)
            writeLine(QStringLiteral("%1 ms  %2").arg(formatMs(paints.at(i).first), -8).arg(paints.at(i).second));

        // Exclusive paint time by widget class over one full repaint: each widget's own paintEvent, without children
        _paintTimes.clear();
        _paintCounts.clear();
        qApp->installEventFilter(this);
        QElapsedTimer fullTimer;
        fullTimer.start();
        _mainWindow->repaint();
        const qint64 fullNs = fullTimer.nsecsElapsed();
        qApp->removeEventFilter(this);

        QList<QPair<qint64, QString>> classTimes;
        qint64 paintSum = 0;
        for(auto it = _paintTimes.constBegin(); it != _paintTimes.constEnd(); ++it)
        {
            classTimes.append({it.value(), it.key()});
            paintSum += it.value();
        }
        std::sort(classTimes.begin(), classTimes.end(), [](const QPair<qint64, QString>& a, const QPair<qint64, QString>& b) { return a.first > b.first; });
        writeLine(QStringLiteral("--- Exclusive paintEvent time by class: full repaint %1 ms, paintEvents %2 ms, rest (compositing, flush) %3 ms ---")
                      .arg(formatMs(fullNs), formatMs(paintSum), formatMs(fullNs - paintSum)));
        for(int i = 0; (i < classTimes.count()) && (i < PAINT_BREAKDOWN_LINES); ++i)
            writeLine(QStringLiteral("%1 ms  x%2  %3").arg(formatMs(classTimes.at(i).first), -8).arg(_paintCounts.value(classTimes.at(i).second)).arg(classTimes.at(i).second));

        // The same paint into an offscreen image at the screen's pixel ratio: no backing store, no flush to the window
        const qreal pixelRatio = _mainWindow->devicePixelRatioF();
        QImage offscreen(_mainWindow->size() * pixelRatio, QImage::Format_ARGB32_Premultiplied);
        offscreen.setDevicePixelRatio(pixelRatio);
        QElapsedTimer renderTimer;
        renderTimer.start();
        _mainWindow->render(&offscreen);
        const qint64 renderNs = renderTimer.nsecsElapsed();
        QElapsedTimer repaintTimer;
        repaintTimer.start();
        _mainWindow->repaint();
        const qint64 repaintNs = repaintTimer.nsecsElapsed();
        QImage offscreenOne(_mainWindow->size(), QImage::Format_ARGB32_Premultiplied);
        QElapsedTimer renderOneTimer;
        renderOneTimer.start();
        _mainWindow->render(&offscreenOne);
        const qint64 renderOneNs = renderOneTimer.nsecsElapsed();
        writeLine(QStringLiteral("--- Offscreen render %1 ms at pixel ratio %2, %3 ms at pixel ratio 1, vs window repaint %4 ms ---")
                      .arg(formatMs(renderNs)).arg(pixelRatio).arg(formatMs(renderOneNs), formatMs(repaintNs)));
    }
}

bool EntrySwitchProfiler::eventFilter(QObject* watched, QEvent* event)
{
    if((event) && (event->type() == QEvent::Paint) && (watched != _paintTiming))
    {
        QWidget* widget = qobject_cast<QWidget*>(watched);
        if(widget)
        {
            // Deliver the paint event here, timed; the guard stops the filter from seeing this same delivery
            QObject* previous = _paintTiming;
            _paintTiming = watched;
            QElapsedTimer timer;
            timer.start();
            const bool result = static_cast<QObject*>(widget)->event(event);
            const qint64 ns = timer.nsecsElapsed();
            _paintTiming = previous;

            const QString key = QStringLiteral("%1 \"%2\"").arg(QString::fromLatin1(widget->metaObject()->className()),
                                                                 widget->objectName().startsWith(QStringLiteral("qt_")) ? widget->objectName() : QString());
            _paintTimes[key] += ns;
            _paintCounts[key] += 1;
            Q_UNUSED(result);
            return true;
        }
    }

    return QObject::eventFilter(watched, event);
}

void EntrySwitchProfiler::report(const QList<QList<Sample>>& passes, qint64 loadNs, bool truncated)
{
    writeLine(QStringLiteral("Campaign load: %1 ms, %2 entries").arg(formatMs(loadNs)).arg(_entries.count()));

    // Every switch: select = the click until the editor is set up, settle = until it is painted
    for(int pass = 0; pass < passes.count(); ++pass)
    {
        writeLine(QStringLiteral("--- Pass %1 ---").arg(pass + 1));
        const QList<Sample>& samples = passes.at(pass);
        for(int i = 0; i < samples.count(); ++i)
        {
            const Entry& entry = _entries.at(i);
            const Sample& sample = samples.at(i);
            QStringList phaseTexts;
            QList<QString> phaseNames = sample.phaseNs.keys();
            std::sort(phaseNames.begin(), phaseNames.end());
            for(const QString& phase : phaseNames)
                phaseTexts.append(QStringLiteral("%1 %2").arg(phase, formatMs(sample.phaseNs.value(phase))));

            writeLine(QStringLiteral("%1 %2 select %3 ms, settle %4 ms (repaint before %5) | %6")
                          .arg(entry.typeName.left(REPORT_TYPE_WIDTH), -REPORT_TYPE_WIDTH)
                          .arg(entry.name.left(REPORT_NAME_WIDTH), -REPORT_NAME_WIDTH)
                          .arg(formatMs(sample.selectNs), formatMs(sample.settleNs), formatMs(sample.baselineNs), phaseTexts.join(QStringLiteral(", "))));
        }
    }

    // Per entry type over the repeat passes (or the first pass if there was only one): mean and worst
    writeLine(QStringLiteral("--- Summary by type (passes 2+) ---"));
    const int firstPass = (passes.count() > 1) ? 1 : 0;
    QHash<QString, QList<qint64>> totals;
    QHash<QString, QHash<QString, qint64>> phaseSums;
    for(int pass = firstPass; pass < passes.count(); ++pass)
    {
        const QList<Sample>& samples = passes.at(pass);
        for(int i = 0; i < samples.count(); ++i)
        {
            const QString& typeName = _entries.at(i).typeName;
            totals[typeName].append(samples.at(i).selectNs + samples.at(i).settleNs);
            phaseSums[typeName][QStringLiteral("(select)")] += samples.at(i).selectNs;
            phaseSums[typeName][QStringLiteral("(settle)")] += samples.at(i).settleNs;
            phaseSums[typeName][QStringLiteral("(repaint before)")] += samples.at(i).baselineNs;
            for(auto it = samples.at(i).phaseNs.constBegin(); it != samples.at(i).phaseNs.constEnd(); ++it)
                phaseSums[typeName][it.key()] += it.value();
        }
    }

    for(auto it = totals.constBegin(); it != totals.constEnd(); ++it)
    {
        const QList<qint64>& values = it.value();
        qint64 sum = 0;
        qint64 worst = 0;
        for(qint64 value : values)
        {
            sum += value;
            worst = std::max(worst, value);
        }
        const qint64 count = values.count();
        QStringList phaseTexts;
        const QHash<QString, qint64>& sums = phaseSums.value(it.key());
        QList<QString> phaseNames = sums.keys();
        std::sort(phaseNames.begin(), phaseNames.end());
        for(const QString& phase : phaseNames)
            phaseTexts.append(QStringLiteral("%1 %2").arg(phase, formatMs(sums.value(phase) / count)));

        writeLine(QStringLiteral("%1 n=%2 mean %3 ms, worst %4 ms | mean phases: %5")
                      .arg(it.key().left(REPORT_TYPE_WIDTH), -REPORT_TYPE_WIDTH)
                      .arg(count)
                      .arg(formatMs(sum / count), formatMs(worst), phaseTexts.join(QStringLiteral(", "))));
    }

    if(truncated)
        writeLine(QStringLiteral("NOTE: stopped early to stay inside the autosave interval"));
}

void EntrySwitchProfiler::writeLine(const QString& line)
{
    qInfo().noquote() << LOG_PREFIX << line;
    _reportLines.append(line);
}

void EntrySwitchProfiler::finish(int exitCode)
{
    if(!_reportFile.isEmpty())
    {
        QFile file(_reportFile);
        if(file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        {
            QTextStream out(&file);
            for(const QString& line : std::as_const(_reportLines))
                out << line << Qt::endl;
        }
    }

    // Leave without the close path: it would offer to save the campaign and write the bestiary and settings
    qInfo() << LOG_PREFIX << "Done, exiting with" << exitCode;
    std::_Exit(exitCode);
}
