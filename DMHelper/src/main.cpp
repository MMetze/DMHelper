#include "mainwindow.h"
#include "dmhlogger.h"
#include "dmhcrashhandler.h"
#include "optionsaccessor.h"
#include "smoketestrunner.h"
#include "entryswitchprofiler.h"
#include <QApplication>
#include <QSurfaceFormat>
#include <QStyleHints>
#include <QDebug>

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Explicitly set the application surface format for OpenGL surfaces
    QSurfaceFormat fmt;
#ifdef Q_OS_MAC
    fmt.setVersion(4, 1);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
#endif
    fmt.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(fmt);

    // this important so we can call makeCurrent from our rendering thread
    QCoreApplication::setAttribute(Qt::AA_DontCheckOpenGLContextThreadAffinity);

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QStyleHints* styleHints = QGuiApplication::styleHints();
    if(styleHints)
        styleHints->setColorScheme(Qt::ColorScheme::Light);
#endif

    int result = 0;
    try {
        DMHLogger logger;

        DMHCrashHandler::install(DMHLogger::getLogDirPath());

        qInfo() << "[Main] #########################################################################################";
        qInfo() << "[Main]                                  DMHELPER STARTED";
        qInfo() << "[Main] #########################################################################################";

        QStringList arguments = QCoreApplication::arguments();
        if(arguments.contains("-clear-settings"))
        {
            qInfo() << "[Main] WARNING: CLEARING ALL REGISTRY SETTINGS";
            OptionsAccessor settings;
            settings.remove("");
        }

        if(arguments.contains("--smoke-test") || arguments.contains("--health-resource-test"))
        {
            qInfo() << "[Main] Running smoke test...";
            bool skipOpenGL = arguments.contains("--skip-opengl");
            SmokeTestRunner smokeTest(skipOpenGL);
            const int reportIndex = arguments.indexOf("--test-report");
            if(reportIndex >= 0 && reportIndex + 1 >= arguments.size())
            {
                qCritical() << "[Main] --test-report requires an output path";
                return 1;
            }
            return smokeTest.run(arguments.contains("--health-resource-test"),
                                 reportIndex >= 0 ? arguments.at(reportIndex + 1) : QString());
        }

        MainWindow* w = new MainWindow;
        w->show();

        // Developer tool: time entry switching on a campaign, then exit without saving
        const int profileIndex = arguments.indexOf("--profile-entries");
        if(profileIndex >= 0)
        {
            if(profileIndex + 1 >= arguments.size())
            {
                qCritical() << "[Main] --profile-entries requires a campaign file";
                return 1;
            }
            const int profileReportIndex = arguments.indexOf("--profile-report");
            const QString profileReport = ((profileReportIndex >= 0) && (profileReportIndex + 1 < arguments.size())) ? arguments.at(profileReportIndex + 1) : QString();
            EntrySwitchProfiler* profiler = new EntrySwitchProfiler(w, arguments.at(profileIndex + 1), profileReport, w);
            profiler->start();
        }

        result = a.exec();

        qInfo() << "[Main] DMHelper exiting...";

        delete w;
        w = nullptr;

        qInfo() << "[Main] #########################################################################################";
        qInfo() << "[Main]                                 DMHELPER SHUT DOWN";
        qInfo() << "[Main] #########################################################################################";

    } catch (const std::exception& e) {
        qDebug() << "DMHelper threw an exception: " << e.what();
    } catch (...) {
        qDebug() << "DMHelper threw an unknown exception";
    }

    return result;
}
