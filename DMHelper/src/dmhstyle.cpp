#include "dmhstyle.h"
#include "dmconstants.h"
#include "themediconengine.h"
#include <QApplication>
#include <QDir>
#include <QHash>
#include <QImageReader>
#include <QLabel>
#include <QStyleFactory>
#include <QStyleHints>
#include <QStyleOption>
#include <QPainter>
#include <QTabBar>

// The flame colours
static const QColor FLAME_ORANGE(0xF7, 0x7C, 0x20);     // base orange: checked buttons, the active combatant, accents
static const QColor FLAME_HIGHLIGHT(0xF8, 0xC9, 0x37);  // highlight: selections and hover
static const QColor FLAME_DARK(0xB8, 0x3C, 0x06);       // darker highlight: borders of checked buttons, links

// The neutral colours: light mode uses the surface as background and the ink for text and lines, dark mode the reverse
static const QColor NEUTRAL_LIGHT(0xF2, 0xF1, 0xEF);    // slightly greyish white
static const QColor NEUTRAL_DARK(0x1F, 0x1E, 0x1D);     // slightly greyish black

static const char* const BASE_STYLE_NAME = "Fusion";

// Palette roles as a mix of the background towards the text colour (0 = background, 1 = text)
static constexpr qreal MIX_ALTERNATE_BASE = 0.04;
static constexpr qreal MIX_TOOLTIP = 0.04;
static constexpr qreal MIX_BUTTON = 0.07;
static constexpr qreal MIX_MIDLIGHT = 0.12;
static constexpr qreal MIX_DARK_MODE_LIGHT = 0.18;      // dark mode has no white to lighten towards
static constexpr qreal MIX_DISABLED_HIGHLIGHT = 0.25;
static constexpr qreal MIX_MID = 0.35;
static constexpr qreal MIX_DISABLED_TEXT = 0.45;
static constexpr qreal MIX_PLACEHOLDER = 0.50;
static constexpr qreal MIX_DARK = 0.55;
static constexpr qreal MIX_SHADOW = 0.80;

// Button state panels
static constexpr int PANEL_CHECKED_ALPHA = 170;         // orange fill of a checked button
static constexpr int PANEL_CHECKED_HOVER_ALPHA = 215;
static constexpr int PANEL_PRESSED_ALPHA = 120;
static constexpr int PANEL_HOVER_ALPHA = 90;            // highlight fill of a hovered button
static constexpr int PANEL_DISABLED_ALPHA_DIVISOR = 3;  // a disabled checked button keeps a faint fill
static constexpr qreal PANEL_RADIUS = 3.0;
static constexpr qreal PANEL_BORDER_WIDTH = 1.0;
static constexpr int TAB_SELECTED_EDGE_WIDTH = 3;      // the orange edge of the selected tab
static constexpr int DARK_LIGHTNESS_LIMIT = 128;        // a window colour darker than this is a dark palette

// The application images that can have a dark version (see ThemedIconEngine)
static const char* const APP_IMAGE_FOLDER = ":/img/data/";
static const char* const APP_IMAGE_FILTER = "*.png";
static constexpr int SIZE_KEY_SHIFT = 32;

// An application image with a dark version. Label pixmaps don't remember their file, so a label's image is recognised
// by its size and then its content.
struct ThemedImage
{
    QString lightFile;
    QString darkFile;
    size_t lightHash = 0;
    size_t darkHash = 0;
    bool hashed = false;
};

static QList<ThemedImage> s_themedImages;
static QMultiHash<quint64, qsizetype> s_themedImagesBySize;
static bool s_themedImagesIndexed = false;

static QColor mixColor(const QColor& from, const QColor& to, qreal fraction)
{
    return QColor::fromRgbF(from.redF() + ((to.redF() - from.redF()) * fraction),
                            from.greenF() + ((to.greenF() - from.greenF()) * fraction),
                            from.blueF() + ((to.blueF() - from.blueF()) * fraction));
}

static QColor withAlpha(const QColor& color, int alpha)
{
    QColor result(color);
    result.setAlpha(alpha);
    return result;
}

static quint64 sizeKey(const QSize& size)
{
    return (static_cast<quint64>(static_cast<quint32>(size.width())) << SIZE_KEY_SHIFT) | static_cast<quint32>(size.height());
}

static size_t pixmapHash(const QPixmap& pixmap)
{
    const QImage image = pixmap.toImage();
    return qHashBits(image.constBits(), static_cast<size_t>(image.sizeInBytes()));
}

// Lists the application images with a dark version by size, reading only the file headers. Done once, when the first
// label with a pixmap is polished.
static void indexThemedImages()
{
    if(s_themedImagesIndexed)
        return;

    s_themedImagesIndexed = true;
    const QString folder = QString::fromLatin1(APP_IMAGE_FOLDER);
    const QStringList names = QDir(folder).entryList(QStringList(QString::fromLatin1(APP_IMAGE_FILTER)), QDir::Files);
    for(const QString& name : names)
    {
        ThemedImage image;
        image.lightFile = folder + name;
        image.darkFile = ThemedIconEngine::darkFileName(image.lightFile);
        if(image.darkFile.isEmpty())
            continue;

        const QSize lightSize = QImageReader(image.lightFile).size();
        const QSize darkSize = QImageReader(image.darkFile).size();
        const qsizetype index = s_themedImages.size();
        s_themedImages.append(image);
        s_themedImagesBySize.insert(sizeKey(lightSize), index);
        if(darkSize != lightSize)
            s_themedImagesBySize.insert(sizeKey(darkSize), index);
    }
}

DMHStyle::DMHStyle() :
    QProxyStyle(QStyleFactory::create(QString(BASE_STYLE_NAME)))
{
}

static bool s_darkActive = false;

void DMHStyle::applyTheme(int appearance)
{
    QApplication::setStyle(new DMHStyle()); // the application takes ownership

    QStyleHints* styleHints = QGuiApplication::styleHints();
    if(styleHints)
        QObject::connect(styleHints, &QStyleHints::colorSchemeChanged, qApp, [](Qt::ColorScheme) { updatePalette(); });

    setAppearance(appearance);
}

void DMHStyle::setAppearance(int appearance)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QStyleHints* styleHints = QGuiApplication::styleHints();
    if(styleHints)
    {
        if(appearance == DMHelper::Appearance_Light)
            styleHints->setColorScheme(Qt::ColorScheme::Light);
        else if(appearance == DMHelper::Appearance_Dark)
            styleHints->setColorScheme(Qt::ColorScheme::Dark);
        else
            styleHints->unsetColorScheme();
    }
#else
    Q_UNUSED(appearance);
#endif

    // The scheme change signal may not come (no change, or an older Qt), so the palette is always set here
    updatePalette();
}

bool DMHStyle::isDarkActive()
{
    return s_darkActive;
}

QPixmap DMHStyle::themedPixmap(const QString& fileName)
{
    const QString darkFile = s_darkActive ? ThemedIconEngine::darkFileName(fileName) : QString();
    return QPixmap(darkFile.isEmpty() ? fileName : darkFile);
}

QPalette DMHStyle::createPalette(bool dark)
{
    const QColor background = dark ? NEUTRAL_DARK : NEUTRAL_LIGHT;
    const QColor text = dark ? NEUTRAL_LIGHT : NEUTRAL_DARK;
    const QColor disabledText = mixColor(background, text, MIX_DISABLED_TEXT);

    QPalette result;
    result.setColor(QPalette::Window, background);
    result.setColor(QPalette::Base, background);
    result.setColor(QPalette::AlternateBase, mixColor(background, text, MIX_ALTERNATE_BASE));
    result.setColor(QPalette::WindowText, text);
    result.setColor(QPalette::Text, text);
    result.setColor(QPalette::ButtonText, text);
    result.setColor(QPalette::Button, mixColor(background, text, MIX_BUTTON));
    result.setColor(QPalette::Light, dark ? mixColor(background, text, MIX_DARK_MODE_LIGHT) : QColor(Qt::white));
    result.setColor(QPalette::Midlight, mixColor(background, text, MIX_MIDLIGHT));
    result.setColor(QPalette::Mid, mixColor(background, text, MIX_MID));
    result.setColor(QPalette::Dark, mixColor(background, text, MIX_DARK));
    result.setColor(QPalette::Shadow, mixColor(background, text, MIX_SHADOW));
    result.setColor(QPalette::BrightText, FLAME_HIGHLIGHT);
    result.setColor(QPalette::ToolTipBase, mixColor(background, text, MIX_TOOLTIP));
    result.setColor(QPalette::ToolTipText, text);
    result.setColor(QPalette::PlaceholderText, mixColor(background, text, MIX_PLACEHOLDER));

    // The yellow highlight needs dark text in both modes
    result.setColor(QPalette::Highlight, FLAME_HIGHLIGHT);
    result.setColor(QPalette::HighlightedText, NEUTRAL_DARK);
    result.setColor(QPalette::Accent, FLAME_ORANGE);
    result.setColor(QPalette::Link, dark ? FLAME_ORANGE : FLAME_DARK);
    result.setColor(QPalette::LinkVisited, dark ? FLAME_HIGHLIGHT : FLAME_DARK);

    result.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
    result.setColor(QPalette::Disabled, QPalette::Text, disabledText);
    result.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
    result.setColor(QPalette::Disabled, QPalette::Highlight, mixColor(background, text, MIX_DISABLED_HIGHLIGHT));
    result.setColor(QPalette::Disabled, QPalette::HighlightedText, text);

    return result;
}

bool DMHStyle::isDarkScheme()
{
    QStyleHints* styleHints = QGuiApplication::styleHints();
    return (styleHints) && (styleHints->colorScheme() == Qt::ColorScheme::Dark);
}

QColor DMHStyle::flameOrange()
{
    return FLAME_ORANGE;
}

QColor DMHStyle::flameHighlight()
{
    return FLAME_HIGHLIGHT;
}

QColor DMHStyle::flameDark()
{
    return FLAME_DARK;
}

void DMHStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if((option) && (painter))
    {
        if((element == PE_PanelButtonCommand) && (option->state & State_On))
        {
            // A checked push button that isn't flat (flat ones are handled in drawControl)
            if(drawStatePanel(painter, option->rect, option->state, option->palette))
                return;
        }
        else if(element == PE_PanelButtonTool)
        {
            // Checked tool buttons always get the flame panel; auto-raise ones also on hover and press
            const bool autoRaise = (option->state & State_AutoRaise);
            if(((option->state & State_On) || ((autoRaise) && (option->state & (State_MouseOver | State_Sunken)))) &&
               (drawStatePanel(painter, option->rect, option->state, option->palette)))
                return;
        }
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void DMHStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    const QStyleOptionButton* button = qstyleoption_cast<const QStyleOptionButton*>(option);
    if((element == CE_PushButtonBevel) && (button) && (painter) && (button->features & QStyleOptionButton::Flat))
    {
        // Flat push buttons (the ribbon buttons): the flame panel for checked, pressed and hovered, then the base
        // bevel without those states so it only adds the menu indicator, if any
        if(drawStatePanel(painter, button->rect, button->state, button->palette))
        {
            QStyleOptionButton plainButton(*button);
            plainButton.state &= ~(State_On | State_Sunken | State_MouseOver);
            QProxyStyle::drawControl(element, &plainButton, painter, widget);
            return;
        }
    }

    QProxyStyle::drawControl(element, option, painter, widget);

    // The selected tab (the ribbon tabs and every other tab bar) gets a flame orange edge on the side facing away
    // from its page
    const QStyleOptionTab* tab = qstyleoption_cast<const QStyleOptionTab*>(option);
    if((element == CE_TabBarTabShape) && (tab) && (painter) && (tab->state & State_Selected))
    {
        QRect edge = tab->rect;
        switch(tab->shape)
        {
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                edge.setTop(edge.bottom() - TAB_SELECTED_EDGE_WIDTH + 1);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                edge.setRight(edge.left() + TAB_SELECTED_EDGE_WIDTH - 1);
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                edge.setLeft(edge.right() - TAB_SELECTED_EDGE_WIDTH + 1);
                break;
            default:
                edge.setBottom(edge.top() + TAB_SELECTED_EDGE_WIDTH - 1);
                break;
        }
        painter->fillRect(edge, FLAME_ORANGE);
    }
}

void DMHStyle::polish(QWidget* widget)
{
    QProxyStyle::polish(widget);
    updateLabelPixmap(qobject_cast<QLabel*>(widget));
}

void DMHStyle::updateLabelPixmap(QLabel* label)
{
    if(!label)
        return;

    const QPixmap current = label->pixmap();
    if(current.isNull())
        return;

    indexThemedImages();
    const QList<qsizetype> candidates = s_themedImagesBySize.values(sizeKey(current.size()));
    if(candidates.isEmpty())
        return;

    const size_t currentHash = pixmapHash(current);
    for(qsizetype index : candidates)
    {
        ThemedImage& image = s_themedImages[index];
        if(!image.hashed)
        {
            // Loaded the same way as the label's pixmap, so the same image gives the same content
            image.lightHash = pixmapHash(QPixmap(image.lightFile));
            image.darkHash = pixmapHash(QPixmap(image.darkFile));
            image.hashed = true;
        }

        if((s_darkActive) && (currentHash == image.lightHash))
        {
            label->setPixmap(QPixmap(image.darkFile));
            return;
        }

        if((!s_darkActive) && (currentHash == image.darkHash))
        {
            label->setPixmap(QPixmap(image.lightFile));
            return;
        }

        if((currentHash == image.lightHash) || (currentHash == image.darkHash))
            return; // already the right version
    }
}

bool DMHStyle::drawStatePanel(QPainter* painter, const QRect& rect, QStyle::State state, const QPalette& palette)
{
    const bool enabled = (state & State_Enabled);
    const bool checked = (state & State_On);
    const bool pressed = (state & State_Sunken);
    const bool hover = (state & State_MouseOver);
    const bool dark = (palette.color(QPalette::Window).lightness() < DARK_LIGHTNESS_LIMIT);

    QColor fill;
    QColor border;
    if(checked)
    {
        fill = withAlpha(FLAME_ORANGE, ((hover) || (pressed)) ? PANEL_CHECKED_HOVER_ALPHA : PANEL_CHECKED_ALPHA);
        border = dark ? FLAME_HIGHLIGHT : FLAME_DARK;
    }
    else if(pressed)
    {
        fill = withAlpha(FLAME_ORANGE, PANEL_PRESSED_ALPHA);
        border = FLAME_ORANGE;
    }
    else if((hover) && (enabled))
    {
        fill = withAlpha(FLAME_HIGHLIGHT, PANEL_HOVER_ALPHA);
        border = FLAME_HIGHLIGHT;
    }
    else
    {
        return false;
    }

    if(!enabled)
    {
        fill.setAlpha(fill.alpha() / PANEL_DISABLED_ALPHA_DIVISOR);
        border.setAlpha(border.alpha() / PANEL_DISABLED_ALPHA_DIVISOR);
    }

    const qreal inset = PANEL_BORDER_WIDTH / 2.0;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(border, PANEL_BORDER_WIDTH));
    painter->setBrush(fill);
    painter->drawRoundedRect(QRectF(rect).adjusted(inset, inset, -inset, -inset), PANEL_RADIUS, PANEL_RADIUS);
    painter->restore();
    return true;
}

void DMHStyle::updatePalette()
{
    // Set before the palette: the palette change repaints everything, and the icons pick light or dark while painting
    s_darkActive = isDarkScheme();
    QApplication::setPalette(createPalette(s_darkActive));

    // Label pixmaps aren't painted through the icon engine, so they are swapped here
    const QWidgetList widgets = QApplication::allWidgets();
    for(QWidget* widget : widgets)
        updateLabelPixmap(qobject_cast<QLabel*>(widget));
}
