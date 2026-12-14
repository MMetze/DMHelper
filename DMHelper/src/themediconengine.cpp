// The icon engine plugin below is built into the application (a static plugin, imported in main.cpp with
// Q_IMPORT_PLUGIN). This must be defined before any Qt header so moc's plugin export creates the static entry point.
#define QT_STATICPLUGIN

#include "themediconengine.h"
#include "dmhstyle.h"
#include <QIconEnginePlugin>
#include <QFile>
#include <QFileInfo>
#include <QPainter>
#include <QPixmap>

static const char* const APP_ICON_PREFIX = ":/img/data/";
static const char* const DARK_ICON_FOLDER = "dark/";
static const char* const THEMED_ICON_ENGINE_KEY = "ThemedIconEngine";

// The DMHelper logo keeps its colours in dark mode: the logo images and the File tab icons that contain the logo
static const char* const LOGO_FILE_PREFIX = "dmhelper";
static const char* const LOGO_ICON_FILES[] = { "icon_update.png", "icon_help.png" };

static bool isLogoFile(const QString& name)
{
    if(name.startsWith(QString::fromLatin1(LOGO_FILE_PREFIX), Qt::CaseInsensitive))
        return true;

    for(const char* logoIcon : LOGO_ICON_FILES)
    {
        if(name.compare(QString::fromLatin1(logoIcon), Qt::CaseInsensitive) == 0)
            return true;
    }

    return false;
}

ThemedIconEngine::ThemedIconEngine() :
    QIconEngine(),
    _lightIcon(),
    _darkIcon()
{
}

ThemedIconEngine::ThemedIconEngine(const ThemedIconEngine& other) :
    QIconEngine(other),
    _lightIcon(other._lightIcon),
    _darkIcon(other._darkIcon)
{
}

ThemedIconEngine::~ThemedIconEngine()
{
}

QString ThemedIconEngine::darkFileName(const QString& fileName)
{
    // Only the icons directly in :/img/data/ have dark versions
    const QString prefix = QString::fromLatin1(APP_ICON_PREFIX);
    if(!fileName.startsWith(prefix))
        return QString();

    const QString name = fileName.mid(prefix.length());
    if((name.contains(QChar('/'))) || (isLogoFile(name)))
        return QString();

    const QString darkName = prefix + QString::fromLatin1(DARK_ICON_FOLDER) + name;
    return QFile::exists(darkName) ? darkName : QString();
}

void ThemedIconEngine::paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state)
{
    currentIcon().paint(painter, rect, Qt::AlignCenter, mode, state);
}

QPixmap ThemedIconEngine::pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state)
{
    return currentIcon().pixmap(size, mode, state);
}

QPixmap ThemedIconEngine::scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale)
{
    return currentIcon().pixmap(size, scale, mode, state);
}

QSize ThemedIconEngine::actualSize(const QSize& size, QIcon::Mode mode, QIcon::State state)
{
    return currentIcon().actualSize(size, mode, state);
}

QList<QSize> ThemedIconEngine::availableSizes(QIcon::Mode mode, QIcon::State state)
{
    return currentIcon().availableSizes(mode, state);
}

void ThemedIconEngine::addPixmap(const QPixmap& pixmap, QIcon::Mode mode, QIcon::State state)
{
    // A pixmap has no file name, so there is no dark version: both modes draw it
    _lightIcon.addPixmap(pixmap, mode, state);
    _darkIcon.addPixmap(pixmap, mode, state);
}

void ThemedIconEngine::addFile(const QString& fileName, const QSize& size, QIcon::Mode mode, QIcon::State state)
{
    Q_UNUSED(size);

    // Loaded as pixmaps: QIcon from a .png file would come back to this engine
    const QPixmap lightPixmap(fileName);
    if(lightPixmap.isNull())
        return;

    _lightIcon.addPixmap(lightPixmap, mode, state);

    const QString darkName = darkFileName(fileName);
    const QPixmap darkPixmap = darkName.isEmpty() ? QPixmap() : QPixmap(darkName);
    _darkIcon.addPixmap(darkPixmap.isNull() ? lightPixmap : darkPixmap, mode, state);
}

QString ThemedIconEngine::key() const
{
    return QString::fromLatin1(THEMED_ICON_ENGINE_KEY);
}

QIconEngine* ThemedIconEngine::clone() const
{
    return new ThemedIconEngine(*this);
}

bool ThemedIconEngine::isNull()
{
    return _lightIcon.isNull();
}

const QIcon& ThemedIconEngine::currentIcon() const
{
    return DMHStyle::isDarkActive() ? _darkIcon : _lightIcon;
}

// The plugin that makes QIcon use ThemedIconEngine for every .png file (see themediconengine.json)
class ThemedIconEnginePlugin : public QIconEnginePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QIconEngineFactoryInterface_iid FILE "themediconengine.json")

public:
    virtual QIconEngine* create(const QString& fileName = QString()) override
    {
        ThemedIconEngine* engine = new ThemedIconEngine();
        if(!fileName.isEmpty())
            engine->addFile(fileName, QSize(), QIcon::Normal, QIcon::Off);
        return engine;
    }
};

#include "themediconengine.moc"
